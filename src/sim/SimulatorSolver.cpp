#include "sim/SimulatorCore.h"
#include "sim/ModelLibrary.h"

#include "core/Language.h"
#include "core/Units.h"

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <vector>

namespace csm
{

namespace
{

double cachedModelCurrent(const QVector<CachedModelStamp> & stamps, const Problem & p,
                          const Component & component, const std::vector<double> & x)
{
  double current = 0.0;
  for(const CachedModelStamp & stamp : stamps) {
    switch(static_cast<ModelStatement::Kind>(stamp.kind)) {
      case ModelStatement::Conductance: {
          const int n1 = p.nodeOf(component.id, stamp.a);
          const int n2 = p.nodeOf(component.id, stamp.b);
          current += stamp.real * (p.voltage(x, n1) - p.voltage(x, n2));
          break;
        }
      case ModelStatement::Current:
        current += stamp.real;
        break;
      case ModelStatement::Branch: {
          const int br = p.branchOf.value(component.id, -1);
          if(br >= 0)
            current += x[size_t(p.nNodes + br)];
          break;
        }
      case ModelStatement::Open:
        break;
    }
  }
  return current;
}

double modelComponentCurrent(const Model & model, const Component & component,
                             const Problem & p, const ElementState & st, bool transient,
                             double h, double t, int elementIndex,
                             const std::vector<double> & x)
{
  const QVector<ModelStatement> & block = transient
                                          ? (model.transient.isEmpty() ? model.dc : model.transient) : model.dc;
  ModelEvalContext context;
  context.component = &component;
  context.h = h;
  context.t = t;
  if(model.usesValue)
    context.value = p.elementValues.at(elementIndex);
  if(model.usesClosed)
    context.closed = p.elementClosed.at(elementIndex);
  if(model.usesSource)
    context.source = component.sourceValueAt(t);
  if(model.usesCapV)
    context.capV = st.capV.value(component.id, 0.0);
  if(model.usesIndI)
    context.indI = st.indI.value(component.id, 0.0);
  if(model.usesSwitch) {
    context.switchOn = p.elementSwitchOn.at(elementIndex);
    context.switchOff = p.elementSwitchOff.at(elementIndex);
  }

  double current = 0.0;
  for(const ModelStatement & statement : block) {
    if(statement.kind == ModelStatement::Open)
      continue;
    if(statement.kind == ModelStatement::Branch) {
      const int br = p.branchOf.value(component.id, -1);
      if(br >= 0)
        current += x[size_t(p.nNodes + br)];
      continue;
    }
    if(statement.expressions.isEmpty() || !statement.expressions.at(0).valid)
      continue;
    const double value = statement.expressions.at(0).evaluate(context);
    if(statement.kind == ModelStatement::Conductance) {
      const int n1 = p.nodeOf(component.id, statement.a);
      const int n2 = p.nodeOf(component.id, statement.b);
      current += value * (p.voltage(x, n1) - p.voltage(x, n2));
    }
    else if(statement.kind == ModelStatement::Current) {
      current += value;
    }
  }
  return current;
}

} // namespace

// ---------------------------------------------------------------- 牛顿迭代
bool newtonSolve(const Problem & p, ElementState & st, bool transient, double h, double t,
                 std::vector<double> & x, const DiodeModel & dm, QString * error)
{
  const int n = p.nNodes + p.nBranches;
  Matrix<double> a(n);
  std::vector<double> b(size_t(n), 0.0);
  std::vector<double> xnew;
  if(int(x.size()) != n)
    x.assign(size_t(n), 0.0);

  const double reltol = 1e-6;
  const double abstol = 1e-9;

  for(int iter = 0; iter < 500; ++iter) {
    a.zero();
    std::fill(b.begin(), b.end(), 0.0);
    assembleReal(p, st, transient, h, t, a, b, dm, x);

    QString solveError;
    if(!a.solve(b, xnew, &solveError)) {
      if(error)
        *error = solveError + CSM_TR(
                   ". Check for shorted voltage sources or parallel ideal sources, "
                   "or for floating nodes that are not connected.");
      return false;
    }

    double maxAbs = 0.0;
    double maxDelta = 0.0;
    for(int i = 0; i < n; ++i) {
      if(!std::isfinite(xnew[size_t(i)])) {
        if(error)
          *error = CSM_TR("The solution contains non-finite values; the circuit may be diverging.");
        return false;
      }
      if(i < p.nNodes) {
        maxAbs = std::max(maxAbs, std::abs(xnew[size_t(i)]));
        maxDelta = std::max(maxDelta, std::abs(xnew[size_t(i)] - x[size_t(i)]));
      }
    }
    x = xnew;

    // 二极管电压限幅更新
    bool hasDiode = false;
    double diodeDelta = 0.0;
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::Diode && cp->type != ComponentType::Zener
         && cp->type != ComponentType::Led && cp->type != ComponentType::Optocoupler)
        continue;
      hasDiode = true;
      const int n1 = p.nodeOf(cp->id, 0);
      const int n2 = p.nodeOf(cp->id, 1);
      const double vNew = p.voltage(x, n1) - p.voltage(x, n2);
      const double vOld = st.diodeV.value(cp->id, 0.0);
      // 限幅必须和 stamp 用同一个模型：拿普通二极管的 0.9 V 上限去卡 LED，
      // 或者反过来，都会让迭代收敛到错误工作点（表现为电流天文数字）
      double vLim = 0.0;
      if(cp->type == ComponentType::Zener) {
        // 正反两个结各限各的：正向按 vf、反向按 Vz
        const ZenerModel zm = zenerModel(*cp, dm.vt);
        if(vNew >= 0.0) {
          vLim = pnjlim(vNew, std::max(vOld, 0.0), zm.fwd.nvt(), zm.fwd.vcrit(),
                        zm.fwd.vmax);
        }
        else {
          const double uNew = -vNew;
          const double uOld = std::max(-vOld, 0.0);
          vLim = -pnjlim(uNew, uOld, zm.rev.nvt(), zm.rev.vcrit(), zm.rev.vmax);
        }
      }
      else {
        const DiodeModel model = diodeModelFor(*cp, dm.vt);
        vLim = pnjlim(vNew, vOld, model.nvt(), model.vcrit(), model.vmax);
      }
      diodeDelta = std::max(diodeDelta, std::abs(vLim - vOld));
      st.diodeV.insert(cp->id, vLim);
    }

