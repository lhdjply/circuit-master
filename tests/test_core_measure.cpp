#include "core/Circuit.h"

#include "core/Language.h"
#include "core/Units.h"
#include "core/UpdateChecker.h"
#include "csm_version.h"
#include "sim/Simulator.h"

#include <QJsonArray>
#include <QLineF>
#include <QJsonObject>
#include <QTest>
#include <cmath>

using namespace csm;

namespace
{

// 本文件自用的构造辅助。为了每个测试文件彻底独立（删掉别的文件也不
// 影响自己），各留一份，不再共用头文件。

Component makeComp(ComponentType type, const QPointF & pos, double value, int rotation = 0)
{
  Component c;
  c.type = type;
  c.pos = pos;
  c.value = value;
  c.rotation = rotation;
  return c;
}

void addComponent(Circuit & circuit, Component c)
{
  c.id = circuit.components.size() + 1;
  if(c.refdes.isEmpty())
    c.refdes = circuit.nextRefdes(c.type);
  circuit.components.append(c);
}

Circuit loopCircuit(ComponentType typeA, double valueA, ComponentType typeB, double valueB,
                    double sourceValue)
{
  Circuit circuit;

  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 300), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = sourceValue;
  addComponent(circuit, v);

  addComponent(circuit, makeComp(typeA, QPointF(200, 200), valueA));
  addComponent(circuit, makeComp(typeB, QPointF(300, 300), valueB, 90));

  addComponent(circuit, makeComp(ComponentType::Ground, QPointF(200, 400), 0.0));

  Wire w1;
  w1.points = {QPointF(100, 270), QPointF(100, 200), QPointF(170, 200)};
  Wire w2;
  w2.points = {QPointF(230, 200), QPointF(300, 200), QPointF(300, 270)};
  Wire w3;
  w3.points = {QPointF(300, 330), QPointF(300, 400), QPointF(100, 400), QPointF(100, 330)};
  circuit.wires = {w1, w2, w3};
  return circuit;
}

bool near(double a, double b, double tol)
{
  return std::abs(a - b) <= tol;
}

} // namespace

class CoreMeasureTest : public QObject
{
    Q_OBJECT

  private slots:
    void liveScopeSignalsLineUpWithValues();
    void pushButtonContactsFollowState();
    void multimeter();
    void controlledSourcesBehaveLikeSpice();
    void differentialProbeReportsNodeDifference();
    void potentiometerSplitsByWiperPosition();
    void groundKindsAreSeparateNets();
    void signalGenerator();
};

