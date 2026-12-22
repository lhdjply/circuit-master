#include "core/Component.h"
#include <QCoreApplication>
#include "core/ComponentLibrary.h"
#include "core/Language.h"

#include "core/Units.h"

#include <QtMath>

#include <algorithm>
#include <cmath>

namespace csm
{

namespace
{
constexpr double kPi = 3.14159265358979323846;
}

QVector<QPointF> pinOffsets(const Component & comp)
{
  if(!comp.customPins.isEmpty())
    return comp.customPins;
  // 运放：打开「电源引脚」后多两个引脚（3 = V+、4 = V−），坐标必须是 10 的
  // 整数倍，否则导线端点落在网格之间画不上去
  if(comp.type == ComponentType::OpAmp && comp.flag("opampPowerPins")) {
    return {QPointF(-30.0, -20.0), QPointF(-30.0, 20.0), QPointF(30.0, 0.0),
            QPointF(0.0, -30.0), QPointF(0.0, 30.0)};
  }
  // 变压器按绕组形式给不同的引脚布局：三绕组时左边初级 + 辅助、右边次级
  if(comp.type == ComponentType::Transformer) {
    if(comp.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary) {
      // 引脚坐标必须是 10 px 的整数倍，否则放在网格上时端点落在网格之间，
      // 导线画不上去（之前用了 ±15，就是这个问题）
      return {QPointF(-30.0, -50.0), QPointF(-30.0, -20.0),   // 初级（1、2）
              QPointF(-30.0, 20.0), QPointF(-30.0, 50.0),     // 辅助（4、5）
              QPointF(30.0, -50.0), QPointF(30.0, 50.0)};     // 次级（8、6）
    }
    return {QPointF(-30.0, -10.0), QPointF(-30.0, 10.0), QPointF(30.0, -10.0),
            QPointF(30.0, 10.0)};
  }
  // 逻辑门：0..n-1 是输入（左侧上下排开），最后一个引脚是输出（右侧）
  if(comp.type == ComponentType::LogicGate) {
    QVector<QPointF> pins;
    const int inputs = gateInputCount(comp.enumRef<GateKind>("gateKind"));
    if(inputs == 1) {
      pins.append(QPointF(-30.0, 0.0));
    }
    else {
      pins.append(QPointF(-30.0, -10.0));
      pins.append(QPointF(-30.0, 10.0));
    }
    pins.append(QPointF(30.0, 0.0));
    return pins;
  }
  return pinOffsets(comp.type);
}

int pinCount(const Component & comp)
{
  return pinOffsets(comp).size();
}

QVector<QPointF> pinOffsets(ComponentType type)
{
  if(const BuiltinSymbolDefinition * definition = builtinSymbolFor(type)) {
    if(!definition->pins.isEmpty())
      return definition->pins;
  }
  if(type == ComponentType::Ground || isVoltageTap(type)
     || type == ComponentType::NetLabel)
    return {QPointF(0.0, 0.0)};
  // 运放：默认三端（−IN 上、+IN 下、输出右）。打开电源引脚后多出 V+（上）与 V−（下）
  if(type == ComponentType::OpAmp)
    return {QPointF(-30.0, -20.0), QPointF(-30.0, 20.0), QPointF(30.0, 0.0)};
  // 变压器：0/1 = 初级 +/−（左），2/3 = 次级 +/−（右）
  if(type == ComponentType::Transformer)
    return {QPointF(-30.0, -10.0), QPointF(-30.0, 10.0), QPointF(30.0, -10.0),
            QPointF(30.0, 10.0)};
  // OB2362（SOT23-6）：0 = GND、1 = FB、2 = PRT、3 = CS、4 = VCC、5 = GATE
  if(type == ComponentType::Ob2362)
    return {QPointF(0.0, 30.0), QPointF(-30.0, 0.0), QPointF(-30.0, 20.0),
            QPointF(30.0, 10.0), QPointF(0.0, -30.0), QPointF(30.0, -10.0)};
  // TL431：0 = 参考端 REF（左侧），1 = 阳极（下），2 = 阴极（上）
  if(type == ComponentType::Tl431)
    return {QPointF(-30.0, 0.0), QPointF(0.0, 30.0), QPointF(0.0, -30.0)};
  // 光耦：0 = 输入 LED 阳极，1 = 阴极，2 = 输出三极管集电极，3 = 发射极
  if(type == ComponentType::Optocoupler)
    return {QPointF(-30.0, -10.0), QPointF(-30.0, 10.0), QPointF(30.0, -10.0),
            QPointF(30.0, 10.0)};
  // 受控源：四端 —— 0/1 = 输出 +/−（右侧），2/3 = 控制 +/−（左侧）。
  // 四个引脚落在正方形四角（40×40），符号的宽高看起来一致
  //   电压控制型：控制量是这两个引脚之间的电压
  //   电流控制型：控制量是流经这两个引脚的电流（相当于串一个 0 V 取样源）
  // 电位器：0 = 左端、1 = 右端、2 = 滑臂（上方）
  if(type == ComponentType::Potentiometer)
    return {QPointF(-30.0, 0.0), QPointF(30.0, 0.0), QPointF(0.0, -30.0)};
  // 差分电压测试点：两端元件，两个引脚之间不出电流
  if(type == ComponentType::DiffProbe)
    return {QPointF(-30.0, 0.0), QPointF(30.0, 0.0)};
  // 单刀双掷：0 = 公共端（左），1 = 上掷，2 = 下掷（右）
  if(type == ComponentType::SpdtSwitch)
    return {QPointF(-30.0, 0.0), QPointF(30.0, -20.0), QPointF(30.0, 20.0)};
  // 双刀双掷：两组单刀双掷上下叠放（0/1/2 为第一组，3/4/5 为第二组）
  if(type == ComponentType::DpdtSwitch)
    return {QPointF(-30.0, -20.0), QPointF(30.0, -30.0), QPointF(30.0, -10.0),
            QPointF(-30.0, 20.0), QPointF(30.0, 10.0), QPointF(30.0, 30.0)};
  if(isControlledSource(type))
    return {QPointF(20.0, -20.0), QPointF(20.0, 20.0), QPointF(-20.0, -20.0),
            QPointF(-20.0, 20.0)};
  // 三极管 / MOSFET / IGBT：0 = 集电极(漏极)，1 = 基极(栅极)，2 = 发射极(源极)
  if(isThreeTerminalDevice(type))
    return {QPointF(30.0, -30.0), QPointF(-30.0, 0.0), QPointF(30.0, 30.0)};
  return {QPointF(-30.0, 0.0), QPointF(30.0, 0.0)};
}

bool isVoltageControlledSource(ComponentType type)
{
  return type == ComponentType::Vcvs || type == ComponentType::Vccs;
}

bool isCurrentControlledSource(ComponentType type)
{
  return type == ComponentType::Ccvs || type == ComponentType::Cccs;
}

bool isControlledSource(ComponentType type)
{
  return isVoltageControlledSource(type) || isCurrentControlledSource(type);
}

bool hasBranchCurrent(ComponentType type)
{
  // 与求解器的分支分配保持一致：电压源、电感、电流探针、电流档万用表、运放输出、
  // OB2362 的 GATE、以及两种「电压型」受控源（支路方程里带电流未知量）
  switch(type) {
    case ComponentType::VoltageSource:
    case ComponentType::SignalGenerator:
    case ComponentType::Inductor:
    case ComponentType::CurrentProbe:
    case ComponentType::OpAmp:
    case ComponentType::Ob2362:
    case ComponentType::Vcvs:
    case ComponentType::Ccvs:
      return true;
    case ComponentType::Multimeter:
      return true;   // 电流档有支路；电压档没有，由求解器分别处理
    default:
      return false;
  }
}

bool isVoltageTap(ComponentType type)
{
  return type == ComponentType::Probe || type == ComponentType::MeasureProbe;
}

int pinCount(ComponentType type)
{
  switch(type) {
    case ComponentType::Ground:
      return 1;
    case ComponentType::Probe:
    case ComponentType::MeasureProbe:
      return 1;
    case ComponentType::NetLabel:
      return 1;
    case ComponentType::SpdtSwitch:
      return 3;
    case ComponentType::DpdtSwitch:
      return 6;
    case ComponentType::Multimeter:
      return 2;
    case ComponentType::OpAmp:
      return 3;
    case ComponentType::Npn:
    case ComponentType::Pnp:
    case ComponentType::Nmos:
    case ComponentType::Pmos:
    case ComponentType::Igbt:
      return 3;
    case ComponentType::Optocoupler:
      return 4;
    case ComponentType::Tl431:
      return 3;
    case ComponentType::Transformer:
      return 4;
    case ComponentType::Ob2362:
      return 6;
    default:
      return 2;
  }
}

QString gateKindName(GateKind kind)
{
  switch(kind) {
    case GateKind::And:
      return CSM_TR("AND gate");
    case GateKind::Or:
      return CSM_TR("OR gate");
    case GateKind::Not:
      return CSM_TR("NOT gate");
    case GateKind::Xor:
      return CSM_TR("XOR gate");
    case GateKind::Xnor:
      return CSM_TR("XNOR gate");
  }
  return CSM_TR("AND gate");
}

int gateInputCount(GateKind kind)
{
  return kind == GateKind::Not ? 1 : 2;
}

QString groundKindName(GroundKind kind)
{
  switch(kind) {
    case GroundKind::Gnd:
      return QStringLiteral("GND");
    case GroundKind::Agnd:
      return QStringLiteral("AGND");
    case GroundKind::Dgnd:
      return QStringLiteral("DGND");
    case GroundKind::Pgnd:
      return QStringLiteral("PGND");
    case GroundKind::Earth:
      return QStringLiteral("EARTH");
  }
  return QStringLiteral("GND");
}

QString typeName(ComponentType type)
{
  switch(type) {
    case ComponentType::NetLabel:
      return CSM_TR("Net label");
    case ComponentType::Ground:
      return CSM_TR("Ground");
    default:
      break;
  }
  const QString name = componentTypeName(type);
  if(name.isEmpty())
    return QString();
  return QCoreApplication::translate("csm", name.toUtf8().constData());
}

QString typeName(const Component & component)
{
  if(component.type == ComponentType::Ground || component.type == ComponentType::NetLabel)
    return typeName(component.type);
  const QString name = componentTypeName(component);
  if(name.isEmpty())
    return QString();
  return QCoreApplication::translate("csm", name.toUtf8().constData());
}

QString refPrefix(ComponentType type)
{
  if(type == ComponentType::Ground)
    return QStringLiteral("GND");
  if(type == ComponentType::NetLabel)
    return QStringLiteral("L");
  return componentTypePrefix(type);
}

bool isTwoTerminal(ComponentType type)
{
  return type != ComponentType::Ground && type != ComponentType::OpAmp
         && type != ComponentType::Probe && type != ComponentType::MeasureProbe
         && !isThreeTerminalDevice(type);
}

bool isThreeTerminalDevice(ComponentType type)
{
  switch(type) {
    case ComponentType::Npn:
    case ComponentType::Pnp:
    case ComponentType::Nmos:
    case ComponentType::Pmos:
    case ComponentType::Igbt:
      return true;
    default:
      return false;
  }
}

bool isPType(ComponentType type)
{
  return type == ComponentType::Pnp || type == ComponentType::Pmos;
}

bool isSource(ComponentType type)
{
  return type == ComponentType::VoltageSource || type == ComponentType::CurrentSource
         || type == ComponentType::SignalGenerator;
}

bool isSwitch(ComponentType type)
{
  return type == ComponentType::Switch || type == ComponentType::SpdtSwitch
         || type == ComponentType::DpdtSwitch;
}

bool isMultiThrowSwitch(ComponentType type)
{
  return type == ComponentType::SpdtSwitch || type == ComponentType::DpdtSwitch;
}

double Component::effectiveSwitchOnResistance() const
{
  return number("switchOnResistance") > 0.0 ? number("switchOnResistance") : kDefaultSwitchOnResistance;
}

double Component::effectiveSwitchOffResistance() const
{
  const double on = effectiveSwitchOnResistance();
  if(number("switchOffResistance") > on)
    return number("switchOffResistance");
  // 断开电阻必须明显大于导通电阻，否则「断开」就失去意义；
  // 文件里填了 0 / 负数 / 小于导通电阻时，用默认值或导通电阻的 1000 倍兜底
  return std::max(kDefaultSwitchOffResistance, on * 1e3);
}

bool supportsRotation(ComponentType type)
{
  // 所有元件都能转：接地符号转 90° 后箭头朝侧/朝上，引脚在原点，
  // 电气连接不受影响，只是画法不同
  Q_UNUSED(type);
  return true;
}

QPointF Component::pinPositionRaw(int index) const
{
  const QVector<QPointF> offsets = pinOffsets(*this);
  if(index < 0 || index >= offsets.size())
    return pos;
  const QPointF local = offsets.at(index);
  const double rad = qDegreesToRadians(double(rotation));
  const double c = std::cos(rad);
  const double s = std::sin(rad);
  const QPointF rotated(local.x() * c - local.y() * s, local.x() * s + local.y() * c);
  return pos + QPointF(rotated.x() * (mirrorX ? -1.0 : 1.0),
                       rotated.y() * (mirrorY ? -1.0 : 1.0));
}

QPointF Component::toScene(const QPointF & local) const
{
  const double rad = qDegreesToRadians(double(rotation));
  const double c = std::cos(rad);
  const double s = std::sin(rad);
  const QPointF rotated(local.x() * c - local.y() * s, local.x() * s + local.y() * c);
  // 镜像在屏幕坐标系中进行（先旋转再左右/上下翻转）
  const QPointF scene = pos + QPointF(rotated.x() * (mirrorX ? -1.0 : 1.0),
                                      rotated.y() * (mirrorY ? -1.0 : 1.0));
  // 不再把引脚取整到网格。
  //
  // 原来是为了照顾「斜放（15°/45°）」的元件：那种角度旋转出来的坐标是小数，
  // 而导线端点都在网格上，不取整会差几个像素。但现在旋转只有 90° 一档
  // （属性面板的任意角度已经去掉），90° 旋转下只要位置在网格上，引脚就在网格上。
  //
  // 而取整本身会坏事：整体旋转时图形按精确值转、引脚却被吸到最近的网格点，
  // 两边立刻错开几个像素 —— 连线和元件就此断开。返回精确坐标后，两者严丝合缝。
  return scene;
}

QPointF Component::pinPosition(int index) const
{
  const QVector<QPointF> offsets = pinOffsets(*this);
  if(index < 0 || index >= offsets.size())
    return pos;
  return toScene(offsets.at(index));
}

QVector<QPointF> Component::pinPositions() const
{
  QVector<QPointF> out;
  const QVector<QPointF> offsets = pinOffsets(*this);
  out.reserve(offsets.size());
  for(const QPointF & p : offsets)
    out.append(toScene(p));
  return out;
}

QString waveformName(Waveform waveform)
{
  switch(waveform) {
    case Waveform::Sine:
      return CSM_TR("Sine");
    case Waveform::Square:
      return CSM_TR("Square");
    case Waveform::Triangle:
      return CSM_TR("Triangle");
    case Waveform::Sawtooth:
      return CSM_TR("Sawtooth");
    case Waveform::Spwm:
      return QStringLiteral("SPWM");
  }
  return {};
}

double Component::peakAmplitude() const
{
  return number("amplitude") * std::sqrt(2.0);
}

double Component::sourceValueAt(double t) const
{
  if(!isSource(type))
    return 0.0;

  switch(enumRef<SourceFunction>("function")) {
    case SourceFunction::Constant:
      return number("dcValue");

    case SourceFunction::Sine: {
        // amplitude 存的是有效值，输出时换算成峰值
        const double peak = peakAmplitude();
        const double local = t - number("delayTime");
        if(local < 0.0)
          return number("offset") + peak * std::sin(qDegreesToRadians(number("phaseDeg")));
        const double angle = 2.0 * kPi * number("frequency") * local
                             + qDegreesToRadians(number("phaseDeg"));
        return number("offset") + peak * std::exp(-number("damping") * local) * std::sin(angle);
      }

    case SourceFunction::Pulse: {
        double local = t - number("delayTime");
        if(local < 0.0)
          return number("pulseV1");
        const double period = number("pulsePeriod") > 0.0 ? number("pulsePeriod") : 1.0;
        local = std::fmod(local, period);
        const double rise = std::max(number("pulseRise"), 1e-12);
        const double fall = std::max(number("pulseFall"), 1e-12);
        const double width = std::max(number("pulseWidth"), 0.0);
        if(local < rise)
          return number("pulseV1") + (number("pulseV2") - number("pulseV1")) * (local / rise);
        if(local < rise + width)
          return number("pulseV2");
        if(local < rise + width + fall)
          return number("pulseV2") + (number("pulseV1") - number("pulseV2")) * ((local - rise - width) / fall);
        return number("pulseV1");
      }
  }
  return number("dcValue");
}

double Component::signalValueAt(double t) const
{
  // 峰值幅值直接取 amplitude（与 SIN 的「存有效值」不同：函数发生器习惯按峰值给）
  const double peak = number("amplitude");
  const double period = number("frequency") > 0.0 ? 1.0 / number("frequency") : 1.0;
  double local = std::fmod(std::max(t - number("delayTime"), 0.0), period);
  if(local < 0.0)
    local += period;
  // 0..1 的相位，含用户设定的相位偏移（单位：度）
  double frac = period > 0.0 ? local / period : 0.0;
  frac += number("phaseDeg") / 360.0;
  frac -= std::floor(frac);   // 归一到 [0,1)

  switch(enumRef<Waveform>("waveform")) {
    case Waveform::Sine:
      return number("offset") + peak * std::sin(2.0 * kPi * frac);
    case Waveform::Square: {
        const double high = std::clamp(number("duty"), 0.0, 1.0);
        return number("offset") + ((frac < high) ? peak : -peak);
      }
    case Waveform::Triangle:
      // 0 → +peak → 0 → −peak → 0
      if(frac < 0.25)
        return number("offset") + peak * (4.0 * frac);
      if(frac < 0.75)
        return number("offset") + peak * (2.0 - 4.0 * frac);
      return number("offset") + peak * (4.0 * frac - 4.0);
    case Waveform::Sawtooth:
      // −peak 线性升到 +peak，然后跳回
      return number("offset") + peak * (2.0 * frac - 1.0);
    case Waveform::Spwm: {
        // 正弦参考与三角载波比较：参考高于载波时输出 +peak，否则 −peak。
        // 频率字段是调制频率，载波频率单独设置；相位只作用于正弦参考。
        const double carrier = number("carrierFrequency") > 0.0 ? number("carrierFrequency") : 10000.0;
        const double modIndex = std::clamp(number("modulationIndex"), 0.0, 1.0);
        const double reference = modIndex * std::sin(2.0 * kPi * frac);
        double carrierLocal = std::fmod(std::max(t - number("delayTime"), 0.0), 1.0 / carrier);
        if(carrierLocal < 0.0)
          carrierLocal += 1.0 / carrier;
        const double carrierFrac = carrierLocal * carrier;
        const double triangle =
          2.0 * std::abs(2.0 * (carrierFrac - std::floor(carrierFrac + 0.5))) - 1.0;
        return number("offset") + (reference > triangle ? peak : -peak);
      }
  }
  return number("offset");
}

QString Component::unitName() const
{
  if(type == ComponentType::Ground || type == ComponentType::NetLabel)
    return QString();
  return componentTypeUnit(type);
}

QString Component::displayValue() const
{
  return componentDisplayValue(*this);
}

QString Component::displayName() const
{
  // 网络标签的名字就是它的「编号」，不另画 refdes
  if(type == ComponentType::NetLabel)
    return text("netLabel");
  return text("refdes");
}

QString multimeterModeName(MultimeterMode mode)
{
  switch(mode) {
    case MultimeterMode::Voltage:
      return CSM_TR("DC volts");
    case MultimeterMode::Current:
      return CSM_TR("DC amps");
    case MultimeterMode::Resistance:
      return CSM_TR("Resistance");
    case MultimeterMode::AcVoltage:
      return CSM_TR("AC volts");
    case MultimeterMode::AcCurrent:
      return CSM_TR("AC amps");
  }
  return QString();
}

QString multimeterModeLetter(MultimeterMode mode)
{
  switch(mode) {
    case MultimeterMode::Voltage:
      return QStringLiteral("V");
    case MultimeterMode::Current:
      return QStringLiteral("A");
    case MultimeterMode::Resistance:
      return QStringLiteral("Ω");
    case MultimeterMode::AcVoltage:
      return QStringLiteral("V~");
    case MultimeterMode::AcCurrent:
      return QStringLiteral("A~");
  }
  return QString();
}

QString multimeterModeUnit(MultimeterMode mode)
{
  switch(mode) {
    case MultimeterMode::Voltage:
    case MultimeterMode::AcVoltage:
      return QStringLiteral("V");
    case MultimeterMode::Current:
    case MultimeterMode::AcCurrent:
      return QStringLiteral("A");
    case MultimeterMode::Resistance:
      return QStringLiteral("Ω");
  }
  return QString();
}

bool isAcMeterMode(MultimeterMode mode)
{
  return mode == MultimeterMode::AcVoltage || mode == MultimeterMode::AcCurrent;
}

} // namespace csm