    // 三极管：两个 PN 结同样用 pnjlim 限幅，避免指数项把迭代踢飞。
    // PNP 的结电压先取反再限幅，存储的始终是“归一化后”的正向结电压。
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::Npn && cp->type != ComponentType::Pnp)
        continue;
      const double sign = isPType(cp->type) ? -1.0 : 1.0;
      hasDiode = true;
      const int nc = p.nodeOf(cp->id, 0);
      const int nb = p.nodeOf(cp->id, 1);
      const int ne = p.nodeOf(cp->id, 2);
      const double vb = p.voltage(x, nb);
      const double vbeOld = st.bjtVbe.value(cp->id, 0.0);
      const double vbcOld = st.bjtVbc.value(cp->id, 0.0);
      const double vbe = pnjlim(sign * (vb - p.voltage(x, ne)), vbeOld, dm.vt, 0.8);
      const double vbc = pnjlim(sign * (vb - p.voltage(x, nc)), vbcOld, dm.vt, 0.8);
      diodeDelta = std::max({diodeDelta, std::abs(vbe - vbeOld), std::abs(vbc - vbcOld)});
      st.bjtVbe.insert(cp->id, vbe);
      st.bjtVbc.insert(cp->id, vbc);
    }

    // 运放：内部输出 y 每轮迭代推进一次，饱和的线性化点跟着走。
    // 这里不加压摆率 —— 限速是「每个时间步」的约束，放进迭代里会让解每轮
    // 只能挪 SR·h，大信号永远追不上。
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::OpAmp)
        continue;
      hasDiode = true;
      const double a0 = cp->number("value") > 1.0 ? cp->number("value") : 1e5;
      const double vd = p.voltage(x, p.nodeOf(cp->id, 0))
                        - p.voltage(x, p.nodeOf(cp->id, 1)) - cp->number("vos");
      double railMid = 0.0;
      double railHalf = 1.0;
      opampSatRange(*cp, &railMid, &railHalf);
      const double yOld = st.opampYIter.value(cp->id, st.opampY.value(cp->id, railMid));
      double y = a0 * vd;
      if(transient && cp->number("gbw") > 0.0) {
        const double tau = a0 / (2.0 * kPi * cp->number("gbw"));
        const double hOverTau = h / std::max(tau, 1e-18);
        const double yPrev = st.opampY.value(cp->id, railMid);
        y = (yPrev + hOverTau * a0 * vd) / (1.0 + hOverTau);
      }
      // 归一化到「伏特」量级再比，免得 A0 很大时这个判据压过别的
      diodeDelta = std::max(diodeDelta, std::abs(y - yOld) / std::max(a0, 1.0));
      st.opampYIter.insert(cp->id, y);
    }

    // TL431：记录参考端电压（相对阳极）与阴极-阳极电压
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::Tl431)
        continue;
      hasDiode = true;
      const int nr = p.nodeOf(cp->id, 0);
      const int na = p.nodeOf(cp->id, 1);
      const int nk = p.nodeOf(cp->id, 2);
      const double vrefOld = st.tlVref.value(cp->id, 0.0);
      const double vrefNew = p.voltage(x, nr) - p.voltage(x, na);
      // 参考端每步最多变化 0.1 V：指数分流管的跨导很高，放开会来回振荡
      const double vref = vrefOld + std::max(-0.1, std::min(vrefNew - vrefOld, 0.1));
      diodeDelta = std::max(diodeDelta, std::abs(vref - vrefOld));
      st.tlVref.insert(cp->id, vref);

      const double vkaNew = p.voltage(x, na) - p.voltage(x, nk); // 阳极相对阴极
      const double vkaOld = st.diodeV.value(cp->id, 0.0);
      const double vka = pnjlim(vkaNew, vkaOld, dm.nvt(), dm.vcrit(), 1.0);
      diodeDelta = std::max(diodeDelta, std::abs(vka - vkaOld));
      st.diodeV.insert(cp->id, vka);
    }

    // 光耦：记录输出侧 Vce，供饱和判断用
    // 每步最多变化 0.1 V —— 饱和区边界是不连续点，放开步长会来回振荡
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::Optocoupler)
        continue;
      hasDiode = true;
      const int nc = p.nodeOf(cp->id, 2);
      const int ne = p.nodeOf(cp->id, 3);
      // 每步最多变化 0.5 V：恒流源跨到饱和区时增益很大，放开会来回振荡；
      // 同时把变化量计入收敛判据，避免状态还没走到就被判为收敛
      const double vceOld = st.optoVce.value(cp->id, 0.0);
      const double vceNew = p.voltage(x, nc) - p.voltage(x, ne);
      diodeDelta = std::max(diodeDelta, std::abs(vceNew - vceOld));
      st.optoVce.insert(cp->id, vceNew);
    }

    // MOSFET / IGBT：栅源、漏源电压每步最多变化 0.5 V，给平方律模型做阻尼
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::Nmos && cp->type != ComponentType::Pmos
         && cp->type != ComponentType::Igbt)
        continue;
      const double sign = isPType(cp->type) ? -1.0 : 1.0;
      hasDiode = true;
      const int n1 = p.nodeOf(cp->id, 0);
      const int ng = p.nodeOf(cp->id, 1);
      const int n2 = p.nodeOf(cp->id, 2);
      const double vgsOld = st.mosVgs.value(cp->id, 0.0);
      const double vdsOld = st.mosVds.value(cp->id, 0.0);
      const double vgsNew = sign * (p.voltage(x, ng) - p.voltage(x, n2));
      const double vdsNew = sign * (p.voltage(x, n1) - p.voltage(x, n2));
      // 步长按电压量级放大：高压开关电路里漏源电压一步要跳几百伏，
      // 固定 0.5 V 的限幅会让迭代爬几百次都到不了解（150 次上限直接失败）
      const double vgsStep = std::max(0.5, 0.25 * std::abs(vgsOld));
      const double vdsStep = std::max(0.5, 0.25 * std::abs(vdsOld));
      const double vgs = vgsOld + std::max(-vgsStep, std::min(vgsNew - vgsOld, vgsStep));
      const double vds = vdsOld + std::max(-vdsStep, std::min(vdsNew - vdsOld, vdsStep));
      diodeDelta = std::max({diodeDelta, std::abs(vgs - vgsOld), std::abs(vds - vdsOld)});
      st.mosVgs.insert(cp->id, vgs);
      st.mosVds.insert(cp->id, vds);
    }

    // 逻辑门：按当前解重新判定每个门的输出电平。数字状态必须进迭代，
    // 否则直流工作点会停在「所有门都是低电平」上。
    double gateDelta = 0.0;
    for(const Component * cp : p.elements) {
      if(cp->type != ComponentType::LogicGate)
        continue;
      const double oldLevel = st.gateLevel.value(cp->id, 0.0);
      const double level = gateLevelFor(p, *cp, x, st);
      gateDelta = std::max(gateDelta, std::abs(level - oldLevel));
      st.gateLevel.insert(cp->id, level);
    }

    const bool nodeConverged = maxDelta <= reltol * (1.0 + maxAbs) + abstol;
    const bool diodeConverged = !hasDiode || diodeDelta <= 1e-7;
    // 门电平只要还在翻转就说明逻辑还没稳定，接着迭代
    const bool gateConverged = gateDelta <= 1e-9;
    if(nodeConverged && diodeConverged && gateConverged && iter >= 1) {
      if(maxAbs > 1e9) {
        if(error)
          *error = CSM_TR("Node voltages exceed a sane range (>1 GV); check the circuit wiring.");
        return false;
      }
      return true;
    }
  }

  if(error)
    *error = CSM_TR("Newton iteration did not converge in 500 steps; check the loops with diodes or switches.");
  return false;
}


