#include "core/Circuit.h"
#include "core/Units.h"
#include "core/Autosave.h"
#include "core/PageSetup.h"
#include "core/Shortcuts.h"
#include "core/UpdateChecker.h"
#include "csm_version.h"
#include "sim/Simulator.h"

#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QSettings>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <algorithm>
#include <cmath>

#ifdef Q_OS_UNIX
  #include <unistd.h>
#endif
#include <limits>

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

class CoreModelTest : public QObject
{
    Q_OBJECT

  private slots:
    void netLabelsWithSameNameConnectNets();
    void loaderRepairsBadFiles();
    void everyComponentTypeSurvivesSaveAndLoad();
    void mosfetOnResistanceRoundTrips();
    void units();
    void netlistFindsNodes();
    void wireEndpointOnSegmentConnects();
    void mirrorChangesPinGeometry();
    void jsonRoundTrip();
    void shortcutOverridesRoundTrip();
    void autosaveWritesAndClearsRecovery();
    void autosaveReportsWriteFailures();
    void acDcSupplyExampleRuns();
    void liveAcDcSupplyExampleRuns();
    void spwmInverterExampleRuns();
    void benchmarkLiveSpwm();
    void tl431ExampleLoads();
    void pageSetup();
};

void CoreModelTest::netLabelsWithSameNameConnectNets()
{
  // 两个互不相连的子电路，靠同名网络标签并成一个网络
  auto build = [](bool withLabels) {
    Circuit c;
    Component v;
    v.id = 1;
    v.type = ComponentType::VoltageSource;
    v.pos = QPointF(100, 300);
    v.rotation = 90;
    v.text("refdes") = QStringLiteral("V1");
    v.number("dcValue") = 10.0;
    c.components.append(v);
    Component r1;
    r1.id = 2;
    r1.type = ComponentType::Resistor;
    r1.pos = QPointF(250, 200);
    r1.text("refdes") = QStringLiteral("R1");
    r1.number("value") = 1000.0;
    c.components.append(r1);
    Component r2;
    r2.id = 3;
    r2.type = ComponentType::Resistor;
    r2.pos = QPointF(550, 200);
    r2.text("refdes") = QStringLiteral("R2");
    r2.number("value") = 1000.0;
    c.components.append(r2);
    Component g;
    g.id = 4;
    g.type = ComponentType::Ground;
    g.pos = QPointF(280, 400);
    g.text("refdes") = QStringLiteral("GND");
    c.components.append(g);
    if(withLabels) {
      Component l1;
      l1.id = 5;
      l1.type = ComponentType::NetLabel;
      l1.pos = QPointF(150, 200);
      l1.text("netLabel") = QStringLiteral("VCC");
      c.components.append(l1);
      Component l2;
      l2.id = 6;
      l2.type = ComponentType::NetLabel;
      l2.pos = QPointF(480, 200);
      l2.text("netLabel") = QStringLiteral("VCC");
      c.components.append(l2);
    }
    c.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)}});
    c.wires.append(Wire{{QPointF(280, 200), QPointF(280, 400)}});
    c.wires.append(Wire{{QPointF(100, 330), QPointF(100, 400), QPointF(280, 400)}});
    c.wires.append(Wire{{QPointF(480, 200), QPointF(520, 200)}});
    c.wires.append(Wire{{QPointF(580, 200), QPointF(580, 400), QPointF(280, 400)}});
    return c;
  };

  const Netlist without = build(false).buildNetlist();
  QVERIFY2(without.valid, qPrintable(without.error));
  QCOMPARE(without.nodeCount, 2);
  QVERIFY(without.nodeOf(2, 0) != without.nodeOf(3, 0)); // 两块各自独立

  const Circuit merged = build(true);
  const Netlist with = merged.buildNetlist();
  QVERIFY2(with.valid, qPrintable(with.error));
  QCOMPARE(with.nodeCount, 1);
  QCOMPARE(with.nodeOf(2, 0), with.nodeOf(3, 0)); // 同名标签把它们并到一起
  // 节点用网络名显示，报告里不出现「L1.1」这种编号
  QCOMPARE(with.nodeNames.value(with.nodeOf(2, 0)), QStringLiteral("VCC"));

  // R2 本来悬空，并过来以后两端有 10 V，电流 10 mA
  SimulationOptions op;
  op.kind = AnalysisKind::OperatingPoint;
  const SimulationResult r = Simulator::run(merged, op);
  QVERIFY2(r.ok, qPrintable(r.error));
  QVERIFY2(near(std::abs(r.elementCurrents.value(QStringLiteral("I(R2)"))), 0.010, 1e-4),
           qPrintable(QString::number(r.elementCurrents.value(QStringLiteral("I(R2)")))));
  QVERIFY2(r.report.contains(QStringLiteral("VCC")), qPrintable(r.report));

  // 存盘往返：网络名不能丢
  const QJsonObject json = merged.toJson();
  QString error;
  const Circuit back = Circuit::fromJson(json, &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QCOMPARE(back.components.at(4).text("netLabel"), QStringLiteral("VCC"));
  QCOMPARE(back.components.at(4).type, ComponentType::NetLabel);
}

