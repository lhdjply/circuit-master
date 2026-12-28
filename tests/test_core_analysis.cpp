#include "core/Circuit.h"

#include "core/Language.h"
#include "core/Units.h"
#include "core/UpdateChecker.h"
#include "csm_version.h"
#include "sim/Fourier.h"
#include "sim/Simulator.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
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

Circuit opAmpInverting(double inputVolts, double gain = 1e5)
{
  Circuit circuit;

  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = inputVolts;
  addComponent(circuit, v);

  addComponent(circuit, makeComp(ComponentType::Resistor, QPointF(180, 320), 1000.0));
  addComponent(circuit, makeComp(ComponentType::Resistor, QPointF(300, 420), 10000.0));
  addComponent(circuit, makeComp(ComponentType::OpAmp, QPointF(300, 300), gain));
  addComponent(circuit, makeComp(ComponentType::Ground, QPointF(100, 410), 0.0));
  addComponent(circuit, makeComp(ComponentType::Ground, QPointF(220, 240), 0.0));

  circuit.wires.append(Wire{{QPointF(100, 350), QPointF(100, 320), QPointF(150, 320)}});
  circuit.wires.append(Wire{{QPointF(210, 320), QPointF(270, 320)}});
  circuit.wires.append(Wire{{QPointF(270, 320), QPointF(270, 420)}});
  circuit.wires.append(Wire{{QPointF(330, 420), QPointF(330, 300)}});
  circuit.wires.append(Wire{{QPointF(270, 280), QPointF(270, 240), QPointF(220, 240)}});
  return circuit;
}

bool near(double a, double b, double tol)
{
  return std::abs(a - b) <= tol;
}

} // namespace

class CoreAnalysisTest : public QObject
{
    Q_OBJECT

  private slots:
    void suggestedStep();
    void sineAmplitudeIsRms();
    void liveTransient();
    void voltageDividerDc();
    void rcCharging();
    void opAmpInvertingDcAc();
    void opAmpClipping();
    void opAmpDynamics();
    void componentJsonOnlyHasItsOwnFields();
    void opAmpResistances();
    void opAmpOffset();
    void rcLowPassAc();
    void probes();
    void allPinsLandOnGrid();
    void groundReference();
    void logicGates();
    void fourier();
    void switchTypes();
    void switchResistance();
    void relayCoilDrivesContacts();
};

void CoreAnalysisTest::suggestedStep()
{
  // 步长不该被「边沿有多陡」绑架。
  // 以前按 1/(edge·4) 算：1 µs 的沿要求 200 ns 步长，而电路时间常数
  // 常在毫秒量级，根本响应不了这么陡的沿 —— 5 s 的仿真要 2500 万步，
  // 实时示波器 1 秒只能推进 0.1 s 仿真时间，卡得没法看。
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Resistor, 1000.0, 0.0);
  Component & v = c.components[0];
  v.function = SourceFunction::Pulse;
  v.pulsePeriod = 1.0;   // 1 Hz
  v.pulseWidth = 0.5;    // 半周期
  v.pulseRise = 1e-6;    // 1 µs 边沿
  v.pulseFall = 1e-6;

  // 由周期决定：1/(1 Hz × 20) = 50 ms
  const double wide = c.suggestedMaxStep();
  QVERIFY2(near(wide, 0.05, 1e-9), qPrintable(QString::number(wide)));
  QVERIFY2(wide > 1e-3,
           qPrintable(QStringLiteral("不该被 1 µs 的沿压到微秒级：%1 s").arg(wide)));

  // 但窄脉冲仍然要细步长：脉宽 1 µs → 1/4 脉宽 = 250 ns
  v.pulsePeriod = 1e-3;
  v.pulseWidth = 1e-6;
  const double narrow = c.suggestedMaxStep();
  QVERIFY2(near(narrow, 2.5e-7, 1e-12), qPrintable(QString::number(narrow)));

  // 边沿本身完全不影响结果：只改上升/下降沿，建议步长不变
  v.pulseRise = 1e-9;
  v.pulseFall = 1e-9;
  QCOMPARE(c.suggestedMaxStep(), narrow);

  // 正弦混叠：每个周期 20 点 → 1 ms
  v.function = SourceFunction::Sine;
  v.amplitude = 220.0 / std::sqrt(2.0); // 峰值 220.0 V
  v.frequency = 50.0; // 周期 20 ms
  QVERIFY2(near(c.suggestedMaxStep(), 1e-3, 1e-9),
           qPrintable(QString::number(c.suggestedMaxStep())));

  auto peakWith = [&c](double step) {
    LiveTransient live;
    QString error;
    if(!live.start(c, step, &error))
      return -1.0;
    const QStringList names = live.signalNames();
    const int index = names.indexOf(QStringLiteral("V(2)"));
    if(index < 0)
      return -1.0;
    double peak = 0.0;
    const int steps = int(0.25 / step);
    for(int i = 0; i < steps; ++i) {
      if(!live.advance(1, &error))
        return -1.0;
      peak = std::max(peak, std::abs(live.values().at(index)));
    }
    return peak;
  };

  // 建议步长下应看到完整正弦峰值（约 110 V）
  const double good = peakWith(c.suggestedMaxStep());
  QVERIFY2(near(good, 110.0, 5.0), qPrintable(QString::number(good)));

  // 步长等于信号周期时完全混叠，输出退化为 0
  const double aliased = peakWith(0.02);
  QVERIFY2(aliased < 1.0, qPrintable(QString::number(aliased)));

  // 运放：一步最多走输出量程的 1/20。不设这个上限时，±5 V 限幅 + 50 V/µs
  // 的运放配 1 MHz 正弦，建议步长是 50 ns（只按周期算的 1/20），
  // 实测 40 ns 起牛顿就不收敛 —— 动态示波器切到 2 µs/格时波形整个消失。
  Circuit slewCircuit;
  Component slewSource = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  slewSource.function = SourceFunction::Sine;
  slewSource.amplitude = 5.0;
  slewSource.frequency = 1e6;
  addComponent(slewCircuit, slewSource);
  Component slewOp = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
  slewOp.vSatHigh = 5.0;
  slewOp.vSatLow = -5.0;
  slewOp.gbw = 1e9;
  slewOp.slewRate = 50e6;      // 50 V/µs
  addComponent(slewCircuit, slewOp);
  addComponent(slewCircuit, makeComp(ComponentType::Ground, QPointF(120, 410), 0.0));
  slewCircuit.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(270, 280)}});
  slewCircuit.wires.append(Wire{{
    QPointF(100, 410), QPointF(100, 440), QPointF(120, 440),
    QPointF(120, 410)
  }});
  slewCircuit.wires.append(Wire{{
    QPointF(270, 320), QPointF(240, 320), QPointF(240, 300),
    QPointF(330, 300)
  }});

  // 0.05 × 量程(10 V) / 50 V/µs = 10 ns
  const double step = slewCircuit.suggestedMaxStep();
  QVERIFY2(step > 0.0 && step <= 1.2e-8,
           qPrintable(QStringLiteral("建议步长 %1 s，应当 ≤ 10 ns").arg(step)));

  // 按建议步长跑，必须收敛
  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 3e-6;
  tr.tStep = step;
  const SimulationResult r = Simulator::run(slewCircuit, tr);
  QVERIFY2(r.ok, qPrintable(r.error));
}

void CoreAnalysisTest::sineAmplitudeIsRms()
{
  // 正弦源的幅值填的是有效值：220 V 有效值 → 峰值 311 V
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Resistor, 1000.0, 0.0);
  Component & v = c.components[0];
  v.function = SourceFunction::Sine;
  v.amplitude = 220.0;
  v.frequency = 50.0;
  QVERIFY2(near(v.peakAmplitude(), 311.13, 0.05),
           qPrintable(QString::number(v.peakAmplitude())));

  const double at90 = v.sourceValueAt(0.005); // 5 ms = 90°
  QVERIFY2(near(at90, 311.13, 0.1), qPrintable(QString::number(at90)));

  // 存盘后再读回来还是有效值
  QString error;
  const QJsonObject json = c.toJson();
  QCOMPARE(json.value(QStringLiteral("version")).toInt(), 2);
  const Circuit back = Circuit::fromJson(json, &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QVERIFY(near(back.components.at(0).amplitude, 220.0, 1e-9));

  // 版本 1 的老文件存的是峰值 311，读入时换算成 219.9 V 有效值
  QJsonObject legacy = json;
  legacy.insert(QStringLiteral("version"), 1);
  QJsonArray comps = legacy.value(QStringLiteral("components")).toArray();
  QJsonObject first = comps.at(0).toObject();
  first.insert(QStringLiteral("amplitude"), 311.0);
  comps.replace(0, first);
  legacy.insert(QStringLiteral("components"), comps);
  const Circuit old = Circuit::fromJson(legacy, &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QVERIFY2(near(old.components.at(0).amplitude, 219.91, 0.05),
           qPrintable(QString::number(old.components.at(0).amplitude)));
}

void CoreAnalysisTest::liveTransient()
{
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Capacitor, 1e-6, 0.0);
  Component & v = c.components[0];
  v.function = SourceFunction::Pulse;
  v.pulseV1 = 0.0;
  v.pulseV2 = 5.0;
  v.pulseRise = 1e-9;
  v.pulseFall = 1e-9;
  v.pulseWidth = 0.004;
  v.pulsePeriod = 0.01;

  LiveTransient live;
  QString error;
  QVERIFY2(live.start(c, 1e-5, &error), qPrintable(error));
  QVERIFY2(live.advance(500, &error), qPrintable(error));
  QCOMPARE(live.time(), 5e-3);
  const QVector<double> values = live.values();
  QVERIFY(values.size() >= 2);
  const double liveCap = values.at(1); // V(2)

  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 5e-3;
  opt.tStep = 1e-5;
  const SimulationResult r = Simulator::run(c, opt);
  QVERIFY2(r.ok, qPrintable(r.error));
  const Signal * s = r.signal(QStringLiteral("V(2)"));
  QVERIFY(s);
  QVERIFY2(near(liveCap, s->y.last(), 1e-9),
           qPrintable(QString::number(liveCap - s->y.last())));

  // 充电到一半时改电阻：电容电压不能突变（改了数值不该等于重新求工作点）
  v.pulseWidth = 0.05;
  v.pulsePeriod = 0.1;

  LiveTransient live2;
  QString error2;
  QVERIFY2(live2.start(c, 1e-5, &error2), qPrintable(error2));
  QVERIFY2(live2.advance(101, &error2), qPrintable(error2));   // t ≈ 1.01 ms ≈ τ
  const int index = live2.signalNames().indexOf(QStringLiteral("V(2)"));
  QVERIFY(index >= 0);

  const double before = live2.values().at(index);
  // 前提：确实在充电途中（τ = 1 ms，t ≈ τ 时应为 5·(1−e⁻¹) ≈ 3.17 V）
  QVERIFY2(near(before, 3.17, 0.1), qPrintable(QString::number(before)));

  c.components[1].value = 2000.0;   // 1 kΩ → 2 kΩ，拓扑没变
  QVERIFY2(live2.updateCircuit(c, &error2), qPrintable(error2));
  const double after = live2.values().at(index);
  QVERIFY2(near(after, before, 0.01),
           qPrintable(QStringLiteral("改参数后电容电压跳了 %1 V").arg(after - before)));

  // 继续走也应当接着充，而不是从 5 V 的稳态开始
  QVERIFY2(live2.advance(10, &error2), qPrintable(error2));
  const double later = live2.values().at(index);
  QVERIFY2(near(later, before, 0.1), qPrintable(QString::number(later)));
  QVERIFY2(later < 4.5, qPrintable(QString::number(later)));
}