// ---------------------------------------------------------------- 结果采样
void sample(const Problem & p, const std::vector<double> & x, const ElementState & st,
            bool transient, double h, double t, const DiodeModel & dm, QVector<double> & out)
{
  ensureModelStepCache(p, st, transient, h, t);
  out.clear();
  out.reserve(p.nNodes + p.elements.size() + 2);

  for(int i = 1; i <= p.nNodes; ++i)
    out.append(p.voltage(x, i));

  for(int elementIndex = 0; elementIndex < p.elements.size(); ++elementIndex) {
    const Component & comp = *p.elements.at(elementIndex);
    const Model * elementModel = p.elementModels.value(elementIndex, nullptr);

    // 变压器一个绕组一路电流：初级是 I(T1)，其余 I(T1.2) / I(T1.3)。
    // 每条绕组支路本身就是一个未知量，直接取即可。
    if(comp.type == ComponentType::Transformer) {
      const QVector<int> branches = p.windingBranches.value(comp.id);
      if(branches.isEmpty()) {
        out.append(0.0);   // 没登记上也要占一路，保持布局一致
        continue;
      }
      for(int br : branches) {
        const size_t idx = size_t(p.nNodes + br);
        out.append(idx < x.size() ? x[idx] : 0.0);
      }
      continue;
    }

    const int n1 = p.nodeOf(comp.id, 0);
    const int n2 = p.nodeOf(comp.id, 1);
    const double v = p.voltage(x, n1) - p.voltage(x, n2);
    double current = 0.0;
    if(elementModel) {
      const QVector<CachedModelStamp> & cached = transient
                                                 ? p.elementStaticTransient.at(elementIndex) : p.elementStaticDc.at(elementIndex);
      if(!cached.isEmpty()) {
        out.append(cachedModelCurrent(cached, p, comp, x));
        continue;
      }
      const QVector<CachedModelStamp> & stepCached = p.elementStepModels.at(elementIndex);
      if(!stepCached.isEmpty()) {
        out.append(cachedModelCurrent(stepCached, p, comp, x));
        continue;
      }
      current = modelComponentCurrent(*elementModel, comp, p, st, transient, h, t,
                                      elementIndex, x);
      out.append(current);
      continue;
    }

    switch(comp.type) {
      case ComponentType::LogicGate: {
          // 输出端灌进负载的电流（正号表示往外送）
          const int outPin = gateInputCount(comp.enumRef<GateKind>("gateKind"));
          const int nout = p.nodeOf(comp.id, outPin);
          const double level = st.gateLevel.value(comp.id, 0.0);
          current = (level - p.voltage(x, nout)) / kGateRout;
          break;
        }
      case ComponentType::Ground:
      case ComponentType::NetLabel:
        // 接地符号与网络标签本身没有电流可采
        break;
      case ComponentType::Transformer:
      case ComponentType::Ob2362:
      case ComponentType::SignalGenerator:
      case ComponentType::OpAmp:
      case ComponentType::Vcvs:
      case ComponentType::Ccvs:
      case ComponentType::CurrentProbe: {
          const int br = p.branchOf.value(comp.id, -1);
          if(br >= 0)
            current = x[size_t(p.nNodes + br)];
          break;
        }
      case ComponentType::Vccs: {
          // 输出电流 = 增益 × 控制电压；VCCS 两端节点是 0/1
          const int cp = p.nodeOf(comp.id, 2);
          const int cn = p.nodeOf(comp.id, 3);
          current = comp.number("value") * (p.voltage(x, cp) - p.voltage(x, cn));
          break;
        }
      case ComponentType::Cccs: {
          const int sense = p.senseBranch.value(comp.id, -1);
          if(sense >= 0) {
            const size_t idx = size_t(p.nNodes + sense);
            current = comp.number("value") * (idx < x.size() ? x[idx] : 0.0);
          }
          break;
        }
      case ComponentType::Diode:
      case ComponentType::Led: {
          const DiodeModel model = diodeModelFor(comp, dm.vt);
          current = model.current(v);
          break;
        }
      case ComponentType::Zener: {
          current = zenerModel(comp, dm.vt).current(v);
          break;
        }
      case ComponentType::Tl431: {
          // 报告阴极吸入的电流
          const double vref0 = comp.number("value") > 0.5 ? comp.number("value") : 2.495;
          const double vref = st.tlVref.value(comp.id, 0.0);
          constexpr double kTlGain = 100.0;
          current = kTlGain * std::max(vref - vref0, 0.0);
          break;
        }

      case ComponentType::Optocoupler: {
          const DiodeModel model = ledModel(comp.number("vf"), dm.vt);
          current = model.current(v);
          break;
        }
      case ComponentType::SpdtSwitch: {
          const int common = p.nodeOf(comp.id, 0);
          const int active = p.nodeOf(comp.id, comp.flag("closed") ? 1 : 2);
          current = (p.voltage(x, common) - p.voltage(x, active))
                    / comp.effectiveSwitchOnResistance();
          break;
        }
      case ComponentType::DpdtSwitch: {
          // 与单刀双掷一样只报第一刀的电流，第二刀走同一个状态
          const int common = p.nodeOf(comp.id, 0);
          const int active = p.nodeOf(comp.id, comp.flag("closed") ? 1 : 2);
          current = (p.voltage(x, common) - p.voltage(x, active))
                    / comp.effectiveSwitchOnResistance();
          break;
        }
      case ComponentType::Potentiometer: {
          // 报左边那一段的电流；滑臂到端点时另一段没有电流
          const int wiper = p.nodeOf(comp.id, 2);
          const double total = std::max(comp.number("value"), 1e-3);
          const double left = std::max(total * comp.number("wiper"), 1e-3);
          current = (p.voltage(x, n1) - p.voltage(x, wiper)) / left;
          break;
        }
      case ComponentType::Npn:
      case ComponentType::Pnp: {
          const double vbe = st.bjtVbe.value(comp.id, 0.0);
          const double vbc = st.bjtVbc.value(comp.id, 0.0);
          const double sign = isPType(comp.type) ? -1.0 : 1.0;
          current = sign * bjtOperating(vbe, vbc, comp.number("beta"), dm.vt).ic;
          break;
        }
      case ComponentType::Nmos:
      case ComponentType::Pmos: {
          const double vgs = st.mosVgs.value(comp.id, 0.0);
          const double vds = st.mosVds.value(comp.id, 0.0);
          const double sign = isPType(comp.type) ? -1.0 : 1.0;
          current = sign * mosSwitchOperating(vgs, vds, comp.number("vth"), comp.number("rdsOn")).id;
          break;
        }
      case ComponentType::Igbt: {
          const double vge = st.mosVgs.value(comp.id, 0.0);
          const double vce = st.mosVds.value(comp.id, 0.0);
          const double vf = std::max(comp.number("vf"), 0.0);
          current = mosOperating(vge, vce - vf, comp.number("vth"), comp.number("k")).id;
          break;
        }
      case ComponentType::MeasureProbe:
      case ComponentType::Probe:
      case ComponentType::DiffProbe:
        break;
      case ComponentType::Multimeter:
        // 读数走专属的 XMM 信号（与 makeSignals 末尾的顺序一致），这里不产生元件电流
        break;
    }
    out.append(current);
  }

  // 与 makeSignals 的顺序保持一致：带参考地的测试点补一条差分值
  for(const Component * cp : p.elements) {
    if(!isVoltageTap(cp->type) || cp->enumRef<GroundKind>("groundKind") == GroundKind::Gnd)
      continue;
    const int a = p.nodeOf(cp->id, 0);
    const int b = p.referenceNode.value(int(cp->enumRef<GroundKind>("groundKind")), 0);
    if(a > 0)
      out.append(p.voltage(x, a) - p.voltage(x, b));
  }

  // 与 makeSignals 的顺序保持一致：差分电压测试点
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::DiffProbe)
      continue;
    const int a = p.nodeOf(cp->id, 0);
    const int b = p.nodeOf(cp->id, 1);
    if(a > 0 || b > 0)
      out.append(p.voltage(x, a) - p.voltage(x, b));
  }

  // 与 makeSignals 的顺序保持一致：万用表读数
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::Multimeter)
      continue;
    const int a = p.nodeOf(cp->id, 0);
    const int b = p.nodeOf(cp->id, 1);
    const bool currentMode = cp->enumRef<MultimeterMode>("multimeterMode") == MultimeterMode::Current
                             || cp->enumRef<MultimeterMode>("multimeterMode") == MultimeterMode::AcCurrent;

    double instant = 0.0;
    if(currentMode) {
      const int br = p.branchOf.value(cp->id, -1);
      instant = br >= 0 ? x[size_t(p.nNodes + br)] : 0.0;
    }
    else {
      // 电压档：V；电阻档：V / 1 A = R（Ω）
      instant = p.voltage(x, a) - p.voltage(x, b);
    }

    if(isAcMeterMode(cp->enumRef<MultimeterMode>("multimeterMode"))) {
      // 交流档：取滑动窗口里算好的有效值（由 updateState 在每步之后喂进去）
      const auto it = st.meterAcRms.constFind(cp->id);
      out.append(it == st.meterAcRms.constEnd() ? 0.0 : it.value());
    }
    else {
      out.append(instant);
    }
  }
}