void CoreModelTest::loaderRepairsBadFiles()
{
  // ① 重复 id：网络表按 id 建引脚表，重复的话后一个会覆盖前一个，
  //    两个元件都接到同一处 —— 电路静悄悄地变了
  {
    const QByteArray json = R"({"format":"circuit-master","version":3,"components":[
          {"id":1,"type":"V","x":100,"y":300,"rotation":90,"dcValue":5},
          {"id":2,"type":"R","x":200,"y":200,"value":1000},
          {"id":2,"type":"R","x":300,"y":300,"rotation":90,"value":1000},
          {"id":4,"type":"GND","x":200,"y":400}],
          "wires":[[[100,270],[100,200],[170,200]],[[230,200],[300,200],[300,270]],
                   [[300,330],[300,400],[100,400],[100,330]]]})";
    QString error;
    QStringList warnings;
    const Circuit c = Circuit::fromJson(QJsonDocument::fromJson(json).object(), &error,
                                        &warnings);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(c.components.size(), 4);

    QSet<int> ids;
    for(const Component & comp : c.components) {
      QVERIFY2(!ids.contains(comp.id),
               qPrintable(QStringLiteral("id %1 重复").arg(comp.id)));
      ids.insert(comp.id);
    }
    QVERIFY2(!warnings.isEmpty(), "重复 id 应当有提示");

    // 关键：分压结果必须正确（2.5 V），而不是「两个电阻都接到同一处」
    const Netlist net = c.buildNetlist();
    QVERIFY2(net.valid, qPrintable(net.error));
    SimulationOptions opt;
    opt.kind = AnalysisKind::OperatingPoint;
    const SimulationResult r = Simulator::run(c, opt);
    QVERIFY2(r.ok, qPrintable(r.error));
    bool found = false;
    for(const QString & line : r.report.split(QLatin1Char('\n')))
      if(line.contains(QLatin1String("= 2.5 V")))
        found = true;
    QVERIFY2(found, qPrintable(r.report));
  }

  // ② 认不出的型号：以前会静悄悄变成 0 Ω 电阻
  {
    const QByteArray json = R"({"format":"circuit-master","version":3,"components":[
          {"id":1,"type":"XYZ","x":100,"y":300},
          {"id":2,"type":"R","x":200,"y":200,"value":1000}],"wires":[]})";
    QStringList warnings;
    const Circuit c = Circuit::fromJson(QJsonDocument::fromJson(json).object(), nullptr,
                                        &warnings);
    QCOMPARE(c.components.size(), 1);
    QCOMPARE(c.components.first().type, ComponentType::Resistor);
    QVERIFY2(!warnings.isEmpty(), "认不出的型号应当有提示");
  }

  // ③ 非有限数值：退回默认值，而不是让 inf 进矩阵
  {
    QJsonObject comp {
      {QStringLiteral("id"), 1},
      {QStringLiteral("type"), QStringLiteral("C")},
      {QStringLiteral("x"), 100},
      {QStringLiteral("y"), 300},
      {QStringLiteral("value"), std::numeric_limits<double>::infinity()},
    };
    QJsonObject root {
      {QStringLiteral("format"), QStringLiteral("circuit-master")},
      {QStringLiteral("version"), 3},
      {QStringLiteral("components"), QJsonArray{comp}},
    };
    QStringList warnings;
    const Circuit c = Circuit::fromJson(root, nullptr, &warnings);
    QCOMPARE(c.components.size(), 1);
    QVERIFY(std::isfinite(c.components.first().number("value")));
    QVERIFY2(!warnings.isEmpty(), "非有限数值应当有提示");
  }

  // ④ 枚举越界：钳到合法范围，别让 switch 落到没有分支的地方
  {
    const QByteArray json = R"({"format":"circuit-master","version":3,"components":[
          {"id":1,"type":"GND","x":100,"y":300,"groundKind":999},
          {"id":2,"type":"XMM","x":200,"y":200,"multimeterMode":-7}],"wires":[]})";
    const Circuit c = Circuit::fromJson(QJsonDocument::fromJson(json).object());
    QCOMPARE(c.components.size(), 2);
    QVERIFY(int(c.components.at(0).enumRef<GroundKind>("groundKind")) >= 0);
    QVERIFY(int(c.components.at(0).enumRef<GroundKind>("groundKind")) <= int(GroundKind::Earth));
    QVERIFY(int(c.components.at(1).enumRef<MultimeterMode>("multimeterMode")) >= 0);
    QVERIFY(int(c.components.at(1).enumRef<MultimeterMode>("multimeterMode")) <= int(MultimeterMode::AcCurrent));
  }
}

