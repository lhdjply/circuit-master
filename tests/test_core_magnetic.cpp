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

class CoreMagneticTest : public QObject
{
    Q_OBJECT

  private slots:
    void transformerStepsVoltageByTurnsRatio();
    void currentTransformerScalesCurrentByRatio();
    void primaryAuxTransformerWindings();
    void transformerThreeWindingsHaveOwnRatios();
    void transformerPolarityFlipsPhase();
    void transformerCurrentIsReported();
    void ob2362();
    void switchingControllerSuggestsFineStep();
    void tl431RegulatesToReference();
};


void CoreMagneticTest::currentTransformerScalesCurrentByRatio()
{
  // 1 kHz 交流电压源经 1 Ω 限流电阻推动 CT 初级（约 10 A 峰值）；
  // 次级接 10 Ω burden 电阻，变比 K = 100 → 次级电流约为初级的 1/100。
  auto build = [](bool inverted) {
    Circuit c;
    Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 300), 0.0, 90);
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Sine;
    v.amplitude = 10.0 / std::sqrt(2.0); // 10 V 峰值
    v.frequency = 1000.0;
    addComponent(c, v);

    Component rs = makeComp(ComponentType::Resistor, QPointF(200, 250), 1.0);
    rs.refdes = QStringLiteral("RS");
    addComponent(c, rs);

    Component ct;
    ct.type = ComponentType::CurrentTransformer;
    ct.pos = QPointF(300, 300);
    ct.refdes = QStringLiteral("CT1");
    ct.value = 100.0;  // 100:1
    ct.lpri = 10.0;    // 次级励磁电感 10 H
    ct.secondaryInverted = inverted;
    addComponent(c, ct);

    Component rb = makeComp(ComponentType::Resistor, QPointF(450, 300), 10.0, 90);
    rb.refdes = QStringLiteral("RB");
    addComponent(c, rb);

    Component g1 = makeComp(ComponentType::Ground, QPointF(100, 360), 0.0);
    addComponent(c, g1);
    Component g2 = makeComp(ComponentType::Ground, QPointF(450, 400), 0.0);
    addComponent(c, g2);

    c.wires = {
      Wire{{QPointF(100, 270), QPointF(100, 250), QPointF(170, 250)}},
      Wire{{QPointF(230, 250), QPointF(270, 250), QPointF(270, 290)}},
      Wire{{QPointF(270, 310), QPointF(270, 360), QPointF(100, 360)}},
      Wire{{QPointF(100, 330), QPointF(100, 360)}},
      Wire{{QPointF(330, 290), QPointF(330, 250), QPointF(450, 250), QPointF(450, 270)}},
      Wire{{QPointF(330, 310), QPointF(330, 350), QPointF(450, 350)}},
      Wire{{QPointF(450, 330), QPointF(450, 350)}},
      Wire{{QPointF(450, 350), QPointF(450, 400)}},
    };
    return c;
  };

  for(bool inverted : {false, true}) {
    const Circuit c = build(inverted);
    const Netlist net = c.buildNetlist();
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 0.005;
    tr.tStep = 1e-5;
    const SimulationResult r = Simulator::run(c, tr);
    QVERIFY2(r.ok, qPrintable(r.error));

    const Signal * iPri = r.signal(QStringLiteral("I(CT1)"));
    const Signal * iSecWinding = r.signal(QStringLiteral("I(CT1.2)"));
    const Signal * vBurden = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(3, 2)));
    QVERIFY(iPri && iSecWinding && vBurden);

    double maxPri = 0.0;
    for(double y : iPri->y)
      maxPri = std::max(maxPri, std::abs(y));
    QVERIFY(maxPri > 9.0); // 10 V / ~1 Ω 量级，未被 CT 显著压低

    // 取后半周稳态段：流过 RB 的负载电流 = −I(CT1.2)，电压 V(RB 上端) = 负载电流 × 10 Ω
    double maxSecLoad = 0.0;
    for(int k = iPri->y.size() / 2; k < iPri->y.size(); ++k) {
      const double is = -iSecWinding->y.at(k); // 流出 S1（同名端）的负载电流
      maxSecLoad = std::max(maxSecLoad, std::abs(is));
      QVERIFY(std::abs(vBurden->y.at(k) - is * 10.0) < 1e-3); // burden 欧姆定律成立
    }
    QVERIFY(maxSecLoad > 0.05);
    // 变比：峰值次级电流与初级电流之比接近 1/100（误差 < 3%）
    const double measuredRatio = maxPri / maxSecLoad;
    QVERIFY2(std::abs(measuredRatio - 100.0) / 100.0 < 0.03,
             qPrintable(QStringLiteral("ratio=%1").arg(measuredRatio)));
    // 极性：正相时流出 S1 的电流与初级电流同号，反相时反号
    double dotProd = 0.0;
    for(int k = iPri->y.size() / 2; k < iPri->y.size(); ++k)
      dotProd += iPri->y.at(k) * (-iSecWinding->y.at(k));
    QVERIFY(inverted ? (dotProd < 0.0) : (dotProd > 0.0));
  }

  // 直流传不到次级：直流工作点下次级绕组电流应为 0，初级直流正常导通
  Circuit dc = build(false);
  for(Component & comp : dc.components) {
    if(comp.type == ComponentType::VoltageSource) {
      comp.function = SourceFunction::Constant;
      comp.dcValue = 10.0;
    }
  }
  SimulationOptions dcOpts;
  dcOpts.kind = AnalysisKind::OperatingPoint;
  const SimulationResult dcRes = Simulator::run(dc, dcOpts);
  QVERIFY2(dcRes.ok, qPrintable(dcRes.error));
  QVERIFY(dcRes.elementCurrents.contains(QStringLiteral("I(CT1.2)")));
  QVERIFY(std::abs(dcRes.elementCurrents.value(QStringLiteral("I(CT1.2)"))) < 1e-6);

  // 存盘 / 读盘保留型号、变比、励磁电感与极性
  const Circuit loaded = Circuit::fromJson(dc.toJson());
  QCOMPARE(loaded.components.size(), dc.components.size());
  bool foundCt = false;
  for(const Component & comp : loaded.components) {
    if(comp.type != ComponentType::CurrentTransformer)
      continue;
    foundCt = true;
    QCOMPARE(comp.refdes, QStringLiteral("CT1"));
    QCOMPARE(comp.value, 100.0);
    QCOMPARE(comp.lpri, 10.0);
    QVERIFY(comp.secondaryInverted == false);
  }
  QVERIFY(foundCt);
}

