#pragma once

#include <QPointF>
#include <QString>
#include <QVector>

namespace csm
{

enum class ComponentType {
  Resistor,
  Capacitor,
  Inductor,
  Diode,
  Zener,       ///< 稳压二极管：正向同普通二极管，反向在 value（Vz）处击穿导通
  Led,
  Npn,
  Pnp,
  Nmos,
  Pmos,
  Igbt,
  Optocoupler,
  Tl431,
  Transformer,
  Ob2362,      ///< OB2362 电流模式 PWM 控制器（反激常用）
  OpAmp,
  Switch,
  PushButton,   ///< 按钮开关：仿真时按住才动作，松开回到静止状态
  SpdtSwitch,   ///< 单刀双掷：0 = 公共端，1 / 2 = 两掷（closed=true 接 1）
  DpdtSwitch,   ///< 双刀双掷：两组公共端与掷，联动（0/1/2 与 3/4/5）
  VoltageSource,
  CurrentSource,
  Probe,
  MeasureProbe,  ///< 测量探针：贴在节点上，显示该节点的电压/电流测量值
  CurrentProbe,
  Multimeter,   ///< 万用表：两引脚仪器，按档位测电压 / 电流 / 电阻
  NetLabel,     ///< 网络标签：单引脚，同名标签在网表里并成一个网络
  LogicGate,    ///< 逻辑门：与 / 或 / 非 / 异或 / 同或，数字电平进出
  Ground,
  SignalGenerator, ///< 信号发生器：两端元件，正弦 / 方波 / 三角波 / 锯齿波 / SPWM / 噪声
  DiffProbe,       ///< 差分电压测试点：量两个引脚之间的电压（两端，不接地）
  Potentiometer,   ///< 电位器：三端可变电阻（两端 + 滑臂），滑臂位置可调
  Relay,           ///< 电磁继电器：线圈驱动触点，relayKind 决定触点配置
  Vcvs,            ///< 电压控制电压源：Vo = gain · (Vc+ − Vc−)
  Vccs,            ///< 电压控制电流源：Io = gain · (Vc+ − Vc−)，gain 单位 A/V
  Ccvs,            ///< 电流控制电压源：Vo = gain · Ictrl，gain 单位 V/A
  Cccs,            ///< 电流控制电流源：Io = gain · Ictrl
  CurrentTransformer, ///< 电流互感器：0/1 初级穿心绕组，2/3 次级绕组，value 为变比 K = I1/I2
};

/// 万用表的档位
enum class MultimeterMode {
  Voltage,     ///< 直流电压档：并联，10 MΩ 内阻，读两点电压
  Current,     ///< 直流电流档：串入电路，读流过自身的电流
  Resistance,  ///< 电阻档：注入 1 A 测试电流，读 V / I
  AcVoltage,   ///< 交流电压档：隔直后按一个 50 Hz 周期算有效值
  AcCurrent,   ///< 交流电流档：隔直后按一个 50 Hz 周期算有效值
};

/// 接地的种类：不同符号代表不同的参考网络，在单点处连到一起
enum class GroundKind {
  Gnd,     ///< 主参考地（节点 0）
  Agnd,    ///< 模拟地
  Dgnd,    ///< 数字地
  Pgnd,    ///< 功率地
  Earth,   ///< 保护地 / 大地
};

/// 逻辑门的种类
enum class GateKind {
  And,   ///< 与门
  Or,    ///< 或门
  Not,   ///< 非门（一个输入）
  Xor,   ///< 异或门
  Xnor,  ///< 同或门
};

/// 变压器的绕组形式
/// 继电器触点配置（引脚 0/1 恒为线圈，其余为触点）：
///   OneNo    一个常开：引脚 2、3
///   OneNc    一个常闭：引脚 2、3
///   TwoNo    两个常开：引脚 2/3（第 1 组）、4/5（第 2 组）
///   TwoNc    两个常闭：引脚 2/3（第 1 组）、4/5（第 2 组）
///   OneSpdt  一对常开常闭：引脚 2 = COM、3 = NO、4 = NC
///   TwoSpdt  两对常开常闭：引脚 2/3/4 = 第 1 组 COM/NO/NC，5/6/7 = 第 2 组 COM/NO/NC
enum class RelayKind {
  OneNo = 0,
  OneNc,
  TwoNo,
  TwoNc,
  OneSpdt,
  TwoSpdt,
};

struct RelayContactGroup {
  bool isSpdt = false;
  bool noContact = true;  // 非 SPDT 时：true 常开 / false 常闭
  int pinA = -1;          // 非 SPDT：触点一端
  int pinB = -1;          // 非 SPDT：触点另一端
  int com = -1;           // SPDT 公共端
  int no = -1;            // SPDT 常开
  int nc = -1;            // SPDT 常闭
};

enum class TransformerKind {
  Single,        ///< 一个初级 + 一个次级（4 引脚）
  PrimaryAuxSecondary, ///< 初级 + 辅助绕组 + 次级（6 引脚）
};

enum class SourceFunction {
  Constant,
  Sine,
  Pulse,
};

/// 信号发生器的波形。与「电压源」的 SourceFunction 分开：
/// 那边是 SPICE 风格的 DC / SIN / PULSE，这边是函数发生器常见的四种波形。
enum class Waveform {
  Sine,
  Square,
  Triangle,
  Sawtooth,
  Spwm,
  Noise,
};

/// 波形的显示名（正弦 / 方波 / 三角波 / 锯齿波 / SPWM / 噪声）
QString waveformName(Waveform waveform);

/// 继电器触点配置名（属性面板 / 库提示用）与画布简写
QString relayKindName(RelayKind kind);
QString relayKindShortTag(RelayKind kind);
QVector<QPointF> relayPinOffsets(RelayKind kind);
QVector<RelayContactGroup> relayContactGroups(RelayKind kind);
bool relayIsSpdtKind(RelayKind kind);

/// 元件在“局部坐标”下的引脚位置（未旋转、未平移）。
/// 两端元件在 x 轴 ±30 处；运放为三引脚（同相、反相、输出）；接地只有一个原点引脚。
/// 变压器这类「同一类型、不同引脚数」的元件请用下面按实例取的重载。
QVector<QPointF> pinOffsets(ComponentType type);
/// 「只在一个节点上取电压」的类型：电压测试点与测量探针。
/// 网表、求解器、测试点列表里都用它代替 `== ComponentType::Probe`，
/// 免得每加一种探针就要改十处。
bool isVoltageTap(ComponentType type);
/// 电压控制型受控源（VCVS / VCCS）：四引脚，控制端是一对节点
bool isVoltageControlledSource(ComponentType type);
/// 电流控制型受控源（CCVS / CCCS）：控制量是另一个元件的电流
bool isCurrentControlledSource(ComponentType type);
bool isControlledSource(ComponentType type);
/// 这种元件在求解器里有没有「支路电流」未知量（受控源要读它的电流当控制量）
bool hasBranchCurrent(ComponentType type);

int pinCount(ComponentType type);
QVector<QPointF> pinOffsets(const struct Component & comp);
int pinCount(const struct Component & comp);

QString typeName(ComponentType type);      // 中文显示名
/// 接地种类的显示名（GND / AGND / DGND / PGND / EARTH）
QString groundKindName(GroundKind kind);
QString gateKindName(GateKind kind);
/// 逻辑门的输入引脚数（非门 1 个，其余 2 个）
int gateInputCount(GateKind kind);
/// 万用表档位的显示名（电压档 / 电流档 / 电阻档）
QString multimeterModeName(MultimeterMode mode);
/// 万用表档位画在符号里的字母（V / A / Ω / V~ / A~）
QString multimeterModeLetter(MultimeterMode mode);
/// 万用表读数用的基本单位（V / A / Ω）
QString multimeterModeUnit(MultimeterMode mode);
/// 是否是需要按周期算有效值的交流档
bool isAcMeterMode(MultimeterMode mode);
QString typeSymbol(ComponentType type);    // R / C / L / D / S / V / I / GND
QString refPrefix(ComponentType type);     // 参考编号前缀
bool isTwoTerminal(ComponentType type);
bool isSource(ComponentType type);
/// 普通开关（单刀单掷 / 单刀双掷 / 双刀双掷）
bool isSwitch(ComponentType type);
/// 多掷开关（单刀双掷 / 双刀双掷）：closed 表示接到第 1 掷
bool isMultiThrowSwitch(ComponentType type);
bool supportsRotation(ComponentType type);

/// P 型器件（PNP / PMOS）：电压与电流方向与 N 型相反
bool isPType(ComponentType type);
/// 三端半导体器件（三极管 / MOS / IGBT）
bool isThreeTerminalDevice(ComponentType type);

/// 单个元件实例。数值一律使用 SI 基本单位存储（Ω、F、H、V、A）。
struct Component {
  int id = 0;
  ComponentType type = ComponentType::Resistor;
  QPointF pos;
  int rotation = 0; // 0 / 90 / 180 / 270
  bool mirrorX = false; // 水平镜像（屏幕左右翻转）
  bool mirrorY = false; // 垂直镜像（屏幕上下翻转）