void CoreAnalysisTest::voltageDividerDc()
{
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Resistor, 2000.0, 10.0);

  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult rop = Simulator::run(c, op);
  QVERIFY2(rop.ok, qPrintable(rop.error));
  QVERIFY(!rop.report.isEmpty());

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-3;
  tr.tStep = 1e-4;
  const SimulationResult rt = Simulator::run(c, tr);
  QVERIFY2(rt.ok, qPrintable(rt.error));
  const Signal * s = rt.signal(QStringLiteral("V(2)"));
  QVERIFY(s);
  QVERIFY(!s->y.isEmpty());
  QVERIFY2(near(s->y.first(), 6.6667, 1e-3), qPrintable(QString::number(s->y.first())));
  QVERIFY2(near(s->y.first(), 10.0 * 2000.0 / 3000.0, 1e-3), "分压公式");
}

void CoreAnalysisTest::rcCharging()
{
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Capacitor, 1e-6, 0.0);

  Component & v = c.components[0];
  v.function = SourceFunction::Pulse;
  v.pulseV1 = 0.0;
  v.pulseV2 = 5.0;
  v.pulseRise = 1e-9;
  v.pulseFall = 1e-9;
  v.pulseWidth = 0.009;
  v.pulsePeriod = 0.02;

  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 0.005;
  opt.tStep = 1e-5;
  const SimulationResult r = Simulator::run(c, opt);
  QVERIFY2(r.ok, qPrintable(r.error));

  const Signal * s = r.signal(QStringLiteral("V(2)"));
  QVERIFY(s);
  QCOMPARE(s->y.size(), 501);
  const int idx = 100; // t = 1 ms, 理论值 3.1606 V
  QVERIFY2(near(s->y.at(idx), 3.16, 0.15), qPrintable(QString::number(s->y.at(idx))));
  QVERIFY2(s->y.last() > 4.8, qPrintable(QString::number(s->y.last())));
}

void CoreAnalysisTest::opAmpInvertingDcAc()
{
  Circuit c = opAmpInverting(1.0);
  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeCount, 3);

  const Component * op = nullptr;
  for(const Component & comp : c.components) {
    if(comp.refdes == QLatin1String("U1"))
      op = &comp;
  }
  QVERIFY(op);
  QCOMPARE(net.compPins.value(op->id).size(), 3);

  const int outNode = net.nodeOf(op->id, 2);
  const int inNode = net.nodeOf(op->id, 1);

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-4;
  tr.tStep = 1e-5;
  const SimulationResult r = Simulator::run(c, tr);
  QVERIFY2(r.ok, qPrintable(r.error));

  const Signal * out = r.signal(QStringLiteral("V(%1)").arg(outNode));
  const Signal * in = r.signal(QStringLiteral("V(%1)").arg(inNode));
  QVERIFY(out);
  QVERIFY(in);
  // 增益 10 倍反相，虚地约 0 V
  QVERIFY2(near(out->y.first(), -10.0, 0.05),
           qPrintable(QString::number(out->y.first())));
  QVERIFY2(std::abs(in->y.first()) < 2e-3,
           qPrintable(QString::number(in->y.first())));

  QString error;
  const Circuit loaded = Circuit::fromJson(c.toJson(), &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QVERIFY(loaded.find(op->id));
  QCOMPARE(loaded.find(op->id)->type, ComponentType::OpAmp);

  // AC 频响：反相 10 倍 → 20 dB
  SimulationOptions opt;
  opt.kind = AnalysisKind::AC;
  opt.fStart = 1000.0;
  opt.fStop = 1000.0001;
  opt.acPoints = 2;
  const SimulationResult ac = Simulator::run(c, opt);
  QVERIFY2(ac.ok, qPrintable(ac.error));

  const Signal * acOut = ac.signal(QStringLiteral("V(%1)").arg(outNode));
  QVERIFY(acOut);
  QVERIFY(!acOut->y.isEmpty());
  QVERIFY2(near(acOut->y.first(), 20.0, 0.1),
           qPrintable(QString::number(acOut->y.first())));
}

namespace
{

/// 反相放大器，可指定运放的全部参数；返回 (电路, 输出节点号)
QPair<Circuit, int> opAmpStage(double inputVolts, double a0, double vSat, double gbw,
                               double slew, double vos, double ibias)
{
  Circuit circuit;
  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = inputVolts;
  addComponent(circuit, v);

  addComponent(circuit, makeComp(ComponentType::Resistor, QPointF(180, 320), 1000.0));
  addComponent(circuit, makeComp(ComponentType::Resistor, QPointF(300, 420), 10000.0));

  Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), a0);
  op.vSatHigh = vSat;
  op.vSatLow = -vSat;
  op.gbw = gbw;
  op.slewRate = slew;
  op.vos = vos;
  op.ibias = ibias;
  addComponent(circuit, op);

  addComponent(circuit, makeComp(ComponentType::Ground, QPointF(100, 410), 0.0));
  addComponent(circuit, makeComp(ComponentType::Ground, QPointF(220, 240), 0.0));

  circuit.wires.append(Wire{{QPointF(100, 350), QPointF(100, 320), QPointF(150, 320)}});
  circuit.wires.append(Wire{{QPointF(210, 320), QPointF(270, 320)}});
  circuit.wires.append(Wire{{QPointF(270, 320), QPointF(270, 420)}});
  circuit.wires.append(Wire{{QPointF(330, 420), QPointF(330, 300)}});
  circuit.wires.append(Wire{{QPointF(270, 280), QPointF(270, 240), QPointF(220, 240)}});

  const Netlist net = circuit.buildNetlist();
  return qMakePair(circuit, net.nodeOf(4, 2));   // 第 4 个元件是运放，引脚 2 = 输出
}

double opAmpOutput(const QPair<Circuit, int> & stage)
{
  // 工作点分析不产生时间序列（waves 为空），所以跑一小段瞬态取末值；
  // 电路是纯电阻反馈，几个时间常数之后就稳定了
  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 20e-6;
  tr.tStep = 0.2e-6;
  const SimulationResult r = Simulator::run(stage.first, tr);
  const Signal * v = r.signal(QStringLiteral("V(%1)").arg(stage.second));
  return v && !v->y.isEmpty() ? v->y.last() : -999.0;
}

} // namespace

void CoreAnalysisTest::opAmpClipping()
{
  // 反相 −10 倍、输入 2 V：理想运放会给 −20 V，±15 V 供电应当压在 −15 V 附近
  const double limited = opAmpOutput(opAmpStage(2.0, 1e5, 15.0, 0.0, 0.0, 0.0, 0.0));
  QVERIFY2(limited < -14.0 && limited > -15.5,
           qPrintable(QStringLiteral("限幅后 %1 V").arg(limited)));

  // 把上限放到 ±1000 V 就回到理想值 −20 V
  const double ideal = opAmpOutput(opAmpStage(2.0, 1e5, 1000.0, 0.0, 0.0, 0.0, 0.0));
  QVERIFY2(ideal < -19.5 && ideal > -20.5,
           qPrintable(QStringLiteral("不限幅 %1 V").arg(ideal)));

  // 跟随器 + 输出限幅：输入峰值 7.07 V、运放限幅 ±7 V，输出应当是「削顶」的正弦。
  // 这条用例守的是一个真实的坑：撞轨时压摆率那条路径曾把未饱和的内部值
  // （A0·vd，几十万伏）直接当成输出电压，波形跑到几千伏。
  Circuit c;
  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  v.function = SourceFunction::Sine;
  v.amplitude = 5.0;          // 有效值 5 A → 峰值 7.07 V
  v.frequency = 1000.0;
  addComponent(c, v);

  Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
  op.vSatHigh = 7.0;
  op.vSatLow = -7.0;
  addComponent(c, op);
  addComponent(c, makeComp(ComponentType::Ground, QPointF(120, 410), 0.0));

  // +IN ← 输入；−IN ← OUT（跟随器）
  c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(270, 280)}});
  c.wires.append(Wire{{
    QPointF(100, 410), QPointF(100, 440), QPointF(120, 440),
    QPointF(120, 410)
  }});
  c.wires.append(Wire{{
    QPointF(270, 320), QPointF(240, 320), QPointF(240, 300),
    QPointF(330, 300)
  }});

  const Netlist net = c.buildNetlist();
  QVERIFY(net.valid);

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 3e-3;
  tr.tStep = 1e-5;
  const SimulationResult r = Simulator::run(c, tr);
  QVERIFY2(r.ok, qPrintable(r.error));

  const Signal * out = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 2)));
  QVERIFY(out);
  double lo = 1e30;
  double hi = -1e30;
  for(double y : out->y) {
    lo = std::min(lo, y);
    hi = std::max(hi, y);
  }
  // 削顶：既不越界太多，也要真的顶到轨（±7）
  QVERIFY2(hi < 7.3 && lo > -7.3,
           qPrintable(QStringLiteral("输出越界：%1 … %2").arg(lo).arg(hi)));
  QVERIFY2(hi > 6.9 && lo < -6.9,
           qPrintable(QStringLiteral("没有顶到轨：%1 … %2").arg(lo).arg(hi)));

  // 限幅压到 ±5 V（输入峰值 7.07 V）时不能卡在轨上不动：饱和时内部值
  // A0·vd 会涨到几十万伏，而极点时间常数 16 ms，退出饱和要十几毫秒 ——
  // 内部值必须钳在轨附近，输出才回得来
  Circuit tight;
  Component v2 = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  v2.function = SourceFunction::Sine;
  v2.amplitude = 5.0;
  v2.frequency = 1000.0;
  addComponent(tight, v2);
  Component op2 = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
  op2.vSatHigh = 5.0;
  op2.vSatLow = -5.0;
  addComponent(tight, op2);
  addComponent(tight, makeComp(ComponentType::Ground, QPointF(120, 410), 0.0));
  tight.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(270, 280)}});
  tight.wires.append(Wire{{
    QPointF(100, 410), QPointF(100, 440), QPointF(120, 440),
    QPointF(120, 410)
  }});
  tight.wires.append(Wire{{
    QPointF(270, 320), QPointF(240, 320), QPointF(240, 300),
    QPointF(330, 300)
  }});

  const Netlist tightNet = tight.buildNetlist();
  QVERIFY(tightNet.valid);
  const SimulationResult tightRun = Simulator::run(tight, tr);
  QVERIFY2(tightRun.ok, qPrintable(tightRun.error));
  const Signal * out2 = tightRun.signal(QStringLiteral("V(%1)").arg(tightNet.nodeOf(2, 2)));
  QVERIFY(out2);
  double lo2 = 1e30;
  double hi2 = -1e30;
  for(double y : out2->y) {
    lo2 = std::min(lo2, y);
    hi2 = std::max(hi2, y);
  }
  QVERIFY2(hi2 < 5.3 && lo2 > -5.3,
           qPrintable(QStringLiteral("±5 V 越界：%1 … %2").arg(lo2).arg(hi2)));
  // 关键：必须能回到负轨（卡在 +5 就是没退出饱和）
  QVERIFY2(lo2 < -4.0, qPrintable(QStringLiteral("卡在正轨没下来：%1").arg(lo2)));
}