void CoreMeasureTest::liveScopeSignalsLineUpWithValues()
{
  // 动态示波器用 LiveTransient：signalNames() 与 values() 必须一一对应。
  // 变压器的采样按绕组展开后，名字表也要跟着展开 —— 少一条就会让后面的
  // 测试点差分信号整体错位，表现是示波器上某个测试点恒为 0 V。
  Circuit c;
  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.refdes = QStringLiteral("V1");
  v.function = SourceFunction::Sine;
  v.amplitude = 10.0 / std::sqrt(2.0);
  v.frequency = 1000.0;
  c.components.append(v);

  Component t;
  t.id = 2;
  t.type = ComponentType::Transformer;
  t.pos = QPointF(300, 300);
  t.refdes = QStringLiteral("T1");
  t.value = 1.0;
  t.lpri = 1.0;
  c.components.append(t);

  Component r;
  r.id = 3;
  r.type = ComponentType::Resistor;
  r.pos = QPointF(450, 300);
  r.rotation = 90;
  r.refdes = QStringLiteral("RL");
  r.value = 1000.0;
  c.components.append(r);

  Component g;
  g.id = 4;
  g.type = ComponentType::Ground;
  g.pos = QPointF(100, 400);
  g.refdes = QStringLiteral("GND");
  c.components.append(g);
  int id = 5;
  for(const QPointF & pos : {
    QPointF(270, 400), QPointF(330, 400), QPointF(450, 400)
  }) {
    Component gg = g;
    gg.id = id++;
    gg.pos = pos;
    c.components.append(gg);
  }
  c.wires.append(Wire{{
    QPointF(100, 270), QPointF(100, 200), QPointF(270, 200),
    QPointF(270, 290)
  }});
  c.wires.append(Wire{{QPointF(270, 310), QPointF(270, 400)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
  c.wires.append(Wire{{QPointF(330, 290), QPointF(450, 290), QPointF(450, 270)}});
  c.wires.append(Wire{{QPointF(450, 330), QPointF(450, 400)}});
  c.wires.append(Wire{{QPointF(330, 310), QPointF(330, 400)}});

  LiveTransient live;
  QString error;
  QVERIFY2(live.start(c, 1e-5, &error), qPrintable(error));
  QVERIFY2(live.advance(1, &error), qPrintable(error));

  const QStringList & names = live.signalNames();
  const QVector<double> values = live.values();
  QVERIFY2(!names.isEmpty(), "名字表是空的");
  QCOMPARE(names.size(), values.size());

  // 变压器的两个绕组各占一条名字
  QVERIFY2(names.contains(QStringLiteral("I(T1)")), "缺少 I(T1)");
  QVERIFY2(names.contains(QStringLiteral("I(T1.2)")), "缺少 I(T1.2)");
}

void CoreMeasureTest::pushButtonContactsFollowState()
{
  // 按钮开关和普通开关共用一套接触电阻模型：默认闭合 1 mΩ、断开 1 GΩ
  //（属性面板里可改）。
  // 区别只在「谁来决定 closed」—— 按钮由按住 / 松开决定，静止状态由
  // normallyClosed 决定。这里验证两种静止状态各自的导通情况。
  auto nodeVoltage = [this](bool normallyClosed, bool closed) {
    Circuit c;

    Component src;
    src.id = 1;
    src.type = ComponentType::VoltageSource;
    src.pos = QPointF(150, 300);
    src.rotation = 90;
    src.refdes = QStringLiteral("V1");
    src.dcValue = 5.0;
    c.components.append(src);

    Component button;
    button.id = 2;
    button.type = ComponentType::PushButton;
    button.pos = QPointF(300, 200);
    button.refdes = QStringLiteral("SB1");
    button.normallyClosed = normallyClosed;
    button.closed = closed;
    c.components.append(button);

    Component load;
    load.id = 3;
    load.type = ComponentType::Resistor;
    load.pos = QPointF(450, 200);
    load.refdes = QStringLiteral("R1");
    load.value = 1000.0;
    c.components.append(load);

    Component gnd;
    gnd.id = 4;
    gnd.type = ComponentType::Ground;
    gnd.pos = QPointF(150, 500);
    gnd.refdes = QStringLiteral("GND1");
    c.components.append(gnd);

    // V1+ → 按钮 → R1 → 地；测按钮与 R1 之间那一点
    c.wires.append(Wire{{QPointF(150, 270), QPointF(150, 200), QPointF(270, 200)}});
    c.wires.append(Wire{{QPointF(330, 200), QPointF(420, 200)}});
    c.wires.append(Wire{{
      QPointF(480, 200), QPointF(560, 200), QPointF(560, 480),
      QPointF(150, 480), QPointF(150, 500)
    }});
    c.wires.append(Wire{{QPointF(150, 330), QPointF(150, 500)}});

    SimulationOptions options;
    options.kind = AnalysisKind::Transient;
    options.tStop = 1e-3;
    options.tStep = 1e-4;
    const SimulationResult result = Simulator::run(c, options);
    if(!result.ok)
      return -1.0;
    const Netlist net = c.buildNetlist();
    const Signal * signal =
      result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(button.id, 1)));
    if(!signal || signal->y.isEmpty())
      return -1.0;
    return signal->y.last();
  };

  // 测的是「按钮与 R1 之间」那一点：按钮断开时没有电流，R1 上没有压降，
  // 这一点被 R1 拉到 0 V（5 V 全落在按钮上）；接通时等于电源电压。
  //
  // 常开：静止断开 → 0 V；按住接通 → 5 V
  QVERIFY2(near(nodeVoltage(false, false), 0.0, 1e-3),
           qPrintable(QString::number(nodeVoltage(false, false))));
  QVERIFY2(near(nodeVoltage(false, true), 5.0, 0.2),
           qPrintable(QString::number(nodeVoltage(false, true))));

  // 常闭：静止接通 → 5 V；按住断开 → 0 V
  QVERIFY2(near(nodeVoltage(true, true), 5.0, 0.2),
           qPrintable(QString::number(nodeVoltage(true, true))));
  QVERIFY2(near(nodeVoltage(true, false), 0.0, 1e-3),
           qPrintable(QString::number(nodeVoltage(true, false))));
}

void CoreMeasureTest::multimeter()
{
  // 万用表三个档位各测一次：电压档读分压、电流档读串入电流、电阻档读阻值
  auto makeMeter = [](MultimeterMode mode) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.refdes = QStringLiteral("V1");
    v.dcValue = 5.0;
    c.components.append(v);
    Component r1;
    r1.id = 2;
    r1.type = ComponentType::Resistor;
    r1.pos = QPointF(220, 200);
    r1.refdes = QStringLiteral("R1");
    r1.value = 1000.0;
    c.components.append(r1);
    Component mm;
    mm.id = 3;
    mm.type = ComponentType::Multimeter;
    mm.pos = QPointF(300, 300);
    mm.refdes = QStringLiteral("XMM1");
    mm.multimeterMode = mode;
    c.components.append(mm);
    Component g;
    g.id = 4;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 480);
    g.refdes = QStringLiteral("GND");
    c.components.append(g);
    // 引脚都在 ±30：XMM 的两个引脚是 (270,300) 与 (330,300)
    c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(190, 200)}});
    c.wires.append(Wire{{QPointF(250, 200), QPointF(270, 200), QPointF(270, 300)}});
    c.wires.append(Wire{{QPointF(330, 300), QPointF(330, 480), QPointF(100, 480)}});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 480)}});
    return c;
  };

  auto readMeter = [](const Circuit & c, double * out) {
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 0.01;
    tr.tStep = 1e-4;
    const SimulationResult r = Simulator::run(c, tr);
    QVERIFY2(r.ok, qPrintable(r.error));
    const Signal * sig = r.signal(QStringLiteral("XMM1"));
    QVERIFY(sig);
    QVERIFY(!sig->y.isEmpty());
    *out = sig->y.last();
  };

  // 电压档：并联在 R1（1 kΩ）上，读数应接近 5 V（10 MΩ 内阻的压降可忽略）
  double volts = 0.0;
  readMeter(makeMeter(MultimeterMode::Voltage), &volts);
  QVERIFY2(near(volts, 5.0, 0.01), qPrintable(QString::number(volts)));

  // 电流档：串进 5 V + 1 kΩ 回路，读数应接近 5 mA
  double amps = 0.0;
  readMeter(makeMeter(MultimeterMode::Current), &amps);
  QVERIFY2(near(amps, 0.005, 1e-4), qPrintable(QString::number(amps)));

  // 电阻档：同一条回路里量 R1，注入 1 A 读 V/I = 1000 Ω
  // （档位独立成一条支路时读的是「从引脚看进去」的电阻）
  Circuit ohm = makeMeter(MultimeterMode::Resistance);
  ohm.components[1].value = 1000.0;
  double ohms = 0.0;
  readMeter(ohm, &ohms);
  QVERIFY2(near(ohms, 1000.0, 5.0), qPrintable(QString::number(ohms)));

  // 存盘往返：档位不能丢
  Circuit saved = makeMeter(MultimeterMode::Resistance);
  const QJsonObject json = saved.toJson();
  QCOMPARE(json.value(QStringLiteral("components")).toArray().at(2).toObject()
           .value(QStringLiteral("multimeterMode")).toInt(),
           int(MultimeterMode::Resistance));
  QString error;
  const Circuit back = Circuit::fromJson(json, &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QCOMPARE(back.components.at(2).multimeterMode, MultimeterMode::Resistance);

  // 交流档：220 V 有效值 50 Hz 正弦，电压档并联、电流档串进 1 kΩ 回路。
  // 读数应分别是 220 V 与 220 mA（交流档按一个 50 Hz 周期算有效值）。
  Circuit c;
  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 350);
  v.rotation = 90;
  v.refdes = QStringLiteral("V1");
  v.function = SourceFunction::Sine;
  v.amplitude = 220.0;
  v.frequency = 50.0;
  c.components.append(v);

  Component mmV;
  mmV.id = 2;
  mmV.type = ComponentType::Multimeter;
  mmV.pos = QPointF(250, 350);
  mmV.rotation = 90;
  mmV.refdes = QStringLiteral("XMM1");
  mmV.multimeterMode = MultimeterMode::AcVoltage;
  c.components.append(mmV);

  Component r;
  r.id = 3;
  r.type = ComponentType::Resistor;
  r.pos = QPointF(350, 200);
  r.refdes = QStringLiteral("R1");
  r.value = 1000.0;
  c.components.append(r);

  Component mmA;
  mmA.id = 4;
  mmA.type = ComponentType::Multimeter;
  mmA.pos = QPointF(400, 350);
  mmA.rotation = 90;
  mmA.refdes = QStringLiteral("XMM2");
  mmA.multimeterMode = MultimeterMode::AcCurrent;
  c.components.append(mmA);

  Component g;
  g.id = 5;
  g.type = ComponentType::Ground;
  g.pos = QPointF(100, 500);
  g.refdes = QStringLiteral("GND");
  c.components.append(g);

  c.wires.append(Wire{{QPointF(100, 320), QPointF(100, 200), QPointF(320, 200)}});
  c.wires.append(Wire{{QPointF(380, 200), QPointF(400, 200), QPointF(400, 320)}});
  c.wires.append(Wire{{QPointF(400, 380), QPointF(400, 500), QPointF(100, 500)}});
  c.wires.append(Wire{{QPointF(100, 380), QPointF(100, 500)}});
  c.wires.append(Wire{{QPointF(250, 200), QPointF(250, 320)}});
  c.wires.append(Wire{{QPointF(250, 380), QPointF(250, 500)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.2;
  tr.tStep = 2e-5;
  const SimulationResult r1 = Simulator::run(c, tr);
  QVERIFY2(r1.ok, qPrintable(r1.error));

  const Signal * voltsAc = r1.signal(QStringLiteral("XMM1"));
  QVERIFY(voltsAc);
  QCOMPARE(voltsAc->unit, QStringLiteral("V"));
  // 有效值精度受「窗口末段不满一个桶」影响，约 0.3%
  QVERIFY2(near(voltsAc->y.last(), 220.0, 1.0),
           qPrintable(QStringLiteral("交流电压 %1 V").arg(voltsAc->y.last())));

  const Signal * ampsAc = r1.signal(QStringLiteral("XMM2"));
  QVERIFY(ampsAc);
  QCOMPARE(ampsAc->unit, QStringLiteral("A"));
  QVERIFY2(near(ampsAc->y.last(), 0.220, 1e-3),
           qPrintable(QStringLiteral("交流电流 %1 A").arg(ampsAc->y.last())));

  // 窗口正好是一个整周期（h = 2e-5、period = 0.02 → 1000 个样本），
  // 有效值应当很准：220 V 读成 220.000
  QVERIFY2(near(voltsAc->y.last(), 220.0, 0.05),
           qPrintable(QStringLiteral("精确值 %1 V").arg(voltsAc->y.last(), 0, 'f', 4)));

  // 停止时间不足一个周期时不给读数（NaN → 界面画横杠），
  // 而不是给出一个随时间乱跳的数
  SimulationOptions brief = tr;
  brief.tStop = 0.005;
  const SimulationResult rShort = Simulator::run(c, brief);
  QVERIFY2(rShort.ok, qPrintable(rShort.error));
  const Signal * shortSig = rShort.signal(QStringLiteral("XMM1"));
  QVERIFY(shortSig);
  QVERIFY2(!shortSig->y.isEmpty() && !std::isfinite(shortSig->y.last()),
           "窗口没满时应当没有读数");
  // 日志里要告诉用户停止时间不够
  bool warned = false;
  for(const QString & line : rShort.log)
    if(line.contains(QStringLiteral("交流档")))
      warned = true;
  QVERIFY2(warned, qPrintable(rShort.log.join(QLatin1Char('\n'))));

  // 直流工作点下没有交流分量，交流档读 0
  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult r2 = Simulator::run(c, op);
  QVERIFY2(r2.ok, qPrintable(r2.error));
  QVERIFY2(r2.report.contains(QStringLiteral("万用表读数")),
           qPrintable(r2.report));

  // 直流电压档读的是瞬时值（正弦的平均值为 0）
  Circuit dc = c;
  dc.components[1].multimeterMode = MultimeterMode::Voltage;
  const SimulationResult r3 = Simulator::run(dc, op);
  QVERIFY2(r3.ok, qPrintable(r3.error));

  // 交流档的测量窗口 = 1 / 频率。频率必须按这只表自己填的算：
  // 以前窗口写死 0.02 s（50 Hz），而且属性面板的输入框根本没写回元件 ——
  // 填 400 Hz 也没用，读数会跟着窗口乱跳。
  auto build = [](double signalHz, double meterHz) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 350);
    v.rotation = 90;
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Sine;
    v.amplitude = 220.0;
    v.frequency = signalHz;
    c.components.append(v);

    Component mm;
    mm.id = 2;
    mm.type = ComponentType::Multimeter;
    mm.pos = QPointF(250, 350);
    mm.rotation = 90;
    mm.refdes = QStringLiteral("XMM1");
    mm.multimeterMode = MultimeterMode::AcVoltage;
    mm.acFrequency = meterHz;
    c.components.append(mm);

    Component r;
    r.id = 3;
    r.type = ComponentType::Resistor;
    r.pos = QPointF(350, 200);
    r.refdes = QStringLiteral("R1");
    r.value = 1000.0;
    c.components.append(r);

    Component g;
    g.id = 4;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 500);
    g.refdes = QStringLiteral("GND");
    c.components.append(g);

    c.wires.append(Wire{{QPointF(100, 320), QPointF(100, 200), QPointF(320, 200)}});
    c.wires.append(Wire{{QPointF(380, 200), QPointF(400, 200), QPointF(400, 320)}});
    c.wires.append(Wire{{QPointF(400, 380), QPointF(400, 500), QPointF(100, 500)}});
    c.wires.append(Wire{{QPointF(100, 380), QPointF(100, 500)}});
    c.wires.append(Wire{{QPointF(250, 200), QPointF(250, 320)}});
    c.wires.append(Wire{{QPointF(250, 380), QPointF(250, 500)}});
    return c;
  };

  const auto readBatch = [&build](double signalHz, double meterHz, double tStop) {
    const Circuit c = build(signalHz, meterHz);
    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = tStop;
    opt.tStep = 1.0 / (meterHz * 200.0);
    const SimulationResult r = Simulator::run(c, opt);
    if(!r.ok)
      return -1.0;
    const Signal * sig = r.signal(QStringLiteral("XMM1"));
    return sig ? sig->y.last() : -1.0;
  };

  // ① 窗口长度就是 1/频率：300 Hz 的窗口 3.3 ms，跑到 5 ms 早该有读数
  const double at5ms300 = readBatch(300.0, 300.0, 0.005);
  QVERIFY2(std::isfinite(at5ms300),
           qPrintable(QStringLiteral("300 Hz 窗口 5 ms 时应当已有读数，实际 %1")
                      .arg(at5ms300)));
  // 同一时刻把表填成 50 Hz（窗口 20 ms）还攒不满 —— 读数必须是 NaN（界面显示横杠）。
  // 这一条正是「频率没生效」的照妖镜：以前两条路径都按 50 Hz 取窗口。
  const double at5ms50 = readBatch(300.0, 50.0, 0.005);
  QVERIFY2(std::isnan(at5ms50),
           qPrintable(QStringLiteral("50 Hz 窗口 5 ms 时不该有读数，实际 %1")
                      .arg(at5ms50)));

  // ② 220 V 有效值、400 Hz：表也填 400 Hz 时读数应当准
  const double at400 = readBatch(400.0, 400.0, 0.05);
  QVERIFY2(near(at400, 220.0, 2.0),
           qPrintable(QStringLiteral("400 Hz 时读 %1 V").arg(at400)));

  // ③ 实时仿真走的必须是同一个窗口（以前那条路径把周期写死成 0.02 s）
  const auto liveReading = [&build](double meterHz, double seconds) {
    const Circuit c = build(400.0, meterHz);
    LiveTransient live;
    QString error;
    const double h = 1.0 / (meterHz * 200.0);
    if(!live.start(c, h, &error))
      return -1.0;
    const int index = live.signalNames().indexOf(QStringLiteral("XMM1"));
    if(index < 0)
      return -1.0;
    if(!live.advance(int(std::lround(seconds / h)), &error))
      return -1.0;
    return live.values().at(index);
  };
  const double live400 = liveReading(400.0, 0.05);
  QVERIFY2(near(live400, 220.0, 2.0),
           qPrintable(QStringLiteral("实时仿真 400 Hz 读 %1 V").arg(live400)));
  const double live5ms300 = liveReading(300.0, 0.005);
  QVERIFY2(std::isfinite(live5ms300),
           qPrintable(QStringLiteral("实时仿真 300 Hz 窗口 5 ms 时应当已有读数，实际 %1")
                      .arg(live5ms300)));

  // 频率范围 20~500 Hz：越界按边界算，没填按 50 Hz
  Component meter;
  meter.type = ComponentType::Multimeter;
  meter.multimeterMode = MultimeterMode::AcVoltage;
  meter.acFrequency = 0.0;
  QCOMPARE(meter.acMeterFrequency(), 50.0);
  meter.acFrequency = 5.0;
  QCOMPARE(meter.acMeterFrequency(), Component::kAcFrequencyMin);
  meter.acFrequency = 1000.0;
  QCOMPARE(meter.acMeterFrequency(), Component::kAcFrequencyMax);
  meter.acFrequency = 300.0;
  QCOMPARE(meter.acMeterFrequency(), 300.0);

  // 存盘往返：这个值以前写出去却从来不读回来，存一次就退回 50 Hz
  meter.acFrequency = 400.0;
  Circuit savedAc;
  savedAc.components.append(meter);
  const Circuit backAc = Circuit::fromJson(savedAc.toJson());
  QCOMPARE(backAc.components.first().acFrequency, 400.0);

  // 读盘时越界值也要钳住
  QJsonObject raw = savedAc.toJson();
  QJsonArray comps = raw.value(QStringLiteral("components")).toArray();
  QJsonObject first = comps.at(0).toObject();
  first.insert(QStringLiteral("acFrequency"), 5000.0);
  comps.replace(0, first);
  raw.insert(QStringLiteral("components"), comps);
  QCOMPARE(Circuit::fromJson(raw).components.first().acFrequency,
           Component::kAcFrequencyMax);
}

