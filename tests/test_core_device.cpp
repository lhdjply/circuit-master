#include "core/Circuit.h"
#include "core/ComponentLibrary.h"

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
  applyBuiltinDefaults(&c);
  c.pos = pos;
  c.number("value") = value;
  c.rotation = rotation;
  return c;
}

void addComponent(Circuit & circuit, Component c)
{
  c.id = circuit.components.size() + 1;
  if(c.text("refdes").isEmpty())
    c.text("refdes") = circuit.nextRefdes(c.type);
  circuit.components.append(c);
}

Circuit loopCircuit(ComponentType typeA, double valueA, ComponentType typeB, double valueB,
                    double sourceValue)
{
  Circuit circuit;

  Component v = makeComp(ComponentType::VoltageSource, QPointF(100, 300), 0.0, 90);
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = sourceValue;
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

class CoreDeviceTest : public QObject
{
    Q_OBJECT

  private slots:
    void bipolarTransistorAmplifies();
    void capacitorFailures();
    void ledForwardVoltage();
    void pnpTransistorMirrorsNpn();
    void optocouplerCouplesLight();
    void mosfetSwitches();
    void pmosConductsWithNegativeGate();
    void igbtConductsAboveThreshold();
    void diode();
    void zener();
    void opAmpPowerPinsLimitSwingToRails();
};

void CoreDeviceTest::bipolarTransistorAmplifies()
{
  // 恒流源向基极注入 10 µA，beta = 100 → 集电极电流 1 mA
  Circuit c;

  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.text("refdes") = QStringLiteral("V1");
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = 12.0;
  c.components.append(v);

  Component rc;
  rc.id = 2;
  rc.type = ComponentType::Resistor;
  rc.pos = QPointF(200, 200);
  rc.text("refdes") = QStringLiteral("RC");
  rc.number("value") = 1000.0;
  c.components.append(rc);

  Component q;
  q.id = 3;
  q.type = ComponentType::Npn;
  q.pos = QPointF(400, 300);
  q.text("refdes") = QStringLiteral("Q1");
  q.number("beta") = 100.0;
  c.components.append(q);

  Component ib;
  ib.id = 4;
  ib.type = ComponentType::CurrentSource;
  ib.pos = QPointF(300, 400);
  ib.text("refdes") = QStringLiteral("IB");
  ib.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  ib.number("dcValue") = 10e-6;
  c.components.append(ib);

  Component g1;
  g1.id = 5;
  g1.type = ComponentType::Ground;
  g1.pos = QPointF(100, 400);
  g1.text("refdes") = QStringLiteral("GND");
  c.components.append(g1);

  Component g2 = g1;
  g2.id = 6;
  g2.pos = QPointF(430, 400);
  c.components.append(g2);

  Component g3 = g1;
  g3.id = 7;
  g3.pos = QPointF(270, 430);
  c.components.append(g3);

  c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(170, 200)}});
  c.wires.append(Wire{{QPointF(230, 200), QPointF(430, 200), QPointF(430, 270)}});
  c.wires.append(Wire{{QPointF(430, 330), QPointF(430, 400)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
  c.wires.append(Wire{{QPointF(270, 400), QPointF(270, 430)}});
  c.wires.append(Wire{{QPointF(330, 400), QPointF(370, 400), QPointF(370, 300)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions opt;
  opt.kind = AnalysisKind::OperatingPoint;
  const SimulationResult r = Simulator::run(c, opt);
  QVERIFY2(r.ok, qPrintable(r.error));

  // 用瞬态取一处稳态读数，便于断言
  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-4;
  tr.tStep = 1e-5;
  const SimulationResult rt = Simulator::run(c, tr);
  QVERIFY2(rt.ok, qPrintable(rt.error));

  const int collector = net.nodeOf(q.id, 0);
  const int base = net.nodeOf(q.id, 1);
  const Signal * vc = rt.signal(QStringLiteral("V(%1)").arg(collector));
  const Signal * vb = rt.signal(QStringLiteral("V(%1)").arg(base));
  QVERIFY(vc && vb);

  // 集电极电压 = 12 − Ic·1kΩ；Ic = beta·Ib = 1 mA → 11 V
  QVERIFY2(near(vc->y.last(), 11.0, 0.2), qPrintable(QString::number(vc->y.last())));
  // 基极-发射极正向导通，约 0.6~0.75 V
  QVERIFY2(vb->y.last() > 0.5 && vb->y.last() < 0.85,
           qPrintable(QString::number(vb->y.last())));
}

void CoreDeviceTest::capacitorFailures()
{
  // 5 V 电源反接在极性电容上：正极接 0 V、负极接 5 V，反向电压 5 V
  auto buildReverse = [](bool reverse) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.text("refdes") = QStringLiteral("V1");
    v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    v.number("dcValue") = 5.0;
    c.components.append(v);

    Component cap;
    cap.id = 2;
    cap.type = ComponentType::Capacitor;
    applyBuiltinDefaults(&cap);
    cap.pos = QPointF(300, 300);
    cap.rotation = 90;
    cap.text("refdes") = QStringLiteral("C1");
    cap.number("value") = 100e-6;
    cap.flag("polarized") = true;
    c.components.append(cap);

    Component g;
    g.id = 3;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 400);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);
    Component g2 = g;
    g2.id = 4;
    g2.pos = QPointF(300, 400);
    c.components.append(g2);

    // 电容竖直放置（rot 90）：引脚 0 在上、引脚 1 在下
    // 反接：5 V 接到引脚 1，引脚 0 接地
    if(reverse) {
      // 5 V → 右侧绕过去接引脚 1（负极）；引脚 0（正极）接地
      c.wires.append(Wire{{
        QPointF(100, 270), QPointF(100, 200), QPointF(380, 200),
        QPointF(380, 330), QPointF(300, 330)
      }});
      c.wires.append(Wire{{
        QPointF(300, 270), QPointF(300, 100), QPointF(60, 100),
        QPointF(60, 400)
      }});
      c.wires.append(Wire{{QPointF(60, 400), QPointF(300, 400)}});
      c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    }
    else {
      c.wires.append(Wire{{
        QPointF(100, 270), QPointF(100, 200), QPointF(300, 200),
        QPointF(300, 270)
      }}); // 5 V 接引脚 0（正极）
      c.wires.append(Wire{{QPointF(300, 330), QPointF(300, 400)}});
      c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    }
    return c;
  };

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-3;
  tr.tStep = 1e-5;

  // 正接：不该击穿
  const SimulationResult ok = Simulator::run(buildReverse(false), tr);
  QVERIFY2(ok.ok, qPrintable(ok.error));
  QVERIFY2(ok.blownCapacitors.isEmpty(), "正接不应报击穿");

  // 反接：应当报击穿，并给出反向电压
  const SimulationResult bad = Simulator::run(buildReverse(true), tr);
  QVERIFY2(bad.ok, qPrintable(bad.error));
  QVERIFY2(bad.blownCapacitors.contains(2), "反接应当被检测到");
  // 记录的是电容端电压（引脚 0 相对引脚 1），反接时为负
  QVERIFY2(bad.blownCapacitors.value(2) < -1.0,
           qPrintable(QString::number(bad.blownCapacitors.value(2))));

  // 非极性电容反接不算击穿
  Circuit plain = buildReverse(true);
  for(Component & comp : plain.components) {
    if(comp.type == ComponentType::Capacitor)
      comp.flag("polarized") = false;
  }
  const SimulationResult none = Simulator::run(plain, tr);
  QVERIFY2(none.ok, qPrintable(none.error));
  QVERIFY2(none.blownCapacitors.isEmpty(), "无极性电容不应报击穿");

  // 电容填了额定电压：端电压（绝对值）超过它就击穿；不填（0）表示不限
  const auto buildRated = [](double sourceVolts, double rating) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.text("refdes") = QStringLiteral("V1");
    v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    v.number("dcValue") = sourceVolts;
    c.components.append(v);

    Component cap;
    cap.id = 2;
    cap.type = ComponentType::Capacitor;
    cap.pos = QPointF(300, 300);
    cap.rotation = 90;
    cap.text("refdes") = QStringLiteral("C1");
    cap.number("value") = 100e-6;
    cap.number("ratedVoltage") = rating;
    c.components.append(cap);

    Component g;
    g.id = 3;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 400);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);
    Component g2 = g;
    g2.id = 4;
    g2.pos = QPointF(300, 400);
    c.components.append(g2);

    // 两端正接：引脚 0（上）连在一起，引脚 1（下）各自接地
    c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(300, 200),
                         QPointF(300, 270)
                        }});
    c.wires.append(Wire{{QPointF(300, 330), QPointF(300, 400)}});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    return c;
  };

  SimulationOptions trRated;
  trRated.kind = AnalysisKind::Transient;
  trRated.tStop = 1e-3;
  trRated.tStep = 1e-5;

  // 20 V 顶在耐压 16 V 的电容上：超压击穿
  const SimulationResult over = Simulator::run(buildRated(20.0, 16.0), trRated);
  QVERIFY2(over.ok, qPrintable(over.error));
  QVERIFY2(over.overvoltedCapacitors.contains(2), "超过额定电压应当被检测到");
  QVERIFY2(over.overvoltedCapacitors.value(2) > 16.0,
           qPrintable(QString::number(over.overvoltedCapacitors.value(2))));
  QVERIFY2(over.blownCapacitors.isEmpty(), "无极性电容正接不该报反接击穿");

  // 10 V 在 16 V 耐压内：不击穿
  const SimulationResult within = Simulator::run(buildRated(10.0, 16.0), trRated);
  QVERIFY2(within.ok, qPrintable(within.error));
  QVERIFY2(within.overvoltedCapacitors.isEmpty(), "没超过额定电压不该击穿");

  // 不填额定电压：不限
  const SimulationResult noneRated = Simulator::run(buildRated(100.0, 0.0), trRated);
  QVERIFY2(noneRated.ok, qPrintable(noneRated.error));
  QVERIFY2(noneRated.overvoltedCapacitors.isEmpty(), "没填额定电压不该报超压");

  // 工作点分析也查
  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult opOver = Simulator::run(buildRated(20.0, 16.0), op);
  QVERIFY2(opOver.ok, qPrintable(opOver.error));
  QVERIFY2(opOver.overvoltedCapacitors.contains(2), "工作点分析也应检出超压");

  // 新放的电容默认额定电压 16 V
  Component defaultCap;
  defaultCap.type = ComponentType::Capacitor;
  applyBuiltinDefaults(&defaultCap);
  QCOMPARE(defaultCap.number("ratedVoltage"), 16.0);

  // 存盘往返：额定电压要跟着文件走（用非默认值验证）
  Circuit saved;
  Component savedCap;
  savedCap.type = ComponentType::Capacitor;
  savedCap.number("ratedVoltage") = 25.0;
  saved.components.append(savedCap);
  const Circuit back = Circuit::fromJson(saved.toJson());
  QCOMPARE(back.components.first().number("ratedVoltage"), 25.0);
}