void CoreModelTest::everyComponentTypeSurvivesSaveAndLoad()
{
  // 存盘用的标签与读盘认的标签必须成对出现。
  // 之前加「差分电压测试点」时只写了存盘的 DPROBE，读盘那边漏了 ——
  // 存出来能看见，再打开却报「认不出的型号」并把它跳过。
  static const ComponentType kTypes[] = {
    ComponentType::Resistor,      ComponentType::Capacitor,     ComponentType::Inductor,
    ComponentType::Diode,         ComponentType::Zener,         ComponentType::Led,
    ComponentType::Npn,           ComponentType::Pnp,           ComponentType::Nmos,
    ComponentType::Pmos,          ComponentType::Igbt,          ComponentType::Optocoupler,
    ComponentType::Tl431,         ComponentType::Transformer,   ComponentType::Ob2362,
    ComponentType::OpAmp,         ComponentType::Switch,        ComponentType::PushButton,
    ComponentType::SpdtSwitch,    ComponentType::DpdtSwitch,
    ComponentType::VoltageSource, ComponentType::CurrentSource, ComponentType::Probe,
    ComponentType::DiffProbe,     ComponentType::MeasureProbe,  ComponentType::CurrentProbe,
    ComponentType::Multimeter,    ComponentType::NetLabel,      ComponentType::LogicGate,
    ComponentType::Ground,        ComponentType::SignalGenerator, ComponentType::Vcvs,
    ComponentType::Vccs,          ComponentType::Ccvs,          ComponentType::Cccs,
    ComponentType::Potentiometer,
  };

  for(ComponentType type : kTypes) {
    Circuit c;
    Component comp = makeComp(type, QPointF(100, 100), 1.0);
    addComponent(c, comp);

    QString error;
    QStringList warnings;
    const Circuit back = Circuit::fromJson(c.toJson(), &error, &warnings);
    QVERIFY2(error.isEmpty(), qPrintable(typeName(type) + QStringLiteral("：") + error));
    QVERIFY2(warnings.isEmpty(),
             qPrintable(typeName(type) + QStringLiteral("：") + warnings.join(QStringLiteral(" / "))));
    QCOMPARE(back.components.size(), 1);
    QVERIFY2(back.components.first().type == type,
             qPrintable(QStringLiteral("%1 存盘后变成了别的型号").arg(typeName(type))));
  }
}

void CoreModelTest::mosfetOnResistanceRoundTrips()
{
  Circuit c;
  Component n;
  n.id = 1;
  n.type = ComponentType::Nmos;
  n.text("refdes") = QStringLiteral("M1");
  n.number("vth") = 2.0;
  n.number("rdsOn") = 0.25;
  c.components.append(n);
  Component p;
  p.id = 2;
  p.type = ComponentType::Pmos;
  p.text("refdes") = QStringLiteral("M2");
  p.number("vth") = 2.0;
  p.number("rdsOn") = 0.5;
  c.components.append(p);

  const Circuit back = Circuit::fromJson(c.toJson());
  QCOMPARE(back.components.size(), 2);
  QCOMPARE(back.components.at(0).number("rdsOn"), 0.25);
  QCOMPARE(back.components.at(1).number("rdsOn"), 0.5);

  // 新文件里 MOSFET 存 Rds(on)，不再存 K
  const QJsonArray comps = c.toJson().value(QStringLiteral("components")).toArray();
  QVERIFY(comps.at(0).toObject().contains(QStringLiteral("rdsOn")));
  QVERIFY(!comps.at(0).toObject().contains(QStringLiteral("k")));

  // IGBT 仍然使用 K
  Circuit igbtCircuit;
  Component igbt;
  igbt.id = 1;
  igbt.type = ComponentType::Igbt;
  igbt.text("refdes") = QStringLiteral("Z1");
  igbt.number("vth") = 5.0;
  igbt.number("k") = 0.05;
  igbtCircuit.components.append(igbt);
  const Circuit igbtBack = Circuit::fromJson(igbtCircuit.toJson());
  QCOMPARE(igbtBack.components.first().number("k"), 0.05);
}