void CoreAnalysisTest::opAmpDynamics()
{
  // 闭环 −10 倍、GBW 1 MHz → 闭环 −3 dB 点在 100 kHz 上下
  const auto gainAt = [](double gbw, double freq) {
    const QPair<Circuit, int> stage = opAmpStage(0.0, 1e5, 1000.0, gbw, 0.0, 0.0, 0.0);
    SimulationOptions ac;
    ac.kind = AnalysisKind::AC;
    ac.fStart = freq;
    ac.fStop = freq;
    ac.acPoints = 1;
    const SimulationResult r = Simulator::run(stage.first, ac);
    const Signal * v = r.signal(QStringLiteral("V(%1)").arg(stage.second));
    return v && !v->y.isEmpty() ? v->y.first() : -999.0;
  };

  const double low = gainAt(1e6, 100.0);
  const double mid = gainAt(1e6, 100e3);
  const double high = gainAt(1e6, 1e6);
  QVERIFY2(low > 19.5 && low < 20.5, qPrintable(QString::number(low)));   // 20 dB
  QVERIFY2(mid < low - 1.5, qPrintable(QStringLiteral("100 kHz 应当开始滚降：%1 dB").arg(mid)));
  QVERIFY2(high < low - 10.0, qPrintable(QStringLiteral("1 MHz 应当降很多：%1 dB").arg(high)));

  // GBW = 0 表示不限带宽：三个频率上增益一样
  const double flatLow = gainAt(0.0, 100.0);
  const double flatHigh = gainAt(0.0, 1e6);
  QVERIFY2(std::abs(flatLow - flatHigh) < 0.1,
           qPrintable(QStringLiteral("不限带宽时应当平坦：%1 vs %2").arg(flatLow).arg(flatHigh)));

  // 跟随器，输入 0→10 V 阶跃，压摆率 1 V/µs → 走完 8 V（10%→90%）约 8 µs
  const auto riseTime = [](double slew) {
    Circuit c;
    Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
    v.function = SourceFunction::Pulse;
    v.pulseV1 = 0.0;
    v.pulseV2 = 10.0;
    v.pulseRise = 1e-9;
    v.pulseWidth = 1.0;
    v.pulsePeriod = 2.0;
    addComponent(c, v);

    Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
    op.vSatHigh = 15.0;
    op.vSatLow = -15.0;
    op.gbw = 0.0;          // 只留压摆率，避免带宽把边沿也拖慢
    op.slewRate = slew;
    addComponent(c, op);
    addComponent(c, makeComp(ComponentType::Ground, QPointF(120, 410), 0.0));

    c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(270, 280)}});
    c.wires.append(Wire{{
      QPointF(100, 410), QPointF(100, 440), QPointF(120, 440),
      QPointF(120, 410)
    }});
    c.wires.append(Wire{{
      QPointF(270, 320), QPointF(240, 320), QPointF(240, 300),
      QPointF(330, 300)
    }});

    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 30e-6;
    tr.tStep = 0.1e-6;
    const Netlist net = c.buildNetlist();
    const SimulationResult r = Simulator::run(c, tr);
    const Signal * out = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 2)));
    if(!out)
      return -1.0;
    double t10 = -1.0;
    double t90 = -1.0;
    for(int i = 0; i < out->y.size(); ++i) {
      if(t10 < 0.0 && out->y.at(i) >= 1.0)
        t10 = out->x.at(i);
      if(t90 < 0.0 && out->y.at(i) >= 9.0)
        t90 = out->x.at(i);
    }
    return (t10 >= 0.0 && t90 > t10) ? (t90 - t10) : -1.0;
  };

  const double slow = riseTime(1e6);    // 1 V/µs
  const double fast = riseTime(10e6);   // 10 V/µs
  QVERIFY2(slow > 6e-6 && slow < 12e-6, qPrintable(QStringLiteral("1 V/µs → %1 s").arg(slow)));
  QVERIFY2(fast > 0.4e-6 && fast < 1.6e-6, qPrintable(QStringLiteral("10 V/µs → %1 s").arg(fast)));
  QVERIFY2(slow > fast * 3.0, "压摆率调大十倍，边沿应当明显变陡");
}


void CoreAnalysisTest::relayCoilDrivesContacts()
{
  const RelayKind kinds[6] = {
    RelayKind::OneNo, RelayKind::OneNc, RelayKind::TwoNo,
    RelayKind::TwoNc, RelayKind::OneSpdt, RelayKind::TwoSpdt
  };
  const int expectedPins[6] = {4, 4, 6, 6, 5, 8};
  for(int k = 0; k < 6; ++k)
    QCOMPARE(relayPinOffsets(kinds[k]).size(), expectedPins[k]);

  const auto addPart = [](Circuit & c, Component comp, const QString & ref) -> int {
    int maxId = 0;
    for(const Component & other : c.components)
      maxId = std::max(maxId, other.id);
    comp.id = maxId + 1;
    comp.refdes = ref;
    c.components.append(comp);
    return comp.id;
  };
  const auto wire = [](Circuit & c, const QPointF & a, const QPointF & b) {
    Wire w;
    w.points = {a, b};
    c.wires.append(w);
  };
  const auto groundPin = [&](Circuit & c, const QPointF & at) -> QPointF {
    Component g = makeComp(ComponentType::Ground, at, 0.0);
    const int gid = addPart(c, g, QStringLiteral("GND"));
    return c.find(gid)->pinPosition(0);
  };

  // 引脚坐标全部落在 10 px 网格上；JSON 存取往返保持参数与触点形式
  for(int k = 0; k < 6; ++k) {
    Circuit c;
    Component r;
    r.type = ComponentType::Relay;
    r.relayKind = kinds[k];
    r.pos = QPointF(500.0, 300.0);
    r.coilVoltage = 24.0;
    r.coilResistance = 600.0;
    r.coilInductance = 0.8;
    r.switchOnResistance = 0.05;
    const int rid = addPart(c, r, QStringLiteral("K1"));
    const QVector<QPointF> pins = c.find(rid)->pinPositions();
    QCOMPARE(pins.size(), expectedPins[k]);
    for(const QPointF & pin : pins) {
      QVERIFY(std::abs(std::fmod(pin.x(), 10.0)) < 1e-6);
      QVERIFY(std::abs(std::fmod(pin.y(), 10.0)) < 1e-6);
    }

    QString err;
    const Circuit back = Circuit::fromJson(c.toJson(), &err);
    QVERIFY2(err.isEmpty(), qPrintable(err));
    const Component & rb = back.components.first();
    QCOMPARE(rb.type, ComponentType::Relay);
    QCOMPARE(rb.relayKind, kinds[k]);
    QCOMPARE(rb.coilVoltage, 24.0);
    QCOMPARE(rb.coilResistance, 600.0);
    QCOMPARE(rb.coilInductance, 0.8);
    QCOMPARE(rb.switchOnResistance, 0.05);
    QCOMPARE(rb.pinPositions().size(), expectedPins[k]);
  }

  // 搭电路：左侧触点引脚向左水平引线、右侧触点引脚向右水平引线，线圈在下方左右引脚分别向左/向右
  // （线圈引脚 y 在所有触点引脚之下，左右两侧的触点引线 y 各自互不相同 → 所有测试线纯水平、零交叉）。
  Circuit liveSampleCircuit;
  for(int k = 0; k < 6; ++k) {
    Circuit c;
    Component r;
    r.type = ComponentType::Relay;
    r.relayKind = kinds[k];
    r.pos = QPointF(500.0, 300.0);
    const int rid = addPart(c, r, QStringLiteral("K1"));
    const QVector<QPointF> rpins = c.find(rid)->pinPositions();

    // 线圈左端（引脚 0）向左接脉冲源 +，脉冲源 − 接地
    Component vc;
    vc.type = ComponentType::VoltageSource;
    vc.function = SourceFunction::Pulse;
    vc.pulseV1 = 0.0;
    vc.pulseV2 = 12.0;
    vc.pulseWidth = 0.02;
    vc.pulsePeriod = 0.04;
    vc.pulseRise = 1e-5;
    vc.pulseFall = 1e-5;
    vc.rotation = 180; // 使 pin0 在右侧朝继电器
    vc.pos = QPointF(rpins.at(0).x() - 170.0, rpins.at(0).y());
    const int vid = addPart(c, vc, QStringLiteral("VC"));
    const QPointF vp0 = c.find(vid)->pinPosition(0);
    const QPointF vp1 = c.find(vid)->pinPosition(1);
    wire(c, rpins.at(0), vp0);
    wire(c, vp1, groundPin(c, QPointF(vp1.x() - 60.0, vp1.y())));
    // 线圈右端（引脚 1）向右直接接地（与其它右侧引线不同 y 行）
    wire(c, rpins.at(1), groundPin(c, QPointF(rpins.at(1).x() + 100.0, rpins.at(1).y())));

    // 左侧测试源工厂：在 (470, y) 的引脚左边串 R（可选）接到 5 V 电源正端，电源负端接地
    const auto pullTo5VLeft = [&](const QPointF & p, double rOhm) {
      Component res = makeComp(ComponentType::Resistor, QPointF(p.x() - 220.0, p.y()), rOhm);
      res.rotation = 0;
      const int rrid = addPart(c, res, QStringLiteral("R"));
      wire(c, p, c.find(rrid)->pinPosition(1));
      Component v5;
      v5.type = ComponentType::VoltageSource;
      v5.function = SourceFunction::Constant;
      v5.dcValue = 5.0;
      v5.rotation = 180; // pin0（+）在右侧朝电阻
      v5.pos = QPointF(p.x() - 360.0, p.y());
      const int v5id = addPart(c, v5, QStringLiteral("VL"));
      wire(c, c.find(rrid)->pinPosition(0), c.find(v5id)->pinPosition(0));
      wire(c, c.find(v5id)->pinPosition(1), groundPin(c, QPointF(c.find(v5id)->pinPosition(1).x() - 60.0, p.y())));
    };
    const auto groundRight = [&](const QPointF & p) {
      wire(c, p, groundPin(c, QPointF(p.x() + 100.0, p.y())));
    };

    struct ProbeCheck {
      int pinForVoltage;
      double expectRest;
      double expectOn;
    };
    QVector<ProbeCheck> checks;

    for(const RelayContactGroup & grp : relayContactGroups(r.relayKind)) {
      if(grp.isSpdt) {
        // NO 向右接 5 V、NC 向右接地；COM 在左侧经 10 kΩ 下拉接地后测电压
        const QPointF pNo = rpins.at(grp.no);
        Component v5;
        v5.type = ComponentType::VoltageSource;
        v5.function = SourceFunction::Constant;
        v5.dcValue = 5.0;
        v5.rotation = 0; // pin0（+）在左端朝继电器
        v5.pos = QPointF(pNo.x() + 320.0, pNo.y());
        const int v5id = addPart(c, v5, QStringLiteral("V5"));
        wire(c, pNo, c.find(v5id)->pinPosition(0));
        wire(c, c.find(v5id)->pinPosition(1),
             groundPin(c, QPointF(c.find(v5id)->pinPosition(1).x() + 60.0, pNo.y())));
        groundRight(rpins.at(grp.nc));
        pullTo5VLeft(rpins.at(grp.com), 10000.0);
        checks.append({grp.com, 0.0, 5.0});
      }
      else {
        // 左端子 pinA 向左串 1 kΩ 上拉到 5 V，右端子 pinB 向右接地
        pullTo5VLeft(rpins.at(grp.pinA), 1000.0);
        groundRight(rpins.at(grp.pinB));
        checks.append({grp.pinA, grp.noContact ? 5.0 : 0.0, grp.noContact ? 0.0 : 5.0});
      }
    }

    if(k == 0)
      liveSampleCircuit = c;
    const Netlist net = c.buildNetlist();
    QVERIFY2(net.valid, qPrintable(net.error));
    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 0.04;
    opt.tStep = 5e-6;
    const SimulationResult res = Simulator::run(c, opt);
    QVERIFY2(res.ok, qPrintable(res.error));

    const auto vAt = [&](int pin, double t) -> double {
      const int node = net.nodeOf(rid, pin);
      const Signal * s = res.signal(QStringLiteral("V(%1)").arg(node));
      if(!s || s->y.isEmpty())
        return -999.0;
      int idx = 0;
      while(idx + 1 < s->x.size() && s->x.at(idx) < t)
        ++idx;
      return s->y.at(idx);
    };
    const Signal * iCoil = res.signal(QStringLiteral("I(K1)"));
    QVERIFY(iCoil && !iCoil->y.isEmpty());

    for(const ProbeCheck & chk : checks) {
      const double vRest0 = vAt(chk.pinForVoltage, 0.0);
      const double vOn = vAt(chk.pinForVoltage, 0.01);
      const double vRest1 = vAt(chk.pinForVoltage, 0.03);
      QVERIFY2(std::abs(vRest0 - chk.expectRest) < 0.2,
               qPrintable(QStringLiteral("kind %1 初始电压 %2（期望 %3）")
                          .arg(int(r.relayKind)).arg(vRest0).arg(chk.expectRest)));
      QVERIFY2(std::abs(vRest1 - chk.expectRest) < 0.2,
               qPrintable(QStringLiteral("kind %1 释放后电压 %2（期望 %3）")
                          .arg(int(r.relayKind)).arg(vRest1).arg(chk.expectRest)));
      QVERIFY2(std::abs(vOn - chk.expectOn) < 0.2,
               qPrintable(QStringLiteral("kind %1 吸合时电压 %2（期望 %3）")
                          .arg(int(r.relayKind)).arg(vOn).arg(chk.expectOn)));
    }

    auto iAt = [&](double t) {
      int idx = 0;
      while(idx + 1 < iCoil->x.size() && iCoil->x.at(idx) < t)
        ++idx;
      return iCoil->y.at(idx);
    };
    QVERIFY2(std::abs(iAt(0.01)) > 0.02 && std::abs(iAt(0.01)) < 0.045,
             qPrintable(QStringLiteral("吸合线圈电流 %1 A").arg(iAt(0.01))));
    QVERIFY2(std::abs(iAt(0.03)) < 1e-3,
             qPrintable(QStringLiteral("释放线圈电流 %1 A").arg(iAt(0.03))));
  }

  // 动态示波器增量求解器同样支持继电器线圈支路与触点回差
  LiveTransient live;
  QString liveErr;
  QVERIFY2(live.start(liveSampleCircuit, liveSampleCircuit.suggestedMaxStep(), &liveErr),
           qPrintable(liveErr));
  while(live.time() < 0.015)
    QVERIFY2(live.advance(50, &liveErr), qPrintable(liveErr));
  QVERIFY(live.signalNames().contains(QStringLiteral("I(K1)")));

  // 线圈电压不足（3 V → 7.5 mA < 60% 额定电流 18 mA）：继电器不吸合，常开保持断开
  Circuit weak;
  Component r2;
  r2.type = ComponentType::Relay;
  r2.relayKind = RelayKind::OneNo;
  r2.pos = QPointF(500.0, 300.0);
  const int rid2 = addPart(weak, r2, QStringLiteral("K1"));
  const QPointF wp0 = weak.find(rid2)->pinPosition(0);
  const QPointF wp1 = weak.find(rid2)->pinPosition(1);
  Component vLow;
  vLow.type = ComponentType::VoltageSource;
  vLow.function = SourceFunction::Constant;
  vLow.dcValue = 3.0;
  vLow.rotation = 180;
  vLow.pos = QPointF(wp0.x() - 170.0, wp0.y());
  const int vlid = addPart(weak, vLow, QStringLiteral("VL"));
  wire(weak, wp0, weak.find(vlid)->pinPosition(0));
  const QPointF wv1 = weak.find(vlid)->pinPosition(1);
  wire(weak, wv1, groundPin(weak, QPointF(wv1.x() - 60.0, wv1.y())));
  wire(weak, wp1, groundPin(weak, QPointF(wp1.x() + 100.0, wp1.y())));

  const QPointF pa = weak.find(rid2)->pinPosition(2);
  const QPointF pb = weak.find(rid2)->pinPosition(3);
  Component rw = makeComp(ComponentType::Resistor, QPointF(pa.x() - 220.0, pa.y()), 1000.0);
  rw.rotation = 0;
  const int rwid = addPart(weak, rw, QStringLiteral("RW"));
  wire(weak, pa, weak.find(rwid)->pinPosition(1));
  Component v5w;
  v5w.type = ComponentType::VoltageSource;
  v5w.function = SourceFunction::Constant;
  v5w.dcValue = 5.0;
  v5w.rotation = 180;
  v5w.pos = QPointF(pa.x() - 360.0, pa.y());
  const int v5wid = addPart(weak, v5w, QStringLiteral("VW"));
  wire(weak, weak.find(rwid)->pinPosition(0), weak.find(v5wid)->pinPosition(0));
  const QPointF wv5p1 = weak.find(v5wid)->pinPosition(1);
  wire(weak, wv5p1, groundPin(weak, QPointF(wv5p1.x() - 60.0, pa.y())));
  wire(weak, pb, groundPin(weak, QPointF(pb.x() + 100.0, pb.y())));

  const Netlist netW = weak.buildNetlist();
  SimulationOptions optW;
  optW.kind = AnalysisKind::Transient;
  optW.tStop = 0.02;
  optW.tStep = 1e-5;
  const SimulationResult resW = Simulator::run(weak, optW);
  QVERIFY2(resW.ok, qPrintable(resW.error));
  const Signal * vw = resW.signal(QStringLiteral("V(%1)").arg(netW.nodeOf(rid2, 2)));
  QVERIFY(vw && !vw->y.isEmpty());
  QVERIFY2(vw->y.last() > 4.8,
           qPrintable(QStringLiteral("低驱动下常开不应闭合，测得 %1 V").arg(vw->y.last())));
}

