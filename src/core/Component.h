#pragma once

#include <QPointF>
#include <QHash>
#include <QJsonArray>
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
  SignalGenerator, ///< 信号发生器：两端元件，正弦 / 方波 / 三角波 / 锯齿波
  DiffProbe,       ///< 差分电压测试点：量两个引脚之间的电压（两端，不接地）
  Potentiometer,   ///< 电位器：三端可变电阻（两端 + 滑臂），滑臂位置可调
  Vcvs,            ///< 电压控制电压源：Vo = gain · (Vc+ − Vc−)
  Vccs,            ///< 电压控制电流源：Io = gain · (Vc+ − Vc−)，gain 单位 A/V
  Ccvs,            ///< 电流控制电压源：Vo = gain · Ictrl，gain 单位 V/A
  Cccs,            ///< 电流控制电流源：Io = gain · Ictrl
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
};

/// 波形的显示名（正弦 / 方波 / 三角波 / 锯齿波 / SPWM）
QString waveformName(Waveform waveform);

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
QString typeName(const Component & component); // 带变体的显示名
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

  // 从 JSON 元件库导入的自定义元件；为空时就是普通内置元件
  QString customId;
  QString customName;
  QString customPrefix;
  QVector<QPointF> customPins;
  QJsonArray customSymbol;

  /// 标号 / 数值标签相对默认位置的偏移（画布上拖动标签时写入）
  QPointF refLabelOffset;
  QPointF valueLabelOffset;

  /// 交流档测量频率的下限 / 上限（Hz）。下限压着「窗口别长到几十秒」，
  /// 上限压着「窗口里的采样点别太少」。
  static constexpr double kAcFrequencyMin = 20.0;
  static constexpr double kAcFrequencyMax = 500.0;
  /// 实际生效的测量频率：没填（<= 0）时按 50 Hz，再夹到合法范围
  double acMeterFrequency() const
  {
    const double f = number(QStringLiteral("acFrequency")) > 0.0
                     ? number(QStringLiteral("acFrequency")) : 50.0;
    if(f < kAcFrequencyMin)
      return kAcFrequencyMin;
    if(f > kAcFrequencyMax)
      return kAcFrequencyMax;
    return f;
  }

  /// 有电源引脚时，输出轨距电源轨的余量（V）：真实运放输出到不了轨
  static constexpr double kOpampRailHeadroom = 1.5;

  /// 开关 / 按钮的导通 / 断开电阻回退值（Ω）
  static constexpr double kDefaultSwitchOnResistance = 1e-3;
  static constexpr double kDefaultSwitchOffResistance = 1e9;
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

  // 元件参数统一存在通用属性包里；下面的方法只是带类型的访问器。
  QHash<QString, double> m_numbers;
  QHash<QString, bool> m_flags;
  QHash<QString, int> m_enums;
  QHash<QString, QString> m_strings;

  double number(const QString & key) const
  {
    return m_numbers.value(key);
  }
  double & number(const QString & key)
  {
    return m_numbers[key];
  }
  bool flag(const QString & key) const
  {
    return m_flags.value(key);
  }
  bool & flag(const QString & key)
  {
    return m_flags[key];
  }
  int integer(const QString & key) const
  {
    return m_enums.value(key);
  }
  int & integer(const QString & key)
  {
    return m_enums[key];
  }
  QString text(const QString & key) const
  {
    return m_strings.value(key);
  }
  QString & text(const QString & key)
  {
    return m_strings[key];
  }

  template<typename T>
  struct EnumRef {
    int * value;
    operator T() const
    {
      return static_cast<T>(*value);
    }
    EnumRef & operator=(T v)
    {
      *value = int(v);
      return *this;
    }
  };
  template<typename T>
  T enumRef(const QString & key) const
  {
    return static_cast<T>(m_enums.value(key));
  }
  template<typename T>
  EnumRef<T> enumRef(const QString & key)
  {
    return EnumRef<T> {&m_enums[key]};
  }
};

} // namespace csm
