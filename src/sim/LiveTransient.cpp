#include "sim/Simulator.h"
#include "sim/SimulatorCore.h"

#include "core/Language.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <complex>
#include <vector>

namespace csm
{

// ---------------------------------------------------------------- 增量瞬态
struct LiveTransient::Impl {
  QHash<int, double> worstReverse; // 极性电容见过的最严重反向电压
  QHash<int, double> worstOvervoltage; // 填了额定电压的电容见过的最大端电压
  Circuit circuit;
  Netlist net;
  Problem problem;
  DiodeModel diode;
  ElementState state;
  std::vector<double> x;
  QStringList names;
  double h = 1e-5;
  double t = 0.0;
  bool started = false;
};

LiveTransient::LiveTransient()
  : m_impl(new Impl)
{
}

LiveTransient::~LiveTransient() = default;

bool LiveTransient::start(const Circuit & circuit, double step, QString * error)
{
  Impl & d = *m_impl;
  d.circuit = circuit;
  d.h = step > 0.0 ? step : 1e-5;
  d.net = circuit.buildNetlist();
  if(!d.net.valid) {
    if(error)
      *error = d.net.error;
    return false;
  }
  if(d.net.nodeCount == 0) {
    if(error)
      *error = CSM_TR("The circuit has no solvable nodes.");
    return false;
  }

  d.diode = DiodeModel();
  d.diode.vt = kBoltzmann * (273.15 + 27.0) / kElectron;
  d.problem = buildProblem(d.circuit, d.net);
  d.x.assign(size_t(d.problem.nNodes + d.problem.nBranches), 0.0);
  d.state = ElementState();
  d.worstReverse.clear();
  d.worstOvervoltage.clear();
  d.t = 0.0;

  if(!newtonSolve(d.problem, d.state, false, 0.0, 0.0, d.x, d.diode, error))
    return false;
  updateState(d.problem, d.state, d.x);

  // 采样向量的名字直接取 makeSignals()：以前这里另抄了一份顺序，
  // 每加一种信号（差分测试点）就得同步两处，漏一处就画不出曲线
  d.names.clear();
  for(const Signal & signal : makeSignals(d.problem))
    d.names << signal.name;

  d.started = true;
  return true;
}

bool LiveTransient::updateCircuit(const Circuit & circuit, QString * error)
{
  Impl & d = *m_impl;
  if(!d.started)
    return start(circuit, d.h, error);

  Netlist net = circuit.buildNetlist();
  if(!net.valid) {
    if(error)
      *error = net.error;
    return false;
  }
  if(net.nodeCount == 0) {
    if(error)
      *error = CSM_TR("The circuit has no solvable nodes.");
    return false;
  }

  // 拓扑是否一致：节点数相同，且每个元件的引脚落点都没变
  const bool sameTopology = net.nodeCount == d.net.nodeCount && net.compPins == d.net.compPins;

  const double t = d.t; // 时间轴继续走，不清零
  ElementState oldState = d.state;
  std::vector<double> oldX = d.x;

  d.circuit = circuit;
  d.net = net;
  d.problem = buildProblem(d.circuit, d.net);

  const int size = d.problem.nNodes + d.problem.nBranches;
  const bool keepState = sameTopology && int(oldX.size()) == size;
  d.t = t;

  if(keepState) {
    // 只是改了数值（电阻、电容、电源值……）：状态变量必须原样留着。
    // 以前这里顺手重解了一次直流工作点，updateState 再把 capV 覆盖成直流值，
    // 于是「充电到一半改个电阻」电容会瞬间跳到稳态电压 —— 电容电压不能突变。
    // 下一次 advance() 会用新的参数和这份历史算出正确的一步。
    d.x = oldX;
    d.state = oldState;
  }
  else {
    // 拓扑变了：旧的状态变量对不上，按新电路从工作点重来
    d.state = ElementState();
    d.x.assign(size_t(size), 0.0);
    if(!newtonSolve(d.problem, d.state, false, 0.0, d.t, d.x, d.diode, error))
      return false;
    updateState(d.problem, d.state, d.x);
  }
  trackCapStresses(d.problem, d.x, d.worstReverse, d.worstOvervoltage);

  d.names.clear();
  for(int i = 1; i <= d.problem.nNodes; ++i)
    d.names << QStringLiteral("V(%1)").arg(i);
  for(const Component * comp : d.problem.elements) {
    const int count = currentSlotCount(d.problem, *comp);
    for(int slot = 0; slot < count; ++slot)
      d.names << currentSignalName(*comp, slot);
  }
  // 带参考地的测试点：与 sample()/makeSignals() 一致，补一条差分信号
  for(const Component * comp : d.problem.elements) {
    if(!isVoltageTap(comp->type) || comp->enumRef<GroundKind>("groundKind") == GroundKind::Gnd)
      continue;
    const int a = d.problem.nodeOf(comp->id, 0);
    const int b = d.problem.referenceNode.value(int(comp->enumRef<GroundKind>("groundKind")), 0);
    if(a > 0)
      d.names << QStringLiteral("V(%1,%2)").arg(a).arg(b);
  }
  // 差分电压测试点：与 sample()/makeSignals() 一致
  for(const Component * comp : d.problem.elements) {
    if(comp->type != ComponentType::DiffProbe)
      continue;
    const int a = d.problem.nodeOf(comp->id, 0);
    const int b = d.problem.nodeOf(comp->id, 1);
    if(a > 0 || b > 0)
      d.names << QStringLiteral("V(%1,%2)").arg(a).arg(b);
  }
  // 万用表：与 makeSignals 的末尾顺序一致（名字就是参考编号，单位随档位）
  for(const Component * comp : d.problem.elements) {
    if(comp->type == ComponentType::Multimeter)
      d.names << comp->text("refdes");
  }
  return true;
}

bool LiveTransient::advance(int steps, QString * error)
{
  Impl & d = *m_impl;
  if(!d.started)
    return false;

  for(int i = 0; i < steps; ++i) {
    d.t += d.h;
    if(!newtonSolve(d.problem, d.state, true, d.h, d.t, d.x, d.diode, error))
      return false;
    if(applySlewLimit(d.problem, d.state, d.x, true, d.h)
       && !newtonSolve(d.problem, d.state, true, d.h, d.t, d.x, d.diode, error))
      return false;
    updateState(d.problem, d.state, d.x, true, d.h);
    updateAcMeters(d.problem, d.state, d.x, d.h);
    trackCapStresses(d.problem, d.x, d.worstReverse, d.worstOvervoltage);
  }
  return true;
}

double LiveTransient::time() const
{
  return m_impl->t;
}

double LiveTransient::step() const
{
  return m_impl->h;
}

int LiveTransient::nodeCount() const
{
  return m_impl->problem.nNodes;
}

const QStringList & LiveTransient::signalNames() const
{
  return m_impl->names;
}

QHash<int, double> LiveTransient::reverseCapacitors() const
{
  QHash<int, double> result;
  const Impl & d = *m_impl;
  for(auto it = d.worstReverse.constBegin(); it != d.worstReverse.constEnd(); ++it) {
    if(it.value() < kCapReverseLimit)
      result.insert(it.key(), it.value());
  }
  return result;
}

QHash<int, double> LiveTransient::overvoltedCapacitors() const
{
  const Impl & d = *m_impl;
  return overvoltedCaps(d.problem, d.worstOvervoltage);
}

QVector<double> LiveTransient::values() const
{
  QVector<double> out;
  sample(m_impl->problem, m_impl->x, m_impl->state, true, m_impl->h, m_impl->t, m_impl->diode,
         out);
  return out;
}


} // namespace csm