void CoreAnalysisTest::componentJsonOnlyHasItsOwnFields()
{
  // .csm 里每个元件只写自己用得到的参数：电阻不该带运放的 vos / gbw，
  // 运放不该带脉冲源的 pulseWidth。以前是全量写 40 多个键，
  // 一个两管小电路的文件就有十几 KB。
  Circuit c;
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(100, 100), 1000.0));
  Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
  op.gbw = 2e6;
  op.vos = 0.005;
  addComponent(c, op);
  Component g = makeComp(ComponentType::Ground, QPointF(100, 400), 0.0);
  addComponent(c, g);

  const QJsonArray comps = c.toJson().value(QStringLiteral("components")).toArray();
  QCOMPARE(comps.size(), 3);

  const QJsonObject resistor = comps.at(0).toObject();
  QVERIFY(resistor.contains(QStringLiteral("value")));
  QVERIFY2(!resistor.contains(QStringLiteral("vos")), "电阻不该有 vos");
  QVERIFY2(!resistor.contains(QStringLiteral("gbw")), "电阻不该有 gbw");
  QVERIFY2(!resistor.contains(QStringLiteral("pulseWidth")), "电阻不该有 pulseWidth");
  QVERIFY2(!resistor.contains(QStringLiteral("beta")), "电阻不该有 beta");
  QVERIFY2(!resistor.contains(QStringLiteral("switchOnResistance")),
           "电阻不该有 switchOnResistance");

  const QJsonObject opamp = comps.at(1).toObject();
  QVERIFY(opamp.contains(QStringLiteral("value")));
  QVERIFY(opamp.contains(QStringLiteral("gbw")));
  QVERIFY(opamp.contains(QStringLiteral("vos")));
  QVERIFY2(!opamp.contains(QStringLiteral("beta")), "运放不该有 beta");
  QVERIFY2(!opamp.contains(QStringLiteral("lpri")), "运放不该有 lpri");

  // 读回来数值不能变
  const Circuit back = Circuit::fromJson(c.toJson());
  QCOMPARE(back.components.size(), 3);
  QCOMPARE(back.components.at(0).value, 1000.0);
  QCOMPARE(back.components.at(1).gbw, 2e6);
  QCOMPARE(back.components.at(1).vos, 0.005);
  QCOMPARE(back.components.at(2).type, ComponentType::Ground);
}

namespace
{

/// 跟随器：V1 经 Rs 驱动 +IN，−IN 接 OUT；可带对地负载
Circuit followerStage(double rs, double rin, double rout, double load)
{
  Circuit c;
  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = 1.0;
  addComponent(c, v);

  Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
  op.rin = rin;
  op.rout = rout;
  addComponent(c, op);
  addComponent(c, makeComp(ComponentType::Ground, QPointF(120, 410), 0.0));

  if(rs > 0.0) {
    addComponent(c, makeComp(ComponentType::Resistor, QPointF(160, 280), rs));
    c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(130, 280)}});
    c.wires.append(Wire{{QPointF(190, 280), QPointF(270, 280)}});
  }
  else {
    c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(270, 280)}});
  }
  c.wires.append(Wire{{
    QPointF(100, 410), QPointF(100, 440), QPointF(120, 440),
    QPointF(120, 410)
  }});
  c.wires.append(Wire{{
    QPointF(270, 320), QPointF(240, 320), QPointF(240, 300),
    QPointF(330, 300)
  }});

  if(load > 0.0) {
    addComponent(c, makeComp(ComponentType::Resistor, QPointF(400, 340), load, 90));
    addComponent(c, makeComp(ComponentType::Ground, QPointF(400, 400), 0.0));
    c.wires.append(Wire{{QPointF(330, 300), QPointF(400, 300), QPointF(400, 310)}});
    c.wires.append(Wire{{QPointF(400, 370), QPointF(400, 400)}});
  }
  return c;
}

/// 开环：+IN 接 2 V、−IN 接地，输出饱和在 ±vSat，可带对地负载
Circuit openLoopStage(double rout, double load, double vSat)
{
  Circuit c;
  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 380), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = 2.0;
  addComponent(c, v);

  Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), 1e5);
  op.rout = rout;
  op.rin = 1e9;
  op.vSatHigh = vSat;
  op.vSatLow = -vSat;
  addComponent(c, op);
  addComponent(c, makeComp(ComponentType::Ground, QPointF(120, 410), 0.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(240, 240), 0.0));

  c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 280), QPointF(270, 280)}});
  c.wires.append(Wire{{
    QPointF(100, 410), QPointF(100, 440), QPointF(120, 440),
    QPointF(120, 410)
  }});
  c.wires.append(Wire{{QPointF(270, 320), QPointF(240, 320), QPointF(240, 240)}});

  if(load > 0.0) {
    addComponent(c, makeComp(ComponentType::Resistor, QPointF(400, 340), load, 90));
    addComponent(c, makeComp(ComponentType::Ground, QPointF(400, 400), 0.0));
    c.wires.append(Wire{{QPointF(330, 300), QPointF(400, 300), QPointF(400, 310)}});
    c.wires.append(Wire{{QPointF(400, 370), QPointF(400, 400)}});
  }
  return c;
}