void CoreDeviceTest::ledForwardVoltage()
{
  // 5 V 电源经 1 kΩ 点亮 LED（Vf = 2 V）：
  // 电流约 (5 − 2)/1k = 3 mA，LED 两端应接近 2 V
  Circuit c;

  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.text("refdes") = QStringLiteral("V1");
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = 5.0;
  c.components.append(v);

  Component r;
  r.id = 2;
  r.type = ComponentType::Resistor;
  r.pos = QPointF(250, 200);
  r.text("refdes") = QStringLiteral("R1");
  r.number("value") = 1000.0;
  c.components.append(r);

  Component led;
  led.id = 3;
  led.type = ComponentType::Led;
  led.pos = QPointF(400, 300);
  led.rotation = 90;
  led.text("refdes") = QStringLiteral("D1");
  led.number("vf") = 2.0;
  c.components.append(led);

  Component g;
  g.id = 4;
  g.type = ComponentType::Ground;
  g.pos = QPointF(100, 400);
  g.text("refdes") = QStringLiteral("GND");
  c.components.append(g);
  Component g2 = g;
  g2.id = 5;
  g2.pos = QPointF(400, 400);
  c.components.append(g2);

  // LED 竖直放置（rot 90）：引脚 0（阳极）在上、引脚 1（阴极）在下接地
  c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)}});
  c.wires.append(Wire{{QPointF(280, 200), QPointF(400, 200), QPointF(400, 270)}});
  c.wires.append(Wire{{QPointF(400, 330), QPointF(400, 400)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-5;
  tr.tStep = 1e-6;
  const SimulationResult r2 = Simulator::run(c, tr);
  QVERIFY2(r2.ok, qPrintable(r2.error));

  const int top = net.nodeOf(led.id, 0); // 阳极
  const Signal * vled = r2.signal(QStringLiteral("V(%1)").arg(top));
  QVERIFY(vled);
  // 正向压降应当落在 1.7~2.4 V（模型按 20 mA 时 2.0 V 标定）
  QVERIFY2(vled->y.last() > 1.7 && vled->y.last() < 2.4,
           qPrintable(QString::number(vled->y.last())));

  // 串联电阻上的压降约为 5 − Vf，电流在 1.5~3.5 mA
  const double current = (5.0 - vled->y.last()) / 1000.0;
  QVERIFY2(current > 1.5e-3 && current < 3.5e-3, qPrintable(QString::number(current)));

  // 界面靠这个电流点亮 LED，直流工作点也要带上元件电流
  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult dc = Simulator::run(c, op);
  QVERIFY(dc.ok);
  const double idc = dc.elementCurrents.value(QStringLiteral("I(D1)"), 0.0);
  QVERIFY2(idc > 1.5e-3 && idc < 3.5e-3, qPrintable(QString::number(idc)));
}

void CoreDeviceTest::pnpTransistorMirrorsNpn()
{
  // PNP：发射极接 +12 V，恒流源从基极抽出 10 µA，集电极经 1 kΩ 到地
  Circuit c;

  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.text("refdes") = QStringLiteral("V1");
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = 12.0;
  c.components.append(v);

  Component rc;
  rc.id = 2;
  rc.type = ComponentType::Resistor;
  rc.pos = QPointF(250, 150);
  rc.text("refdes") = QStringLiteral("RC");
  rc.number("value") = 1000.0;
  c.components.append(rc);

  Component q;
  q.id = 3;
  q.type = ComponentType::Pnp;
  q.pos = QPointF(400, 300);
  q.text("refdes") = QStringLiteral("Q1");
  q.number("beta") = 100.0;
  c.components.append(q);

  Component ib;
  ib.id = 4;
  ib.type = ComponentType::CurrentSource;
  ib.pos = QPointF(300, 400);
  ib.text("refdes") = QStringLiteral("IB");
  ib.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  ib.number("dcValue") = -10e-6; // 负号 = 从基极抽出 10 µA
  c.components.append(ib);

  Component g;
  g.id = 5;
  g.type = ComponentType::Ground;
  g.pos = QPointF(100, 400);
  g.text("refdes") = QStringLiteral("GND");
  c.components.append(g);
  for(const QPointF & pos : {
    QPointF(220, 400), QPointF(270, 430)
  }) {
    Component gg = g;
    gg.id = 6 + static_cast<int>(c.components.size());
    gg.pos = pos;
    c.components.append(gg);
  }

  // 发射极 → 上方电源轨 → V1 正端
  c.wires.append(Wire{{
    QPointF(430, 330), QPointF(500, 330), QPointF(500, 100),
    QPointF(100, 100), QPointF(100, 270)
  }});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
  // 集电极 → 上方 → RC → 地
  c.wires.append(Wire{{QPointF(430, 270), QPointF(430, 150), QPointF(280, 150)}});
  c.wires.append(Wire{{QPointF(220, 150), QPointF(220, 400)}});
  // 基极 → 恒流源 → 地
  c.wires.append(Wire{{QPointF(370, 300), QPointF(330, 300), QPointF(330, 400)}});
  c.wires.append(Wire{{QPointF(270, 400), QPointF(270, 430)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-4;
  tr.tStep = 1e-5;
  const SimulationResult r = Simulator::run(c, tr);
  QVERIFY2(r.ok, qPrintable(r.error));

  const int collector = net.nodeOf(q.id, 0);
  const Signal * vc = r.signal(QStringLiteral("V(%1)").arg(collector));
  QVERIFY(vc);
  // 集电极电流 1 mA 流过 1 kΩ → 约 1 V
  QVERIFY2(vc->y.last() > 0.6 && vc->y.last() < 1.6,
           qPrintable(QString::number(vc->y.last())));
}

void CoreDeviceTest::optocouplerCouplesLight()
{
  // 输入侧：5 V 经 1 kΩ 驱动 LED（Vf≈1.2 V → If≈3.6 mA）
  // 输出侧：10 V 经 1 kΩ 接集电极，CTR=0.5 → Ic≈1.8 mA，Vce≈8.2 V
  auto build = [](double ctr) {
    Circuit c;

    Component vin;
    vin.id = 1;
    vin.type = ComponentType::VoltageSource;
    vin.pos = QPointF(60, 300);
    vin.rotation = 90;
    vin.text("refdes") = QStringLiteral("VIN");
    vin.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    vin.number("dcValue") = 5.0;
    c.components.append(vin);

    Component rin;
    rin.id = 2;
    rin.type = ComponentType::Resistor;
    rin.pos = QPointF(160, 200);
    rin.text("refdes") = QStringLiteral("RIN");
    rin.number("value") = 1000.0;
    c.components.append(rin);

    Component opto;
    opto.id = 3;
    opto.type = ComponentType::Optocoupler;
    opto.pos = QPointF(300, 300);
    opto.text("refdes") = QStringLiteral("U1");
    opto.number("vf") = 1.2;
    opto.number("ctr") = ctr;
    c.components.append(opto);

    Component vcc;
    vcc.id = 4;
    vcc.type = ComponentType::VoltageSource;
    vcc.pos = QPointF(460, 300);
    vcc.rotation = 90;
    vcc.text("refdes") = QStringLiteral("VCC");
    vcc.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    vcc.number("dcValue") = 10.0;
    c.components.append(vcc);

    Component rc;
    rc.id = 5;
    rc.type = ComponentType::Resistor;
    rc.pos = QPointF(400, 200);
    rc.text("refdes") = QStringLiteral("RC");
    rc.number("value") = 1000.0;
    c.components.append(rc);

    Component g;
    g.id = 6;
    g.type = ComponentType::Ground;
    g.pos = QPointF(60, 400);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);
    for(const QPointF & pos : {
      QPointF(150, 400), QPointF(270, 400),
      QPointF(330, 400), QPointF(460, 400)
    }) {
      Component gg = g;
      gg.id = 7 + static_cast<int>(c.components.size());
      gg.pos = pos;
      c.components.append(gg);
    }

    // 输入回路：VIN → RIN → 光耦阳极(引脚0)，阴极(引脚1) → 地
    c.wires.append(Wire{{QPointF(60, 270), QPointF(60, 200), QPointF(130, 200)}});
    c.wires.append(Wire{{QPointF(190, 200), QPointF(270, 200), QPointF(270, 290)}});
    c.wires.append(Wire{{QPointF(60, 330), QPointF(60, 400)}});
    c.wires.append(Wire{{QPointF(270, 310), QPointF(270, 400)}});

    // 输出回路：VCC → RC → 集电极(引脚2，坐标 330,290)，发射极(引脚3) → 地
    c.wires.append(Wire{{QPointF(460, 270), QPointF(460, 200), QPointF(430, 200)}});
    c.wires.append(Wire{{QPointF(370, 200), QPointF(330, 200), QPointF(330, 290)}});
    c.wires.append(Wire{{QPointF(460, 330), QPointF(460, 400)}});
    c.wires.append(Wire{{QPointF(330, 310), QPointF(330, 400)}});
    return c;
  };

  auto collectorVoltage = [](const Circuit & c, int compId) {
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
    // 引脚 2 是输出侧集电极
    const Signal * v = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(compId, 2)));
    return v ? v->y.last() : -1.0;
  };

  // CTR=1：输入约 3.6 mA → 输出约 3.6 mA，Vce ≈ 10 − 3.6 = 6.4 V
  const double vce = collectorVoltage(build(1.0), 3);
  QVERIFY2(vce > 4.0 && vce < 8.5, qPrintable(QString::number(vce)));

  // CTR=0（不导通）：集电极被拉到 VCC
  const double off = collectorVoltage(build(0.0), 3);
  QVERIFY2(off > 9.5, qPrintable(QString::number(off)));

  // CTR 越大，输出电流越大、集电极电压越低（LTV-817 的 C 档是 300%）
  const double strong = collectorVoltage(build(3.0), 3);
  QVERIFY2(strong < vce, qPrintable(QString::number(strong)));

  // 高 CTR 时输出不能把发射极顶到集电极之上（饱和压降要起作用）
  {
    const Circuit sat = build(10.0); // CTR 远超需求，必然饱和
    const Netlist net = sat.buildNetlist();
    QVERIFY2(net.valid, qPrintable(net.error));
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 1e-4;
    tr.tStep = 1e-5;
    const SimulationResult r = Simulator::run(sat, tr);
    QVERIFY2(r.ok, qPrintable(r.error));
    // 节点 0 是地，没有对应信号
    const auto nodeV = [&r, &net](int pin) {
      const int node = net.nodeOf(3, pin);
      if(node == 0)
        return 0.0;
      const Signal * s = r.signal(QStringLiteral("V(%1)").arg(node));
      return s ? s->y.last() : 0.0;
    };
    const double vce = nodeV(2) - nodeV(3);
    QVERIFY2(vce >= -0.01, qPrintable(QStringLiteral("Vce=%1").arg(vce)));
    QVERIFY2(vce <= 0.3, qPrintable(QStringLiteral("Vce=%1").arg(vce))); // 落在饱和区
  }

  // 元件电流必须是物理量级：限幅用错模型时这里会冒出天文数字
  const Circuit c = build(1.0);
  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult dc = Simulator::run(c, op);
  QVERIFY2(dc.ok, qPrintable(dc.error));
  const double ifLed = dc.elementCurrents.value(QStringLiteral("I(U1)"), 0.0);
  QVERIFY2(ifLed > 1e-3 && ifLed < 20e-3, qPrintable(QString::number(ifLed)));
}

void CoreDeviceTest::mosfetSwitches()
{
  // VDD 10 V、漏极电阻 1 kΩ、栅极 5 V；Vth 2 V、Rds(on) 62.5 Ω（10 V 标定）
  Circuit c;

  Component vdd;
  vdd.id = 1;
  vdd.type = ComponentType::VoltageSource;
  vdd.pos = QPointF(100, 300);
  vdd.rotation = 90;
  vdd.text("refdes") = QStringLiteral("VDD");
  vdd.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  vdd.number("dcValue") = 10.0;
  c.components.append(vdd);

  Component vg;
  vg.id = 2;
  vg.type = ComponentType::VoltageSource;
  vg.pos = QPointF(250, 300);
  vg.rotation = 90;
  vg.text("refdes") = QStringLiteral("VG");
  vg.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  vg.number("dcValue") = 5.0;
  c.components.append(vg);

  Component rd;
  rd.id = 3;
  rd.type = ComponentType::Resistor;
  rd.pos = QPointF(400, 200);
  rd.text("refdes") = QStringLiteral("RD");
  rd.number("value") = 1000.0;
  c.components.append(rd);

  Component m;
  m.id = 4;
  m.type = ComponentType::Nmos;
  m.pos = QPointF(500, 300);
  m.text("refdes") = QStringLiteral("M1");
  m.number("vth") = 2.0;
  m.number("rdsOn") = 62.5;
  c.components.append(m);

  Component g1;
  g1.id = 5;
  g1.type = ComponentType::Ground;
  g1.pos = QPointF(100, 400);
  g1.text("refdes") = QStringLiteral("GND");
  c.components.append(g1);
  for(const QPointF & pos : {
    QPointF(250, 400), QPointF(530, 400)
  }) {
    Component g = g1;
    g.id = 6 + static_cast<int>(c.components.size());
    g.pos = pos;
    c.components.append(g);
  }

  // VDD 顶 → 漏极电阻 → 漏极
  c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(370, 200)}});
  c.wires.append(Wire{{QPointF(430, 200), QPointF(530, 200), QPointF(530, 270)}});
  c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
  // 栅极：VG 上端直接拉到栅极引脚
  c.wires.append(Wire{{QPointF(250, 270), QPointF(470, 270), QPointF(470, 300)}});
  c.wires.append(Wire{{QPointF(250, 330), QPointF(250, 400)}});
  // 源极接地
  c.wires.append(Wire{{QPointF(530, 330), QPointF(530, 400)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 1e-5;
  tr.tStep = 1e-6;
  const SimulationResult r = Simulator::run(c, tr);
  QVERIFY2(r.ok, qPrintable(r.error));

  const int drain = net.nodeOf(m.id, 0);
  const Signal * vd = r.signal(QStringLiteral("V(%1)").arg(drain));
  QVERIFY(vd);
  // 与 1 kΩ 分压后漏极电压落在 1–4 V
  QVERIFY2(vd->y.last() > 1.0 && vd->y.last() < 4.0,
           qPrintable(QString::number(vd->y.last())));
}

void CoreDeviceTest::pmosConductsWithNegativeGate()
{
  // PMOS：源极接 +10 V，栅极电压低于源极时导通，漏极经 1 kΩ 到地
  auto build = [](double gateVolts) {
    Circuit c;
    Component vdd;
    vdd.id = 1;
    vdd.type = ComponentType::VoltageSource;
    vdd.pos = QPointF(100, 300);
    vdd.rotation = 90;
    vdd.text("refdes") = QStringLiteral("VDD");
    vdd.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    vdd.number("dcValue") = 10.0;
    c.components.append(vdd);

    Component vg;
    vg.id = 2;
    vg.type = ComponentType::VoltageSource;
    vg.pos = QPointF(250, 300);
    vg.rotation = 90;
    vg.text("refdes") = QStringLiteral("VG");
    vg.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    vg.number("dcValue") = gateVolts;
    c.components.append(vg);

    Component rd;
    rd.id = 3;
    rd.type = ComponentType::Resistor;
    rd.pos = QPointF(400, 150);
    rd.text("refdes") = QStringLiteral("RD");
    rd.number("value") = 1000.0;
    c.components.append(rd);

    Component m;
    m.id = 4;
    m.type = ComponentType::Pmos;
    m.pos = QPointF(500, 300);
    m.text("refdes") = QStringLiteral("M1");
    m.number("vth") = 2.0;
    m.number("rdsOn") = 62.5;
    c.components.append(m);

    Component g;
    g.id = 5;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 400);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);
    for(const QPointF & pos : {
      QPointF(250, 400), QPointF(370, 400)
    }) {
      Component gg = g;
      gg.id = 6 + static_cast<int>(c.components.size());
      gg.pos = pos;
      c.components.append(gg);
    }

    // 电源轨：VDD 正端 → 绕过漏极 → 源极
    c.wires.append(Wire{{
      QPointF(100, 270), QPointF(100, 100), QPointF(560, 100),
      QPointF(560, 330), QPointF(530, 330)
    }});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    // 漏极 → RD → 地
    c.wires.append(Wire{{QPointF(530, 270), QPointF(530, 150), QPointF(430, 150)}});
    c.wires.append(Wire{{QPointF(370, 150), QPointF(370, 400)}});
    // 栅极 → VG → 地
    c.wires.append(Wire{{QPointF(470, 300), QPointF(470, 270), QPointF(250, 270)}});
    c.wires.append(Wire{{QPointF(250, 330), QPointF(250, 400)}});
    return c;
  };

  auto drainVoltage = [](const Circuit & c, int compId) {
    const Netlist net = c.buildNetlist();
    if(!net.valid)
      return -1.0;
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 1e-5;
    tr.tStep = 1e-6;
    const SimulationResult r = Simulator::run(c, tr);
    if(!r.ok)
      return -1.0;
    const Signal * v = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(compId, 0)));
    return v ? v->y.last() : -1.0;
  };

  // 栅极 5 V（Vgs = −5 V，超过 |Vth| = 2 V）→ 导通，漏极被拉高
  const double on = drainVoltage(build(5.0), 4);
  // 栅极 10 V（Vgs = 0）→ 关断，漏极经 RD 落地
  const double off = drainVoltage(build(10.0), 4);
  QVERIFY2(on > 1.0 && on < 10.0, qPrintable(QString::number(on)));
  QVERIFY2(off < 1.0, qPrintable(QString::number(off)));
  QVERIFY2(on > off, "PMOS 应当在栅极电压低于源极时导通");
}

