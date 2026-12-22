#include "sim/SimulatorCore.h"

#include "core/Language.h"
#include "sim/ModelLibrary.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace csm
{

/// 变压器的绕组：每个绕组是一对引脚（按局部引脚编号）
QVector<QPair<int, int>> transformerWindings(const Component & comp)
{
  if(comp.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary) {
    return {{0, 1}, {2, 3}, {4, 5}}; // 初级1、初级2、次级
  }
  return {{0, 1}, {2, 3}}; // 初级、次级
}

/// 各绕组的同名端极性：+1 同名端在上，−1 同名端在下（次级反相）
QVector<double> transformerPolarities(const Component & comp)
{
  const double secondary = comp.integer("secondaryInverted") ? -1.0 : 1.0;
  if(comp.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary)
    return {1.0, 1.0, secondary};
  return {1.0, secondary};
}

/// 各绕组的电感：L_i = L1 · (N_i/N1)²，初级 N1、辅助绕组 N2、次级 N3
QVector<double> transformerInductances(const Component & comp)
{
  const double n = comp.number("value") > 0.01 ? comp.number("value") : 1.0;
  const double aux = comp.number("auxRatio") > 0.01 ? comp.number("auxRatio") : 1.0;
  const double l1 = std::max(comp.number("lpri"), 1e-9);
  if(comp.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary)
    return {l1, l1 * aux * aux, l1 * n * n};
  return {l1, l1 * n * n};
}


QVector<CachedModelStamp> cacheModelBlockWithContext(const QVector<ModelStatement> & block,
                                                     const ModelEvalContext & context, bool ac)
{
  QVector<CachedModelStamp> stamps;
  for(const ModelStatement & statement : block) {
    CachedModelStamp stamp;
    stamp.kind = int(statement.kind);
    stamp.a = statement.a;
    stamp.b = statement.b;
    if(statement.kind == ModelStatement::Branch) {
      if(ac && statement.expressions.size() >= 4) {
        stamp.real = statement.expressions.at(0).evaluate(context);
        stamp.imag = statement.expressions.at(1).evaluate(context);
        stamp.realVoltage = statement.expressions.at(2).evaluate(context);
        stamp.imagVoltage = statement.expressions.at(3).evaluate(context);
      }
      else if(statement.expressions.size() >= 2) {
        stamp.real = statement.expressions.at(0).evaluate(context);
        stamp.realVoltage = statement.expressions.at(1).evaluate(context);
      }
    }
    else if(statement.kind != ModelStatement::Open && !statement.expressions.isEmpty()) {
      stamp.real = statement.expressions.at(0).evaluate(context);
      if(ac && statement.expressions.size() >= 2)
        stamp.imag = statement.expressions.at(1).evaluate(context);
    }
    stamps.append(stamp);
  }
  return stamps;
}

QVector<CachedModelStamp> cacheModelBlock(const QVector<ModelStatement> & block,
                                          const Component & component, bool ac)
{
  ModelEvalContext context;
  context.component = &component;
  context.value = component.number(QStringLiteral("value"));
  context.closed = component.flag(QStringLiteral("closed"));
  context.switchOn = component.effectiveSwitchOnResistance();
  context.switchOff = component.effectiveSwitchOffResistance();
  return cacheModelBlockWithContext(block, context, ac);
}

Problem buildProblem(const Circuit & circuit, const Netlist & net)
{
  Problem p;
  p.circuit = &circuit;
  p.net = &net;
  p.nNodes = net.nodeCount;

  for(const Component & comp : circuit.components) {
    if(const Model * model = modelForComponent(comp))
      p.models.insert(comp.id, model);
    if(comp.type == ComponentType::Ground) {
      // 记录每种地的节点号，供测试点选参考地；接地符号本身也要参与装配，
      // 非主地在单点处串一个隔离电阻连到主地
      p.referenceNode.insert(int(comp.enumRef<GroundKind>("groundKind")), net.nodeOf(comp.id, 0));
      p.elements.append(&comp);
      continue;
    }
    if(isVoltageTap(comp.type)) {
      p.elements.append(&comp);
      continue;
    }
    p.elements.append(&comp);
    if(comp.type == ComponentType::Transformer) {
      // 每个绕组一个支路未知量
      QVector<int> branches;
      bool ok = true;
      for(const auto & pair : transformerWindings(comp)) {
        const int a = net.nodeOf(comp.id, pair.first);
        const int b = net.nodeOf(comp.id, pair.second);
        if(a < 0 || b < 0) {
          ok = false;
          break;
        }
        branches.append(p.nBranches);
        p.branchNodes.append(qMakePair(a, b));
        ++p.nBranches;
      }
      if(ok) {
        p.windingBranches.insert(comp.id, branches);
        // branchOf 只记一条：初级绕组。装配走上面的 windingBranches，
        // 但「读这个元件的电流」全走 branchOf（报告、elementCurrents、
        // 波形），不登记的话 I(T1) 永远是 0。
        if(!branches.isEmpty())
          p.branchOf.insert(comp.id, branches.first());
      }
      continue;
    }
    const bool needsBranch = comp.type == ComponentType::VoltageSource
                             || comp.type == ComponentType::SignalGenerator
                             || comp.type == ComponentType::Inductor || comp.type == ComponentType::OpAmp
                             || comp.type == ComponentType::CurrentProbe
                             || (comp.type == ComponentType::Multimeter
                                 && (comp.enumRef<MultimeterMode>("multimeterMode") == MultimeterMode::Current
                                     || comp.enumRef<MultimeterMode>("multimeterMode") == MultimeterMode::AcCurrent))
                             || comp.type == ComponentType::Ob2362   // GATE 输出当作电压源
                             || comp.type == ComponentType::Vcvs     // 输出是理想电压源，需要支路电流
                             || comp.type == ComponentType::Ccvs;    // 同上（输出也是电压源）
    if(needsBranch) {
      int n1 = -1;
      int n2 = 0;
      if(comp.type == ComponentType::OpAmp) {
        n1 = net.nodeOf(comp.id, 2); // 输出端
        n2 = 0;                      // 参考地
      }
      else if(comp.type == ComponentType::Ob2362) {
        n1 = net.nodeOf(comp.id, 5); // GATE
        n2 = 0;                      // 以主地为参考
      }
      else {
        n1 = net.nodeOf(comp.id, 0);
        n2 = net.nodeOf(comp.id, 1);
      }
      if(n1 < 0 || n2 < 0)
        continue;
      p.branchOf.insert(comp.id, p.nBranches);
      p.branchNodes.append(qMakePair(n1, n2));
      ++p.nBranches;
    }

    // 电流控制型：控制端那一对引脚串一条 0 V 支路，它的电流就是控制量
    if(isCurrentControlledSource(comp.type)) {
      const int sp = net.nodeOf(comp.id, 2);
      const int sn = net.nodeOf(comp.id, 3);
      if(sp >= 0 && sn >= 0) {
        p.senseBranch.insert(comp.id, p.nBranches);
        // addBranch() 按「元件 id」查支路，取样支路借负 id 当键
        p.branchOf.insert(-comp.id, p.nBranches);
        p.branchNodes.append(qMakePair(sp, sn));
        ++p.nBranches;
      }
    }
  }
  p.elementModels.reserve(p.elements.size());
  p.elementValues.reserve(p.elements.size());
  p.elementClosed.reserve(p.elements.size());
  p.elementSwitchOn.reserve(p.elements.size());
  p.elementSwitchOff.reserve(p.elements.size());
  p.elementStaticDc.reserve(p.elements.size());
  p.elementStaticTransient.reserve(p.elements.size());
  p.elementStaticAc.reserve(p.elements.size());
  p.elementStepModels.reserve(p.elements.size());
  p.elementSourceValues.reserve(p.elements.size());
  for(const Component * comp : p.elements) {
    const Model * model = p.models.value(comp->id, nullptr);
    const int elementIndex = p.elementModels.size();
    p.elementModels.append(model);
    p.elementStepModels.append(QVector<CachedModelStamp>());
    p.elementSourceValues.append(0.0);
    if(model && model->dynamic())
      p.dynamicModelElements.append(elementIndex);
    if(comp->type == ComponentType::SignalGenerator || isSource(comp->type))
      p.sourceElements.append(elementIndex);
    p.elementValues.append(comp->number(QStringLiteral("value")));
    p.elementClosed.append(comp->flag(QStringLiteral("closed")));
    p.elementSwitchOn.append(comp->effectiveSwitchOnResistance());
    p.elementSwitchOff.append(comp->effectiveSwitchOffResistance());
    if(model && !model->dynamic()) {
      p.elementStaticDc.append(cacheModelBlock(model->dc, *comp, false));
      p.elementStaticTransient.append(cacheModelBlock(
                                        model->transient.isEmpty() ? model->dc : model->transient, *comp, false));
      p.elementStaticAc.append(cacheModelBlock(model->ac, *comp, true));
    }
    else {
      p.elementStaticDc.append(QVector<CachedModelStamp>());
      p.elementStaticTransient.append(QVector<CachedModelStamp>());
      p.elementStaticAc.append(QVector<CachedModelStamp>());
    }
  }
  return p;
}

void ensureModelStepCache(const Problem & p, const ElementState & st, bool transient,
                          double h, double t)
{
  if(p.modelStepCacheValid && p.modelStepCacheTransient == transient
     && p.modelStepCacheH == h && p.modelStepCacheT == t)
    return;
  for(int i : p.sourceElements) {
    const Component & component = *p.elements.at(i);
    if(component.type == ComponentType::SignalGenerator)
      p.elementSourceValues[i] = component.signalValueAt(t);
    else
      p.elementSourceValues[i] = component.sourceValueAt(t);
  }
  for(int i : p.dynamicModelElements) {
    const Model * model = p.elementModels.value(i, nullptr);
    if(!model)
      continue;
    const Component & component = *p.elements.at(i);
    ModelEvalContext context;
    context.component = &component;
    context.h = h;
    context.t = t;
    if(model->usesValue)
      context.value = p.elementValues.at(i);
    if(model->usesClosed)
      context.closed = p.elementClosed.at(i);
    if(model->usesSource)
      context.source = p.elementSourceValues.at(i);
    if(model->usesCapV)
      context.capV = st.capV.value(component.id, 0.0);
    if(model->usesIndI)
      context.indI = st.indI.value(component.id, 0.0);
    if(model->usesSwitch) {
      context.switchOn = p.elementSwitchOn.at(i);
      context.switchOff = p.elementSwitchOff.at(i);
    }
    const QVector<ModelStatement> & block = transient
                                            ? (model->transient.isEmpty() ? model->dc : model->transient) : model->dc;
    p.elementStepModels[i] = cacheModelBlockWithContext(block, context, false);
  }
  p.modelStepCacheValid = true;
  p.modelStepCacheTransient = transient;
  p.modelStepCacheH = h;
  p.modelStepCacheT = t;
}

/// 运放输出的软饱和区间：mid ± half（上下限填反了也能用）
void opampSatRange(const Component & comp, double * mid, double * half)
{
  const double vHi = std::max(comp.number("vSatHigh"), comp.number("vSatLow"));
  const double vLo = std::min(comp.number("vSatHigh"), comp.number("vSatLow"));
  *mid = 0.5 * (vHi + vLo);
  *half = std::max(0.5 * (vHi - vLo), 1e-6);
}

/// 运放输出的软饱和：mid + half·tanh((y−mid)/half)
double opampSat(const Component & comp, double y)
{
  double mid = 0.0;
  double half = 1.0;
  opampSatRange(comp, &mid, &half);
  return mid + half * std::tanh((y - mid) / half);
}

int currentSlotCount(const Problem & p, const Component & comp)
{
  if(comp.type != ComponentType::Transformer)
    return 1;
  // 变压器没登记上绕组时也占一路，保证采样向量与信号表的布局一致
  const QVector<int> branches = p.windingBranches.value(comp.id);
  return branches.isEmpty() ? 1 : branches.size();
}

QString currentLabel(const Component & comp, int slot)
{
  if(slot == 0)
    return comp.text("refdes");
  return QStringLiteral("%1.%2").arg(comp.text("refdes")).arg(slot + 1);
}

QString currentSignalName(const Component & comp, int slot)
{
  return QStringLiteral("I(%1)").arg(currentLabel(comp, slot));
}

/// 逻辑门的输出电平：按回差判定每个输入是高还是低，再按门类型算布尔函数。
/// 返回 0 或 comp.logicHigh()。
double gateLevelFor(const Problem & p, const Component & comp, const std::vector<double> & x,
                    const ElementState & st)
{
  const double vhigh = comp.number("logicHigh") > 0.0 ? comp.number("logicHigh") : 3.3;
  const double vUp = (0.5 + kGateHysteresis) * vhigh;   // 判 1 的阈值
  const double vDown = (0.5 - kGateHysteresis) * vhigh; // 判 0 的阈值
  const bool wasHigh = st.gateLevel.value(comp.id, 0.0) > 0.5 * vhigh;

  auto isHigh = [&](int pin) {
    const double v = p.voltage(x, p.nodeOf(comp.id, pin));
    // 当前是高就按低阈值判（保持），当前是低就按高阈值判（翻转）
    return v >= (wasHigh ? vDown : vUp);
  };

  const int inputs = gateInputCount(comp.enumRef<GateKind>("gateKind"));
  const bool in0 = isHigh(0);
  const bool in1 = inputs > 1 ? isHigh(1) : false;

  bool on = false;
  switch(comp.enumRef<GateKind>("gateKind")) {
    case GateKind::And:
      on = in0 && in1;
      break;
    case GateKind::Or:
      on = in0 || in1;
      break;
    case GateKind::Not:
      on = !in0;
      break;
    case GateKind::Xor:
      on = in0 != in1;
      break;
    case GateKind::Xnor:
      on = in0 == in1;
      break;
  }
  return on ? vhigh : 0.0;
}

/// 记录电容的端电压（引脚 0 相对引脚 1）：
///   * 极性电容：保留最负的一次（反接击穿检测，见 kCapReverseLimit）
///   * 填了额定电压的电容：保留绝对值最大的一次（超压击穿检测）
void trackCapStresses(const Problem & p, const std::vector<double> & x,
                      QHash<int, double> & worstReverse, QHash<int, double> & worstOver)
{
  for(const Component * comp : p.elements) {
    if(comp->type != ComponentType::Capacitor)
      continue;
    const double v = p.voltage(x, p.nodeOf(comp->id, 0)) - p.voltage(x, p.nodeOf(comp->id, 1));
    if(comp->flag("polarized")
       && (!worstReverse.contains(comp->id) || v < worstReverse.value(comp->id)))
      worstReverse.insert(comp->id, v); // 反接时为负，越负越严重
    if(comp->number("ratedVoltage") > 0.0) {
      const double a = std::abs(v);
      if(!worstOver.contains(comp->id) || a > worstOver.value(comp->id))
        worstOver.insert(comp->id, a);
    }
  }
}

/// 从「见过的最大端电压」里挑出超过额定电压的那些（id → 最大端电压）
QHash<int, double> overvoltedCaps(const Problem & p, const QHash<int, double> & worstOver)
{
  QHash<int, double> out;
  for(const Component * comp : p.elements) {
    if(comp->type != ComponentType::Capacitor || comp->number("ratedVoltage") <= 0.0)
      continue;
    const auto it = worstOver.constFind(comp->id);
    if(it != worstOver.constEnd() && it.value() > comp->number("ratedVoltage"))
      out.insert(comp->id, it.value());
  }
  return out;
}


} // namespace csm