void CoreMagneticTest::transformerStepsVoltageByTurnsRatio()
{
  // 1 kHz、10 V 正弦驱动初级，次级接 1 kΩ；匝数比 1:n → 次级约为 n·10 V
  auto build = [](double ratio) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Sine;
    v.amplitude = 10.0 / std::sqrt(2.0); // 峰值 10.0 V
    v.frequency = 1000.0;
    c.components.append(v);

    Component t;
    t.id = 2;
    t.type = ComponentType::Transformer;
    t.pos = QPointF(300, 300);
    t.refdes = QStringLiteral("T1");
    t.value = ratio;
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
    for(const QPointF & pos : {
      QPointF(270, 400), QPointF(330, 400), QPointF(450, 400)
    }) {
      Component gg = g;
      gg.id = 5 + static_cast<int>(c.components.size());
      gg.pos = pos;
      c.components.append(gg);
    }

    // 初级：V+ → T1 初级+；初级− → 地；V− → 地
    c.wires.append(Wire{{
      QPointF(100, 270), QPointF(100, 200), QPointF(270, 200),
      QPointF(270, 290)
    }});
    c.wires.append(Wire{{QPointF(270, 310), QPointF(270, 400)}});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    // 次级：次级+ → RL → 地；次级− → 地
    c.wires.append(Wire{{QPointF(330, 290), QPointF(450, 290), QPointF(450, 270)}});
    c.wires.append(Wire{{QPointF(450, 330), QPointF(450, 400)}});
    c.wires.append(Wire{{QPointF(330, 310), QPointF(330, 400)}});
    return c;
  };

  auto run = [](const Circuit & c) {
    const Netlist net = c.buildNetlist();
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 0.004;
    tr.tStep = 1e-5;
    const SimulationResult r = Simulator::run(c, tr);
    return qMakePair(net, r);
  };

  const QPair<Netlist, SimulationResult> up = run(build(2.0));
  QVERIFY2(up.second.ok, qPrintable(up.second.error));
  auto peak = [&up](int node) {
    const Signal * s = up.second.signal(QStringLiteral("V(%1)").arg(node));
    if(!s)
      return -1.0;
    double m = 0.0;
    for(double y : s->y)
      m = std::max(m, std::abs(y));
    return m;
  };
  const double primary = peak(up.first.nodeOf(2, 0));
  const double secondary = peak(up.first.nodeOf(2, 2));
  QVERIFY2(primary > 9.5 && primary < 10.5, qPrintable(QString::number(primary)));
  QVERIFY2(secondary > 18.5 && secondary < 21.5,
           qPrintable(QStringLiteral("1:2 次级 %1 V").arg(secondary)));

  // 降压：1:0.5 → 次级约 5 V
  const QPair<Netlist, SimulationResult> down = run(build(0.5));
  QVERIFY2(down.second.ok, qPrintable(down.second.error));
  const Signal * s = down.second.signal(
                       QStringLiteral("V(%1)").arg(down.first.nodeOf(2, 2)));
  QVERIFY(s);
  double m = 0.0;
  for(double y : s->y)
    m = std::max(m, std::abs(y));
  QVERIFY2(m > 4.3 && m < 5.6, qPrintable(QStringLiteral("1:0.5 次级 %1 V").arg(m)));
}