double settledOutput(Circuit c, int opId = 2)
{
  const Netlist net = c.buildNetlist();
  if(!net.valid)
    return -999.0;
  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 5e-3;
  tr.tStep = 1e-6;
  const SimulationResult r = Simulator::run(c, tr);
  const Signal * s = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(opId, 2)));
  return s && !s->y.isEmpty() ? s->y.last() : -999.0;
}

} // namespace

void CoreAnalysisTest::opAmpResistances()
{
  // 输入电阻是「每个输入端对地」的：跟随器里 +IN 与 −IN 几乎等电位，
  // 差模电阻根本不取电流，只有对地的共模电阻才会真正加载信号源
  const double half = settledOutput(followerStage(1e6, 1e6, 50.0, 0.0));
  QVERIFY2(std::abs(half - 0.5) < 0.01,
           qPrintable(QStringLiteral("1 MΩ 源内阻 + 1 MΩ 输入电阻 → %1 V").arg(half)));

  const double full = settledOutput(followerStage(1e6, 1e9, 50.0, 0.0));
  QVERIFY2(std::abs(full - 0.999) < 0.01,
           qPrintable(QStringLiteral("输入电阻 1 GΩ → %1 V").arg(full)));

  // 没有源内阻时输入电阻不影响结果
  const double direct = settledOutput(followerStage(0.0, 1e6, 50.0, 0.0));
  QVERIFY2(std::abs(direct - 1.0) < 0.01,
           qPrintable(QStringLiteral("无源内阻 → %1 V").arg(direct)));

  // 闭环会把输出电阻补偿掉，要观察它得让运放饱和：轨 5 V + 1 kΩ 负载，
  // 输出 = 5·Rl/(Rl + Rout)
  const double noRout = settledOutput(openLoopStage(0.0, 1000.0, 5.0));
  QVERIFY2(std::abs(noRout - 5.0) < 0.05,
           qPrintable(QStringLiteral("Rout = 0 → %1 V").arg(noRout)));

  const double with50 = settledOutput(openLoopStage(50.0, 1000.0, 5.0));
  QVERIFY2(std::abs(with50 - 4.762) < 0.05,
           qPrintable(QStringLiteral("Rout = 50 Ω → %1 V").arg(with50)));

  const double with500 = settledOutput(openLoopStage(500.0, 1000.0, 5.0));
  QVERIFY2(std::abs(with500 - 3.333) < 0.05,
           qPrintable(QStringLiteral("Rout = 500 Ω → %1 V").arg(with500)));

  // 空载时输出电阻不压降
  const double noLoad = settledOutput(openLoopStage(500.0, 0.0, 5.0));
  QVERIFY2(std::abs(noLoad - 5.0) < 0.05,
           qPrintable(QStringLiteral("空载 → %1 V").arg(noLoad)));
}

void CoreAnalysisTest::opAmpOffset()
{
  const double base = opAmpOutput(opAmpStage(0.0, 1e5, 1000.0, 0.0, 0.0, 0.0, 0.0));

  // 反相放大、同相端接地：vout = −(1 + RF/R1)·Vos = −11 × 10 mV = −110 mV
  const double withVos = opAmpOutput(opAmpStage(0.0, 1e5, 1000.0, 0.0, 0.0, 0.010, 0.0));
  QVERIFY2(std::abs((withVos - base) + 0.11) < 0.02,
           qPrintable(QStringLiteral("失调带来的偏移 %1 V").arg(withVos - base)));

  // 偏置电流 1 µA 流过 1 kΩ 的 R1 → 1 mV，×10 → 10 mV
  const double withIb = opAmpOutput(opAmpStage(0.0, 1e5, 1000.0, 0.0, 0.0, 0.0, 1e-6));
  QVERIFY2(std::abs((withIb - base) - 0.010) < 0.005,
           qPrintable(QStringLiteral("偏置电流带来的偏移 %1 V").arg(withIb - base)));

  // 六个新参数要能存进 .csm 再读回来
  Circuit c;
  Component op = makeComp(ComponentType::OpAmp, QPointF(300, 300), 2e5);
  op.vSatHigh = 12.5;
  op.vSatLow = -11.5;
  op.gbw = 2.2e6;
  op.slewRate = 3.3e6;
  op.vos = 0.004;
  op.ibias = 2e-7;
  op.rin = 4.7e6;
  op.rout = 75.0;
  addComponent(c, op);

  const Circuit back = Circuit::fromJson(c.toJson());
  QCOMPARE(back.components.size(), 1);
  const Component & got = back.components.first();
  QCOMPARE(got.vSatHigh, 12.5);
  QCOMPARE(got.vSatLow, -11.5);
  QCOMPARE(got.gbw, 2.2e6);
  QCOMPARE(got.slewRate, 3.3e6);
  QCOMPARE(got.vos, 0.004);
  QCOMPARE(got.ibias, 2e-7);
  QCOMPARE(got.rin, 4.7e6);
  QCOMPARE(got.rout, 75.0);
}

void CoreAnalysisTest::rcLowPassAc()
{
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Capacitor, 100e-9, 0.0);

  const double fc = 1.0 / (2.0 * 3.14159265358979 * 1000.0 * 100e-9);
  SimulationOptions opt;
  opt.kind = AnalysisKind::AC;
  opt.fStart = fc;
  opt.fStop = fc * 1.0001;
  opt.acPoints = 2;
  const SimulationResult r = Simulator::run(c, opt);
  QVERIFY2(r.ok, qPrintable(r.error));

  const Signal * s = r.signal(QStringLiteral("V(2)"));
  QVERIFY(s);
  QVERIFY(!s->y.isEmpty());
  QVERIFY2(near(s->y.first(), -3.01, 0.3), qPrintable(QString::number(s->y.first())));
}

void CoreAnalysisTest::probes()
{
  Circuit c = opAmpInverting(1.0);
  Component tp1;
  tp1.type = ComponentType::Probe;
  tp1.pos = QPointF(130, 320);
  tp1.refdes = QStringLiteral("TP1");
  addComponent(c, tp1);
  Component tp2 = tp1;
  tp2.pos = QPointF(240, 320);
  tp2.refdes = QStringLiteral("TP2");
  addComponent(c, tp2);
  Component tp3 = tp1;
  tp3.pos = QPointF(330, 360);
  tp3.refdes = QStringLiteral("TP3");
  addComponent(c, tp3);

  // addComponent 按值接收，需要回读实际分配的 id
  tp1.id = c.components.at(c.components.size() - 3).id;
  tp2.id = c.components.at(c.components.size() - 2).id;
  tp3.id = c.components.at(c.components.size() - 1).id;

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeCount, 3);

  const int node1 = net.nodeOf(tp1.id, 0);
  const int node2 = net.nodeOf(tp2.id, 0);
  const int node3 = net.nodeOf(tp3.id, 0);
  QVERIFY(node1 > 0);
  QCOMPARE(node2, node1 + 1);
  QCOMPARE(node3, node2 + 1);

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-4;
  tr.tStep = 1e-5;
  const SimulationResult withProbes = Simulator::run(c, tr);
  QVERIFY2(withProbes.ok, qPrintable(withProbes.error));

  Circuit plain = opAmpInverting(1.0);
  const SimulationResult withoutProbes = Simulator::run(plain, tr);
  QVERIFY(withoutProbes.ok);

  const int outNode = net.nodeOf(c.components.at(3).id, 2);
  const Signal * a = withProbes.signal(QStringLiteral("V(%1)").arg(outNode));
  const Signal * b = withoutProbes.signal(QStringLiteral("V(%1)").arg(outNode));
  QVERIFY(a && b);
  QCOMPARE(a->y.size(), b->y.size());
  QVERIFY(near(a->y.last(), b->y.last(), 1e-12));

  Circuit loaded = Circuit::fromJson(c.toJson());
  QVERIFY(loaded.find(tp1.id));
  QCOMPARE(loaded.find(tp1.id)->type, ComponentType::Probe);

  // 把反馈支路的直连导线改成经电流测试点串入
  c = opAmpInverting(1.0);
  QVector<Wire> kept;
  for(const Wire & wire : c.wires) {
    if(wire.points.size() == 2 && wire.points.first() == QPointF(270, 320)
       && wire.points.last() == QPointF(270, 420))
      continue;
    kept.append(wire);
  }
  c.wires = kept;
  c.wires.append(Wire{{QPointF(270, 320), QPointF(270, 340)}});
  c.wires.append(Wire{{QPointF(270, 400), QPointF(270, 420)}});

  Component ip;
  ip.type = ComponentType::CurrentProbe;
  ip.pos = QPointF(270, 370);
  ip.rotation = 90;
  ip.refdes = QStringLiteral("IP1");
  addComponent(c, ip);
  ip.id = c.components.last().id;

  const Netlist net2 = c.buildNetlist();
  QVERIFY2(net2.valid, qPrintable(net2.error));
  QCOMPARE(net2.nodeCount, 4);
  QCOMPARE(net2.compPins.value(ip.id).size(), 2);

  tr.tStop = 0.25e-3;
  tr.tStep = 5e-6;
  const SimulationResult r = Simulator::run(c, tr);
  QVERIFY2(r.ok, qPrintable(r.error));
  const Signal * current = r.signal(QStringLiteral("I(IP1)"));
  QVERIFY(current);
  // 1 V 输入、10 倍反相 → 反馈电流 1 mA
  QVERIFY2(near(current->y.last(), 1e-3, 1e-5),
           qPrintable(QString::number(current->y.last())));

  SimulationOptions ac;
  ac.kind = AnalysisKind::AC;
  ac.fStart = 1000.0;
  ac.fStop = 1000.0001;
  ac.acPoints = 2;
  const SimulationResult ra = Simulator::run(c, ac);
  QVERIFY2(ra.ok, qPrintable(ra.error));
  const Signal * acCurrent = ra.signal(QStringLiteral("I(IP1)"));
  QVERIFY(acCurrent);
  QVERIFY2(near(acCurrent->y.first(), -60.0, 0.5),
           qPrintable(QString::number(acCurrent->y.first())));

  loaded = Circuit::fromJson(c.toJson());
  QVERIFY(loaded.find(ip.id));
  QCOMPARE(loaded.find(ip.id)->type, ComponentType::CurrentProbe);
}

void CoreAnalysisTest::allPinsLandOnGrid()
{
  // 引脚坐标必须是 10 px 整数倍：否则元件放在网格上时端点落在网格之间，
  // 导线（端点都在网格上）画不上去，看起来就是「线画不了」
  const QVector<ComponentType> types = {
    ComponentType::Resistor,    ComponentType::Capacitor,  ComponentType::Inductor,
    ComponentType::Diode,       ComponentType::Led,        ComponentType::Npn,
    ComponentType::Pnp,         ComponentType::Nmos,       ComponentType::Pmos,
    ComponentType::Igbt,        ComponentType::Optocoupler,
    ComponentType::Tl431,       ComponentType::Transformer,
    ComponentType::Ob2362,      ComponentType::OpAmp,      ComponentType::Switch,
    ComponentType::PushButton,  ComponentType::SpdtSwitch, ComponentType::DpdtSwitch,
    ComponentType::VoltageSource, ComponentType::CurrentSource,
    ComponentType::Probe,       ComponentType::CurrentProbe,
    ComponentType::Ground,     ComponentType::Relay, ComponentType::CurrentTransformer,
  };
  for(ComponentType type : types) {
    for(int kind = 0; kind < (type == ComponentType::Relay ? 6 : 2); ++kind) {
      Component comp;
      comp.type = type;
      comp.pos = QPointF(100, 100); // 网格上
      if(type == ComponentType::Transformer)
        comp.transformerKind = kind == 0 ? TransformerKind::Single
                               : TransformerKind::PrimaryAuxSecondary;
      if(type == ComponentType::Relay)
        comp.relayKind = static_cast<RelayKind>(kind);
      for(int i = 0; i < comp.pinPositions().size(); ++i) {
        const QPointF pin = comp.pinPosition(i);
        const bool onGrid = std::abs(pin.x() - std::round(pin.x() / 10.0) * 10.0) < 1e-6
                            && std::abs(pin.y() - std::round(pin.y() / 10.0) * 10.0) < 1e-6;
        QVERIFY2(onGrid, qPrintable(QStringLiteral("%1 kind=%2 引脚 %3 在 (%4,%5) 不在网格上")
                                    .arg(typeName(type))
                                    .arg(kind)
                                    .arg(i)
                                    .arg(pin.x())
                                    .arg(pin.y())));
      }
    }
  }
}