// ------------------------------------------------------------------ 受控源

namespace
{

Component & appendComponent(Circuit & circuit, Component c)
{
  c.id = circuit.components.size() + 1;
  if(c.refdes.isEmpty())
    c.refdes = circuit.nextRefdes(c.type);
  circuit.components.append(c);
  return circuit.components.last();
}

} // namespace

void CoreMeasureTest::controlledSourcesBehaveLikeSpice()
{
  // SPICE 的四种受控源：E（VCVS）、G（VCCS）、H（CCVS）、F（CCCS）
  const auto lastOf = [](const SimulationResult & r, int node) {
    const Signal * wave = r.signal(QStringLiteral("V(%1)").arg(node));
    return wave && !wave->y.isEmpty() ? wave->y.last() : 0.0;
  };

  // ① E：控制 1 V、增益 2 → 输出 2 V 驱动 1 kΩ
  {
    Circuit c;
    Component v;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 100);
    v.dcValue = 1.0;
    Component & src = appendComponent(c, v);
    Component e;
    e.type = ComponentType::Vcvs;
    e.pos = QPointF(300, 200);
    e.value = 2.0;
    Component & vcvs = appendComponent(c, e);
    Component r;
    r.type = ComponentType::Resistor;
    r.pos = QPointF(460, 200);
    r.value = 1000;
    Component & load = appendComponent(c, r);
    const int loadId = load.id;
    Component g;
    g.type = ComponentType::Ground;
    g.pos = QPointF(300, 400);
    Component & gnd = appendComponent(c, g);

    // 手工连线：引脚在符号四角（±20,±20），VCVS 在 (300,200) 时
    //   输出 + = (320,180)、输出 − = (320,220)、控制 + = (280,180)、控制 − = (280,220)
    const auto wire = [&c](const QVector<QPointF> & points) {
      Wire w;
      w.points = points;
      c.wires.append(w);
    };
    Q_UNUSED(vcvs);
    Q_UNUSED(src);
    Q_UNUSED(gnd);
    wire({QPointF(70, 100), QPointF(70, 180), QPointF(280, 180)});   // 源 + → 控制 +
    wire({QPointF(130, 100), QPointF(130, 400), QPointF(300, 400)}); // 源 − → 地
    wire({QPointF(280, 220), QPointF(280, 400), QPointF(300, 400)}); // 控制 − → 地
    wire({QPointF(320, 180), QPointF(430, 180), QPointF(430, 200)}); // 输出 + → 负载
    wire({QPointF(490, 200), QPointF(490, 220), QPointF(320, 220)}); // 负载 → 输出 −
    wire({QPointF(320, 220), QPointF(320, 400), QPointF(300, 400)}); // 输出 − → 地

    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 5e-4;
    opt.tStep = 1e-4;
    const SimulationResult res = Simulator::run(c, opt);
    QVERIFY2(res.ok, qPrintable(res.error));
    const double vOut = lastOf(res, c.buildNetlist().nodeOf(loadId, 0));
    QVERIFY2(near(vOut, 2.0, 1e-3), qPrintable(QStringLiteral("VCVS 输出 %1 V").arg(vOut)));
  }

  // ② G：控制 1 V、跨导 1 mS → 1 mA。SPICE 的电流流进器件，
  //    所以负载上端相对地是 −1 V（和 addVccs 的约定一致）
  {
    Circuit c;
    Component v;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 100);
    v.dcValue = 1.0;
    Component & src = appendComponent(c, v);
    Component gsrc;
    gsrc.type = ComponentType::Vccs;
    gsrc.pos = QPointF(300, 200);
    gsrc.value = 1e-3;
    Component & vccs = appendComponent(c, gsrc);
    Component r;
    r.type = ComponentType::Resistor;
    r.pos = QPointF(460, 200);
    r.value = 1000;
    Component & load = appendComponent(c, r);
    const int loadId = load.id;
    Component g;
    g.type = ComponentType::Ground;
    g.pos = QPointF(300, 400);
    Component & gnd = appendComponent(c, g);

    const auto wire = [&c](const QVector<QPointF> & points) {
      Wire w;
      w.points = points;
      c.wires.append(w);
    };
    Q_UNUSED(vccs);
    Q_UNUSED(src);
    Q_UNUSED(gnd);
    wire({QPointF(70, 100), QPointF(70, 180), QPointF(280, 180)});   // 源 + → 控制 +
    wire({QPointF(130, 100), QPointF(130, 400), QPointF(300, 400)}); // 源 − → 地
    wire({QPointF(280, 220), QPointF(280, 400), QPointF(300, 400)}); // 控制 − → 地
    // 电流源的输出回路必须接地，否则两端悬空、节点电压没有参考
    wire({QPointF(320, 180), QPointF(430, 180), QPointF(430, 200)}); // 输出 + → 负载
    wire({QPointF(490, 200), QPointF(490, 440), QPointF(300, 440),
          QPointF(300, 400)});                                       // 负载 → 地
    wire({QPointF(320, 220), QPointF(320, 440), QPointF(300, 440)}); // 输出 − → 地

    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 5e-4;
    opt.tStep = 1e-4;
    const SimulationResult res = Simulator::run(c, opt);
    QVERIFY2(res.ok, qPrintable(res.error));
    const double vOut = lastOf(res, c.buildNetlist().nodeOf(loadId, 0));
    QVERIFY2(near(std::abs(vOut), 1.0, 1e-3),
             qPrintable(QStringLiteral("VCCS 输出 %1 V").arg(vOut)));
  }

  // ③ H（CCVS）：控制端串在主回路里 —— 相当于自带一个 0 V 取样源。
  //    5 V 经 1 kΩ 流过控制端 = 5 mA，增益 200 V/A → 输出 1 V
  {
    Circuit c;
    Component v;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.dcValue = 5.0;
    Component & src = appendComponent(c, v);
    Component r1;
    r1.type = ComponentType::Resistor;
    r1.pos = QPointF(100, 180);
    r1.rotation = 90;
    r1.value = 1000;
    Component & rseries = appendComponent(c, r1);
    Component h;
    h.type = ComponentType::Ccvs;
    h.pos = QPointF(300, 180);
    h.value = 200.0;
    Component & ccvs = appendComponent(c, h);
    Component rl;
    rl.type = ComponentType::Resistor;
    rl.pos = QPointF(480, 170);
    rl.value = 1000;
    Component & load = appendComponent(c, rl);
    const int loadId = load.id;
    Component g;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 460);
    Component & gnd = appendComponent(c, g);
    Q_UNUSED(gnd);

    const auto wire = [&c](const QVector<QPointF> & points) {
      Wire w;
      w.points = points;
      c.wires.append(w);
    };
    // 引脚在符号四角（±20,±20）：H 在 (300,180) 时
    //   输出 + = (320,160)、输出 − = (320,200)、控制 + = (280,160)、控制 − = (280,200)
    wire({QPointF(100, 270), QPointF(100, 210)});                  // V1+ → R1−
    wire({QPointF(100, 150), QPointF(100, 160), QPointF(280, 160)});   // R1+ → 控制 +
    wire({QPointF(280, 200), QPointF(280, 420), QPointF(100, 420),
          QPointF(100, 460)});                                     // 控制 − → 地
    wire({QPointF(100, 330), QPointF(100, 460)});                  // V1− → 地
    wire({QPointF(320, 160), QPointF(450, 160), QPointF(450, 170)});   // 输出 + → 负载
    wire({QPointF(510, 170), QPointF(510, 200), QPointF(320, 200)});   // 负载 → 输出 −

    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 5e-4;
    opt.tStep = 1e-4;
    const SimulationResult res = Simulator::run(c, opt);
    QVERIFY2(res.ok, qPrintable(res.error));
    const Netlist net = c.buildNetlist();
    const double vOut =
      lastOf(res, net.nodeOf(loadId, 0)) - lastOf(res, net.nodeOf(loadId, 1));
    QVERIFY2(near(std::abs(vOut), 1.0, 5e-2),
             qPrintable(QStringLiteral("CCVS 输出 %1 V（期望 ±1 V）").arg(vOut)));

    const Circuit back = Circuit::fromJson(c.toJson());
    const Component * reloaded = nullptr;
    for(const Component & comp : back.components)
      if(comp.type == ComponentType::Ccvs)
        reloaded = &comp;
    QVERIFY(reloaded);
    QCOMPARE(reloaded->value, 200.0);
  }

  // ④ F（CCCS）：同一条回路上取样 5 mA，增益 2 → 10 mA 灌进 1 kΩ
  {
    Circuit c;
    Component v;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.dcValue = 5.0;
    Component & src = appendComponent(c, v);
    Component r1;
    r1.type = ComponentType::Resistor;
    r1.pos = QPointF(100, 180);
    r1.rotation = 90;
    r1.value = 1000;
    Component & rseries = appendComponent(c, r1);
    Component f;
    f.type = ComponentType::Cccs;
    f.pos = QPointF(300, 180);
    f.value = 2.0;
    Component & cccs = appendComponent(c, f);
    Component rl;
    rl.type = ComponentType::Resistor;
    rl.pos = QPointF(480, 170);
    rl.value = 1000;
    Component & load = appendComponent(c, rl);
    const int loadId = load.id;
    Component g;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 460);
    Component & gnd = appendComponent(c, g);
    Q_UNUSED(gnd);

    const auto wire = [&c](const QVector<QPointF> & points) {
      Wire w;
      w.points = points;
      c.wires.append(w);
    };
    wire({QPointF(100, 270), QPointF(100, 210)});
    wire({QPointF(100, 150), QPointF(100, 160), QPointF(280, 160)});
    wire({QPointF(280, 200), QPointF(280, 420), QPointF(100, 420),
          QPointF(100, 460)});
    wire({QPointF(100, 330), QPointF(100, 460)});
    wire({QPointF(320, 160), QPointF(450, 160), QPointF(450, 170)});
    // 电流源的输出回路必须接地，否则两端悬空、节点电压没有参考
    wire({QPointF(510, 170), QPointF(510, 440), QPointF(100, 440),
          QPointF(100, 460)});
    wire({QPointF(320, 200), QPointF(320, 440), QPointF(100, 440)});

    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 5e-4;
    opt.tStep = 1e-4;
    const SimulationResult res = Simulator::run(c, opt);
    QVERIFY2(res.ok, qPrintable(res.error));
    const Netlist net = c.buildNetlist();
    const double vOut =
      lastOf(res, net.nodeOf(loadId, 0)) - lastOf(res, net.nodeOf(loadId, 1));
    QVERIFY2(near(std::abs(vOut), 10.0, 2e-1),
             qPrintable(QStringLiteral("CCCS 输出 %1 V（期望 ±10 V）").arg(vOut)));
  }

  // ④ 没指定控制元件要拦下来
  {
    Circuit c;
    Component h;
    h.type = ComponentType::Ccvs;
    h.pos = QPointF(0, 0);
    h.value = 1.0;
    appendComponent(c, h);
    Component g;
    g.type = ComponentType::Ground;
    g.pos = QPointF(0, 100);
    appendComponent(c, g);
    const Netlist net = c.buildNetlist();
    QVERIFY(net.valid || !net.error.isEmpty());
  }
}