void CoreMagneticTest::primaryAuxTransformerWindings()
{
  // 初级 + 辅助绕组串联（等效 2N 匝）接 10 V，次级是 N 匝 → 约 5 V
  Circuit c;
  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.refdes = QStringLiteral("V1");
  v.function = SourceFunction::Sine;
  v.amplitude = 10.0 / std::sqrt(2.0); // 峰值 10.0 V
  v.frequency = 1000.0;
  c.components.append(v);

  Component t;
  t.id = 2;
  t.type = ComponentType::Transformer;
  t.pos = QPointF(300, 300);
  t.refdes = QStringLiteral("T1");
  t.value = 1.0;
  t.lpri = 1.0;
  t.transformerKind = TransformerKind::PrimaryAuxSecondary;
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
  for(const QPointF & pos : {
    QPointF(270, 400), QPointF(330, 400), QPointF(450, 400)
  }) {
    Component gg = g;
    gg.id = 5 + static_cast<int>(c.components.size());
    gg.pos = pos;
    c.components.append(gg);
  }

  // 三绕组引脚：0/1 = 初级（y −50/−20），2/3 = 辅助（20/50），4/5 = 次级（±50）
  // 初级与辅助绕组串联：V+ → 初级+，初级− → 辅助+，辅助− → 地
  c.wires.append(Wire{{
    QPointF(100, 270), QPointF(100, 200), QPointF(270, 200),
    QPointF(270, 250)
  }});
  c.wires.append(Wire{{QPointF(270, 280), QPointF(270, 320)}});
  c.wires.append(Wire{{QPointF(270, 350), QPointF(270, 400)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
  // 次级：+ → RL → 地；− → 地
  c.wires.append(Wire{{QPointF(330, 250), QPointF(450, 250), QPointF(450, 270)}});
  c.wires.append(Wire{{QPointF(450, 330), QPointF(450, 400)}});
  c.wires.append(Wire{{QPointF(330, 350), QPointF(330, 400)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.compPins.value(2).size(), 6);

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.004;
  tr.tStep = 1e-5;
  const SimulationResult result = Simulator::run(c, tr);
  QVERIFY2(result.ok, qPrintable(result.error));

  const Signal * s = result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 4)));
  QVERIFY(s);
  double peak = 0.0;
  for(double y : s->y)
    peak = std::max(peak, std::abs(y));
  QVERIFY2(peak > 4.3 && peak < 5.6,
           qPrintable(QStringLiteral("次级峰值 %1 V").arg(peak)));
}

void CoreMagneticTest::transformerThreeWindingsHaveOwnRatios()
{
  // 初级 10 V，辅助 1:1、次级 1:2 → 辅助约 10 V、次级约 20 V
  Circuit c;
  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.refdes = QStringLiteral("V1");
  v.function = SourceFunction::Sine;
  v.amplitude = 10.0 / std::sqrt(2.0); // 峰值 10.0 V
  v.frequency = 1000.0;
  c.components.append(v);

  Component t;
  t.id = 2;
  t.type = ComponentType::Transformer;
  t.pos = QPointF(300, 300);
  t.refdes = QStringLiteral("T1");
  t.value = 2.0;      // 次级 2:1
  t.auxRatio = 1.0;   // 辅助 1:1
  t.lpri = 1.0;
  t.transformerKind = TransformerKind::PrimaryAuxSecondary;
  c.components.append(t);

  Component ra;
  ra.id = 3;
  ra.type = ComponentType::Resistor;
  ra.pos = QPointF(430, 320);
  ra.refdes = QStringLiteral("RA");
  ra.value = 1000.0;
  c.components.append(ra);

  Component rs;
  rs.id = 4;
  rs.type = ComponentType::Resistor;
  rs.pos = QPointF(520, 250);
  rs.refdes = QStringLiteral("RS");
  rs.value = 1000.0;
  c.components.append(rs);

  Component g;
  g.id = 5;
  g.type = ComponentType::Ground;
  g.pos = QPointF(100, 400);
  g.refdes = QStringLiteral("GND");
  c.components.append(g);
  for(const QPointF & pos : {
    QPointF(240, 400), QPointF(270, 400), QPointF(330, 400),
    QPointF(460, 400), QPointF(550, 400)
  }) {
    Component gg = g;
    gg.id = 6 + static_cast<int>(c.components.size());
    gg.pos = pos;
    c.components.append(gg);
  }

  // 初级：V+ → 初级+，初级− → 地
  c.wires.append(Wire{{
    QPointF(100, 270), QPointF(100, 200), QPointF(270, 200),
    QPointF(270, 250)
  }});
  // 初级− 往左绕下去接地：直接走 x=270 会穿过辅助绕组的两个引脚
  c.wires.append(Wire{{QPointF(270, 280), QPointF(240, 280), QPointF(240, 400)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
  // 辅助绕组：辅助+ → RA → 地，辅助− → 地
  c.wires.append(Wire{{QPointF(270, 320), QPointF(400, 320)}});
  c.wires.append(Wire{{QPointF(460, 320), QPointF(460, 400)}});
  c.wires.append(Wire{{QPointF(270, 350), QPointF(270, 400)}});
  // 次级：次级+ → RS → 地，次级− → 地
  c.wires.append(Wire{{QPointF(330, 250), QPointF(490, 250)}});
  c.wires.append(Wire{{QPointF(550, 250), QPointF(550, 400)}});
  c.wires.append(Wire{{QPointF(330, 350), QPointF(330, 400)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.004;
  tr.tStep = 1e-5;
  const SimulationResult result = Simulator::run(c, tr);
  QVERIFY2(result.ok, qPrintable(result.error));

  auto peak = [&result](int node) {
    const Signal * s = result.signal(QStringLiteral("V(%1)").arg(node));
    if(!s)
      return -1.0;
    double m = 0.0;
    for(double y : s->y)
      m = std::max(m, std::abs(y));
    return m;
  };

  const double aux = peak(net.nodeOf(2, 2));
  const double sec = peak(net.nodeOf(2, 4));
  QVERIFY2(aux > 8.5 && aux < 11.5, qPrintable(QStringLiteral("辅助 %1 V").arg(aux)));
  QVERIFY2(sec > 17.0 && sec < 22.5, qPrintable(QStringLiteral("次级 %1 V").arg(sec)));
}

void CoreMagneticTest::transformerPolarityFlipsPhase()
{
  // 次级同名端反过来时，次级电压应当反相 180°
  auto build = [](bool inverted) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Sine;
    v.amplitude = 10.0 / std::sqrt(2.0); // 峰值 10.0 V
    v.frequency = 1000.0;
    c.components.append(v);

    Component t;
    t.id = 2;
    t.type = ComponentType::Transformer;
    t.pos = QPointF(300, 300);
    t.refdes = QStringLiteral("T1");
    t.value = 2.0;
    t.lpri = 1.0;
    t.secondaryInverted = inverted;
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
    for(const QPointF & pos : {
      QPointF(270, 400), QPointF(330, 400), QPointF(450, 400)
    }) {
      Component gg = g;
      gg.id = 5 + static_cast<int>(c.components.size());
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
    return c;
  };

  auto sample = [](const Circuit & c, int pin) {
    const Netlist net = c.buildNetlist();
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 0.004;
    tr.tStep = 1e-5;
    const SimulationResult r = Simulator::run(c, tr);
    QVector<double> out;
    const Signal * s = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, pin)));
    return s ? s->y : out;
  };

  const QVector<double> normal = sample(build(false), 2);
  const QVector<double> inverted = sample(build(true), 2);
  QVERIFY(!normal.isEmpty() && normal.size() == inverted.size());

  // 找一个初级电压明显不为零的时刻，比较次级符号
  const Circuit probe = build(false);
  const Netlist net = probe.buildNetlist();
  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.004;
  tr.tStep = 1e-5;
  const SimulationResult r = Simulator::run(probe, tr);
  const Signal * primary = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 0)));
  QVERIFY(primary);

  int checked = 0;
  for(int i = 0; i < normal.size() && checked < 20; ++i) {
    if(std::abs(primary->y.at(i)) < 2.0)
      continue;
    ++checked;
    const double same = normal.at(i) * primary->y.at(i);
    const double flip = inverted.at(i) * primary->y.at(i);
    QVERIFY2(same * flip < 0.0, "反相后次级电压应当与正接时反号");
  }
  QVERIFY2(checked > 0, "应当找到初级电压不为零的时刻");
}

void CoreMagneticTest::transformerCurrentIsReported()
{
  // 变压器的装配走 windingBranches（每个绕组一条支路），但「读这个元件的电流」
  // 走 branchOf。漏了登记的话 I(T1) 恒为 0 —— 工作点报告、elementCurrents、
  // 波形全错，而电路本身算得没错。多绕组还要各占一路：I(T1) / I(T1.2) / I(T1.3)。
  auto build = [](SourceFunction fn) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.refdes = QStringLiteral("V1");
    v.function = fn;
    v.dcValue = 12.0;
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
    // 初级：V+ → T1 初级+；初级− → 地；V− → 地
    c.wires.append(Wire{{
      QPointF(100, 270), QPointF(100, 200), QPointF(270, 200),
      QPointF(270, 290)
    }});
    c.wires.append(Wire{{QPointF(270, 310), QPointF(270, 400)}});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    // 次级：次级+ → RL → 地；次级− → 地
    c.wires.append(Wire{{QPointF(330, 290), QPointF(450, 290), QPointF(450, 270)}});
    c.wires.append(Wire{{QPointF(450, 330), QPointF(450, 400)}});
    c.wires.append(Wire{{QPointF(330, 310), QPointF(330, 400)}});
    return c;
  };

  // 工作点：初级与电源串联，电流必须相等；两路都得出现在 elementCurrents 里
  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult dc = Simulator::run(build(SourceFunction::Constant), op);
  QVERIFY2(dc.ok, qPrintable(dc.error));

  QVERIFY2(dc.elementCurrents.contains(QStringLiteral("I(T1)")), "报告里没有 I(T1)");
  QVERIFY2(dc.elementCurrents.contains(QStringLiteral("I(T1.2)")), "报告里没有 I(T1.2)");
  const double primary = dc.elementCurrents.value(QStringLiteral("I(T1)"));
  const double source = dc.elementCurrents.value(QStringLiteral("I(V1)"));
  QVERIFY2(std::abs(primary) > 1.0,
           qPrintable(QStringLiteral("I(T1) 不该是 0：%1").arg(primary)));
  QVERIFY2(std::abs(std::abs(primary) - std::abs(source)) < 0.5,
           qPrintable(QStringLiteral("I(T1)=%1 与 I(V1)=%2 应当相等").arg(primary).arg(source)));

  bool primaryLine = false;
  bool secondLine = false;
  for(const QString & line : dc.report.split(QLatin1Char('\n'))) {
    const QString trimmed = line.trimmed();
    if(trimmed.startsWith(QStringLiteral("T1 "))) {
      primaryLine = true;
      QVERIFY2(!line.contains(QStringLiteral("= 0 A")), qPrintable(line));
    }
    if(trimmed.startsWith(QStringLiteral("T1.2")))
      secondLine = true;
  }
  QVERIFY2(primaryLine, "工作点报告里没有 T1 这一行");
  QVERIFY2(secondLine, "工作点报告里没有 T1.2 这一行");

  // 瞬态：两个绕组都该有实际电流（直流下次级没有感应电动势，所以要用正弦）
  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.004;
  tr.tStep = 1e-5;
  const SimulationResult ac = Simulator::run(build(SourceFunction::Sine), tr);
  QVERIFY2(ac.ok, qPrintable(ac.error));
  auto peak = [&ac](const QString & name) {
    const Signal * sig = ac.signal(name);
    if(!sig)
      return -1.0;
    double m = 0.0;
    for(double y : sig->y)
      m = std::max(m, std::abs(y));
    return m;
  };
  const double iPrimary = peak(QStringLiteral("I(T1)"));
  const double iSecondary = peak(QStringLiteral("I(T1.2)"));
  // 10 V 峰值 / 1 kΩ 负载 → 次级约 10 mA；初级还要加上励磁电流
  QVERIFY2(iPrimary > 1e-3, qPrintable(QStringLiteral("I(T1) 峰值 %1").arg(iPrimary)));
  QVERIFY2(iSecondary > 5e-3 && iSecondary < 15e-3,
           qPrintable(QStringLiteral("I(T1.2) 峰值 %1").arg(iSecondary)));

  // 三绕组：每个绕组各占一路信号，名字依次是 I(T1) / I(T1.2) / I(T1.3)
  Circuit three = build(SourceFunction::Sine);
  for(Component & comp : three.components) {
    if(comp.type == ComponentType::Transformer)
      comp.transformerKind = TransformerKind::PrimaryAuxSecondary;
  }
  const SimulationResult tri = Simulator::run(three, tr);
  QVERIFY2(tri.ok, qPrintable(tri.error));
  for(const char * name : {
    "I(T1)", "I(T1.2)", "I(T1.3)"
  })
    QVERIFY2(tri.signal(QLatin1String(name)) != nullptr, name);
}

void CoreMagneticTest::ob2362()
{
  // OB2362 简化模型：FB 决定占空比，GATE 在每周期按占空比拉高，
  // CS 达到限流阈值就关断（逐周期限流）。VCC 要高于 UVLO 起机电压 17 V。
  Circuit c;
  Component vcc;
  vcc.id = 1;
  vcc.type = ComponentType::VoltageSource;
  vcc.pos = QPointF(300, 300);
  vcc.rotation = 90;
  vcc.refdes = QStringLiteral("V1");
  vcc.dcValue = 20.0;
  c.components.append(vcc);

  Component ctl;
  ctl.id = 2;
  ctl.type = ComponentType::Ob2362;
  ctl.pos = QPointF(500, 300);
  ctl.refdes = QStringLiteral("U1");
  ctl.frequency = 65000.0;
  ctl.value = 0.72;
  c.components.append(ctl);

  Component fb;
  fb.id = 3;
  fb.type = ComponentType::VoltageSource;
  fb.pos = QPointF(400, 360);
  fb.rotation = 90;
  fb.refdes = QStringLiteral("VFB");
  fb.dcValue = 3.0; // 使 CS 目标 ≈ (3−0.5)/3.5 ≈ 0.71 V
  c.components.append(fb);

  Component rcs;
  rcs.id = 4;
  rcs.type = ComponentType::Resistor;
  rcs.pos = QPointF(590, 310);
  rcs.refdes = QStringLiteral("RCS");
  rcs.value = 0.5;
  c.components.append(rcs);

  Component g;
  g.id = 5;
  g.type = ComponentType::Ground;
  g.pos = QPointF(300, 400);
  g.refdes = QStringLiteral("GND");
  c.components.append(g);
  for(const QPointF & pos : {
    QPointF(500, 400), QPointF(400, 420), QPointF(620, 400)
  }) {
    Component gg = g;
    gg.id = 6 + static_cast<int>(c.components.size());
    gg.pos = pos;
    c.components.append(gg);
  }

  // VCC 与 GND
  c.wires.append(Wire{{
    QPointF(300, 270), QPointF(300, 200), QPointF(500, 200),
    QPointF(500, 270)
  }});
  c.wires.append(Wire{{QPointF(500, 330), QPointF(500, 400)}});
  c.wires.append(Wire{{QPointF(300, 330), QPointF(300, 400)}});
  // FB 接 3 V
  c.wires.append(Wire{{QPointF(470, 300), QPointF(400, 300), QPointF(400, 330)}});
  c.wires.append(Wire{{QPointF(400, 390), QPointF(400, 420)}});
  // CS 经 0.5 Ω 到地
  c.wires.append(Wire{{QPointF(530, 310), QPointF(560, 310)}});
  c.wires.append(Wire{{QPointF(620, 310), QPointF(620, 400)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.compPins.value(2).size(), 6);

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 5e-5;
  tr.tStep = 1e-7;
  const SimulationResult result = Simulator::run(c, tr);
  QVERIFY2(result.ok, qPrintable(result.error));

  const Signal * gate = result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 5)));
  QVERIFY(gate);
  double high = 0.0;
  double low = 1e9;
  for(double y : gate->y) {
    high = std::max(high, y);
    low = std::min(low, y);
  }
  // 每周期 GATE 拉到约 11 V，关断时回 0
  QVERIFY2(high > 9.0 && high < 12.5, qPrintable(QStringLiteral("GATE 高 %1 V").arg(high)));
  QVERIFY2(low < 0.5, qPrintable(QStringLiteral("GATE 低 %1 V").arg(low)));

  // FB 偏置：光耦不通时 FB 应当浮到约 4.5 V（开环 OLP 阈值），占空比拉满
  auto build = [](double vccSource) {
    Circuit c;
    Component vcc;
    vcc.id = 1;
    vcc.type = ComponentType::VoltageSource;
    vcc.pos = QPointF(300, 300);
    vcc.rotation = 90;
    vcc.refdes = QStringLiteral("V1");
    vcc.dcValue = vccSource;
    c.components.append(vcc);

    Component ctl;
    ctl.id = 2;
    ctl.type = ComponentType::Ob2362;
    ctl.pos = QPointF(500, 300);
    ctl.refdes = QStringLiteral("U1");
    ctl.frequency = 65000.0;
    ctl.value = 0.72;
    c.components.append(ctl);

    Component g;
    g.id = 3;
    g.type = ComponentType::Ground;
    g.pos = QPointF(300, 400);
    g.refdes = QStringLiteral("GND");
    c.components.append(g);
    for(const QPointF & pos : {
      QPointF(500, 400), QPointF(620, 400)
    }) {
      Component gg = g;
      gg.id = 4 + static_cast<int>(c.components.size());
      gg.pos = pos;
      c.components.append(gg);
    }
    // VCC 经 10 kΩ 接电源（模拟启动电阻）
    Component r;
    r.id = 9;
    r.type = ComponentType::Resistor;
    r.pos = QPointF(400, 270);
    r.refdes = QStringLiteral("R1");
    r.value = 500.0; // 20 V 经 500 Ω，扣掉 2.5 mA 工作电流后仍有 ~18.8 V
    c.components.append(r);

    // 电源 + → R1 → U1 的 VCC 脚（pin4 = 500,270）
    c.wires.append(Wire{{QPointF(300, 270), QPointF(370, 270)}});
    c.wires.append(Wire{{QPointF(430, 270), QPointF(500, 270)}});
    c.wires.append(Wire{{QPointF(300, 330), QPointF(300, 400)}});
    c.wires.append(Wire{{QPointF(500, 330), QPointF(500, 400)}});
    return c;
  };

  auto measure = [](const Circuit & c, QString * error) {
    const Netlist net = c.buildNetlist();
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 2e-4;
    tr.tStep = 1e-6;
    const SimulationResult r = Simulator::run(c, tr);
    if(error)
      *error = r.error;
    return qMakePair(net, r);
  };

  // 1) 正常供电（高于 UVLO 17 V）：FB 浮到 ~4.5 V，占空比接近上限
  QString error1;
  const auto pair1 = measure(build(20.0), &error1);
  QVERIFY2(pair1.second.ok, qPrintable(error1));
  const Signal * fb1 = pair1.second.signal(
                         QStringLiteral("V(%1)").arg(pair1.first.nodeOf(2, 1)));
  QVERIFY(fb1);
  QVERIFY2(fb1->y.last() > 4.0 && fb1->y.last() < 5.0,
           qPrintable(QStringLiteral("FB = %1 V").arg(fb1->y.last())));
  const Signal * gate1 = pair1.second.signal(
                           QStringLiteral("V(%1)").arg(pair1.first.nodeOf(2, 5)));
  QVERIFY(gate1);
  int high1 = 0;
  for(double y : gate1->y)
    high1 += (y > 5.0) ? 1 : 0;
  const double duty1 = double(high1) / std::max(1, int(gate1->y.size()));
  QVERIFY2(duty1 > 0.5, qPrintable(QStringLiteral("占空比 %1").arg(duty1)));

  // 2) VCC 过压：28 V 钳位，不会跟着电源一路爬到 300 V
  QString error2;
  const auto pair2 = measure(build(300.0), &error2);
  QVERIFY2(pair2.second.ok, qPrintable(error2));
  const Signal * vcc2 = pair2.second.signal(
                          QStringLiteral("V(%1)").arg(pair2.first.nodeOf(2, 4)));
  QVERIFY(vcc2);
  QVERIFY2(vcc2->y.last() > 25.0 && vcc2->y.last() < 31.0,
           qPrintable(QStringLiteral("VCC = %1 V").arg(vcc2->y.last())));

  // 3) UVLO：VCC 只有 5 V 时 GATE 一直是低
  QString error3;
  const auto pair3 = measure(build(5.0), &error3);
  QVERIFY2(pair3.second.ok, qPrintable(error3));
  const Signal * gate3 = pair3.second.signal(
                           QStringLiteral("V(%1)").arg(pair3.first.nodeOf(2, 5)));
  QVERIFY(gate3);
  for(double y : gate3->y)
    QVERIFY2(y < 1.0, qPrintable(QStringLiteral("UVLO 期间 GATE = %1 V").arg(y)));
}