/// 搭一个「两个理想源驱动一个逻辑门，输出接 1 kΩ 到地」的电路，
/// 返回输出节点在仿真结束时的电压（失败返回 -1）。
/// 源用 rotation 90：0 号引脚（+）在上，1 号引脚（−）在下。
double gateOutput(GateKind kind, double va, double vb)
{
  Circuit c;

  Component gate;
  gate.id = 1;
  gate.type = ComponentType::LogicGate;
  gate.pos = QPointF(400, 300);
  gate.refdes = QStringLiteral("U1");
  gate.gateKind = kind;
  gate.logicHigh = 5.0;
  c.components.append(gate);

  Component src1;
  src1.id = 2;
  src1.type = ComponentType::VoltageSource;
  src1.pos = QPointF(200, 290);
  src1.rotation = 90;
  src1.refdes = QStringLiteral("V1");
  src1.dcValue = va;
  c.components.append(src1);

  Component src2;
  src2.id = 3;
  src2.type = ComponentType::VoltageSource;
  src2.pos = QPointF(200, 420);
  src2.rotation = 90;
  src2.refdes = QStringLiteral("V2");
  src2.dcValue = vb;
  c.components.append(src2);

  Component load;
  load.id = 4;
  load.type = ComponentType::Resistor;
  load.pos = QPointF(600, 300);
  load.refdes = QStringLiteral("R1");
  load.value = 1000.0;
  c.components.append(load);

  Component gnd;
  gnd.id = 5;
  gnd.type = ComponentType::Ground;
  gnd.pos = QPointF(100, 480);
  gnd.refdes = QStringLiteral("GND1");
  c.components.append(gnd);

  // 门引脚：0 = 输入 A，1 = 输入 B（非门没有它），最后一个 = 输出
  const QVector<QPointF> pins = gate.pinPositions();
  const int outPin = int(pins.size()) - 1;

  c.wires.append(Wire{{
    QPointF(200, 260), QPointF(200, 240), QPointF(340, 240),
    QPointF(340, 290), pins.at(0)
  }});
  if(outPin == 2)
    c.wires.append(Wire{{
      QPointF(200, 390), QPointF(200, 370), QPointF(320, 370),
      QPointF(320, 310), pins.at(1)
    }});
  c.wires.append(Wire{{QPointF(200, 320), QPointF(100, 320), QPointF(100, 480)}});
  c.wires.append(Wire{{QPointF(200, 450), QPointF(100, 450)}});
  c.wires.append(Wire{{pins.last(), QPointF(570, 300)}});
  c.wires.append(Wire{{QPointF(630, 300), QPointF(630, 480), QPointF(100, 480)}});

  SimulationOptions options;
  options.kind = AnalysisKind::Transient;
  options.tStop = 3e-3;
  options.tStep = 1e-3;
  const SimulationResult result = Simulator::run(c, options);
  if(!result.ok)
    return -1.0;

  const Netlist net = c.buildNetlist();
  const Signal * out = result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(gate.id, outPin)));
  if(!out || out->y.isEmpty())
    return -1.0;
  return out->y.last();
}

void CoreAnalysisTest::groundReference()
{
  Circuit c;
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(0, 0), 100.0));
  addComponent(c, makeComp(ComponentType::VoltageSource, QPointF(-60, 0), 5.0));
  const Netlist net = c.buildNetlist();
  QVERIFY(!net.valid);
  QVERIFY(!net.error.isEmpty());

  // 没有 GND，但有万用表：拿它的负端（1 号引脚，真表上的 COM）当参考节点，
  // 仿真照常能跑 —— 万用表本来就是两脚表，读数只看两端之差。
  c = Circuit();

  Component source;
  source.id = 1;
  source.type = ComponentType::VoltageSource;
  source.pos = QPointF(100, 300);
  source.rotation = 90;
  source.refdes = QStringLiteral("V1");
  source.dcValue = 10.0;
  c.components.append(source);

  Component resistor;
  resistor.id = 2;
  resistor.type = ComponentType::Resistor;
  resistor.pos = QPointF(300, 200);
  resistor.refdes = QStringLiteral("R1");
  resistor.value = 1000.0;
  c.components.append(resistor);

  Component meter;
  meter.id = 3;
  meter.type = ComponentType::Multimeter;
  meter.pos = QPointF(300, 340);
  meter.refdes = QStringLiteral("XMM1");
  meter.multimeterMode = MultimeterMode::Voltage;
  c.components.append(meter);

  // V1+ → R1 左 → 万用表+；R1 右 → 万用表− → V1−
  c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(270, 200)}});
  c.wires.append(Wire{{QPointF(270, 200), QPointF(270, 340)}});
  c.wires.append(Wire{{
    QPointF(330, 200), QPointF(420, 200), QPointF(420, 400),
    QPointF(100, 400), QPointF(100, 330)
  }});
  c.wires.append(Wire{{QPointF(330, 340), QPointF(330, 400)}});

  const Netlist netMeter = c.buildNetlist();
  QVERIFY2(netMeter.valid, qPrintable(netMeter.error));
  // 得说清楚参考节点是怎么来的，不能悄悄换掉
  bool told = false;
  for(const QString & warning : netMeter.warnings) {
    if(warning.contains(QStringLiteral("XMM1")) && warning.contains(QStringLiteral("参考节点")))
      told = true;
  }
  QVERIFY2(told, "应当提示已把万用表负端当作参考节点");

  // 万用表负端就是节点 0，正端读到 10 V
  QCOMPARE(netMeter.nodeOf(meter.id, 1), 0);
  QVERIFY(netMeter.nodeOf(meter.id, 0) > 0);

  SimulationOptions options;
  options.kind = AnalysisKind::Transient;
  options.tStop = 1e-3;
  options.tStep = 1e-4;
  const SimulationResult result = Simulator::run(c, options);
  QVERIFY2(result.ok, qPrintable(result.error));
  const Signal * reading = result.signal(QStringLiteral("XMM1"));
  QVERIFY(reading);
  QVERIFY2(near(reading->y.last(), 10.0, 1e-6),
           qPrintable(QString::number(reading->y.last())));

  // 既没有 GND 也没有万用表时，仍然要报错
  Circuit bare;
  addComponent(bare, makeComp(ComponentType::Resistor, QPointF(0, 0), 100.0));
  addComponent(bare, makeComp(ComponentType::VoltageSource, QPointF(-60, 0), 5.0));
  QVERIFY(!bare.buildNetlist().valid);

  // 只画了 AGND、没画 GND 的电路也要能仿真：参考点取哪一个只影响读数基准，
  // 不影响电路本身的方程。「五种地相互隔离」说的是它们各自成网，不是
  // 「必须有 GND」。
  c = Circuit();

  Component sourceAgnd;
  sourceAgnd.id = 1;
  sourceAgnd.type = ComponentType::VoltageSource;
  sourceAgnd.pos = QPointF(300, 200);
  sourceAgnd.refdes = QStringLiteral("V1");
  sourceAgnd.dcValue = 10.0;
  c.components.append(sourceAgnd);

  // 源的两个引脚正好落在两个元件的位置上：不需要画线也算连接
  Component probe;
  probe.id = 2;
  probe.type = ComponentType::Probe;
  probe.pos = QPointF(270, 200); // 落在 V1 的 0 号引脚上
  probe.refdes = QStringLiteral("TP1");
  probe.groundKind = GroundKind::Agnd; // 以 AGND 为参考
  c.components.append(probe);

  Component agnd;
  agnd.id = 3;
  agnd.type = ComponentType::Ground;
  agnd.pos = QPointF(330, 200); // 落在 V1 的 1 号引脚上
  agnd.refdes = QStringLiteral("GND1");
  agnd.groundKind = GroundKind::Agnd; // 只画了 AGND，没有 GND
  c.components.append(agnd);

  const Netlist netAgnd = c.buildNetlist();
  QVERIFY2(netAgnd.valid, qPrintable(netAgnd.error));
  // 参考节点是 AGND 那个根
  QCOMPARE(netAgnd.nodeOf(agnd.id, 0), 0);
  QVERIFY(netAgnd.nodeOf(sourceAgnd.id, 0) > 0);
  // 应当说清楚参考点是怎么来的
  bool toldAgnd = false;
  for(const QString & warning : netAgnd.warnings) {
    if(warning.contains(QStringLiteral("AGND")) && warning.contains(QStringLiteral("参考节点")))
      toldAgnd = true;
  }
  QVERIFY2(toldAgnd, "应当提示已把 AGND 当作参考节点");

  SimulationOptions optionsAgnd;
  optionsAgnd.kind = AnalysisKind::Transient;
  optionsAgnd.tStop = 1e-3;
  optionsAgnd.tStep = 1e-4;
  const SimulationResult resultAgnd = Simulator::run(c, optionsAgnd);
  QVERIFY2(resultAgnd.ok, qPrintable(resultAgnd.error));
  // AGND 是节点 0，源的正端就是 10 V
  const Signal * readingAgnd =
    resultAgnd.signal(QStringLiteral("V(%1)").arg(netAgnd.nodeOf(sourceAgnd.id, 0)));
  QVERIFY(readingAgnd);
  QVERIFY2(near(readingAgnd->y.last(), 10.0, 1e-6),
           qPrintable(QString::number(readingAgnd->y.last())));

  // 同时画了 GND 和 AGND 时，AGND 仍然是独立网络（原有行为不变）
  Circuit mixed;
  Component g;
  g.id = 1;
  g.type = ComponentType::Ground;
  g.pos = QPointF(0, 0);
  g.refdes = QStringLiteral("GND1");
  mixed.components.append(g);
  Component a;
  a.id = 2;
  a.type = ComponentType::Ground;
  a.pos = QPointF(200, 0);
  a.refdes = QStringLiteral("GND2");
  a.groundKind = GroundKind::Agnd;
  mixed.components.append(a);
  const Netlist mixedNet = mixed.buildNetlist();
  QVERIFY(mixedNet.valid);
  QCOMPARE(mixedNet.nodeOf(g.id, 0), 0);
  QVERIFY(mixedNet.nodeOf(a.id, 0) > 0); // AGND 不是 0
}