QVector<Signal> makeSignals(const Problem & p)
{
  QVector<Signal> list;
  list.reserve(p.nNodes + p.elements.size());
  for(int i = 1; i <= p.nNodes; ++i)
    list.append(Signal{QStringLiteral("V(%1)").arg(i), QStringLiteral("V"), {}, {}});
  for(const Component * cp : p.elements) {
    const int count = currentSlotCount(p, *cp);   // slots 是 Qt 的关键字宏，别用它当变量名
    for(int slot = 0; slot < count; ++slot)
      list.append(Signal{currentSignalName(*cp, slot), QStringLiteral("A"), {}, {}});
  }

  // 测试点可以指定参考地：非 GND 时补一条 V(a,b) 的差分信号
  for(const Component * cp : p.elements) {
    if(!isVoltageTap(cp->type) || cp->enumRef<GroundKind>("groundKind") == GroundKind::Gnd)
      continue;
    const int a = p.nodeOf(cp->id, 0);
    const int b = p.referenceNode.value(int(cp->enumRef<GroundKind>("groundKind")), 0);
    if(a > 0)
      list.append(Signal{QStringLiteral("V(%1,%2)").arg(a).arg(b), QStringLiteral("V"),
                         {}, {}});
  }

  // 差分电压测试点：V(a) − V(b)
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::DiffProbe)
      continue;
    const int a = p.nodeOf(cp->id, 0);
    const int b = p.nodeOf(cp->id, 1);
    if(a > 0 || b > 0)
      list.append(Signal{QStringLiteral("V(%1,%2)").arg(a).arg(b), QStringLiteral("V"),
                         {}, {}});
  }

  // 万用表：每个档位一条专属信号，读数含义随档位变化（V / A / Ω）
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::Multimeter)
      continue;
    list.append(Signal{cp->text("refdes"), multimeterModeUnit(cp->enumRef<MultimeterMode>("multimeterMode")), {}, {}});
  }
  return list;
}