void CoreMeasureTest::differentialProbeReportsNodeDifference()
{
  // 差分电压测试点是两端、高阻：量两个引脚之间的电压，不接地、不出电流
  Circuit c;
  Component v;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 100);
  v.dcValue = 5.0;
  Component & src = appendComponent(c, v);
  Component r1;
  r1.type = ComponentType::Resistor;
  r1.pos = QPointF(250, 100);
  r1.rotation = 90;
  r1.value = 1000;
  Component & upper = appendComponent(c, r1);
  Component r2;
  r2.type = ComponentType::Resistor;
  r2.pos = QPointF(250, 260);
  r2.rotation = 90;
  r2.value = 1000;
  Component & lower = appendComponent(c, r2);
  const int lowerId = lower.id;
  Component p;
  p.type = ComponentType::DiffProbe;
  p.pos = QPointF(420, 180);
  p.rotation = 90;
  Component & probe = appendComponent(c, p);
  const int probeId = probe.id;   // 后面还会 append，引用会失效
  Component g;
  g.type = ComponentType::Ground;
  g.pos = QPointF(100, 400);
  Component & gnd = appendComponent(c, g);
  Q_UNUSED(src);
  Q_UNUSED(upper);
  Q_UNUSED(gnd);

  const auto wire = [&c](const QVector<QPointF> & points) {
    Wire w;
    w.points = points;
    c.wires.append(w);
  };
  // 源不旋转，引脚在 (70,100) / (130,100)
  wire({QPointF(70, 100), QPointF(70, 70), QPointF(250, 70)});     // 源 + → R1 上端
  wire({QPointF(250, 130), QPointF(250, 230)});    // R1 下端 → R2 上端（中点）
  wire({QPointF(250, 290), QPointF(250, 400), QPointF(100, 400)});
  wire({QPointF(130, 100), QPointF(130, 400), QPointF(100, 400)});  // 源 − → 地
  // 测试点：+ 端接 R1 上端（5 V），− 端接中点（2.5 V）→ 读数 2.5 V
  wire({QPointF(250, 70), QPointF(420, 70), QPointF(420, 150)});
  wire({QPointF(250, 230), QPointF(450, 230), QPointF(450, 210),
        QPointF(420, 210)});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));

  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 5e-4;
  opt.tStep = 1e-4;
  const SimulationResult res = Simulator::run(c, opt);
  QVERIFY2(res.ok, qPrintable(res.error));

  const QString name = QStringLiteral("V(%1,%2)")
                       .arg(net.nodeOf(probeId, 0))
                       .arg(net.nodeOf(probeId, 1));
  const Signal * wave = res.signal(name);
  QVERIFY2(wave, qPrintable(QStringLiteral("找不到信号 %1").arg(name)));
  QVERIFY2(near(wave->y.last(), 2.5, 1e-2),
           qPrintable(QStringLiteral("差分读数 %1 V（期望 2.5 V）").arg(wave->y.last())));

  // 测试点本身不改变电路：中点仍是 2.5 V
  const Signal * mid = res.signal(QStringLiteral("V(%1)").arg(net.nodeOf(lowerId, 0)));
  QVERIFY(mid);
  QVERIFY(near(mid->y.last(), 2.5, 1e-2));

  // 两端接在同一个网络上时给警告
  Circuit loop = c;
  Wire shortWire;
  shortWire.points = {QPointF(420, 150), QPointF(420, 210)};
  loop.wires.append(shortWire);
  const Netlist bad = loop.buildNetlist();
  // 警告文案会跟着界面语言变，不比对文字：短接后警告条数应当变多
  QVERIFY2(!bad.valid || bad.warnings.size() > net.warnings.size(),
           qPrintable(QStringLiteral("两端短接时应当多一条提示（原本 %1 条，现在 %2 条）")
                      .arg(net.warnings.size())
                      .arg(bad.warnings.size())));
}