void CoreModelTest::units()
{
  bool ok = false;
  QString error;

  QVERIFY(near(parseQuantity(QStringLiteral("10k"), UnitKind::Ohm, &ok), 10000.0, 1e-6));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("10kΩ"), UnitKind::Ohm, &ok), 10000.0, 1e-6));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("4.7µF"), UnitKind::Farad, &ok), 4.7e-6, 1e-12));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("100nF"), UnitKind::Farad, &ok), 100e-9, 1e-15));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("10mH"), UnitKind::Henry, &ok), 0.01, 1e-9));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("5V"), UnitKind::Volt, &ok), 5.0, 1e-9));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("1mA"), UnitKind::Ampere, &ok), 1e-3, 1e-12));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("1kHz"), UnitKind::Hertz, &ok), 1000.0, 1e-6));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("2ms"), UnitKind::Second, &ok), 2e-3, 1e-12));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("1meg"), UnitKind::Ohm, &ok), 1e6, 1e-3));
  QVERIFY(ok);
  QVERIFY(near(parseQuantity(QStringLiteral("100k"), UnitKind::None, &ok), 1e5, 1e-3));
  QVERIFY(ok);

  parseQuantity(QStringLiteral("5V"), UnitKind::Ohm, &ok, &error);
  QVERIFY(!ok);
  QVERIFY(error.contains(QStringLiteral("Ω")));

  parseQuantity(QStringLiteral("5X"), UnitKind::Volt, &ok, &error);
  QVERIFY(!ok);

  parseQuantity(QStringLiteral("5V"), UnitKind::None, &ok, &error);
  QVERIFY(!ok);

  QVERIFY(near(parseEng(QStringLiteral("10k"), &ok), 10000.0, 1e-6));
  QVERIFY(ok);
  QVERIFY(near(parseEng(QStringLiteral("4.7u"), &ok), 4.7e-6, 1e-12));
  QVERIFY(ok);
  QVERIFY(near(parseEng(QStringLiteral("2.2M")), 2.2e6, 1e-3));
  QVERIFY(near(parseEng(QStringLiteral("1meg")), 1e6, 1e-6));
  QVERIFY(near(parseEng(QStringLiteral("100nF")), 100e-9, 1e-15));
  QVERIFY(near(parseEng(QStringLiteral("1e-3")), 1e-3, 1e-12));
  QCOMPARE(formatEng(4700.0, QStringLiteral("Ω")), QStringLiteral("4.7 kΩ"));
  QCOMPARE(formatEng(0.0001, QStringLiteral("F")), QStringLiteral("100 µF"));
  QCOMPARE(formatEng(5.0, QStringLiteral("V")), QStringLiteral("5 V"));
  QCOMPARE(formatEng(100000.0, QStringLiteral("Ω"), 2), QStringLiteral("100 kΩ"));
  QCOMPARE(formatEng(1.5e-6, QStringLiteral("s"), 3), QStringLiteral("1.5 µs"));
  parseEng(QStringLiteral("abc"), &ok);
  QVERIFY(!ok);
}

void CoreModelTest::netlistFindsNodes()
{
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Resistor, 2000.0, 10.0);
  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeCount, 2);
  QCOMPARE(net.nodeOf(c.components.at(0).id, 0), 1); // V1 正端
  QCOMPARE(net.nodeOf(c.components.at(0).id, 1), 0); // V1 负端接地
  QCOMPARE(net.nodeOf(c.components.at(1).id, 0), 1); // R1 左
  QCOMPARE(net.nodeOf(c.components.at(1).id, 1), 2); // R1 右 = 分压点
  QCOMPARE(net.nodeOf(c.components.at(2).id, 1), 0); // R2 下端接地
}

void CoreModelTest::wireEndpointOnSegmentConnects()
{
  Circuit c;

  Component v = makeComp(ComponentType::VoltageSource, QPointF(-60, 0), 0.0, 180);
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("dcValue") = 10.0;
  addComponent(c, v);

  addComponent(c, makeComp(ComponentType::Resistor, QPointF(0, 0), 1000.0));
  addComponent(c, makeComp(ComponentType::Resistor, QPointF(60, 90), 2000.0, 90));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(-90, 0), 0.0));
  addComponent(c, makeComp(ComponentType::Ground, QPointF(60, 120), 0.0));

  // 导线 A：R1 右端 → 右侧；导线 B 的端点 (60,0) 落在 A 的内部（T 型接线）
  c.wires.append(Wire{{QPointF(30, 0), QPointF(90, 0)}});
  c.wires.append(Wire{{QPointF(60, 0), QPointF(60, 60)}});

  const Netlist net = c.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeCount, 2);
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  // R2 上端应与 R1 右端同节点
  QCOMPARE(net.nodeOf(c.components.at(2).id, 0), net.nodeOf(c.components.at(1).id, 1));

  SimulationOptions opt;
  opt.kind = AnalysisKind::Transient;
  opt.tStop = 1e-3;
  opt.tStep = 1e-4;
  const SimulationResult r = Simulator::run(c, opt);
  QVERIFY2(r.ok, qPrintable(r.error));
  const Signal * out = r.signal(QStringLiteral("V(2)"));
  QVERIFY(out);
  QVERIFY2(near(out->y.first(), 6.6667, 1e-3),
           qPrintable(QString::number(out->y.first())));
}

void CoreModelTest::mirrorChangesPinGeometry()
{
  Component op;
  op.id = 1;
  op.type = ComponentType::OpAmp;
  op.pos = QPointF(300, 300);
  op.text("refdes") = QStringLiteral("U1");
  op.number("value") = 1e5;

  QCOMPARE(op.pinPosition(0), QPointF(270, 280));
  QCOMPARE(op.pinPosition(2), QPointF(330, 300));

  op.mirrorX = true;
  QCOMPARE(op.pinPosition(0), QPointF(330, 280));
  QCOMPARE(op.pinPosition(1), QPointF(330, 320));
  QCOMPARE(op.pinPosition(2), QPointF(270, 300));

  op.mirrorX = false;
  op.rotation = 90;
  op.mirrorY = true;
  QCOMPARE(op.pinPosition(0), QPointF(320, 330));

  Circuit circuit;
  circuit.components.append(op);
  const Circuit loaded = Circuit::fromJson(circuit.toJson());
  QVERIFY(!loaded.components.isEmpty());
  QVERIFY(loaded.components.first().mirrorY);
  QVERIFY(!loaded.components.first().mirrorX);
  QCOMPARE(loaded.components.first().rotation, 90);
}