/// 把当前时刻的万用表读数喂进交流档的滑动窗口（瞬态每步调用一次）。
/// 直流工作点不调用 —— 没有时间轴，交流有效值就是 0。
void updateAcMeters(const Problem & p, ElementState & st, const std::vector<double> & x, double h)
{
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::Multimeter || !isAcMeterMode(cp->enumRef<MultimeterMode>("multimeterMode")))
      continue;
    // 窗口按这只表自己的频率取一个周期。以前这里写死 0.02 s（= 50 Hz），
    // 用户把频率改成 400 Hz 也没用 —— 窗口对不上信号周期，读数会乱跳。
    const double period = 1.0 / cp->acMeterFrequency();
    double instant = 0.0;
    if(cp->enumRef<MultimeterMode>("multimeterMode") == MultimeterMode::AcCurrent) {
      const int br = p.branchOf.value(cp->id, -1);
      if(br >= 0)
        instant = x[size_t(p.nNodes + br)];
    }
    else {
      const int a = p.nodeOf(cp->id, 0);
      const int b = p.nodeOf(cp->id, 1);
      instant = p.voltage(x, a) - p.voltage(x, b);
    }
    st.meterAcRms.insert(cp->id, st.feedAcWindow(cp->id, instant, h, period));
  }
}

/// 检查这一步有没有运放的内部输出「走得太快」。有的话把它们记进
/// st.opampSlew（值 = 上一步 ± SR·h），调用方重解一次即可按恒压源处理。
/// 返回是否发生了限速。
bool applySlewLimit(const Problem & p, ElementState & st, const std::vector<double> & x,
                    bool transient, double h)
{
  st.opampSlew.clear();
  if(!transient || h <= 0.0)
    return false;

  bool limited = false;
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::OpAmp || cp->number("slewRate") <= 0.0)
      continue;
    const double a0 = cp->number("value") > 1.0 ? cp->number("value") : 1e5;
    const double vd = p.voltage(x, p.nodeOf(cp->id, 0))
                      - p.voltage(x, p.nodeOf(cp->id, 1)) - cp->number("vos");
    // 摆幅中点：内部 y 的 0 点。没记录内部状态时按中点起步（中点为 0 只是
    // 对称限幅的特例），所以 mid 要在下面用到之前先算出来
    double mid = 0.0;
    double half = 1.0;
    opampSatRange(*cp, &mid, &half);
    // 这一步本来想去的值（极点之后的内部输出）
    double want = a0 * vd;
    if(cp->number("gbw") > 0.0) {
      const double tau = a0 / (2.0 * kPi * cp->number("gbw"));
      const double hOverTau = h / std::max(tau, 1e-18);
      want = (st.opampY.value(cp->id, mid) + hOverTau * a0 * vd) / (1.0 + hOverTau);
    }
    // 比较和钉住的都必须是「输出电压」：opampY 是内部值（A0·vd，可能是几万伏），
    // 拿它跟 SR·h 比会永远成立，限速器一直开着、输出爬不动
    const double yPrev = st.opampY.value(cp->id, mid);
    const double outPrev = opampSat(*cp, yPrev);
    const double wantOut = opampSat(*cp, want);
    const double maxStep = cp->number("slewRate") * h;
    if(std::abs(wantOut - outPrev) > maxStep) {
      st.opampSlew.insert(cp->id, outPrev + (wantOut > outPrev ? maxStep : -maxStep));
      limited = true;
    }
  }
  return limited;
}