void CoreDeviceTest::igbtConductsAboveThreshold()
{
  auto build = [](double gateVolts) {
    Circuit c;
    Component vcc;
    vcc.id = 1;
    vcc.type = ComponentType::VoltageSource;
    vcc.pos = QPointF(100, 300);
    vcc.rotation = 90;
    vcc.text("refdes") = QStringLiteral("VCC");
    vcc.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    vcc.number("dcValue") = 20.0;
    c.components.append(vcc);

    Component vg;
    vg.id = 2;
    vg.type = ComponentType::VoltageSource;
    vg.pos = QPointF(250, 300);
    vg.rotation = 90;
    vg.text("refdes") = QStringLiteral("VG");
    vg.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    vg.number("dcValue") = gateVolts;
    c.components.append(vg);

    Component rc;
    rc.id = 3;
    rc.type = ComponentType::Resistor;
    rc.pos = QPointF(400, 200);
    rc.text("refdes") = QStringLiteral("RC");
    rc.number("value") = 10.0;
    c.components.append(rc);

    Component z;
    z.id = 4;
    z.type = ComponentType::Igbt;
    z.pos = QPointF(500, 300);
    z.text("refdes") = QStringLiteral("Z1");
    z.number("vth") = 5.0;
    z.number("k") = 0.05;
    z.number("vf") = 0.7;
    c.components.append(z);

    Component g;
    g.id = 5;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 400);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);
    for(const QPointF & pos : {
      QPointF(250, 400), QPointF(530, 400)
    }) {
      Component gg = g;
      gg.id = 6 + static_cast<int>(c.components.size());
      gg.pos = pos;
      c.components.append(gg);
    }

    c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(370, 200)}});
    c.wires.append(Wire{{QPointF(430, 200), QPointF(530, 200), QPointF(530, 270)}});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400)}});
    c.wires.append(Wire{{QPointF(250, 270), QPointF(470, 270), QPointF(470, 300)}});
    c.wires.append(Wire{{QPointF(250, 330), QPointF(250, 400)}});
    c.wires.append(Wire{{QPointF(530, 330), QPointF(530, 400)}});
    return c;
  };

  auto collectorVoltage = [](const Circuit & c, int compId) {
    const Netlist net = c.buildNetlist();
    if(!net.valid)
      return -1.0;
    SimulationOptions tr;
    tr.kind = AnalysisKind::Transient;
    tr.tStop = 1e-5;
    tr.tStep = 1e-6;
    const SimulationResult r = Simulator::run(c, tr);
    if(!r.ok)
      return -1.0;
    const Signal * v = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(compId, 0)));
    return v ? v->y.last() : -1.0;
  };

  // 栅极 10 V > Vth 5 V：导通，集电极被拉到较低电压
  const double on = collectorVoltage(build(10.0), 4);
  // 栅极 0 V：关断，集电极保持 20 V
  const double off = collectorVoltage(build(0.0), 4);
  QVERIFY2(on > 0.0 && on < 18.0, qPrintable(QString::number(on)));
  QVERIFY2(off > 19.0, qPrintable(QString::number(off)));
  QVERIFY2(on < off, "IGBT 应当在高栅压下导通");
}