  QString refdes;   // 例如 R1
  double value = 0.0;

  // 电容：有极性（电解/钽电容）时符号带「+」，负极接在引脚 1 一侧
  bool polarized = false;
  /// 电容额定电压（V）：端电压的绝对值超过它就击穿冒蘑菇云；默认 16 V。
  /// 属性面板里必须填正值（0 表示不限，仅兼容旧数据）
  double ratedVoltage = 16.0;

  // 三端半导体器件的模型参数（不使用 value）
  double beta = 100.0;  // NPN 直流电流放大系数 hFE
  double vth = 2.0;     // MOSFET / IGBT 开启电压 (V)
  double k = 2e-3;      // IGBT 跨导参数 (A/V²)
  double rdsOn = 0.1;   // MOSFET 导通电阻 (Ω)
  double vf = 0.7;      // IGBT 输出侧导通压降 (V) / 光耦输入侧 LED 的正向压降
  /// 光耦电流传输比：Ic = CTR · If。
  /// 默认按 LTV-817S-TA1-C（CTR 档位 C，200~400%，典型 300%）
  double ctr = 3.0;
  /// 光耦输出侧饱和压降：Vce 低于此值时输出按电阻性收窄（LTV-817 max 0.2 V）
  double vceSat = 0.2;
  /// 变压器初级电感（H）；次级电感 = lpri · n²，耦合系数按理想 1 处理。
  /// 电流互感器里复用为次级励磁电感 Lm（H）：次级自感 = lpri，初级自感 = lpri / K²
  double lpri = 1.0;
  /// 接地符号的种类（Ground）；测试点的参考地也用它（Probe）
  GroundKind groundKind = GroundKind::Gnd;
  /// 网络标签的名字（NetLabel）：同名标签在网表里并成一个网络
  QString netLabel;
  /// 逻辑门的种类（LogicGate）
  GateKind gateKind = GateKind::And;
  /// 逻辑门输出的高电平（V）；低电平固定 0 V，输入阈值取它的一半
  double logicHigh = 3.3;
  /// 标号 / 数值标签相对默认位置的偏移（画布上拖动标签时写入）
  QPointF refLabelOffset;
  QPointF valueLabelOffset;
  /// 万用表的档位（Multimeter）
  MultimeterMode multimeterMode = MultimeterMode::Voltage;
  /// 交流档算有效值用的频率（Hz）：测量窗口取一个周期。
  /// 默认 50 Hz（市电）；被测信号不是 50 Hz 时必须跟着改，
  /// 否则窗口里装不下一个完整周期，读数会随时间乱跳。
  /// 可用范围 20~500 Hz —— 见 acMeterFrequency()。
  double acFrequency = 50.0;
  /// 交流档测量频率的下限 / 上限（Hz）。下限压着「窗口别长到几十秒」，
  /// 上限压着「窗口里的采样点别太少」。
  static constexpr double kAcFrequencyMin = 20.0;
  static constexpr double kAcFrequencyMax = 500.0;
  /// 实际生效的测量频率：没填（<= 0）时按 50 Hz，再夹到合法范围
  double acMeterFrequency() const
  {
    const double f = acFrequency > 0.0 ? acFrequency : 50.0;
    if(f < kAcFrequencyMin)
      return kAcFrequencyMin;
    if(f > kAcFrequencyMax)
      return kAcFrequencyMax;
    return f;
  }
  /// 变压器的绕组形式（单绕组 / 初级 + 辅助 + 次级）
  TransformerKind transformerKind = TransformerKind::Single;
  RelayKind relayKind = RelayKind::OneNo;
  double coilVoltage = 12.0;       // 额定线圈电压（决定吸合 / 释放电流阈值）
  double coilResistance = 400.0;   // 线圈直流电阻 Ω
  double coilInductance = 0.5;     // 线圈电感 H
  /// 次级同名端画在下方（反相）：耦合系数取负，次级电压反 180°
  bool secondaryInverted = false;
  /// 辅助绕组的匝数比（相对初级）；三绕组变压器才有意义
  double auxRatio = 1.0;
  /// 初级匝数：只用于显示 —— 比值仍按「相对初级」存（value = N次/N初），
  /// 但用户填 2:1 时应当原样显示 2:1，而不是归一化成 1:0.5。
  /// 电流互感器里复用为变比第一个数（如填 100:5 时存 100，画布与面板原样显示 100:5）
  double turnsPrimary = 1.0;