void updateState(const Problem & p, ElementState & st, const std::vector<double> & x,
                 bool transient, double h)
{
  for(const Component * cp : p.elements) {
    const int n1 = p.nodeOf(cp->id, 0);
    const int n2 = p.nodeOf(cp->id, 1);
    const double v = p.voltage(x, n1) - p.voltage(x, n2);
    if(cp->type == ComponentType::Capacitor) {
      st.capV.insert(cp->id, v);
    }
    else if(cp->type == ComponentType::Inductor) {
      const int br = p.branchOf.value(cp->id, -1);
      if(br >= 0)
        st.indI.insert(cp->id, x[size_t(p.nNodes + br)]);
    }
    else if(cp->type == ComponentType::OpAmp) {
      // 极点已经在牛顿迭代里推进过（存于 opampYIter），这里只补「每步」的
      // 压摆率限速，然后提交成下一步的初值。
      // opampY 一律存「内部」值（饱和之前）。被限速时把钉住的输出电压
      // 反解成内部值（sat 的反函数），保证 sat(opampY) == 钉住的输出
      double mid = 0.0;
      double half = 1.0;
      opampSatRange(*cp, &mid, &half);
      // 没有内部状态时按「中点」理解，理由同上：中点为 0 是特例而非通例
      double y = st.opampYIter.value(cp->id, mid);
      if(st.opampSlew.contains(cp->id)) {
        const double arg = std::clamp((st.opampSlew.value(cp->id) - mid) / half,
                                      -0.9999, 0.9999);
        y = mid + half * std::atanh(arg);
      }
      // 内部值必须钳在「轨附近」：饱和时 A0·vd 会一路涨到几十万伏，而极点
      // 时间常数是 16 ms —— 每一步只挪回零点几伏，退出饱和要十几毫秒，
      // 波形就卡在轨上不动了（±5 V 限幅、±7 V 输入时实测如此）
      {
        const double vHi = std::max(cp->number("vSatHigh"), cp->number("vSatLow"));
        const double vLo = std::min(cp->number("vSatHigh"), cp->number("vSatLow"));
        const double margin = std::max(vHi - vLo, 1.0);
        y = std::clamp(y, vLo - margin, vHi + margin);
      }
      st.opampY.insert(cp->id, y);
      st.opampYIter.insert(cp->id, y);
    }
    else if(cp->type == ComponentType::Ob2362) {
      st.obFb.insert(cp->id, p.voltage(x, p.nodeOf(cp->id, 1)));  // FB
      st.obCs.insert(cp->id, p.voltage(x, p.nodeOf(cp->id, 3)));  // CS
      const double vcc = p.voltage(x, p.nodeOf(cp->id, 4));
      st.obVcc.insert(cp->id, vcc);
      // UVLO 带回差：17 V 起机、7.3 V 关断
      double on = st.obUvloOn.value(cp->id, 0.0);
      if(on < 0.5 && vcc > 17.0)
        on = 1.0;
      else if(on > 0.5 && vcc < 7.3)
        on = 0.0;
      st.obUvloOn.insert(cp->id, on);
    }
    else if(cp->type == ComponentType::Transformer) {
      QVector<double> currents;
      for(int br : p.windingBranches.value(cp->id))
        currents.append(x[size_t(p.nNodes + br)]);
      st.windingI.insert(cp->id, currents);
    }
  }
}