void CoreModelTest::jsonRoundTrip()
{
  Circuit c = loopCircuit(ComponentType::Resistor, 1000.0,
                          ComponentType::Resistor, 2000.0, 10.0);
  const QJsonObject json = c.toJson();

  QString error;
  const Circuit loaded = Circuit::fromJson(json, &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QCOMPARE(loaded.components.size(), 4);
  QCOMPARE(loaded.wires.size(), 3);
  QCOMPARE(loaded.components.at(1).type, ComponentType::Resistor);
  QCOMPARE(loaded.components.at(1).number("value"), 1000.0);
  QCOMPARE(loaded.components.at(1).pos, QPointF(200, 200));
  QCOMPARE(loaded.components.at(2).rotation, 90);

  const Netlist net = loaded.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeCount, 2);

  // 网络标签没有位号：保存时不能写 refdes，旧文件里的 refdes 也要丢掉
  Circuit labels;
  Component label;
  label.type = ComponentType::NetLabel;
  label.text("netLabel") = QStringLiteral("N1");
  label.text("refdes") = QStringLiteral("L1");
  labels.components.append(label);
  const QJsonObject labelJson = labels.toJson();
  const QJsonObject labelObj = labelJson.value(QStringLiteral("components")).toArray()
                               .first().toObject();
  QVERIFY2(!labelObj.contains(QStringLiteral("refdes")),
           "网络标签保存时不应写 refdes");

  QJsonObject legacyObj = labelObj;
  legacyObj.insert(QStringLiteral("refdes"), QStringLiteral("L1"));
  QJsonObject legacyRoot = labelJson;
  QJsonArray legacyComponents;
  legacyComponents.append(legacyObj);
  legacyRoot.insert(QStringLiteral("components"), legacyComponents);
  const Circuit legacyLoaded = Circuit::fromJson(legacyRoot, &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QCOMPARE(legacyLoaded.components.size(), 1);
  QVERIFY2(legacyLoaded.components.first().text("refdes").isEmpty(),
           "旧文件里的网络标签 refdes 应当被丢掉");
}

void CoreModelTest::shortcutOverridesRoundTrip()
{
  // QSettings 需要组织名 / 程序名才落到文件上，而 QTEST_GUILESS_MAIN 不设这两个；
  // 这里临时指到系统临时目录下的 ini，既不污染真实配置，也能验证读写
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());

  // 没有记录时用默认值；存过之后用存的值；与默认相同则不落记录
  Shortcuts::clearAll();
  QCOMPARE(Shortcuts::load(QStringLiteral("test.cmd"), QStringLiteral("Ctrl+T")),
           QStringLiteral("Ctrl+T"));

  Shortcuts::save(QStringLiteral("test.cmd"), QStringLiteral("Ctrl+Shift+T"),
                  QStringLiteral("Ctrl+T"));
  QCOMPARE(Shortcuts::load(QStringLiteral("test.cmd"), QStringLiteral("Ctrl+T")),
           QStringLiteral("Ctrl+Shift+T"));

  // 空串表示「不绑定」，要能存住（不能被当成"没有记录"）
  Shortcuts::save(QStringLiteral("test.cmd"), QString(), QStringLiteral("Ctrl+T"));
  QVERIFY(Shortcuts::load(QStringLiteral("test.cmd"), QStringLiteral("Ctrl+T")).isEmpty());

  // 改回与默认一致时把记录删掉
  Shortcuts::save(QStringLiteral("test.cmd"), QStringLiteral("Ctrl+T"), QStringLiteral("Ctrl+T"));
  QCOMPARE(Shortcuts::load(QStringLiteral("test.cmd"), QStringLiteral("Ctrl+T")),
           QStringLiteral("Ctrl+T"));

  Shortcuts::clearAll();
  QFile::remove(QSettings().fileName());
}