void CoreDeviceTest::diode()
{
  Circuit c = loopCircuit(ComponentType::Diode, 0.0,
                          ComponentType::Resistor, 1000.0, 0.0);
  Component & v = c.components[0];
  v.enumRef<SourceFunction>("function") = SourceFunction::Sine;
  v.number("amplitude") = 5.0 / std::sqrt(2.0); // 峰值 5.0 V
  v.number("frequency") = 50.0;
  v.number("offset") = 0.0;

  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 0.04;
  opt.tStep = 2e-5;
  const SimulationResult r = Simulator::run(c, opt);
  QVERIFY2(r.ok, qPrintable(r.error));

  const Signal * s = r.signal(QStringLiteral("V(2)"));
  QVERIFY(s);
  double maxV = -1e9;
  double minV = 1e9;
  for(double y : s->y) {
    maxV = std::max(maxV, y);
    minV = std::min(minV, y);
  }
  // 正半周导通时输出约为输入减去二极管压降
  QVERIFY2(maxV > 3.8 && maxV < 5.05, qPrintable(QString::number(maxV)));
  QVERIFY2(minV > -0.2 && minV < 0.1, qPrintable(QString::number(minV)));

  // 半波整流：压降调大，输出峰值就该低一截
  const auto peak = [](double vf) {
    Circuit c = loopCircuit(ComponentType::Diode, 0.0,
                            ComponentType::Resistor, 1000.0, 0.0);
    Component & v = c.components[0];
    v.enumRef<SourceFunction>("function") = SourceFunction::Sine;
    v.number("amplitude") = 5.0 / std::sqrt(2.0);   // 峰值 5 V
    v.number("frequency") = 50.0;
    v.number("offset") = 0.0;
    for(Component & comp : c.components)
      if(comp.type == ComponentType::Diode)
        comp.number("vf") = vf;

    SimulationOptions opt;
    opt.kind = AnalysisKind::Transient;
    opt.tStop = 0.04;
    opt.tStep = 2e-5;
    const SimulationResult r = Simulator::run(c, opt);
    if(!r.ok)
      return -999.0;
    const Signal * s = r.signal(QStringLiteral("V(2)"));
    if(!s)
      return -999.0;
    double hi = -1e30;
    for(double y : s->y)
      hi = std::max(hi, y);
    return hi;
  };

  const double low = peak(0.3);
  const double mid = peak(0.7);
  const double high = peak(1.5);
  QVERIFY2(low > mid && mid > high,
           qPrintable(QStringLiteral("压降越大输出越低：%1 / %2 / %3")
                      .arg(low).arg(mid).arg(high)));
  // 0.7 V 的管子，5 V 峰值输入下输出应在 4.2~4.6 V（20 mA 标定、实际电流更小）
  QVERIFY2(mid > 4.2 && mid < 4.6,
           qPrintable(QStringLiteral("vf = 0.7 时峰值 %1 V").arg(mid)));
  // 压降大约按差值平移
  QVERIFY2(std::abs((mid - high) - 0.8) < 0.35,
           qPrintable(QStringLiteral("0.7→1.5 V 的落差只有 %1 V").arg(mid - high)));
}