  // 运放（OpAmp）：value 是开环增益 A0，其余是让它不再「理想」的参数
  /// 输出上限 / 下限（V）。真实运放撞到电源轨就压不动了
  double vSatHigh = 15.0;
  double vSatLow = -15.0;
  /// 增益带宽积（Hz）：主极点 ωp = 2π·GBW / A0，交流增益随频率滚降。
  /// 0 表示不限带宽（理想）
  double gbw = 1e6;
  /// 压摆率（V/s）：输出最多按这个速率变化。0 表示不限
  double slewRate = 0.5e6;
  /// 输入失调电压（V）：等效成 v+ − v− 上的固定偏差
  double vos = 0.0;
  /// 输入偏置电流（A）：两个输入端各自流进器件的电流
  double ibias = 0.0;
  /// 输入电阻（Ω）：每个输入端对地各一个。默认按通用型运放取 2 MΩ ——
  /// 高阻信号源（MΩ 级）串在输入端时能看到明显的分压
  double rin = 2e6;
  /// 输出电阻（Ω）：输出端等效串联电阻，带载时输出电压会掉
  double rout = 50.0;
  /// 是否画 / 接 V+ / V− 电源引脚（引脚 3 = V+、4 = V−）。
  /// 打开后输出摆幅改由这两条实际电源轨决定，vSatHigh/vSatLow 不再生效。
  bool opampPowerPins = false;
  /// 有电源引脚时，输出轨距电源轨的余量（V）：真实运放输出到不了轨
  static constexpr double kOpampRailHeadroom = 1.5;