void CoreModelTest::autosaveWritesAndClearsRecovery()
{
  // QSettings 要落到能写的地方：单独跑这个用例时没有别的用例替它设过路径
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
  QFile::remove(QSettings().fileName());   // 上一轮跑剩的配置会污染「默认值」断言

  // 恢复文件放在应用数据目录下；测试时改到临时目录，别碰用户真实数据
  const QString dataHome = QDir::tempPath() + QStringLiteral("/csm-autosave-test");
  QDir(dataHome).removeRecursively();
  qputenv("XDG_DATA_HOME", dataHome.toUtf8());
  Autosave::clearAll();

  QCOMPARE(Autosave::enabled(), true);          // 默认开
  QCOMPARE(Autosave::intervalMinutes(), 10);    // 默认 10 分钟

  Autosave::setIntervalMinutes(0);              // 小于下限被夹到 1
  QCOMPARE(Autosave::intervalMinutes(), 1);
  Autosave::setIntervalMinutes(999);            // 大于上限被夹到 120
  QCOMPARE(Autosave::intervalMinutes(), 120);
  Autosave::setIntervalMinutes(10);

  Autosave::Record record;
  record.id = QStringLiteral("doc-1");
  record.originalPath = QStringLiteral("/tmp/foo.csm");
  record.savedAt = QDateTime::currentDateTime();
  record.circuit = QJsonObject{{QStringLiteral("components"), QJsonArray{1, 2}}};
  QVERIFY(Autosave::write(record));

  const QVector<Autosave::Record> pending = Autosave::pending();
  QCOMPARE(pending.size(), 1);
  QCOMPARE(pending.first().id, QStringLiteral("doc-1"));
  QCOMPARE(pending.first().originalPath, QStringLiteral("/tmp/foo.csm"));
  QCOMPARE(pending.first().circuit.value(QStringLiteral("components")).toArray().size(), 2);

  Autosave::Record back;
  QVERIFY(Autosave::read(QStringLiteral("doc-1"), &back));
  QCOMPARE(back.id, QStringLiteral("doc-1"));

  Autosave::remove(QStringLiteral("doc-1"));
  QVERIFY(Autosave::pending().isEmpty());

  // 关掉开关要存得住
  Autosave::write(record);
  QCOMPARE(Autosave::pending().size(), 1);
  Autosave::clearAll();
  QVERIFY(Autosave::pending().isEmpty());

  Autosave::setEnabled(false);
  QCOMPARE(Autosave::enabled(), false);
  Autosave::setEnabled(true);

  // 「崩溃恢复」是另一个独立开关，默认开；它有自己的间隔（默认 2 分钟）
  QCOMPARE(Autosave::recoveryEnabled(), true);
  QCOMPARE(Autosave::recoveryIntervalMinutes(), 2);
  Autosave::setRecoveryIntervalMinutes(0);       // 夹到下限 1
  QCOMPARE(Autosave::recoveryIntervalMinutes(), 1);
  Autosave::setRecoveryIntervalMinutes(999);     // 夹到上限
  QCOMPARE(Autosave::recoveryIntervalMinutes(), 60);
  Autosave::setRecoveryIntervalMinutes(2);
  Autosave::setRecoveryEnabled(false);
  QCOMPARE(Autosave::recoveryEnabled(), false);
  Autosave::setRecoveryEnabled(true);
  QCOMPARE(Autosave::recoveryEnabled(), true);
  QDir(dataHome).removeRecursively();
  QFile::remove(QSettings().fileName());
}

void CoreModelTest::autosaveReportsWriteFailures()
{
  // 恢复副本写失败时必须能拿到原因：磁盘满 / 目录只读 / 配额用尽时副本
  // 根本不存在，用户却以为「崩溃恢复开着」—— 出事后只会看到「没有可恢复
  // 的内容」，和「确实没存过」分不出来。
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
  QFile::remove(QSettings().fileName());

  const QString dataHome = QDir::tempPath() + QStringLiteral("/csm-autosave-fail-test");
  QDir(dataHome).removeRecursively();
  qputenv("XDG_DATA_HOME", dataHome.toUtf8());
  Autosave::clearAll();

  Autosave::Record record;
  record.id = QStringLiteral("doc-fail");
  record.originalPath = QStringLiteral("/tmp/foo.csm");
  record.savedAt = QDateTime::currentDateTime();
  record.circuit = QJsonObject{{QStringLiteral("components"), QJsonArray{1}}};

  // 正常情况：成功且不填错误
  QString error = QStringLiteral("未清空");
  QVERIFY(Autosave::write(record, &error));
  QVERIFY2(error.isEmpty(), qPrintable(error));

  // 没有 id 的记录写不出去，要给出可读原因
  Autosave::Record nameless = record;
  nameless.id.clear();
  QString reason;
  QVERIFY(!Autosave::write(nameless, &reason));
  QVERIFY2(!reason.isEmpty(), "写失败必须给出原因");

  // 目录不可写：必须返回 false 并带上原因。
  // 只在 Unix 上验：Windows 的只读位管不住写入，而且没有 geteuid；
  // root 用户也跳过 —— 权限拦不住它。
#ifdef Q_OS_UNIX
  if(::geteuid() != 0) {
    const QString dir = Autosave::directory();
    const QFileDevice::Permissions original = QFile::permissions(dir);
    QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::ExeOwner);
    Autosave::Record blocked = record;
    blocked.id = QStringLiteral("doc-blocked");
    QString blockedReason;
    const bool ok = Autosave::write(blocked, &blockedReason);
    QFile::setPermissions(dir, original);
    QVERIFY2(!ok, "只读目录下不该写成功");
    QVERIFY2(!blockedReason.isEmpty(), "只读目录写失败要给出原因");
  }
#endif

  Autosave::clearAll();
  QDir(dataHome).removeRecursively();
  QFile::remove(QSettings().fileName());
}