QString nodeLabel(const Circuit & circuit, const Netlist & net, int node)
{
  // 分两趟收集：网络标签（网络的「名字」）优先，再补引脚。
  // compPins 是 QHash，迭代顺序每个进程都不一样；只有一趟遍历时，
  // 三个引脚名额可能被器件占满，标签名就时有时无 —— 报告也跟着飘。
  QStringList names;
  QStringList pins;
  QSet<QString> seenNames;
  for(auto it = net.compPins.constBegin(); it != net.compPins.constEnd(); ++it) {
    const Component * comp = circuit.find(it.key());
    if(!comp || comp->type != ComponentType::NetLabel)
      continue;
    const QString name = comp->displayName();
    if(it.value().value(0) == node && !seenNames.contains(name)) {
      seenNames.insert(name);
      names << name;
    }
  }
  for(auto it = net.compPins.constBegin(); it != net.compPins.constEnd(); ++it) {
    const Component * comp = circuit.find(it.key());
    if(!comp || comp->type == ComponentType::NetLabel)
      continue;
    const QVector<int> & nodes = it.value();
    for(int i = 0; i < nodes.size(); ++i) {
      if(nodes.at(i) == node)
        pins << QStringLiteral("%1.%2").arg(comp->text("refdes")).arg(i + 1);
    }
  }

  QStringList parts = names;
  for(const QString & pin : pins) {
    if(parts.size() >= 3)
      break;
    parts << pin;
  }
  if(parts.isEmpty())
    return CSM_TR("Node %1").arg(node);
  return CSM_TR("Node %1 (%2)").arg(node).arg(parts.join(QStringLiteral(", ")));
}