namespace
{

/// 稳压管反接：阴极经 1 kΩ 接 supply、阳极接地。返回阴极电压（= 稳压值）
double zenerClampVoltage(double supply, double vz, double vf = 0.7)
{
  Circuit c;
  Component v;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 380);
  v.rotation = 90;
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = supply;
  addComponent(c, v);

  Component z;
  z.type = ComponentType::Zener;
  z.pos = QPointF(300, 300);
  z.number("value") = vz;
  z.number("vf") = vf;
  addComponent(c, z);

  addComponent(c, makeComp(ComponentType::Resistor, QPointF(200, 200), 1000.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(100, 410), 0.0));

  // 引脚 0 = 阳极（左，接地），1 = 阴极（右，经电阻接正）
  c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 200), QPointF(170, 200)}});
  c.wires.append(Wire{{
    QPointF(230, 200), QPointF(280, 200), QPointF(280, 300),
    QPointF(330, 300)
  }});
  c.wires.append(Wire{{
    QPointF(270, 300), QPointF(240, 300), QPointF(240, 420),
    QPointF(100, 420), QPointF(100, 410)
  }});

  const Netlist net = c.buildNetlist();
  if(!net.valid)
    return -999.0;
  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 1e-4;
  opt.tStep = 1e-6;
  const SimulationResult r = Simulator::run(c, opt);
  if(!r.ok)
    return -999.0;
  const Signal * k = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 1)));
  return k && !k->y.isEmpty() ? k->y.last() : -999.0;
}