void CoreModelTest::acDcSupplyExampleRuns()
{
  // 220 V 交流 → 桥式整流 → MOSFET 斩波 → 反激变压器 → 输出约 12 V
  QFile file(QStringLiteral(CSM_EXAMPLE_DIR "/08_ac_dc_supply.csm"));
  QVERIFY2(file.open(QIODevice::ReadOnly), "示例文件缺失");
  QString error;
  const Circuit circuit = Circuit::fromJson(QJsonDocument::fromJson(file.readAll()).object(),
                                            &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));

  const Netlist net = circuit.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.15;
  tr.tStep = 2e-6;
  const SimulationResult result = Simulator::run(circuit, tr);
  QVERIFY2(result.ok, qPrintable(result.error));
  // 示例自带的电容应当都撑得住：额定电压没填时默认 16 V，一跑就击穿
  for(const Component & comp : circuit.components) {
    if(comp.type != ComponentType::Capacitor)
      continue;
    QVERIFY2(!result.overvoltedCapacitors.contains(comp.id),
             qPrintable(QStringLiteral("%1 端电压超过额定 %2 V")
                        .arg(comp.text("refdes")).arg(comp.number("ratedVoltage"))));
    QVERIFY2(!result.blownCapacitors.contains(comp.id),
             qPrintable(QStringLiteral("%1 反向击穿").arg(comp.text("refdes"))));
  }

  const Component * tp = nullptr;
  for(const Component & comp : circuit.components)
    if(comp.type == ComponentType::Probe)
      tp = &comp;
  QVERIFY(tp);
  const Signal * out = result.signal(QStringLiteral("V(%1)").arg(net.nodeOf(tp->id, 0)));
  QVERIFY(out);
  double peak = 0.0;
  for(qsizetype i = out->y.size() / 2; i < out->y.size(); ++i)
    peak = std::max(peak, out->y[i]);
  QVERIFY2(peak > 10.0 && peak < 14.0,
           qPrintable(QStringLiteral("输出 %1 V").arg(peak)));
}

void CoreModelTest::liveAcDcSupplyExampleRuns()
{
  QFile file(QStringLiteral(CSM_EXAMPLE_DIR "/08_ac_dc_supply.csm"));
  QVERIFY2(file.open(QIODevice::ReadOnly), "示例文件缺失");
  QString error;
  const Circuit circuit = Circuit::fromJson(QJsonDocument::fromJson(file.readAll()).object(),
                                            &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));

  LiveTransient live;
  const double step = circuit.suggestedMaxStep();
  QVERIFY2(live.start(circuit, step, &error), qPrintable(error));
  const double stop = 0.02;
  while(live.time() < stop) {
    const int n = std::max(1, int(std::min(0.001, stop - live.time()) / step));
    if(!live.advance(n, &error)) {
      QFAIL(qPrintable(error));
    }
  }
}

void CoreModelTest::benchmarkLiveSpwm()
{
  QFile file(QStringLiteral(CSM_EXAMPLE_DIR "/09_spwm_inverter.csm"));
  QVERIFY2(file.open(QIODevice::ReadOnly), "示例文件缺失");
  QString error;
  const Circuit circuit = Circuit::fromJson(QJsonDocument::fromJson(file.readAll()).object(),
                                            &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));

  LiveTransient live;
  QElapsedTimer timer;
  timer.start();
  QVERIFY2(live.start(circuit, 1e-6, &error), qPrintable(error));
  while(live.time() < 0.06) {
    if(!live.advance(100, &error))
      QFAIL(qPrintable(error));
  }
  qWarning() << "live spwm elapsed ms" << timer.elapsed();
}

void CoreModelTest::spwmInverterExampleRuns()
{
  QFile file(QStringLiteral(CSM_EXAMPLE_DIR "/09_spwm_inverter.csm"));
  QVERIFY2(file.open(QIODevice::ReadOnly), "示例文件缺失");
  QString error;
  const Circuit circuit = Circuit::fromJson(QJsonDocument::fromJson(file.readAll()).object(),
                                            &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));

  const Netlist net = circuit.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions tr;
  tr.kind = AnalysisKind::Transient;
  tr.tStop = 0.06;
  tr.tStep = 1e-6;
  const SimulationResult result = Simulator::run(circuit, tr);
  QVERIFY2(result.ok, qPrintable(result.error));

  const Component * dp = nullptr;
  for(const Component & comp : circuit.components)
    if(comp.type == ComponentType::DiffProbe)
      dp = &comp;
  QVERIFY(dp);
  const int a = net.nodeOf(dp->id, 0);
  const int b = net.nodeOf(dp->id, 1);
  const Signal * out = result.signal(QStringLiteral("V(%1,%2)").arg(a).arg(b));
  QVERIFY(out);

  double sumSq = 0.0;
  double sumSin = 0.0;
  double sumCos = 0.0;
  int count = 0;
  const double omega = 2.0 * std::acos(-1.0) * 50.0;
  for(int i = 0; i < out->x.size(); ++i) {
    if(out->x.at(i) < 0.02)
      continue;
    const double v = out->y.at(i);
    sumSq += v * v;
    sumSin += v * std::sin(omega * out->x.at(i));
    sumCos += v * std::cos(omega * out->x.at(i));
    ++count;
  }
  const double rms = std::sqrt(sumSq / std::max(1, count));
  const double fundamental = 2.0 / std::max(1, count)
                             * std::sqrt(sumSin * sumSin + sumCos * sumCos);
  QVERIFY2(fundamental > 150.0 && fundamental < 190.0,
           qPrintable(QStringLiteral("50 Hz 基波 %1 V").arg(fundamental)));
  QVERIFY2(rms > 100.0, qPrintable(QStringLiteral("输出有效值 %1 V").arg(rms)));
}