void CoreMagneticTest::switchingControllerSuggestsFineStep()
{
  // 65 kHz 的开关控制器要求步长 ≤ 1/(f·20) ≈ 0.77 µs，
  // 否则每个开关周期都被跨过去、波形算成直流
  Circuit c;
  Component ctl;
  ctl.id = 1;
  ctl.type = ComponentType::Ob2362;
  ctl.pos = QPointF(100, 100);
  ctl.refdes = QStringLiteral("U1");
  ctl.frequency = 65000.0;
  c.components.append(ctl);
  const double suggested = c.suggestedMaxStep();
  QVERIFY2(suggested > 0.0 && suggested < 1e-6,
           qPrintable(QStringLiteral("suggested = %1 s").arg(suggested)));

  // 同时有 50 Hz 正弦时，仍以快的那个为准
  Component src;
  src.id = 2;
  src.type = ComponentType::VoltageSource;
  src.pos = QPointF(200, 100);
  src.refdes = QStringLiteral("V1");
  src.function = SourceFunction::Sine;
  src.frequency = 50.0;
  c.components.append(src);
  QCOMPARE(c.suggestedMaxStep(), suggested);
}

void CoreMagneticTest::tl431RegulatesToReference()
{
  // 5 V 经 1 kΩ 接阴极，REF 与阴极相连（2.5 V 基准的典型接法），阳极接地：
  // 稳压后阴极约 2.5 V，电阻上的电流约 (5 − 2.5)/1k = 2.5 mA
  auto build = [](bool refTied) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(60, 300);
    v.rotation = 90;
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Constant;
    v.dcValue = 5.0;
    c.components.append(v);

    Component r;
    r.id = 2;
    r.type = ComponentType::Resistor;
    r.pos = QPointF(180, 200);
    r.refdes = QStringLiteral("R1");
    r.value = 1000.0;
    c.components.append(r);

    Component tl;
    tl.id = 3;
    tl.type = ComponentType::Tl431;
    tl.pos = QPointF(320, 300);
    tl.refdes = QStringLiteral("VR1");
    tl.value = 2.495;
    c.components.append(tl);

    Component g;
    g.id = 4;
    g.type = ComponentType::Ground;
    g.pos = QPointF(320, 400);
    g.refdes = QStringLiteral("GND");
    c.components.append(g);
    Component g2 = g;
    g2.id = 5;
    g2.pos = QPointF(60, 400);
    c.components.append(g2);

    // V1 → R1 → 阴极（上端，引脚 2）；阳极（下端，引脚 1）→ 地
    c.wires.append(Wire{{QPointF(60, 270), QPointF(60, 200), QPointF(150, 200)}});
    c.wires.append(Wire{{QPointF(210, 200), QPointF(320, 200), QPointF(320, 270)}});
    c.wires.append(Wire{{QPointF(320, 330), QPointF(320, 400)}});
    c.wires.append(Wire{{QPointF(60, 330), QPointF(60, 400)}});
    if(refTied)  // REF（左侧引脚）绕上去接阴极
      c.wires.append(Wire{{QPointF(290, 300), QPointF(290, 270), QPointF(320, 270)}});
    return c;
  };

  auto cathode = [](const Circuit & c) {
    const Netlist net = c.buildNetlist();
    if(!net.valid)
      return -1.0;
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 1e-4;
    tr.tStep = 1e-5;
    const SimulationResult r = Simulator::run(c, tr);
    if(!r.ok)
      return -1.0;
    const Signal * v = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(3, 2)));
    return v ? v->y.last() : -1.0;
  };

  // REF 接阴极：稳压到基准电压附近
  const double regulated = cathode(build(true));
  QVERIFY2(regulated > 2.2 && regulated < 2.8, qPrintable(QString::number(regulated)));

  // REF 悬空（这里接不到基准）：分流管不导通，阴极被拉到 5 V
  const double off = cathode(build(false));
  QVERIFY2(off > 4.5, qPrintable(QString::number(off)));
}

int main(int argc, char ** argv)
{
  QCoreApplication app(argc, argv);
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言里的提示文案是中文
  CoreMagneticTest tc;
  return QTest::qExec(&tc, argc, argv);
}

#include "test_core_magnetic.moc"