void CoreAnalysisTest::logicGates()
{
  // 五个门逐一核对真值表。输出按「理想电平 + 100 Ω 内阻」等效，
  // 接 1 kΩ 到地时仍是干净的电平（高 5 V / 低 0 V）
  auto high = [](double v) {
    return v > 2.5;
  };
  auto low = [](double v) {
    return v >= 0.0 && v < 0.2;
  };

  // 与门：只有两个输入都高才输出高
  const double andOut = gateOutput(GateKind::And, 5.0, 5.0);
  QVERIFY2(high(andOut), qPrintable(QString::number(andOut)));
  QVERIFY(low(gateOutput(GateKind::And, 5.0, 0.0)));
  QVERIFY(low(gateOutput(GateKind::And, 0.0, 5.0)));
  QVERIFY(low(gateOutput(GateKind::And, 0.0, 0.0)));

  // 或门：有一个高就高
  QVERIFY(high(gateOutput(GateKind::Or, 5.0, 0.0)));
  QVERIFY(high(gateOutput(GateKind::Or, 0.0, 5.0)));
  QVERIFY(high(gateOutput(GateKind::Or, 5.0, 5.0)));
  QVERIFY(low(gateOutput(GateKind::Or, 0.0, 0.0)));

  // 非门：一个输入，反相
  QVERIFY(low(gateOutput(GateKind::Not, 5.0, 0.0)));
  QVERIFY(high(gateOutput(GateKind::Not, 0.0, 0.0)));

  // 异或门：两个不一样才高
  QVERIFY(high(gateOutput(GateKind::Xor, 5.0, 0.0)));
  QVERIFY(high(gateOutput(GateKind::Xor, 0.0, 5.0)));
  QVERIFY(low(gateOutput(GateKind::Xor, 5.0, 5.0)));
  QVERIFY(low(gateOutput(GateKind::Xor, 0.0, 0.0)));

  // 同或门：两个一样才高
  QVERIFY(high(gateOutput(GateKind::Xnor, 5.0, 5.0)));
  QVERIFY(high(gateOutput(GateKind::Xnor, 0.0, 0.0)));
  QVERIFY(low(gateOutput(GateKind::Xnor, 5.0, 0.0)));
  QVERIFY(low(gateOutput(GateKind::Xnor, 0.0, 5.0)));

  // 两级串联（与门 → 非门）：门的状态要能在同一次求解里传下去，
  // 不能靠「上一步的输入」慢慢爬 —— 否则直流工作点会停在中间态
  Circuit c;

  Component andGate;
  andGate.id = 1;
  andGate.type = ComponentType::LogicGate;
  andGate.pos = QPointF(400, 300);
  andGate.refdes = QStringLiteral("U1");
  andGate.gateKind = GateKind::And;
  andGate.logicHigh = 5.0;
  c.components.append(andGate);

  Component notGate;
  notGate.id = 2;
  notGate.type = ComponentType::LogicGate;
  notGate.pos = QPointF(560, 300);
  notGate.refdes = QStringLiteral("U2");
  notGate.gateKind = GateKind::Not;
  notGate.logicHigh = 5.0;
  c.components.append(notGate);

  Component src;
  src.id = 3;
  src.type = ComponentType::VoltageSource;
  src.pos = QPointF(200, 290);
  src.rotation = 90;
  src.refdes = QStringLiteral("V1");
  src.dcValue = 5.0;
  c.components.append(src);

  Component load;
  load.id = 4;
  load.type = ComponentType::Resistor;
  load.pos = QPointF(700, 300);
  load.refdes = QStringLiteral("R1");
  load.value = 1000.0;
  c.components.append(load);

  Component gnd;
  gnd.id = 5;
  gnd.type = ComponentType::Ground;
  gnd.pos = QPointF(100, 480);
  gnd.refdes = QStringLiteral("GND1");
  c.components.append(gnd);

  const QPointF andIn0 = andGate.pinPositions().at(0);
  const QPointF andIn1 = andGate.pinPositions().at(1);
  const QPointF andOutPin = andGate.pinPositions().at(2);
  const QPointF notIn = notGate.pinPositions().at(0);
  const QPointF notOut = notGate.pinPositions().at(1);

  // 源的 + 极同时接到与门的两个输入上
  c.wires.append(Wire{{
    QPointF(200, 260), QPointF(200, 240), QPointF(340, 240),
    QPointF(340, 310), andIn1
  }});
  c.wires.append(Wire{{QPointF(340, 290), andIn0}});
  c.wires.append(Wire{{andOutPin, notIn}});
  c.wires.append(Wire{{notOut, QPointF(670, 300)}});
  c.wires.append(Wire{{QPointF(200, 320), QPointF(100, 320), QPointF(100, 480)}});
  c.wires.append(Wire{{QPointF(730, 300), QPointF(730, 480), QPointF(100, 480)}});

  SimulationOptions options;
  options.kind = AnalysisKind::Transient;
  options.tStop = 3e-3;
  options.tStep = 1e-3;
  const SimulationResult result = Simulator::run(c, options);
  QVERIFY2(result.ok, qPrintable(result.error));

  const Netlist net = c.buildNetlist();
  const Signal * andSignal =
    result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(andGate.id, 2)));
  const Signal * notSignal =
    result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(notGate.id, 1)));
  QVERIFY(andSignal);
  QVERIFY(notSignal);
  // 与门两个输入都是 5 V → 输出 5 V；非门再反相 → 0 V
  QVERIFY2(andSignal->y.last() > 4.9, qPrintable(QString::number(andSignal->y.last())));
  QVERIFY2(notSignal->y.last() < 0.01, qPrintable(QString::number(notSignal->y.last())));
}

void CoreAnalysisTest::fourier()
{
  // 合成波形：1 V 峰值、50 Hz 基波 + 0.1 V 峰值、150 Hz 三次谐波 + 2 V 直流
  constexpr int N = 1024;
  const double h = 1.0 / 1024.0;
  Signal time;
  time.name = QStringLiteral("V(test)");
  time.unit = QStringLiteral("V");
  for(int i = 0; i < N; ++i) {
    const double t = i * h;
    time.x.append(t);
    time.y.append(2.0 + std::sin(2.0 * M_PI * 50.0 * t)
                  + 0.1 * std::sin(2.0 * M_PI * 150.0 * t));
  }

  const QVector<Signal> spectra = fourierSpectrum({time}, h);
  QCOMPARE(spectra.size(), 1);
  const Signal & s = spectra.at(0);
  QCOMPARE(s.unit, QStringLiteral("dB"));
  QVERIFY(s.x.first() > 0.0);
  QCOMPARE(s.x.size(), s.y.size());

  const auto levelAt = [&s](double hz) {
    int best = 0;
    double bestDiff = 1e300;
    for(int i = 0; i < s.x.size(); ++i) {
      const double diff = std::abs(s.x.at(i) - hz);
      if(diff < bestDiff) {
        bestDiff = diff;
        best = i;
      }
    }
    return s.y.at(best);
  };

  // 幅值是峰值：1 V 应为 0 dB，0.1 V 应为 -20 dB；直流已扣除
  QVERIFY2(std::abs(levelAt(50.0)) < 0.5,
           qPrintable(QStringLiteral("50 Hz 读 %1 dB").arg(levelAt(50.0))));
  QVERIFY2(std::abs(levelAt(150.0) + 20.0) < 0.5,
           qPrintable(QStringLiteral("150 Hz 读 %1 dB").arg(levelAt(150.0))));
  QVERIFY2(levelAt(1.0) < -80.0,
           qPrintable(QStringLiteral("直流泄漏到 1 Hz：%1 dB").arg(levelAt(1.0))));

  // 半波整流：正弦源 + 二极管 + 电阻，频谱里应有 1 kHz 基波
  Circuit c = loopCircuit(ComponentType::Diode, 0.0, ComponentType::Resistor, 1000.0, 0.0);
  Component & v = c.components[0];
  v.function = SourceFunction::Sine;
  v.amplitude = 1.0;      // 有效值 1 V -> 峰值 1.414 V
  v.frequency = 1000.0;

  SimulationOptions opt;
  opt.kind = AnalysisKind::Fourier;
  opt.tStop = 0.01;
  opt.tStep = 1e-5;
  const SimulationResult result = Simulator::run(c, opt);
  QVERIFY2(result.ok, qPrintable(result.error));
  QCOMPARE(result.kind, AnalysisKind::Fourier);

  const Netlist net = c.buildNetlist();
  QVERIFY(net.valid);
  const Signal * out = result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(v.id, 0)));
  QVERIFY2(out, "整流输出的频谱应当存在");
  QCOMPARE(out->unit, QStringLiteral("dB"));
  QVERIFY(out->x.size() >= 100);
  QVERIFY(out->x.first() > 0.0);
  QVERIFY(out->x.last() > 1e4);   // 最高到 Nyquist（50 kHz）

  double fundamental = -1e300;
  for(int i = 0; i < out->x.size(); ++i) {
    if(out->x.at(i) >= 700.0 && out->x.at(i) <= 1300.0)
      fundamental = std::max(fundamental, out->y.at(i));
  }
  QVERIFY2(fundamental > -20.0,
           qPrintable(QStringLiteral("1 kHz 基波幅度只有 %1 dB").arg(fundamental)));

  // 4 段 × 256 点，步长 1/1024 s → 每段频率间隔 4 Hz；
  // 64 Hz 与 192 Hz 正好落在 4 Hz 的整数倍上，各窗都应还原峰值。
  time.x.clear();
  time.y.clear();
  time.name = QStringLiteral("V(seg)");
  time.unit = QStringLiteral("V");
  for(int i = 0; i < N; ++i) {
    const double t = i * h;
    time.x.append(t);
    time.y.append(std::sin(2.0 * M_PI * 64.0 * t)
                  + 0.1 * std::sin(2.0 * M_PI * 192.0 * t));
  }

  for(FftWindow window : {
    FftWindow::Rectangular, FftWindow::Hann,
    FftWindow::Hamming, FftWindow::Blackman
  }) {
    const QVector<Signal> spectra = fourierSpectrum({time}, h, window, 4);
    QCOMPARE(spectra.size(), 1);
    const Signal & s = spectra.at(0);
    QCOMPARE(s.x.first(), 4.0);
    const auto levelAt = [&s](double hz) {
      int best = 0;
      double bestDiff = 1e300;
      for(int i = 0; i < s.x.size(); ++i) {
        const double diff = std::abs(s.x.at(i) - hz);
        if(diff < bestDiff) {
          bestDiff = diff;
          best = i;
        }
      }
      return s.y.at(best);
    };
    QVERIFY2(std::abs(levelAt(64.0)) < 0.5,
             qPrintable(QStringLiteral("窗 %1：64 Hz 读 %2 dB")
                        .arg(int(window)).arg(levelAt(64.0))));
    QVERIFY2(std::abs(levelAt(192.0) + 20.0) < 0.5,
             qPrintable(QStringLiteral("窗 %1：192 Hz 读 %2 dB")
                        .arg(int(window)).arg(levelAt(192.0))));
  }

  // 不分段时是整段 1024 点，频率间隔 1 Hz
  QCOMPARE(fourierSpectrum({time}, h, FftWindow::Rectangular, 1).at(0).x.first(), 1.0);
}