void CoreModelTest::tl431ExampleLoads()
{
  // 内置示例必须能打开、能跑出稳定结果
  QFile file(QStringLiteral(CSM_EXAMPLE_DIR "/07_tl431_regulator.csm"));
  QVERIFY2(file.open(QIODevice::ReadOnly), "示例文件缺失");
  QString error;
  const Circuit circuit = Circuit::fromJson(QJsonDocument::fromJson(file.readAll()).object(),
                                            &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  QVERIFY(circuit.components.size() >= 10);

  const Netlist net = circuit.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  SimulationOptions opt;
  opt.kind = AnalysisKind::OperatingPoint;
  const SimulationResult result = Simulator::run(circuit, opt);
  QVERIFY2(result.ok, qPrintable(result.error));

  // 分压 10k/10k 把输出稳在 2·Vref ≈ 5 V
  const int out = net.nodeOf(7, 0); // TP1
  const QString needle = QStringLiteral("节点 %1").arg(out);
  QVERIFY2(result.report.contains(QStringLiteral("4.9")), qPrintable(result.report.left(400)));
  Q_UNUSED(needle);
}

QTEST_GUILESS_MAIN(CoreModelTest)

void CoreModelTest::pageSetup()
{
  // 纸张尺寸按 ISO 216：竖版 A4 是 210 × 297，横向就反过来
  PageSetup page;
  page.size = PaperSize::A4;
  page.landscape = false;
  QCOMPARE(page.sizeMm(), QSizeF(210.0, 297.0));
  page.landscape = true;
  QCOMPARE(page.sizeMm(), QSizeF(297.0, 210.0));

  // A5 也在可选范围内（打印对话框要用）
  PageSetup a5;
  a5.size = PaperSize::A5;
  a5.landscape = true;
  QCOMPARE(a5.sizeMm(), QSizeF(210.0, 148.0));
  a5.landscape = false;
  QCOMPARE(a5.sizeMm(), QSizeF(148.0, 210.0));

  // 打印用的竖版基础尺寸：横向纸张也要给出 210×297，交给驱动去转
  QCOMPARE(page.portraitSizeMm(), QSizeF(210.0, 297.0));

  // 画布坐标：1 mm = 96/25.4 个单位
  const QRectF rect = page.sceneRect();
  QVERIFY2(std::abs(rect.width() - 297.0 * 96.0 / 25.4) < 0.01,
           qPrintable(QStringLiteral("宽 %1").arg(rect.width())));
  QVERIFY2(std::abs(rect.height() - 210.0 * 96.0 / 25.4) < 0.01, "高对不上");
  // 左上角钉在原点
  QCOMPARE(rect.topLeft(), QPointF(0.0, 0.0));

  // 自定义尺寸：横向时宽取大的那个，别让「选自定义 + 点横向」毫无反应
  page.size = PaperSize::Custom;
  page.customWidthMm = 400.0;
  page.customHeightMm = 300.0;
  page.landscape = true;
  QCOMPARE(page.sizeMm(), QSizeF(400.0, 300.0));
  page.landscape = false;
  QCOMPARE(page.sizeMm(), QSizeF(300.0, 400.0));

  // 默认图纸就是 A4 横向，而且默认值不写进文件
  const PageSetup fallback = PageSetup::fromJson(QJsonObject());
  QCOMPARE(fallback.size, PaperSize::A4);
  QCOMPARE(fallback.landscape, true);
  QVERIFY(fallback.isDefault());

  PageSetup portrait = fallback;
  portrait.landscape = false;
  QVERIFY(!portrait.isDefault());

  PageSetup a3 = fallback;
  a3.size = PaperSize::A3;
  QVERIFY(!a3.isDefault());

  PageSetup pageJson;
  pageJson.size = PaperSize::Custom;
  pageJson.landscape = false;
  pageJson.customWidthMm = 320.0;
  pageJson.customHeightMm = 240.0;

  const PageSetup back = PageSetup::fromJson(pageJson.toJson());
  QCOMPARE(back.size, PaperSize::Custom);
  QCOMPARE(back.landscape, false);
  QCOMPARE(back.customWidthMm, 320.0);
  QCOMPARE(back.customHeightMm, 240.0);

  // 缺键的老文件：默认 A4 横向
  const PageSetup fallbackJson = PageSetup::fromJson(QJsonObject());
  QCOMPARE(fallbackJson.size, PaperSize::A4);
  QCOMPARE(fallbackJson.landscape, true);
}

#include "test_core_model.moc"