/// 稳压管正接：阳极经 1 kΩ 接 5 V、阴极接地。返回阳极电压（= 正向压降）
double zenerForwardVoltage(double vz, double vf)
{
  Circuit c;
  Component v;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 380);
  v.rotation = 90;
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = 5.0;
  addComponent(c, v);

  Component z;
  z.type = ComponentType::Zener;
  z.pos = QPointF(300, 300);
  z.number("value") = vz;
  z.number("vf") = vf;
  addComponent(c, z);

  addComponent(c, makeComp(ComponentType::Resistor, QPointF(200, 200), 1000.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(100, 410), 0.0));

  c.wires.append(Wire{{QPointF(100, 350), QPointF(100, 200), QPointF(170, 200)}});
  c.wires.append(Wire{{
    QPointF(230, 200), QPointF(280, 200), QPointF(280, 300),
    QPointF(270, 300)
  }});
  c.wires.append(Wire{{
    QPointF(330, 300), QPointF(360, 300), QPointF(360, 420),
    QPointF(100, 420), QPointF(100, 410)
  }});

  const Netlist net = c.buildNetlist();
  if(!net.valid)
    return -999.0;
  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 1e-4;
  opt.tStep = 1e-6;
  const SimulationResult r = Simulator::run(c, opt);
  if(!r.ok)
    return -999.0;
  const Signal * a = r.signal(QStringLiteral("V(%1)").arg(net.nodeOf(2, 0)));
  return a && !a->y.isEmpty() ? a->y.last() : -999.0;
}

} // namespace