void CoreAnalysisTest::switchTypes()
{
  QCOMPARE(pinCount(ComponentType::SpdtSwitch), 3);
  QCOMPARE(pinCount(ComponentType::DpdtSwitch), 6);

  // 10 V 源 → 单刀双掷 → 1 kΩ / 2 kΩ 两只电阻到地
  Circuit c;
  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 300), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = 10.0;
  addComponent(c, v);
  addComponent(c, makeComp(ComponentType::Ground, QPointF(100, 400), 0.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(380, 300), 0.0));
  Component sw = makeComp(ComponentType::SpdtSwitch, QPointF(250, 300), 0.0);
  sw.closed = true;
  addComponent(c, sw);
  const int swId = c.components.last().id;
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(350, 230), 1000.0));
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(350, 370), 2000.0));
  c.wires = {
    Wire{{QPointF(100, 270), QPointF(100, 300), QPointF(220, 300)}},
    Wire{{QPointF(280, 280), QPointF(280, 230), QPointF(320, 230)}},
    Wire{{QPointF(280, 320), QPointF(280, 370), QPointF(320, 370)}},
    Wire{{QPointF(380, 230), QPointF(380, 300)}},
    Wire{{QPointF(380, 370), QPointF(380, 300)}},
    Wire{{QPointF(100, 330), QPointF(100, 400)}},
  };
  const Netlist net = c.buildNetlist();
  QVERIFY(net.valid);
  const int throw1 = net.nodeOf(swId, 1);
  const int throw2 = net.nodeOf(swId, 2);
  QVERIFY(throw1 > 0 && throw1 != throw2);

  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 1e-4;
  opt.tStep = 1e-5;
  auto voltageAt = [&](const SimulationResult & result, int node) {
    const Signal * s = result.signal(QStringLiteral("V(%1)").arg(node));
    return s ? s->y.first() : std::nan("");
  };

  c.find(swId)->closed = true;
  SimulationResult first = Simulator::run(c, opt);
  QVERIFY2(first.ok, qPrintable(first.error));
  QVERIFY2(voltageAt(first, throw1) > 9.9,
           qPrintable(QString::number(voltageAt(first, throw1))));
  QVERIFY2(voltageAt(first, throw2) < 0.01,
           qPrintable(QString::number(voltageAt(first, throw2))));

  c.find(swId)->closed = false;
  SimulationResult second = Simulator::run(c, opt);
  QVERIFY2(second.ok, qPrintable(second.error));
  QVERIFY2(voltageAt(second, throw2) > 9.9,
           qPrintable(QString::number(voltageAt(second, throw2))));
  QVERIFY2(voltageAt(second, throw1) < 0.01,
           qPrintable(QString::number(voltageAt(second, throw1))));

  // 双刀双掷：两路一起切换
  c = Circuit();
  Component v2 = makeComp(ComponentType::VoltageSource, QPointF(100, 300), 0.0, 90);
  v2.function = SourceFunction::Constant;
  v2.dcValue = 10.0;
  addComponent(c, v2);
  addComponent(c, makeComp(ComponentType::Ground, QPointF(100, 400), 0.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(380, 300), 0.0));
  Component sw2 = makeComp(ComponentType::DpdtSwitch, QPointF(250, 300), 0.0);
  sw2.closed = true;
  addComponent(c, sw2);
  const int swId2 = c.components.last().id;
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(350, 230), 1000.0));
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(350, 370), 2000.0));
  c.wires = {
    // 两个公共端都接 10 V
    Wire{{QPointF(100, 270), QPointF(100, 280), QPointF(220, 280)}},
    Wire{{QPointF(100, 280), QPointF(100, 320), QPointF(220, 320)}},
    // 两组第 1 掷各接一只电阻到地
    Wire{{QPointF(280, 270), QPointF(280, 230), QPointF(320, 230)}},
    Wire{{QPointF(280, 310), QPointF(300, 310), QPointF(300, 370), QPointF(320, 370)}},
    Wire{{QPointF(380, 230), QPointF(380, 300)}},
    Wire{{QPointF(380, 370), QPointF(380, 300)}},
    Wire{{QPointF(100, 330), QPointF(100, 400)}},
  };
  const Netlist net2 = c.buildNetlist();
  QVERIFY(net2.valid);
  const int pole1Throw1 = net2.nodeOf(swId2, 1);
  const int pole2Throw1 = net2.nodeOf(swId2, 4);
  QVERIFY(pole1Throw1 > 0 && pole2Throw1 > 0 && pole1Throw1 != pole2Throw1);

  c.find(swId2)->closed = true;
  SimulationResult first2 = Simulator::run(c, opt);
  QVERIFY2(first2.ok, qPrintable(first2.error));
  QVERIFY2(voltageAt(first2, pole1Throw1) > 9.9,
           qPrintable(QString::number(voltageAt(first2, pole1Throw1))));
  QVERIFY2(voltageAt(first2, pole2Throw1) > 9.9,
           qPrintable(QString::number(voltageAt(first2, pole2Throw1))));

  c.find(swId2)->closed = false;
  SimulationResult second2 = Simulator::run(c, opt);
  QVERIFY2(second2.ok, qPrintable(second2.error));
  QVERIFY2(voltageAt(second2, pole1Throw1) < 0.01,
           qPrintable(QString::number(voltageAt(second2, pole1Throw1))));
  QVERIFY2(voltageAt(second2, pole2Throw1) < 0.01,
           qPrintable(QString::number(voltageAt(second2, pole2Throw1))));
}

void CoreAnalysisTest::switchResistance()
{
  // 开关的导通 / 断开电阻可以在属性面板里改，仿真必须真的按新值算
  QCOMPARE(Component().effectiveSwitchOnResistance(), 1e-3);
  QCOMPARE(Component().effectiveSwitchOffResistance(), 1e9);

  // 坏值兜底：导通电阻 0 回退默认；断开电阻不大于导通电阻时也回退
  Component bad;
  bad.switchOnResistance = 0.0;
  bad.switchOffResistance = 1e-6;
  QCOMPARE(bad.effectiveSwitchOnResistance(), 1e-3);
  QCOMPARE(bad.effectiveSwitchOffResistance(), 1e9);

  // 10 V → 开关 → 1 kΩ → 地
  Circuit c;
  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 300), 0.0, 90);
  v.function = SourceFunction::Constant;
  v.dcValue = 10.0;
  addComponent(c, v);
  Component sw = makeComp(ComponentType::Switch, QPointF(250, 300), 0.0);
  sw.closed = true;
  sw.switchOnResistance = 1.0;
  sw.switchOffResistance = 1e6;
  addComponent(c, sw);
  const int swId = c.components.last().id;
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(350, 300), 1000.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(100, 400), 0.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(380, 400), 0.0));
  c.wires = {
    Wire{{QPointF(100, 270), QPointF(100, 300), QPointF(220, 300)}},
    Wire{{QPointF(280, 300), QPointF(320, 300)}},
    Wire{{QPointF(380, 300), QPointF(380, 400)}},
    Wire{{QPointF(100, 330), QPointF(100, 400)}},
  };
  const Netlist net = c.buildNetlist();
  QVERIFY(net.valid);
  const int out = net.nodeOf(swId, 1);
  QVERIFY(out > 0);

  auto voltageAt = [&](const Circuit & circuit) {
    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 1e-4;
    opt.tStep = 1e-5;
    const SimulationResult r = Simulator::run(circuit, opt);
    if(!r.ok)
      return std::nan("");
    const Signal * s = r.signal(QStringLiteral("V(%1)").arg(out));
    return s ? s->y.first() : std::nan("");
  };
  auto expectVoltage = [&](double expected, const char * what) {
    const double v = voltageAt(c);
    QVERIFY2(std::abs(v - expected) < 1e-3,
             qPrintable(QStringLiteral("%1：%2 V（应为 %3 V）")
                        .arg(QString::fromUtf8(what)).arg(v).arg(expected)));
  };

  // 导通电阻 1 Ω：分压 10 V × 1 k / 1.001 k ≈ 9.99 V
  c.find(swId)->closed = true;
  c.find(swId)->switchOnResistance = 1.0;
  expectVoltage(10.0 * 1000.0 / 1001.0, "导通电阻 1 Ω");

  // 导通电阻改成 4 kΩ：分压 10 V × 1 k / 5 k = 2 V
  c.find(swId)->switchOnResistance = 4000.0;
  expectVoltage(2.0, "导通电阻 4 kΩ");

  // 断开电阻 1 MΩ：几乎全压在开关上，输出 ≈ 10 mV
  c.find(swId)->closed = false;
  c.find(swId)->switchOnResistance = 1.0;
  c.find(swId)->switchOffResistance = 1e6;
  expectVoltage(10.0 * 1000.0 / 1001000.0, "断开电阻 1 MΩ");

  // 断开电阻改成 4 kΩ：输出 2 V —— 证明断开电阻也参与仿真
  c.find(swId)->switchOffResistance = 4000.0;
  expectVoltage(2.0, "断开电阻 4 kΩ");

  // 开关 / 按钮 / 单刀双掷 / 双刀双掷的导通、断开电阻都要存进 .csm 再读回来
  c = Circuit();
  Component swRound = makeComp(ComponentType::Switch, QPointF(100, 100), 0.0);
  swRound.switchOnResistance = 0.05;
  swRound.switchOffResistance = 2e6;
  addComponent(c, swRound);
  Component pb = makeComp(ComponentType::PushButton, QPointF(200, 100), 0.0);
  pb.switchOnResistance = 10.0;
  pb.switchOffResistance = 5e5;
  addComponent(c, pb);
  Component spdt = makeComp(ComponentType::SpdtSwitch, QPointF(300, 100), 0.0);
  spdt.switchOnResistance = 2.5;
  spdt.switchOffResistance = 4e6;
  addComponent(c, spdt);
  Component dpdt = makeComp(ComponentType::DpdtSwitch, QPointF(400, 100), 0.0);
  dpdt.switchOnResistance = 0.2;
  dpdt.switchOffResistance = 8e5;
  addComponent(c, dpdt);

  const Circuit back = Circuit::fromJson(c.toJson());
  QCOMPARE(back.components.size(), 4);
  QCOMPARE(back.components.at(0).switchOnResistance, 0.05);
  QCOMPARE(back.components.at(0).switchOffResistance, 2e6);
  QCOMPARE(back.components.at(1).switchOnResistance, 10.0);
  QCOMPARE(back.components.at(1).switchOffResistance, 5e5);
  QCOMPARE(back.components.at(2).switchOnResistance, 2.5);
  QCOMPARE(back.components.at(2).switchOffResistance, 4e6);
  QCOMPARE(back.components.at(3).switchOnResistance, 0.2);
  QCOMPARE(back.components.at(3).switchOffResistance, 8e5);

  // 老文件没有这两个字段：用默认值，不能读成 0
  const Circuit legacy = Circuit::fromJson(QJsonObject{
    {QStringLiteral("format"), QStringLiteral("circuit-master")},
    {QStringLiteral("version"), 2},
    {
      QStringLiteral("components"), QJsonArray{
        QJsonObject{{QStringLiteral("id"), 1}, {QStringLiteral("type"), QStringLiteral("SW")},
          {QStringLiteral("x"), 0}, {QStringLiteral("y"), 0}}
      }
    },
    {QStringLiteral("wires"), QJsonArray{}}
  });
  QCOMPARE(legacy.components.size(), 1);
  QCOMPARE(legacy.components.first().switchOnResistance, Component::kDefaultSwitchOnResistance);
  QCOMPARE(legacy.components.first().switchOffResistance, Component::kDefaultSwitchOffResistance);
}

int main(int argc, char ** argv)
{
  QCoreApplication app(argc, argv);
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言里的提示文案是中文
  CoreAnalysisTest tc;
  return QTest::qExec(&tc, argc, argv);
}

#include "test_core_analysis.moc"