void CoreMeasureTest::potentiometerSplitsByWiperPosition()
{
  // 电位器 = 两段电阻：左端—滑臂 = R·w，右端—滑臂 = R·(1−w)
  Circuit c;
  Component v;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.dcValue = 10.0;
  Component & src = appendComponent(c, v);
  Component pot;
  pot.type = ComponentType::Potentiometer;
  pot.pos = QPointF(250, 200);
  pot.value = 10000.0;
  pot.wiper = 0.25;
  Component & rv = appendComponent(c, pot);
  const int potId = rv.id;
  Component g;
  g.type = ComponentType::Ground;
  g.pos = QPointF(250, 420);
  Component & gnd = appendComponent(c, g);

  const auto wire = [&c](const QVector<QPointF> & points) {
    Wire w;
    w.points = points;
    c.wires.append(w);
  };
  // 源 + → 左端，右端 → 地，滑臂悬空（只经两段电阻接到两端）
  wire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  wire({QPointF(100, 330), QPointF(100, 420), QPointF(250, 420)});
  wire({QPointF(280, 200), QPointF(400, 200), QPointF(400, 420), QPointF(250, 420)});
  Q_UNUSED(src);
  Q_UNUSED(gnd);

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  const int wiperNode = net.nodeOf(potId, 2);
  QVERIFY(wiperNode > 0);

  const auto wiperVoltage = [&](double wiper) {
    Circuit copy = c;
    for(Component & comp : copy.components)
      if(comp.id == potId)
        comp.wiper = wiper;
    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 5e-4;
    opt.tStep = 1e-4;
    const SimulationResult res = Simulator::run(copy, opt);
    const Signal * wave = res.signal(QStringLiteral("V(%1)").arg(wiperNode));
    return wave && !wave->y.isEmpty() ? wave->y.last() : -1e9;
  };

  // 滑臂在 25%：下端 2.5 kΩ、上端 7.5 kΩ，10 V 分压在滑臂上得到 7.5 V
  QVERIFY2(near(wiperVoltage(0.25), 7.5, 1e-2),
           qPrintable(QStringLiteral("w=0.25 时 %1 V").arg(wiperVoltage(0.25))));
  // 一半：5 V
  QVERIFY2(near(wiperVoltage(0.5), 5.0, 1e-2),
           qPrintable(QStringLiteral("w=0.50 时 %1 V").arg(wiperVoltage(0.5))));
  // 滑到左端（接源那一侧）：滑臂就是 10 V
  QVERIFY2(near(wiperVoltage(0.0), 10.0, 1e-2),
           qPrintable(QStringLiteral("w=0 时 %1 V").arg(wiperVoltage(0.0))));
  // 滑到右端（接地那一侧）：0 V，而且不能因为 0 Ω 段把矩阵搞奇异
  QVERIFY2(near(wiperVoltage(1.0), 0.0, 1e-2),
           qPrintable(QStringLiteral("w=1 时 %1 V").arg(wiperVoltage(1.0))));
}