void CoreDeviceTest::zener()
{
  // 没到击穿电压：原样通过
  const double below = zenerClampVoltage(3.0, 5.1);
  QVERIFY2(std::abs(below - 3.0) < 0.05,
           qPrintable(QStringLiteral("3 V 输入 → %1 V").arg(below)));

  // 远超击穿电压：稳在 Vz 附近（软拐点，会略高于 Vz）
  const double clamped = zenerClampVoltage(20.0, 5.1);
  QVERIFY2(clamped > 5.0 && clamped < 5.3,
           qPrintable(QStringLiteral("20 V 输入、Vz=5.1 → %1 V").arg(clamped)));

  // 换档位：3.3 V / 12 V
  const double low = zenerClampVoltage(20.0, 3.3);
  QVERIFY2(low > 3.2 && low < 3.5,
           qPrintable(QStringLiteral("Vz=3.3 → %1 V").arg(low)));
  const double high = zenerClampVoltage(30.0, 12.0);
  QVERIFY2(high > 11.8 && high < 12.3,
           qPrintable(QStringLiteral("Vz=12 → %1 V").arg(high)));

  // 正接时就是一个普通二极管：压降由 vf 决定，与 Vz 无关
  const double thin = zenerForwardVoltage(5.1, 0.3);
  const double normal = zenerForwardVoltage(5.1, 0.7);
  QVERIFY2(normal > thin, qPrintable(QStringLiteral("%1 / %2").arg(thin).arg(normal)));
  QVERIFY2(normal > 0.55 && normal < 0.75,
           qPrintable(QStringLiteral("vf=0.7 时正向压降 %1 V").arg(normal)));

  // Vz 不影响正向
  const double other = zenerForwardVoltage(1.0, 0.7);
  QVERIFY2(std::abs(other - normal) < 0.02, "正向压降不该随 Vz 变");
}