  // 独立源参数
  SourceFunction function = SourceFunction::Constant;
  double dcValue = 0.0;
  /// 正弦源的有效值（RMS）。峰值 = 有效值 × √2
  double amplitude = 1.0;
  double offset = 0.0;
  double frequency = 1000.0; // Hz
  double phaseDeg = 0.0;
  double delayTime = 0.0;
  double damping = 0.0;      // 1/s，SIN 的衰减因子
  double pulseV1 = 0.0;
  double pulseV2 = 5.0;
  double pulseRise = 1e-6;
  double pulseFall = 1e-6;
  double pulseWidth = 5e-4;
  double pulsePeriod = 1e-3;

  // 信号发生器：waveform 选波形，amplitude 存**峰值**（不像 SIN 那样存有效值），
  // offset 是直流偏置，duty 是方波的占空比（0..1）。
  Waveform waveform = Waveform::Sine;
  double duty = 0.5;
  /// SPWM 的载波频率（Hz）与调制指数（0..1）；频率字段是调制频率
  double carrierFrequency = 10000.0;
  double modulationIndex = 0.8;

  /// 电位器的滑臂位置（0 = 滑到左端，1 = 滑到右端）
  double wiper = 0.5;

  bool closed = true; // 开关 / 按钮（按钮：按住时与静止状态相反）
  /// 按钮开关的静止状态：false = 常开（按下才接通），true = 常闭（按下才断开）
  bool normallyClosed = false;
  /// 开关 / 按钮的导通 / 断开电阻（Ω）。默认 1 mΩ / 1 GΩ
  static constexpr double kDefaultSwitchOnResistance = 1e-3;
  static constexpr double kDefaultSwitchOffResistance = 1e9;
  double switchOnResistance = kDefaultSwitchOnResistance;
  double switchOffResistance = kDefaultSwitchOffResistance;
  /// 仿真实际使用的导通 / 断开电阻：非正数回退默认值；
  /// 断开电阻不大于导通电阻时，按导通电阻的 1000 倍兜底
  double effectiveSwitchOnResistance() const;
  double effectiveSwitchOffResistance() const;

  QPointF toScene(const QPointF & local) const;
  QPointF pinPosition(int index) const;
  /// 未吸附到网格的引脚位置（画符号时补引线用）
  QPointF pinPositionRaw(int index) const;
  QVector<QPointF> pinPositions() const;

  /// 独立源在 t 时刻的输出值；非独立源返回 0。
  double sourceValueAt(double t) const;
  /// 信号发生器的瞬时输出（峰值 = amplitude，含直流偏置）
  double signalValueAt(double t) const;
  /// 正弦源的峰值（有效值 × √2）
  double peakAmplitude() const;

  QString displayValue() const;   // 画在原理图上的数值文本
  QString displayName() const;    // 例如 "R1"
  QString unitName() const;

};

} // namespace csm