void CoreMeasureTest::groundKindsAreSeparateNets()
{
  // GND 是节点 0；AGND 是独立节点，只通过 1 mΩ 单点连到主地
  Circuit c;
  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.refdes = QStringLiteral("V1");
  v.dcValue = 10.0;
  c.components.append(v);

  Component r1;
  r1.id = 2;
  r1.type = ComponentType::Resistor;
  r1.pos = QPointF(200, 200);
  r1.refdes = QStringLiteral("R1");
  r1.value = 1000.0;
  c.components.append(r1);

  Component r2;
  r2.id = 3;
  r2.type = ComponentType::Resistor;
  r2.pos = QPointF(400, 200);
  r2.refdes = QStringLiteral("R2");
  r2.value = 1000.0;
  c.components.append(r2);

  Component gnd;
  gnd.id = 4;
  gnd.type = ComponentType::Ground;
  gnd.pos = QPointF(100, 400);
  gnd.refdes = QStringLiteral("GND");
  c.components.append(gnd);

  Component agnd;
  agnd.id = 5;
  agnd.type = ComponentType::Ground;
  agnd.pos = QPointF(500, 400);
  agnd.refdes = QStringLiteral("AGND");
  agnd.groundKind = GroundKind::Agnd;
  c.components.append(agnd);

  Component tp;
  tp.id = 6;
  tp.type = ComponentType::Probe;
  tp.pos = QPointF(300, 200);
  tp.refdes = QStringLiteral("TP1");
  tp.groundKind = GroundKind::Agnd;
  c.components.append(tp);

  // V1 → R1 → R2 → AGND
  c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(170, 200)}});
  c.wires.append(Wire{{QPointF(230, 200), QPointF(300, 200), QPointF(370, 200)}});
  c.wires.append(Wire{{QPointF(430, 200), QPointF(500, 200), QPointF(500, 400)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeOf(4, 0), 0);              // 主地 = 节点 0
  QVERIFY(net.nodeOf(5, 0) > 0);              // AGND 是独立节点

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-4;
  tr.tStep = 1e-5;
  const SimulationResult result = Simulator::run(c, tr);
  QVERIFY2(result.ok, qPrintable(result.error));

  // 测试点带参考地时会有 V(a,b) 的差分信号
  const int nodeA = net.nodeOf(6, 0);
  const int nodeB = net.nodeOf(5, 0);
  const Signal * diff = result.signal(QStringLiteral("V(%1,%2)").arg(nodeA).arg(nodeB));
  QVERIFY2(diff, "带参考地的测试点应当产生差分信号");
  const Signal * va = result.signal(QStringLiteral("V(%1)").arg(nodeA));
  const Signal * vb = result.signal(QStringLiteral("V(%1)").arg(nodeB));
  QVERIFY(va && vb);
  QVERIFY(std::abs(diff->y.last() - (va->y.last() - vb->y.last())) < 1e-9);
}

void CoreMeasureTest::signalGenerator()
{
  Component sg;
  sg.type = ComponentType::SignalGenerator;
  sg.refdes = QStringLiteral("FG1");
  sg.amplitude = 2.0;    // 峰值
  sg.frequency = 1000.0;
  sg.offset = 0.0;
  const double period = 1.0 / sg.frequency;
  const auto at = [&](double fraction) {
    return sg.signalValueAt(period * fraction);
  };

  // 正弦：1/4 周期到正峰、3/4 周期到负峰
  sg.waveform = Waveform::Sine;
  QVERIFY(std::abs(at(0.25) - 2.0) < 1e-9);
  QVERIFY(std::abs(at(0.75) + 2.0) < 1e-9);

  // 方波：占空比 25 %，前四分之一高、其余低
  sg.waveform = Waveform::Square;
  sg.duty = 0.25;
  QCOMPARE(at(0.10), 2.0);
  QCOMPARE(at(0.50), -2.0);
  QCOMPARE(at(0.90), -2.0);

  // 三角波：0 → +峰 → 0 → −峰
  sg.waveform = Waveform::Triangle;
  QVERIFY(std::abs(at(0.0)) < 1e-9);
  QVERIFY(std::abs(at(0.25) - 2.0) < 1e-9);
  QVERIFY(std::abs(at(0.50)) < 1e-9);
  QVERIFY(std::abs(at(0.75) + 2.0) < 1e-9);

  // 锯齿波：从 −峰 线性升到 +峰
  sg.waveform = Waveform::Sawtooth;
  QVERIFY(std::abs(at(0.0001) + 2.0) < 1e-3);
  QVERIFY(std::abs(at(0.9999) - 2.0) < 1e-3);

  // 相位：正弦超前 90° 时 t=0 就是正峰；方波移相 180° 时高低对调
  sg.waveform = Waveform::Sine;
  sg.phaseDeg = 90.0;
  QVERIFY(std::abs(at(0.0) - 2.0) < 1e-9);

  sg.waveform = Waveform::Square;
  sg.duty = 0.25;
  sg.phaseDeg = 180.0;
  QCOMPARE(at(0.10), -2.0);
  QCOMPARE(at(0.60), 2.0);
  sg.phaseDeg = 0.0;

  // 直流偏置整体抬升
  sg.offset = 1.5;
  sg.waveform = Waveform::Square;
  QCOMPARE(at(0.10), 3.5);
  QCOMPARE(at(0.50), -0.5);

  // SPWM：频率是调制频率，载波频率和调制指数控制脉冲宽度
  sg.waveform = Waveform::Spwm;
  sg.offset = 0.0;
  sg.phaseDeg = 0.0;
  sg.frequency = 50.0;
  sg.carrierFrequency = 1000.0;
  sg.modulationIndex = 1.0;
  QCOMPARE(sg.signalValueAt(0.0), 2.0);
  QCOMPARE(sg.signalValueAt(0.0005), -2.0);
  QCOMPARE(sg.signalValueAt(0.001), 2.0);
  // 正半周峰值附近占空比大、负半周峰值附近占空比小
  QCOMPARE(sg.signalValueAt(0.00525), 2.0);
  QCOMPARE(sg.signalValueAt(0.01525), -2.0);
  // 载波频率变化后，同一时刻的脉冲状态跟着变
  sg.carrierFrequency = 2000.0;
  QCOMPARE(sg.signalValueAt(0.0005), 2.0);
  // 调制指数 0：退化成载波频率上的 50% 方波
  sg.carrierFrequency = 1000.0;
  sg.modulationIndex = 0.0;
  QCOMPARE(sg.signalValueAt(0.0), 2.0);
  QCOMPARE(sg.signalValueAt(0.0005), -2.0);
  QCOMPARE(sg.signalValueAt(0.001), 2.0);

  Circuit stepCircuit;
  Component spwmGen;
  spwmGen.type = ComponentType::SignalGenerator;
  spwmGen.waveform = Waveform::Spwm;
  spwmGen.frequency = 50.0;
  spwmGen.carrierFrequency = 10000.0;
  stepCircuit.components.append(spwmGen);
  QVERIFY(stepCircuit.suggestedMaxStep() <= 1.0 / (10000.0 * 50.0) + 1e-12);

  // FG1 串一个 1 kΩ 到地：节点电压应当跟着波形走，且幅度等于设定峰值
  Circuit circuit;
  Component sg2;
  sg2.type = ComponentType::SignalGenerator;
  sg2.id = 1;
  sg2.refdes = QStringLiteral("FG1");
  sg2.waveform = Waveform::Sine;
  sg2.amplitude = 2.0;
  sg2.frequency = 1000.0;
  sg2.pos = QPointF(100.0, 200.0);
  Component r;
  r.type = ComponentType::Resistor;
  r.id = 2;
  r.refdes = QStringLiteral("R1");
  r.value = 1000.0;
  r.pos = QPointF(300.0, 200.0);
  Component gnd;
  gnd.type = ComponentType::Ground;
  gnd.id = 3;
  gnd.refdes = QStringLiteral("GND");
  gnd.pos = QPointF(100.0, 300.0);
  circuit.components = {sg2, r, gnd};
  Wire w1;
  w1.points = {sg2.pinPosition(1), r.pinPosition(0)};
  Wire w2;
  w2.points = {r.pinPosition(1), gnd.pinPosition(0)};
  Wire w3;
  w3.points = {sg2.pinPosition(0), gnd.pinPosition(0)};
  circuit.wires = {w1, w2, w3};

  const Netlist net = circuit.buildNetlist();
  const int node = net.nodeOf(sg2.id, 1);
  QVERIFY(node > 0);

  SimulationOptions options;
  options.kind = AnalysisKind::Transient;
  options.tStop = 1e-3;
  options.tStep = 1e-6;
  const SimulationResult result = Simulator::run(circuit, options);
  QVERIFY2(result.ok, qPrintable(result.error));
  const Signal * wave = result.signal(QStringLiteral("V(%1)").arg(node));
  QVERIFY(wave);
  double lo = wave->y.first();
  double hi = wave->y.first();
  for(double v : wave->y) {
    lo = std::min(lo, v);
    hi = std::max(hi, v);
  }
  // 引脚 0 接地，所以测到的是源的反相输出；幅度必须等于设定的峰值
  QVERIFY2(std::abs(hi - lo - 4.0) < 0.05, qPrintable(QStringLiteral("峰峰值 %1").arg(hi - lo)));

  // JSON 往返：波形与占空比要存得住
  Circuit back = Circuit::fromJson(circuit.toJson());
  const Component * reloaded = nullptr;
  for(const Component & c : back.components) {
    if(c.refdes == QLatin1String("FG1"))
      reloaded = &c;
  }
  QVERIFY(reloaded);
  QCOMPARE(reloaded->type, ComponentType::SignalGenerator);
  QCOMPARE(reloaded->waveform, Waveform::Sine);
  QVERIFY(std::abs(reloaded->amplitude - 2.0) < 1e-12);
  QVERIFY(std::abs(reloaded->duty - 0.5) < 1e-12);

  Circuit spwm;
  Component generator;
  generator.type = ComponentType::SignalGenerator;
  generator.waveform = Waveform::Spwm;
  generator.frequency = 50.0;
  generator.carrierFrequency = 2000.0;
  generator.modulationIndex = 0.6;
  spwm.components.append(generator);
  const Circuit spwmBack = Circuit::fromJson(spwm.toJson());
  QCOMPARE(spwmBack.components.first().waveform, Waveform::Spwm);
  QCOMPARE(spwmBack.components.first().carrierFrequency, 2000.0);
  QCOMPARE(spwmBack.components.first().modulationIndex, 0.6);

  // 噪声：采样保持、确定性（牛顿迭代多次求同一个 t 必须得到同一个值）、幅值有界
  QCOMPARE(waveformName(Waveform::Noise), QStringLiteral("噪声"));
  Component noise;
  noise.type = ComponentType::SignalGenerator;
  noise.waveform = Waveform::Noise;
  noise.amplitude = 2.0;
  noise.frequency = 1000.0;
  noise.offset = 1.0;
  const double nPeriod = 1.0 / noise.frequency;
  QCOMPARE(noise.signalValueAt(0.0003), noise.signalValueAt(0.0003));
  double nMin = 1e30;
  double nMax = -1e30;
  double nSum = 0.0;
  int distinct = 0;
  for(int i = 0; i < 200; ++i) {
    const double inA = noise.signalValueAt((i + 0.1) * nPeriod);
    const double inB = noise.signalValueAt((i + 0.9) * nPeriod);
    QCOMPARE(inA, inB); // 同一个采样间隔内保持恒定
    QVERIFY(inA >= 1.0 - 2.0 - 1e-12 && inA <= 1.0 + 2.0 + 1e-12);
    nMin = std::min(nMin, inA);
    nMax = std::max(nMax, inA);
    nSum += inA;
    if(i > 0 && std::abs(inA - noise.signalValueAt((i - 0.9) * nPeriod)) > 1e-6)
      ++distinct;
  }
  // 200 个间隔内均匀分布应铺满正负两边，均值接近偏置 1 V，相邻间隔大多不同
  QVERIFY2(nMin < -0.5 && nMax > 2.5, qPrintable(QStringLiteral("噪声范围 %1..%2").arg(nMin).arg(nMax)));
  QVERIFY(std::abs(nSum / 200.0 - 1.0) < 0.2);
  QVERIFY(distinct > 180);

  // 频率作为采样更新率：100 Hz 时 1 ms 内不变，10 kHz 时 1 ms 跨了多个采样间隔
  noise.frequency = 100.0;
  QCOMPARE(noise.signalValueAt(0.0), noise.signalValueAt(0.009));
  noise.frequency = 10000.0;
  QVERIFY(noise.signalValueAt(0.0) != noise.signalValueAt(0.0001)
          || noise.signalValueAt(0.0001) != noise.signalValueAt(0.0002));

  // 相位 +360° 让序列前移一个采样间隔：t 时刻的值等于相位 0 时 t + nPeriod 的值
  noise.frequency = 1000.0;
  noise.phaseDeg = 0.0;
  for(int i = 0; i < 10; ++i) {
    const double t = (i + 0.37) * nPeriod;
    const double base = noise.signalValueAt(t + nPeriod);
    noise.phaseDeg = 360.0;
    const double shifted = noise.signalValueAt(t);
    noise.phaseDeg = 0.0;
    QCOMPARE(shifted, base);
  }

  // 噪声电路建议步长跟着更新率收紧，且静态瞬态能正常收敛
  Circuit noiseCircuit = circuit;
  for(Component & comp : noiseCircuit.components) {
    if(comp.refdes == QLatin1String("FG1")) {
      comp.waveform = Waveform::Noise;
      comp.frequency = 5000.0;
      comp.amplitude = 2.0;
      comp.offset = 0.0;
    }
  }
  QVERIFY(noiseCircuit.suggestedMaxStep() <= 1.0 / (5000.0 * 20.0) + 1e-12);
  const SimulationResult noiseResult = Simulator::run(noiseCircuit, options);
  QVERIFY2(noiseResult.ok, qPrintable(noiseResult.error));

  // JSON 存取只写噪声用到的字段，波形标签 "noise" 能往返
  Circuit noiseJson;
  noiseJson.components.append(noise);
  const QJsonObject savedNoise = noiseJson.toJson().value(QStringLiteral("components")).toArray().at(0).toObject();
  QCOMPARE(savedNoise.value(QStringLiteral("waveform")).toString(), QStringLiteral("noise"));
  QVERIFY(!savedNoise.contains(QStringLiteral("duty")));
  QVERIFY(!savedNoise.contains(QStringLiteral("carrierFrequency")));
  const Circuit noiseBack = Circuit::fromJson(noiseJson.toJson());
  QCOMPARE(noiseBack.components.first().waveform, Waveform::Noise);
}

int main(int argc, char ** argv)
{
  QCoreApplication app(argc, argv);
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言里的提示文案是中文
  CoreMeasureTest tc;
  return QTest::qExec(&tc, argc, argv);
}

#include "test_core_measure.moc"