QString buildReport(const Circuit & circuit, const Problem & p, const Netlist & net,
                    const std::vector<double> & x, const ElementState & st, const DiodeModel & dm,
                    double t)
{
  QStringList lines;
  lines << CSM_TR("DC operating point result");
  lines << QStringLiteral("————————————————————————————");
  lines << CSM_TR("Node voltages:");
  for(int i = 1; i <= p.nNodes; ++i) {
    lines << QStringLiteral("  %1 = %2")
          .arg(nodeLabel(circuit, net, i).leftJustified(28, QLatin1Char(' ')),
               formatEng(p.voltage(x, i), QStringLiteral("V"), 5));
  }

  lines << QString();
  lines << CSM_TR("Element currents:");
  QVector<double> currents;
  sample(p, x, st, false, 0.0, t, dm, currents);
  int idx = p.nNodes;
  for(const Component * cp : p.elements) {
    const int count = currentSlotCount(p, *cp);
    if(idx + count > currents.size())
      break;
    // 网络标签不是器件，不列电流
    if(cp->type != ComponentType::NetLabel) {
      // 变压器一个绕组一行：T1 / T1.2 / T1.3
      for(int slot = 0; slot < count; ++slot) {
        lines << QStringLiteral("  %1 = %2")
              .arg(currentLabel(*cp, slot).leftJustified(8, QLatin1Char(' ')),
                   formatEng(currents.at(idx + slot), QStringLiteral("A"), 4));
      }
    }
    idx += count;
  }

  // 万用表读数：排在采样向量的最后一段（节点电压 + 元件电流 + 测试点差分之后），
  // 含义随档位变化（V / A / Ω）
  // 万用表读数在采样向量里排在最后：节点电压 + 元件电流 + 带参考地的测试点差分之后
  int meterBase = p.nNodes;
  for(const Component * cp : p.elements) {
    meterBase += currentSlotCount(p, *cp);
    if(isVoltageTap(cp->type) && cp->enumRef<GroundKind>("groundKind") != GroundKind::Gnd)
      ++meterBase;
  }
  QVector<QPair<QString, QString>> meters; // (名字, 单位)
  for(const Component * cp : p.elements) {
    if(cp->type != ComponentType::Multimeter)
      continue;
    meters.append(qMakePair(cp->text("refdes"), multimeterModeUnit(cp->enumRef<MultimeterMode>("multimeterMode"))));
  }
  if(!meters.isEmpty()) {
    lines << QString();
    lines << CSM_TR("Multimeter readings:");
    for(int k = 0; k < meters.size(); ++k) {
      const double value = meterBase + k < currents.size()
                           ? currents.at(meterBase + k) : 0.0;
      lines << QStringLiteral("  %1 = %2")
            .arg(meters.at(k).first.leftJustified(8, QLatin1Char(' ')),
                 formatEng(value, meters.at(k).second, 4));
    }
  }
  return lines.join(QLatin1Char('\n'));
}


} // namespace csm