void CoreDeviceTest::opAmpPowerPinsLimitSwingToRails()
{
  // 运放可以选要不要 V+ / V− 引脚。接上之后输出摆幅由实际电源轨决定
  // （各留 kOpampRailHeadroom 余量），不再是属性面板里那两个写死的摆幅。
  const auto follower = [](bool withPowerPins, double inputVolts) {
    Circuit c;
    Component v1;
    v1.id = 1;
    v1.type = ComponentType::VoltageSource;
    v1.pos = QPointF(100, 400);
    v1.rotation = 90;
    v1.text("refdes") = QStringLiteral("V1");
    v1.enumRef<SourceFunction>("function") = SourceFunction::Constant;
    v1.number("dcValue") = inputVolts;
    c.components.append(v1);

    Component op;
    op.id = 2;
    op.type = ComponentType::OpAmp;
    applyBuiltinDefaults(&op);
    op.pos = QPointF(300, 300);
    op.text("refdes") = QStringLiteral("U1");
    op.number("value") = 1e5;
    op.flag("opampPowerPins") = withPowerPins;
    c.components.append(op);

    Component g;
    g.id = 3;
    g.type = ComponentType::Ground;
    g.pos = QPointF(100, 500);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);

    // 输入接到 +IN（引脚 0）
    c.wires.append(Wire{{QPointF(100, 370), QPointF(100, 280), QPointF(270, 280)}});
    c.wires.append(Wire{{QPointF(100, 430), QPointF(100, 500)}});
    // 输出回接到 −IN（引脚 1），构成跟随器
    c.wires.append(Wire{{
      QPointF(330, 300), QPointF(350, 300), QPointF(350, 340),
      QPointF(270, 340), QPointF(270, 320)
    }});

    if(withPowerPins) {
      Component rail;
      rail.id = 4;
      rail.type = ComponentType::VoltageSource;
      rail.pos = QPointF(400, 400);
      rail.rotation = 90;
      rail.text("refdes") = QStringLiteral("VCC");
      rail.enumRef<SourceFunction>("function") = SourceFunction::Constant;
      rail.number("dcValue") = 5.0;
      c.components.append(rail);
      // V+（引脚 3）接 5 V；V−（引脚 4）接地
      c.wires.append(Wire{{QPointF(400, 370), QPointF(400, 270), QPointF(300, 270)}});
      c.wires.append(Wire{{
        QPointF(400, 430), QPointF(400, 500), QPointF(300, 500),
        QPointF(100, 500), QPointF(100, 430)
      }});
      c.wires.append(Wire{{QPointF(300, 330), QPointF(300, 500)}});
    }
    return c;
  };

  // 引脚数：默认三端，勾上电源后五端
  Component plain;
  plain.type = ComponentType::OpAmp;
  QCOMPARE(pinCount(plain), 3);
  plain.flag("opampPowerPins") = true;
  QCOMPARE(pinCount(plain), 5);

  const auto outputOf = [&follower](bool rails, double input) {
    const Circuit c = follower(rails, input);
    const Netlist net = c.buildNetlist();
    if(!net.valid)
      return -1e9;
    // 输出是引脚下标 2（标签里写成 U1.3，1 起算）；再从工作点报告里取它的电压
    const int outNode = net.nodeOf(2, 2);
    if(outNode <= 0)
      return -1e9;
    SimulationOptions opt;
    opt.kind = AnalysisKind::OperatingPoint;
    const SimulationResult r = Simulator::run(c, opt);
    if(!r.ok)
      return -1e9;
    for(const QString & line : r.report.split(QLatin1Char('\n'))) {
      const int eq = line.indexOf(QLatin1Char('='));
      if(eq < 0 || !line.startsWith(QStringLiteral("  ")))
        continue;
      // 行格式：`  <标签左对齐 28> = <数值> V`
      const QString value = line.mid(eq + 1).trimmed();
      if(!value.endsWith(QLatin1String("V")))
        continue;
      // 标签里必须出现这个节点号，否则可能取错行
      const QString label = line.mid(2, eq - 2).trimmed();
      if(!label.contains(QStringLiteral("U1.%1").arg(3)))
        continue;
      bool ok = false;
      const double volts = parseQuantity(value, UnitKind::Volt, &ok, nullptr);
      return ok ? volts : -1e9;
    }
    return -1e9;
  };

  // 没有电源引脚：摆幅用默认 ±15 V，4 V 输入跟得上去
  const double noRails = outputOf(false, 4.0);
  QVERIFY2(noRails > 3.5, qPrintable(QStringLiteral("无电源引脚时输出 %1").arg(noRails)));

  // 有电源引脚、5 V 供电：摆幅上限 = 5 − 1.5 = 3.5 V
  const double withRails = outputOf(true, 4.0);
  QVERIFY2(near(withRails, 5.0 - Component::kOpampRailHeadroom, 0.1),
           qPrintable(QStringLiteral("5 V 供电时输出 %1 V").arg(withRails)));

  // 存盘往返：这个开关要跟着文件走
  Circuit saved;
  Component op;
  op.type = ComponentType::OpAmp;
  op.flag("opampPowerPins") = true;
  saved.components.append(op);
  const Circuit back = Circuit::fromJson(saved.toJson());
  QCOMPARE(back.components.first().flag("opampPowerPins"), true);
}

int main(int argc, char ** argv)
{
  QCoreApplication app(argc, argv);
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言里的提示文案是中文
  CoreDeviceTest tc;
  return QTest::qExec(&tc, argc, argv);
}

#include "test_core_device.moc"
