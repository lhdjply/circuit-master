#include "core/Circuit.h"
#include "core/PageSetup.h"

#include "core/Language.h"
#include "core/Netlist.h"
#include "csm_platform.h"
#include "csm_version.h"
#include "ui/ComponentItem.h"
#include "ui/I18n.h"
#include "ui/MainWindow.h"
#include "ui/MultimeterWindow.h"
#include "ui/PropertyPanel.h"
#include "ui/SchematicScene.h"
#include "ui/PrintPlan.h"
#include "ui/SchematicView.h"
#include "ui/AnnotationItem.h"
#include "ui/Symbols.h"
#include "ui/Theme.h"
#include "ui/UpdateDialog.h"
#include "ui/WaveformWindow.h"
#include "ui/WireItem.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QGraphicsPathItem>
#include <QKeyEvent>
#include <QTextCursor>
#include <QGraphicsSceneMouseEvent>
#include <QLineEdit>
#include <QImage>
#include <QLayout>
#include <QMenu>
#include <QToolBar>
#include <QMouseEvent>
#include <QScrollBar>
#include <QScopedPointer>
#include <QMimeData>
#include <QSet>
#include <QTabWidget>
#include <QtTest/QTest>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QPainter>
#include <QTest>
#include <QTimer>
#include <QWidget>
#include <cmath>
#include <cstdio>

using namespace csm;

class UiWireTest : public QObject
{
    Q_OBJECT

  private slots:
    void initTestCase();
    void selectedWireColoursItsJunction();
    void splitDrawnWiresKeepJunction();
    void crossingJunction();
    void pasteKeepsWiresStraight();
    void snapWiresRepairsSkewedGeometry();
    void pastedWiresSnapToPins();
    void movingComponentDragsItsWires();
    void draggingResistorWithBranches();
    void undoAfterDraggingResistor();
    void draggingAnchoredWireStretchesInsteadOfDetaching();
    void clickingWireHighlightsOnlyThatSegment();
    void tJunctionSegmentSelectsOneSide();
    void tJunctionSequentialDragTrimsBranch();
    void clickingWireKeepsItSelected();
    void drawnWireMergesWithNeighbour();
    void wireCanBeSelectedAndDeleted();
    void dragWireEndpointKeepsOtherEnd();
    void drawWireWithMouse();
    void wireDrawingStaysOrthogonal();
    void wireElbowFollowsMousePath();
    void wireRightClickByStage();
    void wirePreviewTurnsSolidAfterClick();
    void draggingAwayFromATouchingPinAddsAWire();
    void escapeBehavior();
    void draggingAComponentDoesNotPullUnrelatedWires();
    void pinClickWiring();
    void pinHoverShowsCrosshair();
    void bridgeSpanDragKeepsBothEndsConnected();
    void componentDragTrimsOverlappingWire();
    void deletingBranchMergesRemainingCollinearWires();
    void draggingVerticalWireWithPinEndMovesJunctionLive();
    void undoAfterWireMergeRestoresOriginalWires();
    void draggingWireSegmentRefreshesJunctionsLive();
    void draggingHorizontalSegmentSlidesJunctionDot();
    void draggingHorizontalSegmentExtendsVerticalWire();
    void draggingHorizontalSegmentLeavesNoStub();
    void draggingSegmentDownKeepsBranchConnected();
    void multiSelectDragDoesNotPullUnselectedNeighborWires();
    void rotatedLabelHoverIsNotCrosshair();
    void wireOverComponentIsSelectable();
    void deletingWireSegmentKeepsRest();
    void ctrlClickMultiSelect();
    void rubberBandSelectsWireSegments();
    void clickingAnotherWireOrSegmentUpdatesHighlightImmediately();
    void doubleClickWireSelectsWholeWire();
    void draggingRightSegmentExpandsOnlyRightSide();
    void draggingBottomSegmentOnlyMovesVertically();
    void draggingTopRightSegmentCreatesStep();
    void wireToolKeepsCrosshair();
    void wireEndsOnExistingWire();
    void draggingSingleSegmentWireMovesFreely();
    void rubberBandMultiSegmentMovesTogether();
    void draggingWireKeepsConnections();
    void wireOverlapMerge();
    void draggingComponentPullsBranchAndMergesOverlap();
    void pinAtWireCornerShowsJunctionAndPullsBranch();
    void pinCircleCoversWire();
    void gndDragUpDoesNotLeaveStub();
    void gndDragThroughWireKeepsConnection();

  private:

    /// 「波形监控」面板里的动态示波器页
    static WaveformWindow * livePanel(MainWindow & window)
    {
      for(QTabWidget * tabs : window.findChildren<QTabWidget * >()) {
        if(tabs->count() == 2 && tabs->tabText(0) == QStringLiteral("静态波形"))
          return qobject_cast<WaveformWindow * >(tabs->widget(1));
      }
      return nullptr;
    }

    /// 当前标签页对应的画布。
    /// 「新建」「打开」都是开新标签页，而 findChild 拿到的是第一个（可能已在后台），
    /// 所以要按「当前可见的 view」反查它自己的 scene。
    static SchematicScene * currentScene(MainWindow & window)
    {
      SchematicView * view = currentView(window);
      return view ? qobject_cast<SchematicScene *>(view->scene()) : nullptr;
    }

    static SchematicView * currentView(MainWindow & window)
    {
      for(QTabWidget * tabs : window.findChildren<QTabWidget * >()) {
        if(tabs->count() > 0 && tabs->tabText(0) != QStringLiteral("静态波形")) {
          auto * view = qobject_cast<SchematicView *>(tabs->currentWidget());
          if(view)
            return view;
        }
      }
      return nullptr;
    }

    /// 把窗口截图存到 build/shots/ 下（目录不存在就建出来）。
    /// 拆成独立可执行文件后，不能再指望「别的用例先建好了目录」——
    /// 干净构建时 shots/ 并不存在，grab().save() 会直接失败。
    static bool saveShot(QWidget * widget, const QString & fileName)
    {
      QDir dir(QCoreApplication::applicationDirPath());
      if(!dir.mkpath(QStringLiteral("shots")))
        return false;
      return widget->grab().save(dir.filePath(QStringLiteral("shots/") + fileName));
    }

    // 下面几个是本文件自用的界面操作辅助。为了每个测试文件彻底独立
    // （删掉别的文件也不影响自己），各留一份，不再共用头文件。
    static void settle(int rounds = 3)
    {
      for(int i = 0; i < rounds; ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }

    static void waitShown(MainWindow & window)
    {
      QTRY_VERIFY_WITH_TIMEOUT(window.isVisible(), 3000);
      settle();
    }
};

void UiWireTest::initTestCase()
{
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言按中文写的
  // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
  // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
  // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::setvbuf(stderr, nullptr, _IONBF, 0);
  csm::installQtTranslations(qApp);
}

void UiWireTest::selectedWireColoursItsJunction()
{
  // 交点画在导线上面，选中导线时它也得跟着变橙，否则中间留一个蓝点
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  QVERIFY(scene);

  scene->addWire({QPointF(80, 200), QPointF(320, 200)});
  scene->addWire({QPointF(200, 100), QPointF(200, 200)});
  settle();

  const QColor selected = Theme::selected();
  const QColor wire = Theme::wire();
  // 交点颜色和导线颜色本来就不同，正好用来判断
  QVERIFY(selected != wire);

  const auto junctionColour = [&] {
    settle();
    // 目标与源同尺寸：render() 默认按比例缩放并居中，尺寸不一样就对不准了
    const QRectF source(40, 60, 300, 200);
    QImage image(300, 200, QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    scene->render(&painter, QRectF(0, 0, image.width(), image.height()), source);
    painter.end();
    // 交点就在 (200,200)：取它周围一小圈里最深的像素
    const int cx = int(200.0 - source.left());
    const int cy = int(200.0 - source.top());
    QColor darkest(Qt::white);
    for(int dy = -6; dy <= 6; ++dy)
    {
      for(int dx = -6; dx <= 6; ++dx) {
        const int x = cx + dx, y = cy + dy;
        if(x < 0 || y < 0 || x >= image.width() || y >= image.height())
          continue;
        const QColor c = image.pixelColor(x, y);
        if(c.lightness() < darkest.lightness())
          darkest = c;
      }
    }
    return darkest;
  };

  const QColor plain = junctionColour();
  const auto distance = [](const QColor & a, const QColor & b) {
    return std::hypot(std::hypot(a.red() - b.red(), a.green() - b.green()),
                      a.blue() - b.blue());
  };
  QVERIFY2(distance(plain, wire) < distance(plain, selected),
           qPrintable(QStringLiteral("没选中时交点颜色 %1 不该像选中色").arg(plain.name())));

  for(QGraphicsItem * item : scene->items())
    if(item->type() == WireItem::Type)
      item->setSelected(true);

  const QColor highlighted = junctionColour();
  QVERIFY2(distance(highlighted, selected) < distance(highlighted, wire),
           qPrintable(QStringLiteral("选中后交点颜色还是 %1").arg(highlighted.name())));
}

void UiWireTest::splitDrawnWiresKeepJunction()
{
  // 竖线一次穿过、横线分两次画到同一点：这里应当是一个交点，
  // 不能把两段横线自动并成一条（并掉顶点交点就没了）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  const auto draw = [scene](QVector<QPointF> pts) {
    WireItem * wire = scene->addWire(pts);
    scene->mergeWireWithNeighbors(wire);
  };

  draw({QPointF(250, 100), QPointF(250, 300)}); // 竖线直接穿过
  draw({QPointF(150, 200), QPointF(250, 200)}); // 横线左半段
  draw({QPointF(250, 200), QPointF(350, 200)}); // 横线右半段
  settle();

  bool hasJunction = false;
  for(const QPointF & p : scene->junctions())
    if(QLineF(p, QPointF(250, 200)).length() < 0.01)
      hasJunction = true;
  QVERIFY2(hasJunction, "分开画出来的交点应当保留");

  // 左半段和右半段不能被合成一条（否则顶点消失、交点也就没了）
  int horizontalPieces = 0;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    if(qAbs(pts.first().y() - 200.0) < 0.01 && qAbs(pts.last().y() - 200.0) < 0.01)
      ++horizontalPieces;
  }
  QVERIFY2(horizontalPieces >= 2,
           qPrintable(QStringLiteral("横线被并成了 %1 段").arg(horizontalPieces)));

  // 交点处一共三条线：竖线直穿（没有顶点）+ 两段横线各收一个端点，
  // 电气上仍然连在一起（网表会把「端点落在别的线中间」也算作连接）
  const Circuit circuit = scene->toCircuit();
  int endsAtPoint = 0;
  for(const Wire & wire : circuit.wires)
    for(const QPointF & p : wire.points)
      if(QLineF(p, QPointF(250, 200)).length() < 0.01)
        ++endsAtPoint;
  QVERIFY2(endsAtPoint >= 2, qPrintable(QStringLiteral("交点处线端 %1 个").arg(endsAtPoint)));
}

void UiWireTest::crossingJunction()
{
  // 两条线十字交叉：默认不相连（不画交点）；右键菜单可以把交叉处打成交点，
  // 打上之后才电气相连
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = currentView(window);
  QVERIFY(scene && view);

  // 水平线 y=200，x 100→400；竖直线上 x=250，y 100→300（两者只在 (250,200) 交叉）
  scene->addWire({QPointF(100, 200), QPointF(400, 200)});
  settle();

  const auto findJunction = [view](const QPoint & pos, bool * enabled) {
    QScopedPointer<QMenu> menu(view->buildContextMenu(pos));
    for(QAction * action : menu->actions()) {
      QString text = action->text();
      text.remove(QLatin1Char('&'));
      if(text == QStringLiteral("在此处打交点")) {
        if(enabled)
          *enabled = action->isEnabled();
        return true;
      }
    }
    return false;
  };

  bool enabled = false;
  QVERIFY2(!findJunction(view->mapFromScene(QPointF(600, 500)), &enabled),
           "空白处不应当出现「在此处打交点」");
  QVERIFY2(findJunction(view->mapFromScene(QPointF(300, 200)), &enabled),
           "导线上应当出现「在此处打交点」");
  QVERIFY2(!enabled, "导线非交叉点上的「在此处打交点」应当置灰");

  scene->addWire({QPointF(250, 100), QPointF(250, 300)});
  settle();
  QCOMPARE(scene->wireItems().size(), 2);
  QCOMPARE(scene->junctions().size(), 0); // 交叉处不画交点
  QVERIFY(scene->hasCrossingAt(QPointF(250, 200)));

  const QPoint pos = view->mapFromScene(QPointF(250, 200));
  QScopedPointer<QMenu> menu(view->buildContextMenu(pos));
  QAction * junction = nullptr;
  for(QAction * action : menu->actions()) {
    QString text = action->text();
    text.remove(QLatin1Char('&'));
    if(text == QStringLiteral("在此处打交点"))
      junction = action;
  }
  QVERIFY2(junction, "交叉处右键菜单应当有「在此处打交点」");
  QVERIFY2(junction->isEnabled(), "交叉处的「在此处打交点」应当可用");

  junction->trigger();
  settle();
  bool hasJunction = false;
  for(const QPointF & point : scene->junctions())
    if(QLineF(point, QPointF(250, 200)).length() < 0.01)
      hasJunction = true;
  QVERIFY2(hasJunction, "点菜单项后交叉处应当出现交点");

  // 电气上也连起来了
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 400));
  source->setRotationAngle(90);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 500));
  scene->addWire({QPointF(100, 430), QPointF(100, 500)});
  settle();

  const Circuit circuit = scene->toCircuit();
  const Netlist net = circuit.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  int count = 0;
  for(const Wire & wire : circuit.wires)
    for(const QPointF & p : wire.points)
      if(QLineF(p, QPointF(250, 200)).length() < 0.01)
        ++count;
  QVERIFY2(count >= 4, qPrintable(QStringLiteral("交点处只有 %1 个线端").arg(count)));
}

void UiWireTest::pasteKeepsWiresStraight()
{
  // 粘贴的偏移量必须是 10 px 整数倍：否则元件被 snap 到网格、导线只做平移，
  // 两者步长不一致，粘出来的线就歪了
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  QVERIFY(source && resistor);
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  settle();

  for(QGraphicsItem * item : scene->items())
    item->setSelected(true);
  settle();
  scene->copySelection();
  // 故意给一个「不整齐」的光标位置
  scene->setCursorScenePos(QPointF(1237, 763));
  scene->pasteClipboard();
  settle();

  // 每条导线的每一段都必须是水平或竖直，且所有顶点都在网格上
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    for(int i = 1; i < pts.size(); ++i) {
      const QPointF d = pts.at(i) - pts.at(i - 1);
      QVERIFY2(qAbs(d.x()) < 1e-6 || qAbs(d.y()) < 1e-6,
               qPrintable(QStringLiteral("出现斜段 (%1,%2)→(%3,%4)")
                          .arg(pts.at(i - 1).x()).arg(pts.at(i - 1).y())
                          .arg(pts.at(i).x()).arg(pts.at(i).y())));
    }
    for(const QPointF & p : pts) {
      QVERIFY2(qAbs(p.x() - qRound(p.x() / 10.0) * 10.0) < 1e-6
               && qAbs(p.y() - qRound(p.y() / 10.0) * 10.0) < 1e-6,
               qPrintable(QStringLiteral("顶点 (%1,%2) 不在网格上")
                          .arg(p.x()).arg(p.y())));
    }
  }
}

void UiWireTest::snapWiresRepairsSkewedGeometry()
{
  // 老版本粘贴留下的歪线：菜单「导线对齐网格」应当能修好
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  // 造一条歪线（终点偏 5 px）
  scene->addWire({QPointF(200, 230), QPointF(200, 305), QPointF(280, 305)});
  settle();
  QCOMPARE(scene->wireItems().size(), 1);

  scene->snapWiresToGrid();
  settle();
  for(WireItem * wire : scene->wireItems()) {
    for(const QPointF & p : wire->scenePoints()) {
      QVERIFY2(qAbs(p.x() - qRound(p.x() / 10.0) * 10.0) < 1e-6
               && qAbs(p.y() - qRound(p.y() / 10.0) * 10.0) < 1e-6,
               qPrintable(QStringLiteral("顶点 (%1,%2) 不在网格上")
                          .arg(p.x()).arg(p.y())));
    }
  }
}

void UiWireTest::pastedWiresSnapToPins()
{
  // 斜放元件的引脚原本带小数，复制粘贴后导线端点会对不上（看着像「连错」）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  // 一对 45° 斜放二极管 + 一条连接它们的导线
  auto * d1 = scene->placeComponent(ComponentType::Diode, QPointF(300, 300));
  auto * d2 = scene->placeComponent(ComponentType::Diode, QPointF(400, 300));
  QVERIFY(d1 && d2);
  d1->setRotationAngle(45);
  d2->setRotationAngle(225);
  settle();
  scene->addWire({d1->pinScenePositions().at(1), d2->pinScenePositions().at(0)});
  settle();

  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(scene->componentItems().size(), 2);

  // 全选 → 复制 → 光标放到别处 → 粘贴
  for(QGraphicsItem * item : scene->items())
    item->setSelected(true);
  settle();
  scene->copySelection();
  scene->setCursorScenePos(QPointF(700, 300));
  scene->pasteClipboard();
  settle();

  QCOMPARE(scene->componentItems().size(), 4);
  QCOMPARE(scene->wireItems().size(), 2);

  // 粘贴出来的导线端点必须落在元件的引脚上
  QVector<QPointF> pins;
  for(ComponentItem * comp : scene->componentItems())
    for(const QPointF & p : comp->pinScenePositions())
      pins.append(p);
  for(WireItem * wire : scene->wireItems()) {
    for(const QPointF & end : {
      wire->scenePoints().first(), wire->scenePoints().last()
    }) {
      double best = 1e9;
      for(const QPointF & pin : pins)
        best = std::min(best, QLineF(end, pin).length());
      QVERIFY2(best < 0.01, qPrintable(QStringLiteral("导线端点离引脚 %1 px").arg(best)));
    }
  }
}

void UiWireTest::movingComponentDragsItsWires()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  // 电阻 R1 在 (200,200)，导线从它的引脚引出到右下角
  ComponentItem * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  QVERIFY(resistor);
  const QVector<QPointF> pins = resistor->pinScenePositions();
  QCOMPARE(pins.size(), 2);
  WireItem * wire = scene->addWire({pins.at(1), QPointF(pins.at(1).x() + 80, pins.at(1).y())});
  QVERIFY(wire);
  settle();

  const QVector<QPointF> before = wire->scenePoints();
  QCOMPARE(before.first(), pins.at(1));

  // 把电阻往右下挪 60/40：连着它的那端要跟着走，另一端不动
  resistor->setPos(resistor->pos() + QPointF(60, 40));
  settle();

  const QVector<QPointF> after = wire->scenePoints();
  QVERIFY(after.size() >= 2);
  QCOMPARE(after.first(), before.first() + QPointF(60, 40));
  QCOMPARE(after.last(), before.last());
  // 端点跟着元件走，但走线要保持横平竖直（会补出直角拐点）
  for(int i = 1; i < after.size(); ++i) {
    const QPointF d = after.at(i) - after.at(i - 1);
    QVERIFY2(std::abs(d.x()) < 0.5 || std::abs(d.y()) < 0.5,
             qPrintable(QStringLiteral("第 %1 段是斜线").arg(i)));
  }
}

void UiWireTest::draggingResistorWithBranches()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  Circuit circuit;
  Component r1;
  r1.id = 1;
  r1.refdes = QStringLiteral("R1");
  r1.type = ComponentType::Resistor;
  r1.value = 1000.0;
  r1.pos = QPointF(360, 370);
  circuit.components.append(r1);
  Component r2;
  r2.id = 2;
  r2.refdes = QStringLiteral("R2");
  r2.type = ComponentType::Resistor;
  r2.value = 1000.0;
  r2.pos = QPointF(580, 370);
  circuit.components.append(r2);
  Component r3;
  r3.id = 3;
  r3.refdes = QStringLiteral("R3");
  r3.type = ComponentType::Resistor;
  r3.value = 1000.0;
  r3.pos = QPointF(470, 280);
  r3.rotation = 270;
  circuit.components.append(r3);
  Component r4;
  r4.id = 4;
  r4.refdes = QStringLiteral("R4");
  r4.type = ComponentType::Resistor;
  r4.value = 1000.0;
  r4.pos = QPointF(500, 400);
  r4.rotation = 270;
  circuit.components.append(r4);
  circuit.wires.append(Wire{{QPointF(390, 370), QPointF(550, 370)}});
  circuit.wires.append(Wire{{QPointF(470, 370), QPointF(470, 310)}});
  circuit.wires.append(Wire{{QPointF(410, 440), QPointF(410, 370)}});

  scene->load(circuit);
  settle();
  view->centerOn(QPointF(470, 370));
  settle();

  ComponentItem * r1Item = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R1"))
      r1Item = item;
  QVERIFY(r1Item);
  const QPointF before = r1Item->pos();

  const QPoint from = view->mapFromScene(before);
  const QPoint to = view->mapFromScene(before + QPointF(60, 40));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QMouseEvent move(QEvent::MouseMove, QPointF(to), view->viewport()->mapToGlobal(to),
                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &move);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  QVERIFY2(r1Item->pos() != before,
           qPrintable(QStringLiteral("拖动 R1 后位置没有变化，仍在 (%1, %2)")
                      .arg(r1Item->pos().x()).arg(r1Item->pos().y())));
  QCOMPARE(r1Item->pos(), before + QPointF(60, 40));

  const QPointF newPin = r1Item->pinScenePositions().at(1);
  bool wireFollowed = false;
  bool otherEndKept = false;
  for(WireItem * wire : scene->wireItems()) {
    for(const QPointF & point : wire->scenePoints()) {
      if(QLineF(point, newPin).length() <= 0.5)
        wireFollowed = true;
      if(QLineF(point, QPointF(550, 370)).length() <= 0.5)
        otherEndKept = true;
    }
  }
  QVERIFY2(wireFollowed, "拖动 R1 后导线端点应当跟着走");
  QVERIFY2(otherEndKept, "导线另一端应当留在 R2 引脚");

  const auto vertexCount = [scene](const QPointF & point) {
    int count = 0;
    for(WireItem * wire : scene->wireItems()) {
      for(const QPointF & vertex : wire->scenePoints()) {
        if(QLineF(vertex, point).length() <= 0.5) {
          ++count;
          break;
        }
      }
    }
    return count;
  };
  QVERIFY2(vertexCount(QPointF(410, 370)) >= 2,
           "R1 拖动后，x=410 的支路连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(470, 370)) >= 2,
           "R1 拖动后，R3 的支路连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(500, 370)) >= 2,
           "R1 拖动后，R4 的引脚连接点应当仍是导线顶点");

  // 向下拖 R1：R1 的线会经过原来的悬空支路，重叠段必须合并掉，不能留下
  // 一个多余的连接点和悬空线头
  scene->load(circuit);
  settle();
  view->centerOn(QPointF(470, 370));
  settle();

  ComponentItem * downItem = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R1"))
      downItem = item;
  QVERIFY(downItem);
  const QPointF beforeDown = downItem->pos();
  const QPoint downFrom = view->mapFromScene(beforeDown);
  const QPoint downTo = view->mapFromScene(beforeDown + QPointF(0, 100));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, downFrom);
  QMouseEvent downMove(QEvent::MouseMove, QPointF(downTo),
                       view->viewport()->mapToGlobal(downTo),
                       Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &downMove);
  settle();
  QVERIFY2(vertexCount(QPointF(410, 440)) == 0,
           "拖动过程中，重叠的悬空支路就应当被合并掉");
  QVERIFY2(!scene->junctions().contains(QPointF(410, 440)),
           "拖动过程中不应留下多余的悬空支路交点");
  QVERIFY2(vertexCount(QPointF(410, 370)) == 1,
           "拖动过程中，x=410 的连接点应当已经并成一根导线");
  QVERIFY2(!scene->junctions().contains(QPointF(410, 370)),
           "拖动过程中，x=410 不应再是交点");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, downTo);
  settle();

  QCOMPARE(downItem->pos(), beforeDown + QPointF(0, 100));
  const QPointF downPin = downItem->pinScenePositions().at(1);
  bool downWireFollowed = false;
  for(WireItem * wire : scene->wireItems()) {
    for(const QPointF & point : wire->scenePoints()) {
      if(QLineF(point, downPin).length() <= 0.5)
        downWireFollowed = true;
    }
  }
  QVERIFY2(downWireFollowed, "向下拖动后导线端点应当跟着走");
  QVERIFY2(vertexCount(QPointF(410, 370)) == 1,
           "向下拖动后，x=410 的连接点应当并成一根导线");
  QVERIFY2(!scene->junctions().contains(QPointF(410, 370)),
           "向下拖动后，x=410 不应再是交点");
  QVERIFY2(vertexCount(QPointF(470, 370)) >= 2,
           "向下拖动后，R3 的支路连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(500, 370)) >= 2,
           "向下拖动后，R4 的引脚连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(410, 440)) == 0,
           "向下拖动后，旧的悬空支路端点应当被合并掉");
  QVERIFY2(!scene->junctions().contains(QPointF(410, 440)),
           "向下拖动后，旧的悬空支路端点不应再是交点");

  // 拖动另一端的 R2，支路连接点同样要保留
  scene->load(circuit);
  settle();
  view->centerOn(QPointF(470, 370));
  settle();

  ComponentItem * r2Item = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R2"))
      r2Item = item;
  QVERIFY(r2Item);
  const QPointF before2 = r2Item->pos();
  const QPoint from2 = view->mapFromScene(before2);
  const QPoint to2 = view->mapFromScene(before2 + QPointF(-60, 40));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from2);
  QMouseEvent move2(QEvent::MouseMove, QPointF(to2), view->viewport()->mapToGlobal(to2),
                    Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &move2);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to2);
  settle();

  QVERIFY2(r2Item->pos() != before2,
           qPrintable(QStringLiteral("拖动 R2 后位置没有变化，仍在 (%1, %2)")
                      .arg(r2Item->pos().x()).arg(r2Item->pos().y())));
  QCOMPARE(r2Item->pos(), before2 + QPointF(-60, 40));
  QVERIFY2(vertexCount(QPointF(410, 370)) >= 2,
           "R2 拖动后，x=410 的支路连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(470, 370)) >= 2,
           "R2 拖动后，R3 的支路连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(500, 370)) >= 1,
           "R2 拖动后，R4 的引脚应当仍接在导线上");
}

void UiWireTest::undoAfterDraggingResistor()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  Circuit circuit;
  Component r1;
  r1.id = 1;
  r1.refdes = QStringLiteral("R1");
  r1.type = ComponentType::Resistor;
  r1.value = 1000.0;
  r1.pos = QPointF(360, 370);
  circuit.components.append(r1);
  Component r2;
  r2.id = 2;
  r2.refdes = QStringLiteral("R2");
  r2.type = ComponentType::Resistor;
  r2.value = 1000.0;
  r2.pos = QPointF(580, 370);
  circuit.components.append(r2);
  Component r3;
  r3.id = 3;
  r3.refdes = QStringLiteral("R3");
  r3.type = ComponentType::Resistor;
  r3.value = 1000.0;
  r3.pos = QPointF(470, 280);
  r3.rotation = 270;
  circuit.components.append(r3);
  Component r4;
  r4.id = 4;
  r4.refdes = QStringLiteral("R4");
  r4.type = ComponentType::Resistor;
  r4.value = 1000.0;
  r4.pos = QPointF(500, 400);
  r4.rotation = 270;
  circuit.components.append(r4);
  circuit.wires.append(Wire{{QPointF(390, 370), QPointF(550, 370)}});
  circuit.wires.append(Wire{{QPointF(470, 370), QPointF(470, 310)}});
  circuit.wires.append(Wire{{QPointF(410, 440), QPointF(410, 370)}});

  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  const QString path = dir.filePath(QStringLiteral("111.csm"));
  QFile file(path);
  QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
  file.write(QJsonDocument(circuit.toJson()).toJson());
  file.close();

  QVERIFY(window.openPath(path));
  settle();
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);
  view->centerOn(QPointF(470, 370));
  settle();

  QAction * undoAction = nullptr;
  QAction * redoAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text() == QStringLiteral("撤销"))
      undoAction = action;
    else if(action->text() == QStringLiteral("重做"))
      redoAction = action;
  }
  QVERIFY(undoAction && redoAction);

  const auto vertexCount = [scene](const QPointF & point) {
    int count = 0;
    for(WireItem * wire : scene->wireItems()) {
      for(const QPointF & vertex : wire->scenePoints()) {
        if(QLineF(vertex, point).length() <= 0.5) {
          ++count;
          break;
        }
      }
    }
    return count;
  };

  ComponentItem * r1Item = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R1"))
      r1Item = item;
  QVERIFY(r1Item);
  const QPointF before = r1Item->pos();
  const QPoint from = view->mapFromScene(before);
  const QPoint to = view->mapFromScene(before + QPointF(0, 100));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QMouseEvent move(QEvent::MouseMove, QPointF(to), view->viewport()->mapToGlobal(to),
                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &move);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  QVERIFY2(r1Item->pos() != before, "拖动后元件位置应当变化");
  QVERIFY2(vertexCount(QPointF(410, 440)) == 0,
           "拖动后旧的悬空支路端点应当被合并掉");
  QVERIFY2(undoAction->isEnabled(), "拖动后应当可以撤销");

  undoAction->trigger();
  settle();
  QVERIFY2(vertexCount(QPointF(410, 440)) >= 1,
           "撤销后应当恢复原来的悬空支路");
  ComponentItem * restored = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R1"))
      restored = item;
  QVERIFY(restored);
  QCOMPARE(restored->pos(), before);
  QVERIFY2(redoAction->isEnabled(), "撤销后应当可以重做");

  redoAction->trigger();
  settle();
  QVERIFY2(vertexCount(QPointF(410, 440)) == 0,
           "重做后悬空支路端点应当仍是合并状态");
  QVERIFY2(!scene->junctions().contains(QPointF(410, 440)),
           "重做后不应再出现多余的悬空支路交点");
  ComponentItem * redone = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R1"))
      redone = item;
  QVERIFY(redone);
  QCOMPARE(redone->pos(), before + QPointF(0, 100));
  QVERIFY2(vertexCount(QPointF(410, 370)) == 1,
           "重做后 x=410 的连接点应当并成一根导线");
  QVERIFY2(vertexCount(QPointF(470, 370)) >= 2,
           "重做后 R3 的支路连接点应当仍是导线顶点");
  QVERIFY2(vertexCount(QPointF(500, 370)) >= 2,
           "重做后 R4 的引脚连接点应当仍是导线顶点");
}

void UiWireTest::draggingAnchoredWireStretchesInsteadOfDetaching()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  // 两个电阻之间接一条导线，两端都落在引脚上
  ComponentItem * left = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  ComponentItem * right = scene->placeComponent(ComponentType::Resistor, QPointF(400, 200));
  QVERIFY(left && right);
  const QPointF a = left->pinScenePositions().at(1);
  const QPointF b = right->pinScenePositions().at(0);
  WireItem * wire = scene->addWire({a, b});
  QVERIFY(wire);
  settle();

  auto * view = window.findChild<SchematicView *>();
  QVERIFY(view);
  scene->clearSelection();
  wire->setSelected(true);
  settle();

  // 抓导线中间往下拖：两端应当钉在引脚上，导线被拉成折线
  const QPointF mid = (a + b) / 2.0;
  const QPoint pressAt = view->mapFromScene(mid);
  const QPoint dragTo = view->mapFromScene(mid + QPointF(0, 60));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, pressAt);
  QMouseEvent move(QEvent::MouseMove, QPointF(dragTo), view->viewport()->mapToGlobal(dragTo),
                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &move);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, dragTo);
  settle();

  const QVector<QPointF> after = wire->scenePoints();
  QVERIFY2(after.size() >= 3, "应当插入拐点，把导线拉长而不是整条挪走");
  QCOMPARE(after.first(), a);
  QCOMPARE(after.last(), b);
  // 中间确实往下走了
  double lowest = a.y();
  for(const QPointF & p : after)
    lowest = std::max(lowest, p.y());
  QVERIFY2(lowest >= mid.y() + 50, qPrintable(QString::number(lowest)));

  QVERIFY(saveShot(&window, QStringLiteral("wire_orthogonal.png")));

  // 走线必须是直角：每段要么水平要么竖直
  for(int i = 1; i < after.size(); ++i) {
    const QPointF d = after.at(i) - after.at(i - 1);
    const bool horizontal = std::abs(d.y()) < 0.5;
    const bool vertical = std::abs(d.x()) < 0.5;
    QVERIFY2(horizontal || vertical,
             qPrintable(QStringLiteral("第 %1 段是斜线：(%2,%3) → (%4,%5)")
                        .arg(i)
                        .arg(after.at(i - 1).x())
                        .arg(after.at(i - 1).y())
                        .arg(after.at(i).x())
                        .arg(after.at(i).y())));
  }
}

void UiWireTest::clickingWireHighlightsOnlyThatSegment()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  // 一条带拐点的折线：横段 + 竖段
  WireItem * wire = scene->addWire({QPointF(200, 200), QPointF(400, 200), QPointF(400, 320)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  // 点横段：只高亮第 0 段
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 200)));
  settle();
  QVERIFY(wire->isSelected());
  QCOMPARE(wire->activeSegment(), 0);

  // 点竖段：高亮切到第 1 段
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(400, 270)));
  settle();
  QCOMPARE(wire->activeSegment(), 1);

  // 取消选中后恢复整条高亮的状态
  scene->clearSelection();
  settle();
  QCOMPARE(wire->activeSegment(), -1);

  // 只点一下（没有拖动）不应该把导线改脏、触发整理重建
  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(scene->wireItems().first(), wire);
}

void UiWireTest::tJunctionSegmentSelectsOneSide()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  // 和用户图纸一样：主线是一条折线，竖支路接在主线中间，形成 T 形接头。
  scene->addWire({QPointF(280, 320), QPointF(200, 320), QPointF(200, 160),
                  QPointF(570, 160), QPointF(570, 320), QPointF(490, 320)});
  scene->addWire({QPointF(430, 320), QPointF(340, 320)});
  scene->addWire({QPointF(380, 320), QPointF(380, 160)});
  settle();
  QCOMPARE(scene->wireItems().size(), 3);

  scene->clearSelection();
  view->setTool(SchematicView::Tool::Select);
  settle();

  // 点交点右侧的主线：按下时就在交点处切开，只选中右侧这一块。
  const QPoint clickPos = view->mapFromScene(QPointF(480, 160));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QCOMPARE(scene->wireItems().size(), 4);

  WireItem * selectedWire = nullptr;
  for(WireItem * wire : scene->wireItems()) {
    if(wire->isSelected())
      selectedWire = wire;
  }
  QVERIFY(selectedWire);
  QVERIFY2(selectedWire->selectedSegments().contains(0),
           "应当只高亮交点右侧的横段");
  const QVector<QPointF> pts = selectedWire->scenePoints();
  QVERIFY(pts.size() >= 2);
  QVERIFY2(QLineF(pts.first(), QPointF(380, 160)).length() <= 0.5,
           "选中的折线应当从交点开始");
  QVERIFY2(QLineF(pts.last(), QPointF(490, 320)).length() <= 0.5,
           "选中的折线应当到右下端结束");

  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();

  WireItem * leftWire = nullptr;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p.size() >= 2 && QLineF(p.first(), QPointF(280, 320)).length() <= 0.5
       && QLineF(p.last(), QPointF(380, 160)).length() <= 0.5)
      leftWire = wire;
  }
  QVERIFY2(leftWire, "交点左侧的主线应当保留");

  // 按住拖动右侧：只动右侧这一块，左侧留在交点。
  const QVector<QPointF> leftBefore = leftWire->scenePoints();
  const QVector<QPointF> rightBefore = selectedWire->scenePoints();
  const QPoint dragTo = view->mapFromScene(QPointF(480, 120));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  QTest::mouseMove(view->viewport(), dragTo);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, dragTo);
  settle();
  QCOMPARE(scene->wireItems().size(), 4);
  QCOMPARE(leftWire->scenePoints(), leftBefore);
  QVERIFY2(selectedWire->scenePoints() != rightBefore,
           "按住拖动时应当只拖动交点右侧这一块");
}

void UiWireTest::tJunctionSequentialDragTrimsBranch()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);
  scene->addWire({QPointF(280, 320), QPointF(200, 320), QPointF(200, 160),
                  QPointF(570, 160), QPointF(570, 320), QPointF(490, 320)});
  scene->addWire({QPointF(430, 320), QPointF(340, 320)});
  scene->addWire({QPointF(380, 320), QPointF(380, 160)});
  settle();
  scene->clearSelection();
  view->setTool(SchematicView::Tool::Select);
  settle();

  QPoint from = view->mapFromScene(QPointF(300, 160));
  QPoint to = view->mapFromScene(QPointF(300, 240));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), to);
  settle();
  QVERIFY2(!scene->junctions().contains(QPointF(380, 160)),
           "拖动过程中旧的高位交点圆点应当立即消失");
  QVERIFY2(scene->junctions().contains(QPointF(380, 240)),
           "拖动过程中新的低位交点圆点应当立即出现");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();
  QCOMPARE(scene->wireItems().size(), 4);

  bool branchStillHigh = false;
  bool leftMovedDown = false;
  bool rightStillHigh = false;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p == QVector<QPointF>({QPointF(380, 320), QPointF(380, 160)})
       || p == QVector<QPointF>({QPointF(380, 160), QPointF(380, 320)}))
      branchStillHigh = true;
    if(p == QVector<QPointF>({QPointF(280, 320), QPointF(200, 320),
                              QPointF(200, 240), QPointF(380, 240)}))
      leftMovedDown = true;
    if(p == QVector<QPointF>({QPointF(380, 160), QPointF(570, 160),
                              QPointF(570, 320), QPointF(490, 320)}))
      rightStillHigh = true;
  }
  QVERIFY2(branchStillHigh, "拖左边后支路应当仍接在右边的高位");
  QVERIFY2(leftMovedDown, "左边应当整体移到新的低位");
  QVERIFY2(rightStillHigh, "右边应当还在原来的高度");
  QVERIFY2(scene->junctions().contains(QPointF(380, 240)),
           "左边的新位置应当和支路形成 T 形交点");

  from = view->mapFromScene(QPointF(480, 160));
  to = view->mapFromScene(QPointF(480, 240));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), to);
  settle();
  bool branchTrimmedLive = false;
  bool stubAboveLive = false;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p == QVector<QPointF>({QPointF(380, 320), QPointF(380, 240)})
       || p == QVector<QPointF>({QPointF(380, 240), QPointF(380, 320)}))
      branchTrimmedLive = true;
    for(const QPointF & point : p) {
      if(point.y() < 240.0 - 0.5)
        stubAboveLive = true;
    }
  }
  QVERIFY2(branchTrimmedLive, "拖动过程中支路就应当已经裁到新顶边");
  QVERIFY2(!stubAboveLive, "拖动过程中不应生成顶边上方的支路");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();
  QCOMPARE(scene->wireItems().size(), 4);

  bool branchTrimmed = false;
  bool leftMoved = false;
  bool rightMoved = false;
  bool oldJunction = false;
  bool stubAbove = false;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p == QVector<QPointF>({QPointF(380, 320), QPointF(380, 240)})
       || p == QVector<QPointF>({QPointF(380, 240), QPointF(380, 320)}))
      branchTrimmed = true;
    if(p == QVector<QPointF>({QPointF(280, 320), QPointF(200, 320),
                              QPointF(200, 240), QPointF(380, 240)}))
      leftMoved = true;
    if(p == QVector<QPointF>({QPointF(380, 240), QPointF(570, 240),
                              QPointF(570, 320), QPointF(490, 320)}))
      rightMoved = true;
    for(const QPointF & point : p) {
      if(QLineF(point, QPointF(380, 160)).length() <= 0.5)
        oldJunction = true;
      if(point.y() < 240.0 - 0.5)
        stubAbove = true;
    }
  }
  QVERIFY2(branchTrimmed, "两边都拖下来后，支路应当裁到新顶边 (380, 240)");
  QVERIFY2(leftMoved, "左侧应当整体移到新高度");
  QVERIFY2(rightMoved, "右侧应当整体移到新高度");
  QVERIFY2(!oldJunction, "旧的 T 形交点 (380, 160) 不应再保留");
  QVERIFY2(!stubAbove, "新顶边上方不应再留下支路线段");
  QVERIFY2(scene->junctions().contains(QPointF(380, 240)),
           "两边和支路应当在 (380, 240) 形成 T 形交点");

  // 存盘再载入后，切开的各段仍应保持独立，不能被自动合并回去。
  const Circuit saved = scene->toCircuit();
  scene->load(saved);
  settle();
  WireItem * rightAfterLoad = nullptr;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p.size() == 4 && QLineF(p.first(), QPointF(380, 240)).length() <= 0.5
       && QLineF(p.last(), QPointF(490, 320)).length() <= 0.5)
      rightAfterLoad = wire;
  }
  QVERIFY(rightAfterLoad);
  scene->mergeWireWithNeighbors(rightAfterLoad);
  settle();
  QCOMPARE(scene->wireItems().size(), 4);
  bool branchAfterLoad = false;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p == QVector<QPointF>({QPointF(380, 320), QPointF(380, 240)})
       || p == QVector<QPointF>({QPointF(380, 240), QPointF(380, 320)}))
      branchAfterLoad = true;
  }
  QVERIFY2(branchAfterLoad, "重新载入后支路仍应接在新顶边");
}

void UiWireTest::clickingWireKeepsItSelected()
{
  // 电路里有分叉点时，整理导线会重建图元；点击之后的 commitEdit
  // 不应该把刚选中的导线弄丢（否则界面上会「红一下就消失」）
  SchematicScene scene;
  WireItem * vertical = scene.addWire({QPointF(0, 0), QPointF(0, 200)});
  scene.addWire({QPointF(0, 100), QPointF(100, 100)}); // T 型支路
  QVERIFY(vertical);

  scene.clearSelection();
  vertical->setSelected(true);
  QVERIFY(vertical->isSelected());

  scene.commitEdit(); // 相当于松开鼠标
  // 可能因为整理而重建图元：选中状态要跟到新的那根线上，不能凭空消失
  bool stillSelected = false;
  for(WireItem * wire : scene.wireItems())
    stillSelected = stillSelected || wire->isSelected();
  QVERIFY2(stillSelected, "commitEdit 之后选中状态应当保留");
  QCOMPARE(scene.wireItems().size(), 2); // 竖线 + 支路

  // 真的改了几何之后才需要整理，并且整理完仍然选中
  vertical->setScenePoints({QPointF(0, 0), QPointF(0, 220)});
  scene.commitEdit();
  bool anySelected = false;
  for(WireItem * wire : scene.wireItems())
    anySelected = anySelected || wire->isSelected();
  QVERIFY2(anySelected, "整理后仍应保留选中状态");
}

void UiWireTest::drawnWireMergesWithNeighbour()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  // 已有导线：(200,200) → (400,200)
  WireItem * first = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
  QVERIFY(first);
  settle();
  QCOMPARE(scene->wireItems().size(), 1);

  // 画一条接着它往右延伸的线：应当并成一条
  WireItem * second = scene->addWire({QPointF(400, 200), QPointF(600, 200)});
  QVERIFY(second);
  scene->mergeWireWithNeighbors(second);
  settle();
  QCOMPARE(scene->wireItems().size(), 1);
  const QVector<QPointF> merged = scene->wireItems().first()->scenePoints();
  QCOMPARE(merged.size(), 2);
  QCOMPARE(merged.first(), QPointF(200, 200));
  QCOMPARE(merged.last(), QPointF(600, 200));

  // 再画一条垂直的线接在末端：拐角相接，并成一条折线（文件里同样是一条线）
  WireItem * third = scene->addWire({QPointF(600, 200), QPointF(600, 320)});
  QVERIFY(third);
  scene->mergeWireWithNeighbors(third);
  settle();
  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(scene->wireItems().first()->scenePoints().size(), 3);

  // 先画 C 形（上、左、下三段），再画中间支路：左边那条竖线应当并成一条
  {
    SchematicScene scene;
    // 分三次画：上横、左竖、下横（各自独立导线）
    WireItem * top = scene.addWire({QPointF(0, 0), QPointF(200, 0)});
    WireItem * left = scene.addWire({QPointF(0, 0), QPointF(0, 100)});
    WireItem * lower = scene.addWire({QPointF(0, 100), QPointF(0, 200)});
    QVERIFY(top && left && lower);
    // 画完左竖线时，两个端点都接得上（上横、下横）：整条 C 并成一条
    scene.mergeWireWithNeighbors(left);
    QCOMPARE(scene.wireItems().size(), 1);
    // 上横 + 竖 + 下横：竖线中间的重复点会被规整掉，剩 3 个顶点
    const QVector<QPointF> cshape = scene.wireItems().first()->scenePoints();
    QCOMPARE(cshape.size(), 3);
    // 走向（哪头是首）不影响结论，两端点应当是 C 的两个开口端
    const QPointF a = cshape.first();
    const QPointF b = cshape.last();
    const bool openEnds = (a == QPointF(200, 0) && b == QPointF(0, 200))
                          || (a == QPointF(0, 200) && b == QPointF(200, 0));
    QVERIFY2(openEnds, qPrintable(QStringLiteral("(%1,%2)-(%3,%4)")
                                  .arg(a.x()).arg(a.y()).arg(b.x()).arg(b.y())));

    // 再画中间支路接到竖线中点：支路独立，C 仍然是一条线
    WireItem * branch = scene.addWire({QPointF(0, 100), QPointF(150, 100)});
    QVERIFY(branch);
    scene.mergeWireWithNeighbors(branch);

    QCOMPARE(scene.wireItems().size(), 2); // C 形一条 + 支路一条
    int withVerticalRun = 0;
    for(WireItem * w : scene.wireItems()) {
      const QVector<QPointF> pts = w->scenePoints();
      bool spans = false;
      for(const QPointF & p : pts) {
        if(QPointF(p) == QPointF(0, 0) || QPointF(p) == QPointF(0, 200))
          spans = true;
      }
      if(spans)
        ++withVerticalRun;
    }
    QCOMPARE(withVerticalRun, 1); // 左边那条竖线整条在同一根导线里
  }

  // 用户给的例子：第一笔画「上横+左竖到中点+中横」，第二笔从该点继续往下，
  // 画完后左边竖线应当是一条（中横保持独立）
  {
    SchematicScene scene;
    WireItem * first = scene.addWire({QPointF(100, 50), QPointF(0, 50),
                                      QPointF(0, 150), QPointF(100, 150)});
    QVERIFY(first);
    scene.mergeWireWithNeighbors(first);
    WireItem * second = scene.addWire({QPointF(0, 150), QPointF(0, 250),
                                       QPointF(100, 250)});
    QVERIFY(second);
    scene.mergeWireWithNeighbors(second);

    const Circuit drawn = scene.toCircuit();
    QCOMPARE(drawn.wires.size(), 2);

    bool verticalWhole = false;
    bool branchAlone = false;
    for(const Wire & wire : drawn.wires) {
      if(wire.points.size() == 4 && wire.points.first() == QPointF(100, 50)
         && wire.points.last() == QPointF(100, 250))
        verticalWhole = true;
      if(wire.points.size() == 2 && wire.points.contains(QPointF(0, 150))
         && wire.points.contains(QPointF(100, 150)))
        branchAlone = true;
    }
    QVERIFY2(verticalWhole, "左竖线应当是一条（上横—竖—下横连在一起）");
    QVERIFY2(branchAlone, "中间横线应当独立");
  }

  // 3.csm 的画法：第一笔「上横+上竖到中点」，第二笔「下横+下竖到中点再右拐」，
  // 画完应当是 2.csm 那样：一条完整竖线（带上下横）+ 一条独立的中横
  {
    SchematicScene scene;
    WireItem * first = scene.addWire({QPointF(100, 50), QPointF(0, 50), QPointF(0, 150)});
    QVERIFY(first);
    scene.mergeWireWithNeighbors(first);
    WireItem * second = scene.addWire({QPointF(100, 250), QPointF(0, 250),
                                       QPointF(0, 150), QPointF(100, 150)});
    QVERIFY(second);
    scene.mergeWireWithNeighbors(second);

    const Circuit drawn = scene.toCircuit();
    QCOMPARE(drawn.wires.size(), 2);
    bool verticalWhole = false;
    bool branchAlone = false;
    for(const Wire & wire : drawn.wires) {
      if(wire.points.size() == 4 && wire.points.first() == QPointF(100, 50)
         && wire.points.last() == QPointF(100, 250))
        verticalWhole = true;
      if(wire.points.size() == 2 && wire.points.contains(QPointF(0, 150))
         && wire.points.contains(QPointF(100, 150)))
        branchAlone = true;
    }
    QVERIFY2(verticalWhole, "竖线应当合成一条");
    QVERIFY2(branchAlone, "中间横线应当独立");
  }

  // test2 → 往左拖动 → test1：拖动后共线相接的两段自动并成一条
  {
    SchematicScene scene;
    WireItem * top = scene.addWire({QPointF(150, 200), QPointF(120, 200),
                                    QPointF(120, 300)});
    QVERIFY(top);
    scene.addWire({QPointF(150, 400), QPointF(100, 400), QPointF(100, 300),
                   QPointF(150, 300)});
    QCOMPARE(scene.toCircuit().wires.size(), 2);

    // 模拟把上方导线往左拖：竖段落到 x=100，与下方导线共线相接
    top->setScenePoints({QPointF(150, 200), QPointF(100, 200), QPointF(100, 300)});
    emit top->wireChanged();
    settle();
    settle();

    const Circuit after = scene.toCircuit();
    QCOMPARE(after.wires.size(), 2);
    bool verticalWhole = false;
    bool stubAlone = false;
    for(const Wire & wire : after.wires) {
      if(wire.points.size() == 4 && wire.points.first() == QPointF(150, 200)
         && wire.points.last() == QPointF(150, 400))
        verticalWhole = true;
      if(wire.points.size() == 2 && wire.points.contains(QPointF(100, 300))
         && wire.points.contains(QPointF(150, 300)))
        stubAlone = true;
    }
    QVERIFY2(verticalWhole, "拖动后竖线应当合成一条");
    QVERIFY2(stubAlone, "中间横线应当独立");
  }

  // 已存在的两根共线导线，载入/提交时不应被强行合并
  Circuit circuit;
  circuit.wires.append(Wire{{QPointF(0, 0), QPointF(100, 0)}});
  circuit.wires.append(Wire{{QPointF(100, 0), QPointF(200, 0)}});
  scene->load(circuit);
  settle();
  QCOMPARE(scene->wireItems().size(), 2);
  scene->commitEdit();
  settle();
  QCOMPARE(scene->wireItems().size(), 2);
}

void UiWireTest::wireCanBeSelectedAndDeleted()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  WireItem * wire = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  // 单击导线应当选中它（不能因为自己处理按下事件就吞掉选中）
  const QPointF mid = (wire->scenePoints().first() + wire->scenePoints().last()) / 2.0;
  const QPoint at = view->mapFromScene(mid);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, at);
  settle();
  QVERIFY2(wire->isSelected(), "单击应当选中导线");

  // 选中后能删除（走真正的 Del 快捷键，而不是直接调接口）
  window.activateWindow();
  view->setFocus();
  settle();
  QTest::keyClick(&window, Qt::Key_Delete);
  settle();
  QCOMPARE(scene->wireItems().size(), 0);
  QCOMPARE(scene->toCircuit().wires.size(), 0);
}

void UiWireTest::dragWireEndpointKeepsOtherEnd()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  WireItem * wire = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
  QVERIFY(wire);
  settle();

  const QVector<QPointF> before = wire->scenePoints();
  QCOMPARE(before.size(), 2);

  // 抓末端（400,200）往上拖到 (400,120)
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(view);
  const QPoint end = view->mapFromScene(before.last());
  const QPoint moved = view->mapFromScene(QPointF(400, 120));

  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, end);
  QCOMPARE(wire->draggedEndpoint(), 1);
  QMouseEvent move(QEvent::MouseMove, QPointF(moved), view->viewport()->mapToGlobal(moved),
                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &move);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, moved);
  settle();

  const QVector<QPointF> after = wire->scenePoints();
  QCOMPARE(after.size(), 3);
  // 首点不动，末点跟到新位置，中间补了直角拐点
  QCOMPARE(after.first(), before.first());
  QCOMPARE(after.last(), QPointF(400, 120));
  for(int i = 1; i < after.size(); ++i) {
    const QPointF d = after.at(i) - after.at(i - 1);
    QVERIFY2(std::abs(d.x()) < 0.5 || std::abs(d.y()) < 0.5,
             "拖端点也不能出现斜线");
  }

  // 电路数据也跟着变
  const Circuit circuit = scene->toCircuit();
  QCOMPARE(circuit.wires.size(), 1);
  QCOMPARE(circuit.wires.first().points.last(), QPointF(400, 120));

  // 抓住中间整体平移：另起一根两点的线，两个端点一起动
  WireItem * flat = scene->addWire({QPointF(200, 320), QPointF(400, 320)});
  QVERIFY(flat);
  settle();
  scene->clearSelection();
  settle();
  const QPoint mid = view->mapFromScene(QPointF(300, 320));
  const QPoint shifted = view->mapFromScene(QPointF(340, 320));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, mid);
  QCOMPARE(flat->draggedEndpoint(), -1);
  QMouseEvent drag(QEvent::MouseMove, QPointF(shifted), view->viewport()->mapToGlobal(shifted),
                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(view->viewport(), &drag);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, shifted);
  settle();

  const QVector<QPointF> moved2 = flat->scenePoints();
  QCOMPARE(moved2.first(), QPointF(240, 320));
  QCOMPARE(moved2.last(), QPointF(440, 320));
}

void UiWireTest::drawWireWithMouse()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QVERIFY(newAction);
  newAction->trigger();
  settle();

  // 「新建」是开一个新标签页，画面已经换成新文档 —— 得重新取当前的 scene / view，
  // 抓着新建之前那个已经在后台了
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  scene->placeComponent(ComponentType::VoltageSource, QPointF(300, 420));

  view->setTool(SchematicView::Tool::Wire);
  settle();

  const QPoint start = view->mapFromScene(QPointF(270, 300));
  const QPoint end = view->mapFromScene(QPointF(270, 420));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, start);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, end);
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, end);
  settle();

  QCOMPARE(scene->wireItems().size(), 1);
  const QVector<QPointF> points = scene->wireItems().first()->scenePoints();
  QVERIFY(points.size() >= 2);
  QCOMPARE(points.first(), QPointF(270, 300));
  QCOMPARE(points.last(), QPointF(270, 420));
}

void UiWireTest::wireDrawingStaysOrthogonal()
{
  // 走线只走直角：斜着点两下，落笔的折线必须由水平 / 竖直段组成，
  // 中间自动补拐点（拐点坐标来自两个端点，所以仍在网格上）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QVERIFY(newAction);
  newAction->trigger();
  settle();

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  view->setTool(SchematicView::Tool::Wire);
  settle();

  // 故意画一条斜的：x 与 y 都变
  const QPoint start = view->mapFromScene(QPointF(200, 200));
  const QPoint end = view->mapFromScene(QPointF(360, 300));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, start);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, end);
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, end);
  settle();

  QCOMPARE(scene->wireItems().size(), 1);
  const QVector<QPointF> points = scene->wireItems().first()->scenePoints();
  QVERIFY2(points.size() >= 3, "斜线段应当被拆成两段并补一个拐点");

  for(int i = 1; i < points.size(); ++i) {
    const QPointF a = points.at(i - 1);
    const QPointF b = points.at(i);
    const bool horizontal = std::abs(a.y() - b.y()) < 0.5;
    const bool vertical = std::abs(a.x() - b.x()) < 0.5;
    QVERIFY2(horizontal || vertical,
             qPrintable(QStringLiteral("第 %1 段是斜线：(%2,%3) → (%4,%5)")
                        .arg(i)
                        .arg(a.x()).arg(a.y()).arg(b.x()).arg(b.y())));
  }
  QCOMPARE(points.first(), QPointF(200, 200));
  QCOMPARE(points.last(), QPointF(360, 300));

  // 继续往下画：新的一段也要是直角，且不能斜着接上去
  const QPoint third = view->mapFromScene(QPointF(280, 420));
  view->setTool(SchematicView::Tool::Wire);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, end);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, third);
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, third);
  settle();

  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    for(int i = 1; i < pts.size(); ++i) {
      const QPointF a = pts.at(i - 1);
      const QPointF b = pts.at(i);
      QVERIFY(std::abs(a.y() - b.y()) < 0.5 || std::abs(a.x() - b.x()) < 0.5);
    }
  }
}

void UiWireTest::wireElbowFollowsMousePath()
{
  // 拐点跟着鼠标滑过的路径走：先往下滑再往右滑，画出来就是先竖后横
  // （拐点在下面），反过来就先横后竖（拐点在右边）。
  // path 是鼠标依次滑过的位置，最后一个是落点
  const auto drawWithPath = [](const QPointF & start, const QVector<QPointF> & path) {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction * newAction = nullptr;
    for(QAction * action : window.findChildren<QAction * >()) {
      if(action->text().startsWith(QStringLiteral("新建")))
        newAction = action;
    }
    if(!newAction)
      return QVector<QPointF>();
    newAction->trigger();
    settle();

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    if(!scene || !view)
      return QVector<QPointF>();

    view->setTool(SchematicView::Tool::Wire);
    settle();

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(start));
    for(const QPointF & step : path)
      QTest::mouseMove(view->viewport(), view->mapFromScene(step));
    const QPointF end = path.last();
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(end));
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier,
                      view->mapFromScene(end));
    settle();

    if(scene->wireItems().size() != 1)
      return QVector<QPointF>();
    return scene->wireItems().first()->scenePoints();
  };

  // 往下滑再往右滑：拐点在下面（起点正下方）
  const QVector<QPointF> downThenRight =
    drawWithPath(QPointF(200, 200), {QPointF(200, 300), QPointF(360, 300)});
  QCOMPARE(downThenRight.size(), 3);
  QCOMPARE(downThenRight.at(0), QPointF(200, 200));
  QCOMPARE(downThenRight.at(1), QPointF(200, 300));   // 先竖着下去
  QCOMPARE(downThenRight.at(2), QPointF(360, 300));

  // 往右滑再往下滑：拐点在右边（起点正右方）
  const QVector<QPointF> rightThenDown =
    drawWithPath(QPointF(200, 200), {QPointF(360, 200), QPointF(360, 300)});
  QCOMPARE(rightThenDown.size(), 3);
  QCOMPARE(rightThenDown.at(1), QPointF(360, 200));   // 先横着过去
  QCOMPARE(rightThenDown.at(2), QPointF(360, 300));

  // 中途退成一条竖线再往右：从竖线重新开始，拐角仍在左下
  // （往右 → 往下 → 往左退到起点正下方 → 再往右）
  const QVector<QPointF> foldBackAndRight =
    drawWithPath(QPointF(200, 200), {
    QPointF(400, 200), QPointF(400, 400), QPointF(200, 400),
    QPointF(300, 400)
  });
  QCOMPARE(foldBackAndRight.size(), 3);
  QCOMPARE(foldBackAndRight.at(1), QPointF(200, 400));
  QCOMPARE(foldBackAndRight.at(2), QPointF(300, 400));
}

void UiWireTest::wireRightClickByStage()
{
  // 布线状态下的右键按「画到哪一步」分三种：
  //   一个点都没有       → 回到选择工具
  //   只有起点           → 清掉起点，留在布线
  //   已经有线段         → 保留这条线并断开，留在布线
  //   再右键（没在画）   → 回到选择
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QVERIFY(newAction);
  newAction->trigger();
  settle();

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  const QPoint a = view->mapFromScene(QPointF(200, 200));
  const QPoint b = view->mapFromScene(QPointF(320, 200));
  const QPoint c = view->mapFromScene(QPointF(320, 320));

  // ① 一个点都没画：右键回到选择工具
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, a);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);
  QCOMPARE(scene->wireItems().size(), 0);

  // ② 只落了起点：右键清掉起点、留在布线，什么也没画出来
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, a);
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, a);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
  QCOMPARE(scene->wireItems().size(), 0);

  // 此时再右键（没在画）→ 回到选择
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, a);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);

  // ③ 画了线段再右键：线保留下来，工具仍在布线，下一条与它不相连
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, a);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, b);
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, b);
  settle();
  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);

  // 再画一条：从 c 开始，是一条独立的线（不与前一条合并）
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, c);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(460, 320)));
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(460, 320)));
  settle();
  QCOMPARE(scene->wireItems().size(), 2);

  // 再右键（没在画）→ 回到选择
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, c);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);
}

void UiWireTest::wirePreviewTurnsSolidAfterClick()
{
  // 点了左键落下一点之后，已经确定的那几段要变成实线，只有橡皮筋还是虚线。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QVERIFY(newAction);
  newAction->trigger();
  settle();

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  // 画线时用两件临时图元：实线的已落段、虚线的橡皮筋
  const auto countPaths = [scene](Qt::PenStyle style) {
    int count = 0;
    for(QGraphicsItem * item : scene->items()) {
      auto * path = dynamic_cast<QGraphicsPathItem *>(item);
      if(!path || path->pen().style() != style)
        continue;
      if(path->path().isEmpty() || path->path().length() < 1.0)
        continue;   // 只有 moveTo 的空路径不算
      ++count;
    }
    return count;
  };

  view->setTool(SchematicView::Tool::Wire);
  settle();

  const QPoint start = view->mapFromScene(QPointF(200, 200));
  const QPoint end = view->mapFromScene(QPointF(200, 320));
  const QPoint further = view->mapFromScene(QPointF(420, 320));

  // 只点了起点：还没有实线段，只有虚线橡皮筋
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, start);
  QTest::mouseMove(view->viewport(), end);
  settle();
  QCOMPARE(countPaths(Qt::SolidLine), 0);
  QCOMPARE(countPaths(Qt::DashLine), 1);

  // 落下第二点：刚才那一段变实线，剩下的仍然是虚线
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, end);
  QTest::mouseMove(view->viewport(), further);
  settle();
  QCOMPARE(countPaths(Qt::SolidLine), 1);
  QCOMPARE(countPaths(Qt::DashLine), 1);

  // 收尾之后两件临时图元都收掉，场景里只剩真正的导线
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, further);
  settle();
  QCOMPARE(countPaths(Qt::SolidLine), 0);
  QCOMPARE(countPaths(Qt::DashLine), 0);
  QCOMPARE(scene->wireItems().size(), 1);
}

void UiWireTest::draggingAwayFromATouchingPinAddsAWire()
{
  // 两个元件的引脚直接贴在一起（中间没有导线）时，把其中一个拖走应当自动补一根线，
  // 而不是悄悄断开
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QVERIFY(newAction);
  newAction->trigger();
  settle();

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  // 两个电阻首尾相接：R1 右引脚 (330,200) 正好是 R2 左引脚
  ComponentItem * left = scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
  ComponentItem * right = scene->placeComponent(ComponentType::Resistor, QPointF(360, 200));
  settle();
  QCOMPARE(scene->wireItems().size(), 0);
  const QPointF joint = left->pinScenePositions().last();
  QVERIFY2(QLineF(joint, right->pinScenePositions().first()).length() < 0.5,
           "两个引脚应当贴在一起");

  scene->clearSelection();
  right->setSelected(true);
  settle();

  const QPoint from = view->mapFromScene(right->symbolRect().center());
  const QPoint mid = view->mapFromScene(right->symbolRect().center() + QPointF(80, 60));
  const QPoint to = view->mapFromScene(right->symbolRect().center() + QPointF(160, 120));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), mid);
  settle();

  // 拖动**过程中**线就该出现并跟着走，而不是松手才补
  QCOMPARE(scene->wireItems().size(), 1);
  QVERIFY2(QLineF(scene->wireItems().first()->scenePoints().last(),
                  right->pinScenePositions().first()).length() < 0.5,
           "拖动中补出来的线应当跟到当前引脚位置");

  QTest::mouseMove(view->viewport(), to);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  QCOMPARE(scene->wireItems().size(), 1);
  const QVector<QPointF> points = scene->wireItems().first()->scenePoints();
  QVERIFY(points.size() >= 2);
  QVERIFY2(QLineF(points.first(), joint).length() < 0.5, "新线应当从原来的接点出发");
  QVERIFY2(QLineF(points.last(), right->pinScenePositions().first()).length() < 0.5,
           "新线应当落在被拖走的引脚上");

  // 拖回原位线要收干净，再拖一次不能多出第二条（以前会留下零长度的残骸，
  // 渲染成一个小圆点，看着像凭空多了个交点）
  const QPoint home = view->mapFromScene(QPointF(360, 200));      // 最初的位置
  const QPoint away = view->mapFromScene(QPointF(520, 320));      // 拖走之后的位置
  scene->clearSelection();
  right->setSelected(true);
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, away);
  QTest::mouseMove(view->viewport(), home);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, home);
  settle();
  QCOMPARE(scene->wireItems().size(), 0);

  scene->clearSelection();
  right->setSelected(true);
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, home);
  QTest::mouseMove(view->viewport(), away);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, away);
  settle();
  QCOMPARE(scene->wireItems().size(), 1);
  for(WireItem * wire : scene->wireItems())
    QVERIFY2(wire->scenePoints().size() >= 2, "不该留下零长度的导线");
}

void UiWireTest::escapeBehavior()
{
  // Esc 是可改键的动作（「取消 / 取消选择」）：
  // 连线时按 Esc 退出工具但留下已画的线；只落一个点时 Esc 什么都不留下；
  // 选择模式下按 Esc 取消选择
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  QAction * wireAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    const QString text = QString(action->text()).remove(QLatin1Char('&'));
    if(text.startsWith(QStringLiteral("新建")))
      newAction = action;
    else if(text == QStringLiteral("连线"))
      wireAction = action;
  }
  QVERIFY(newAction && wireAction);

  QAction * cancel = window.findChild<QAction *>(QStringLiteral("actCancel"));
  QVERIFY(cancel);
  QCOMPARE(cancel->shortcut(), QKeySequence(Qt::Key_Escape));

  newAction->trigger();
  settle();

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  // 连线模式下直接按 Esc：取消连线并回到选择工具
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
  view->setFocus();
  settle();
  QTest::keyClick(view, Qt::Key_Escape);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);

  const auto click = [view](const QPointF & p) {
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(p));
  };

  // 布线时按 Esc 只是退出工具，已经点出来的那条线要留下
  wireAction->trigger();
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
  click(QPointF(200, 200));
  click(QPointF(360, 200));
  click(QPointF(360, 320));
  settle();
  QCOMPARE(scene->wireItems().size(), 0);   // 还没收笔

  QTest::keyClick(view, Qt::Key_Escape);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);
  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(scene->wireItems().first()->scenePoints().size(), 3);

  // 只点了一个点就 Esc：什么都不该留下
  wireAction->trigger();
  settle();
  click(QPointF(500, 200));
  settle();
  QTest::keyClick(view, Qt::Key_Escape);
  settle();
  QCOMPARE(scene->wireItems().size(), 1);

  // 选择模式下按 Esc：取消选择
  ComponentItem * item = scene->placeComponent(ComponentType::Resistor, QPointF(300.0, 300.0));
  QVERIFY(item);
  item->setSelected(true);
  settle();
  QVERIFY(!scene->selectedItems().isEmpty());
  view->setFocus();
  settle();
  QTest::keyClick(view, Qt::Key_Escape);
  settle();
  QVERIFY2(scene->selectedItems().isEmpty(), "Esc 应当取消选择");
}

void UiWireTest::draggingAComponentDoesNotPullUnrelatedWires()
{
  // 拖动元件时，只有「一开始就接着它的引脚」的导线才跟着走。
  // 早先是每步重新判断「有没有导线顶点压在引脚上」，于是元件扫过一根线时
  // 那根线的顶点会被临时认领、被一路拖走 —— 看起来就是「线被吸过来了」。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * view = currentView(window);
  auto * scene = currentScene(window);
  QVERIFY(view && scene);

  // 一根与元件无关的悬空竖线，自由端正好在元件拖过去要经过的位置
  WireItem * wire = scene->addWire({QPointF(400.0, 600.0), QPointF(400.0, 400.0)});
  QVERIFY(wire);
  ComponentItem * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(430.0, 340.0));
  QVERIFY(resistor);
  scene->clearSelection();
  resistor->setSelected(true);
  settle();

  const QVector<QPointF> before = wire->scenePoints();

  // 往下拖：中途引脚正好压过导线自由端 (400,400)
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(430.0, 340.0)));
  for(int y = 360; y <= 520; y += 20) {
    const QPoint p = view->mapFromScene(QPointF(430.0, y));
    QMouseEvent move(QEvent::MouseMove, QPointF(p), view->viewport()->mapToGlobal(p),
                     Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(view->viewport(), &move);
  }
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(430.0, 520.0)));
  settle();

  QVERIFY(resistor->pos().y() > 400.0);   // 元件确实动了
  const QVector<QPointF> after = wire->scenePoints();
  QCOMPARE(after.size(), before.size());
  for(int i = 0; i < before.size(); ++i) {
    QVERIFY2(QLineF(before.at(i), after.at(i)).length() <= 0.5,
             qPrintable(QStringLiteral("导线第 %1 个点被拖动了").arg(i)));
  }
}

void UiWireTest::pinClickWiring()
{
  // 选择模式下直接点引脚就进入布线，点另一个引脚收笔；
  // 画完仍留在布线状态，可以接着画下一条；点元件本体则只选中
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  scene->placeComponent(ComponentType::Resistor, QPointF(300, 420));
  settle();

  QCOMPARE(view->tool(), SchematicView::Tool::Select);

  // 点上面电阻的左引脚：直接切到布线，并在引脚上起笔
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(270, 300)));
  settle();
  QVERIFY2(view->tool() == SchematicView::Tool::Wire,
           "点引脚应当直接进入布线模式");
  QCOMPARE(scene->wireItems().size(), 0);   // 还没收笔

  // 再点下面电阻的左引脚：这一笔接完，工具仍在布线状态
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(270, 420)));
  settle();
  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
  // 画完这条线仍留在连线模式，光标也保持十字（不是箭头 / 手形）
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);
  const QVector<QPointF> first = scene->wireItems().first()->scenePoints();
  QCOMPARE(first.first(), QPointF(270, 300));
  QCOMPARE(first.last(), QPointF(270, 420));

  // 连续画：再点两个引脚就是第二条线（不用重新按 W）
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(330, 420)));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(330, 300)));
  settle();
  QCOMPARE(scene->wireItems().size(), 2);
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);

  // 第一条线没有被接长（还是 (270,300) → (270,420)），第二条是 (330,420) → (330,300)
  QVector<QPointF> left, right;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    if(pts.first() == QPointF(270, 300))
      left = pts;
    else if(pts.first() == QPointF(330, 420))
      right = pts;
  }
  QVERIFY2(!left.isEmpty(), "找不到 (270,300) 起的那条线");
  QVERIFY2(!right.isEmpty(), "找不到 (330,420) 起的那条线");
  QCOMPARE(left.last(), QPointF(270, 420));
  QCOMPARE(right.last(), QPointF(330, 300));

  // 点元件本体（不是引脚）仍然只是选中，不会误进布线
  view->setTool(SchematicView::Tool::Select);
  scene->clearSelection();
  settle();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 300)));
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);
  QCOMPARE(scene->wireItems().size(), 2);
}


void UiWireTest::rotatedLabelHoverIsNotCrosshair()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  window.activateWindow();
  for(int i = 0; i < 10; ++i)
    QApplication::processEvents(QEventLoop::AllEvents, 20);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);
  auto * item = scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  QVERIFY(item);
  Component c = item->component();
  c.rotation = 90; // 旋转后引脚在上下 (300,270)/(300,330)，标签在左右两侧
  item->setComponent(c);
  item->setRotationAngle(90);
  view->zoomFitPage();
  for(int i = 0; i < 10; ++i)
    QApplication::processEvents(QEventLoop::AllEvents, 20);

  auto hoverAt = [&](const QPointF & scenePt) {
    const QPoint vp = view->mapFromScene(scenePt);
    QMouseEvent ev(QEvent::MouseMove, QPointF(vp),
                   QPointF(view->viewport()->mapToGlobal(vp)),
                   Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(view->viewport(), &ev);
    for(int i = 0; i < 5; ++i)
      QApplication::processEvents(QEventLoop::AllEvents, 10);
    return view->viewport()->cursor().shape();
  };

  // 先在真实引脚上悬停得到十字光标，再移到左侧数值标签上 —— 标签绝不能残留十字
  const QPointF pinTop = item->pinScenePositions().value(0);
  QCOMPARE(hoverAt(pinTop), Qt::CrossCursor);

  const QRectF labelScene = item->mapRectToScene(item->valueLabelRect());
  QVERIFY(!labelScene.isEmpty());
  const QPointF labelPt = labelScene.center() + QPointF(-4.0, 0.0); // 「1」字附近
  QVERIFY(QLineF(labelPt, pinTop).length() > 20.0);                  // 离真实引脚足够远
  QCOMPARE(hoverAt(labelPt), Qt::PointingHandCursor);

  // 另一个真实引脚（下方）同样要是十字
  QCOMPARE(hoverAt(item->pinScenePositions().value(1)), Qt::CrossCursor);
}



void UiWireTest::multiSelectDragDoesNotPullUnselectedNeighborWires()
{
  // 复刻现场：U3 输出经反馈节点接到 C7（C7 未选中），C7 右边串联 R8 及更多右侧元件。
  // 只选中 R8 及右边元件向左拖动：C7 不动，C7 左边的导线端点与反馈竖线不能被带着走。
  MainWindow window;
  window.resize(1400, 900);
  window.show();
  window.activateWindow();
  for(int i = 0; i < 10; ++i)
    QApplication::processEvents(QEventLoop::AllEvents, 20);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  Circuit c;
  auto addComp = [&c](ComponentType type, const QPointF & pos, const QString & ref, double val = 1000.0) {
    Component comp;
    comp.id = c.components.size() + 1;
    comp.type = type;
    comp.pos = pos;
    comp.refdes = ref;
    comp.value = val;
    c.components.append(comp);
  };
  addComp(ComponentType::VoltageSource, QPointF(440, 520), QStringLiteral("V1"), 10.0);
  addComp(ComponentType::Resistor, QPointF(480, 410), QStringLiteral("R5"), 82000.0);
  addComp(ComponentType::Capacitor, QPointF(620, 520), QStringLiteral("C7"), 1e-4);
  addComp(ComponentType::Resistor, QPointF(690, 520), QStringLiteral("R8"), 1000.0);
  addComp(ComponentType::Resistor, QPointF(840, 520), QStringLiteral("R9"), 330.0);
  addComp(ComponentType::Ground, QPointF(440, 600), QStringLiteral("GND"));
  c.wires = {
    Wire{{QPointF(410, 490), QPointF(410, 410), QPointF(450, 410)}}, // 顶点到 R5 左
    Wire{{QPointF(510, 410), QPointF(590, 410)}},                     // R5 右到反馈节点 (590,410)
    Wire{{QPointF(590, 410), QPointF(590, 520)}},                     // 反馈竖线下到 C7 左引脚 (590,520)
    Wire{{QPointF(650, 520), QPointF(660, 520)}},                     // C7 右引脚 (650,520) 到 R8 左引脚 (660,520)
    Wire{{QPointF(720, 520), QPointF(810, 520)}},                     // R8 右引脚到 R9 左引脚
  };
  scene->load(c);
  for(int i = 0; i < 20; ++i)
    QApplication::processEvents(QEventLoop::AllEvents, 20);

  // 选中 R8 和 R9（多个选中元件同时移动），C7 和反馈线保持未选中
  scene->clearSelection();
  ComponentItem * r8 = nullptr;
  ComponentItem * c7 = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().refdes == QLatin1String("R8")) {
      r8 = item;
      item->setSelected(true);
    }
    else if(item->component().refdes == QLatin1String("R9")) {
      item->setSelected(true);
    }
    else if(item->component().refdes == QLatin1String("C7")) {
      c7 = item;
    }
  }
  QVERIFY(r8 && c7);

  const QPointF c7PosBefore = c7->component().pos;
  const QPointF r8PosBefore = r8->scenePos();
  const QPointF startScene = r8->scenePos(); // R8 中心，远离引脚本体命中
  const QPoint vpStart = view->mapFromScene(startScene);

  QMouseEvent press(QEvent::MouseButtonPress, QPointF(vpStart),
                    QPointF(view->viewport()->mapToGlobal(vpStart)), Qt::LeftButton,
                    Qt::LeftButton, Qt::NoModifier);
  QApplication::sendEvent(view->viewport(), &press);
  for(int k = 1; k <= 6; ++k) {
    const QPoint vpMove = view->mapFromScene(startScene + QPointF(-10 * k, 0));
    QMouseEvent move(QEvent::MouseMove, QPointF(vpMove),
                     QPointF(view->viewport()->mapToGlobal(vpMove)), Qt::NoButton,
                     Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view->viewport(), &move);
    QApplication::processEvents(QEventLoop::AllEvents, 10);
  }
  const QPoint vpEnd = view->mapFromScene(startScene + QPointF(-60, 0));
  QMouseEvent release(QEvent::MouseButtonRelease, QPointF(vpEnd),
                      QPointF(view->viewport()->mapToGlobal(vpEnd)), Qt::LeftButton,
                      Qt::NoButton, Qt::NoModifier);
  QApplication::sendEvent(view->viewport(), &release);
  for(int i = 0; i < 10; ++i)
    QApplication::processEvents(QEventLoop::AllEvents, 20);

  // 两个选中元件都只移动了 -60（不多不少）
  QCOMPARE(r8->scenePos().x() - r8PosBefore.x(), -60.0);
  // C7 完全没被拖动
  QCOMPARE(c7->component().pos, c7PosBefore);

  // C7 左边的反馈竖线顶点不应包含任何被拽飞/错位的点：必须在原位（或精确移动 -60 的 x）
  bool foundOriginalFeedback = false;
  for(WireItem * w : scene->wireItems()) {
    const QVector<QPointF> pts = w->scenePoints();
    for(const QPointF & p : pts) {
      // 任何导线顶点都不应偏离网格超过容差，且左侧反馈竖线上端 (510..590,410) 不应被扯乱
      QVERIFY2(std::abs(p.x() - std::round(p.x() / 10.0) * 10.0) < 0.5, "导线顶点不应脱离网格");
    }
    if(pts.size() == 2 && QLineF(pts.at(0), QPointF(590, 410)).length() < 1.0
       && QLineF(pts.at(1), QPointF(590, 520)).length() < 1.0)
      foundOriginalFeedback = true;
  }
  // C7 左引脚 (590,520) 与反馈节点 (590,410) 之间的竖线应当保留（或端点未被拖拽扯偏）
  QVERIFY2(foundOriginalFeedback, "C7 未选中时其左下反馈竖线不应被拖动右边的元件改乱");
}


namespace
{
/// 某个点上有几个方向（上下左右）真的连着导线
int wireDirectionsAt(SchematicScene * scene, const QPointF & j)
{
  bool left = false, right = false, up = false, down = false;
  for(WireItem * w : scene->wireItems()) {
    const QVector<QPointF> pts = w->scenePoints();
    for(int i = 0; i + 1 < pts.size(); ++i) {
      const QPointF a = pts.at(i), b = pts.at(i + 1);
      const double cross = (b.x() - a.x()) * (j.y() - a.y()) - (b.y() - a.y()) * (j.x() - a.x());
      if(std::abs(cross) > 0.5)
        continue;
      if(std::min(a.x(), b.x()) - 0.5 > j.x() || std::max(a.x(), b.x()) + 0.5 < j.x())
        continue;
      if(std::min(a.y(), b.y()) - 0.5 > j.y() || std::max(a.y(), b.y()) + 0.5 < j.y())
        continue;
      if(std::abs(a.y() - j.y()) < 0.5 && a.x() - j.x() < -0.5) left = true;
      if(std::abs(b.y() - j.y()) < 0.5 && b.x() - j.x() > 0.5) right = true;
      if(std::abs(a.x() - j.x()) < 0.5 && a.y() - j.y() < -0.5) up = true;
      if(std::abs(a.x() - j.x()) < 0.5 && a.y() - j.y() > 0.5) down = true;
      if(std::abs(b.y() - j.y()) < 0.5 && b.x() - j.x() < -0.5) left = true;
      if(std::abs(a.y() - j.y()) < 0.5 && a.x() - j.x() > 0.5) right = true;
      if(std::abs(b.x() - j.x()) < 0.5 && b.y() - j.y() > 0.5) down = true;
      if(std::abs(a.x() - j.x()) < 0.5 && a.y() - j.y() > 0.5) up = true;
    }
  }
  return int(left) + int(right) + int(up) + int(down);
}
} // namespace

void UiWireTest::bridgeSpanDragKeepsBothEndsConnected()
{
  // 复刻 111.csm：运放输出经 L 形线往上接到反馈节点（R7 右端 / C6 下端），再往右是 R9。
  // 点选 L 形线里的竖段往左 / 往右拖动：竖段移动，上下水平干线伸缩合并成一条，
  // 全程电气连通、无重叠双线、无假圆点、无悬空尾巴、上方竖直干线不动。
  const auto buildCircuit = [](MainWindow & window, SchematicScene * scene) {
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    scene->placeComponent(ComponentType::OpAmp, QPointF(780, 540));     // 输出 (810,540)
    scene->placeComponent(ComponentType::Resistor, QPointF(790, 430)); // 右引脚 (820,430)
    scene->placeComponent(ComponentType::Capacitor, QPointF(780, 350)); // 右引脚 (810,350)
    scene->placeComponent(ComponentType::Resistor, QPointF(900, 540)); // 左引脚 (870,540)
    scene->placeComponent(ComponentType::Ground, QPointF(400, 700));   // 独立参考 GND，让网表有效
    scene->addWire({QPointF(810, 350), QPointF(840, 350), QPointF(840, 430)});
    scene->addWire({QPointF(840, 430), QPointF(820, 430)});
    scene->addWire({QPointF(840, 430), QPointF(840, 540), QPointF(810, 540)});
    scene->addWire({QPointF(870, 540), QPointF(840, 540)});
    settle();
  };

  const auto verify = [](SchematicScene * scene, double tag, int round) {
    const Circuit circuit = scene->toCircuit();
    const Netlist net = circuit.buildNetlist();
    QVERIFY2(net.valid, "网表应有效");
    int idU4 = -1, idR7 = -1, idR9 = -1;
    for(const Component & c : circuit.components) {
      if(c.type == ComponentType::OpAmp)
        idU4 = c.id;
      if(c.type == ComponentType::Resistor && std::abs(c.pos.x() - 790.0) < 1.0)
        idR7 = c.id;
      if(c.type == ComponentType::Resistor && std::abs(c.pos.x() - 900.0) < 1.0)
        idR9 = c.id;
    }
    const int nU4 = net.nodeOf(idU4, 2), nR7 = net.nodeOf(idR7, 1), nR9 = net.nodeOf(idR9, 0);
    QVERIFY2(nU4 > 0 && nU4 == nR7 && nU4 == nR9,
             qPrintable(QStringLiteral("tag=%1 r=%2 断开 U4=%3 R7=%4 R9=%5")
                        .arg(tag).arg(round).arg(nU4).arg(nR7).arg(nR9)));

    // 上方竖直干线（从 C6 下来到 840,430）必须不动
    bool upperTrunkFound = false;
    for(WireItem * w : scene->wireItems()) {
      const QVector<QPointF> pts = w->scenePoints();
      if(pts.size() == 3 && QLineF(pts.first(), QPointF(810, 350)).length() < 0.5
         && QLineF(pts.at(1), QPointF(840, 350)).length() < 0.5) {
        QVERIFY2(QLineF(pts.last(), QPointF(840, 430)).length() < 0.5,
                 qPrintable(QStringLiteral("tag=%1 r=%2 上方干线被移动").arg(tag).arg(round)));
        upperTrunkFound = true;
      }
    }
    QVERIFY2(upperTrunkFound, "上方干线应保持原样");

    // 非引脚圆点处必须是真分支（>=3 个方向）
    for(const QPointF & j : scene->junctions()) {
      if(scene->isPinPoint(j, 0.5))
        continue;
      QVERIFY2(wireDirectionsAt(scene, j) >= 3,
               qPrintable(QStringLiteral("tag=%1 r=%2 假圆点 (%3,%4)")
                          .arg(tag).arg(round).arg(j.x()).arg(j.y())));
    }

    // 任意两根导线之间不能有共线重叠区间（重叠必须合并成一条，不能两根线）
    const QVector<WireItem *> wires = scene->wireItems();
    for(int a = 0; a < wires.size(); ++a) {
      const QVector<QPointF> pa = wires.at(a)->scenePoints();
      if(pa.size() < 2)
        continue;
      for(int b = a + 1; b < wires.size(); ++b) {
        const QVector<QPointF> pb = wires.at(b)->scenePoints();
        if(pb.size() < 2)
          continue;
        for(int i = 1; i < pa.size(); ++i) {
          for(int j = 1; j < pb.size(); ++j) {
            const QPointF a1 = pa.at(i - 1), a2 = pa.at(i), b1 = pb.at(j - 1), b2 = pb.at(j);
            if(std::abs(a1.y() - a2.y()) < 0.5 && std::abs(b1.y() - b2.y()) < 0.5
               && std::abs(a1.y() - b1.y()) < 0.5) {
              const double lo = std::max(std::min(a1.x(), a2.x()), std::min(b1.x(), b2.x()));
              const double hi = std::min(std::max(a1.x(), a2.x()), std::max(b1.x(), b2.x()));
              QVERIFY2(hi - lo < 0.5,
                       qPrintable(QStringLiteral("tag=%1 r=%2 水平重叠 [%3,%4]@%5")
                                  .arg(tag).arg(round).arg(lo).arg(hi).arg(a1.y())));
            }
            if(std::abs(a1.x() - a2.x()) < 0.5 && std::abs(b1.x() - b2.x()) < 0.5
               && std::abs(a1.x() - b1.x()) < 0.5) {
              const double lo = std::max(std::min(a1.y(), a2.y()), std::min(b1.y(), b2.y()));
              const double hi = std::min(std::max(a1.y(), a2.y()), std::max(b1.y(), b2.y()));
              QVERIFY2(hi - lo < 0.5,
                       qPrintable(QStringLiteral("tag=%1 r=%2 竖直重叠 [%3,%4]@%5")
                                  .arg(tag).arg(round).arg(lo).arg(hi).arg(a1.x())));
            }
          }
        }
      }
    }

    // 不能有悬空尾巴：每根导线的两个端点都要接引脚，或落在别的导线上
    for(WireItem * w : wires) {
      const QVector<QPointF> pts = w->scenePoints();
      if(pts.size() < 2)
        continue;
      for(const QPointF & ep : {pts.first(), pts.last()}) {
        bool ok = scene->isPinPoint(ep, 0.5);
        for(WireItem * other : wires) {
          if(other == w)
            continue;
          const QVector<QPointF> op = other->scenePoints();
          for(int i = 0; i + 1 < op.size(); ++i) {
            const QPointF a = op.at(i), b = op.at(i + 1);
            const double cr = (b.x() - a.x()) * (ep.y() - a.y()) - (b.y() - a.y()) * (ep.x() - a.x());
            if(std::abs(cr) < 0.5 && ep.x() >= std::min(a.x(), b.x()) - 0.5
               && ep.x() <= std::max(a.x(), b.x()) + 0.5
               && ep.y() >= std::min(a.y(), b.y()) - 0.5
               && ep.y() <= std::max(a.y(), b.y()) + 0.5)
              ok = true;
          }
        }
        QVERIFY2(ok, qPrintable(QStringLiteral("tag=%1 r=%2 悬空尾巴 (%3,%4)")
                                .arg(tag).arg(round).arg(ep.x()).arg(ep.y())));
      }
    }
  };

  // 1) 单次左右多距离：未松手与松手后都要满足
  const double dxs[] = {-60, -40, -20, 20, 40, 60};
  for(double dx : dxs) {
    MainWindow window;
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    buildCircuit(window, scene);
    const QPointF start(840, 485);
    const QPoint vpF = view->mapFromScene(start), vpT = view->mapFromScene(start + QPointF(dx, 0));
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, vpF);
    QTest::mouseMove(view->viewport(), vpT);
    settle();
    verify(scene, dx, 0);
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, vpT);
    settle();
    verify(scene, dx, 1);
  }

  // 2) 多轮「拖 → 松手 → 反向再拖」序列
  const QVector<QVector<double>> sequences = {
    {40, -40}, {40, -60}, {-40, 40}, {20, -20, 40, -40, 60, -60}, {-10, 30, -50, 50}
  };
  for(const QVector<double> & seq : sequences) {
    MainWindow window;
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    buildCircuit(window, scene);
    QPointF grab(840, 485);
    for(int r = 0; r < seq.size(); ++r) {
      const QPointF target = grab + QPointF(seq.at(r), 0);
      QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(grab));
      QTest::mouseMove(view->viewport(), view->mapFromScene(target));
      settle();
      verify(scene, seq.at(r), r * 2);
      QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(target));
      settle();
      verify(scene, seq.at(r), r * 2 + 1);
      // 找到移动后的竖段中点作为下一次抓取点
      QPointF nextGrab = target;
      bool found = false;
      for(WireItem * w : scene->wireItems()) {
        const QVector<QPointF> pts = w->scenePoints();
        for(int i = 0; i + 1 < pts.size(); ++i) {
          if(std::abs(pts.at(i).x() - pts.at(i + 1).x()) < 0.5
             && std::abs(pts.at(i).x() - target.x()) < 0.5
             && std::min(pts.at(i).y(), pts.at(i + 1).y()) <= 460
             && std::max(pts.at(i).y(), pts.at(i + 1).y()) >= 510) {
            nextGrab = (pts.at(i) + pts.at(i + 1)) / 2.0;
            found = true;
          }
        }
      }
      QVERIFY2(found, qPrintable(QStringLiteral("第 %1 轮后找不到目标竖段").arg(r)));
      grab = nextGrab;
    }
  }
}

void UiWireTest::componentDragTrimsOverlappingWire()
{
  // 复刻 111.csm 左半边：R5 左右引脚各经一小段横线接到两条竖直导线。
  // 把 R5 往下拖：接在引脚上的横线会折弯，折出来的竖直段与竖导线重叠 ——
  // 重叠部分必须自动合并掉，不能留下两根叠在一起的线或旧位置的圆点。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  // 用 Circuit 建电路再 scene->load：这样 T 形接头处切开的导线会带上「不自动合并」标记，
  // 与打开 111.csm 时的状态一致（否则测不出这个问题）。
  Circuit circuit;
  const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref) {
    Component comp;
    comp.id = circuit.components.size() + 1;
    comp.type = type;
    comp.pos = pos;
    comp.refdes = ref;
    circuit.components.append(comp);
  };
  addComp(ComponentType::Capacitor, QPointF(540, 330), QStringLiteral("C4"));
  addComp(ComponentType::OpAmp, QPointF(530, 520), QStringLiteral("U3"));
  addComp(ComponentType::Ground, QPointF(480, 540), QStringLiteral("GND"));
  addComp(ComponentType::Resistor, QPointF(540, 410), QStringLiteral("R5"));
  circuit.wires = {
    Wire{{QPointF(510, 330), QPointF(480, 330), QPointF(480, 500), QPointF(500, 500)}},
    Wire{{QPointF(510, 410), QPointF(480, 410)}},
    Wire{{QPointF(570, 330), QPointF(590, 330), QPointF(590, 410)}},
    Wire{{QPointF(590, 410), QPointF(590, 520)}},
    Wire{{QPointF(570, 410), QPointF(590, 410)}},
    Wire{{QPointF(560, 520), QPointF(590, 520)}},
    Wire{{QPointF(500, 540), QPointF(480, 540)}},
  };
  scene->load(circuit);
  ComponentItem * r5 = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().refdes == QLatin1String("R5"))
      r5 = item;
  QVERIFY(r5);
  settle();

  const QPointF from = r5->scenePos();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(from));
  QTest::mouseMove(view->viewport(), view->mapFromScene(from + QPointF(0, 40)));
  settle();

  const auto checkState = [&](const char * phase) {
    // 1. 不能有两根导线共线重叠
    const QVector<WireItem *> wires = scene->wireItems();
    for(int a = 0; a < wires.size(); ++a) {
      const QVector<QPointF> pa = wires.at(a)->scenePoints();
      if(pa.size() < 2)
        continue;
      for(int b = a + 1; b < wires.size(); ++b) {
        const QVector<QPointF> pb = wires.at(b)->scenePoints();
        if(pb.size() < 2)
          continue;
        for(int i = 1; i < pa.size(); ++i) {
          for(int j = 1; j < pb.size(); ++j) {
            const QPointF a1 = pa.at(i - 1), a2 = pa.at(i), b1 = pb.at(j - 1), b2 = pb.at(j);
            if(std::abs(a1.x() - a2.x()) < 0.5 && std::abs(b1.x() - b2.x()) < 0.5
               && std::abs(a1.x() - b1.x()) < 0.5) {
              const double lo = std::max(std::min(a1.y(), a2.y()), std::min(b1.y(), b2.y()));
              const double hi = std::min(std::max(a1.y(), a2.y()), std::max(b1.y(), b2.y()));
              QVERIFY2(hi - lo < 0.5,
                       qPrintable(QStringLiteral("%1 存在未合并的竖直重叠线 [%2,%3]@%4")
                                  .arg(phase).arg(lo).arg(hi).arg(a1.x())));
            }
            if(std::abs(a1.y() - a2.y()) < 0.5 && std::abs(b1.y() - b2.y()) < 0.5
               && std::abs(a1.y() - b1.y()) < 0.5) {
              const double lo = std::max(std::min(a1.x(), a2.x()), std::min(b1.x(), b2.x()));
              const double hi = std::min(std::max(a1.x(), a2.x()), std::max(b1.x(), b2.x()));
              QVERIFY2(hi - lo < 0.5,
                       qPrintable(QStringLiteral("%1 存在未合并的水平重叠线 [%2,%3]@%4")
                                  .arg(phase).arg(lo).arg(hi).arg(a1.y())));
            }
          }
        }
      }
    }
    // 2. 不能有悬空线头
    for(WireItem * w : wires) {
      const QVector<QPointF> pts = w->scenePoints();
      if(pts.size() < 2)
        continue;
      for(const QPointF & ep : {pts.first(), pts.last()}) {
        bool ok = scene->isPinPoint(ep, 0.5);
        for(WireItem * other : wires) {
          if(other == w)
            continue;
          const QVector<QPointF> op = other->scenePoints();
          for(int i = 0; i + 1 < op.size(); ++i) {
            const QPointF a = op.at(i), b = op.at(i + 1);
            const double cr = (b.x() - a.x()) * (ep.y() - a.y()) - (b.y() - a.y()) * (ep.x() - a.x());
            if(std::abs(cr) < 0.5 && ep.x() >= std::min(a.x(), b.x()) - 0.5
               && ep.x() <= std::max(a.x(), b.x()) + 0.5
               && ep.y() >= std::min(a.y(), b.y()) - 0.5
               && ep.y() <= std::max(a.y(), b.y()) + 0.5)
              ok = true;
          }
        }
        QVERIFY2(ok, qPrintable(QStringLiteral("%1 悬空线头 (%2,%3)").arg(phase).arg(ep.x()).arg(ep.y())));
      }
    }
    // 3. R5 两个引脚仍然接在左右竖线上（引脚位置落在导线上）
    QVERIFY2(scene->isWirePoint(r5->pinScenePositions().value(0), 0.5),
             qPrintable(QStringLiteral("%1 左引脚脱开").arg(phase)));
    QVERIFY2(scene->isWirePoint(r5->pinScenePositions().value(1), 0.5),
             qPrintable(QStringLiteral("%1 右引脚脱开").arg(phase)));
    // 4. 旧连接点 (590,410) 不应再残留圆点；新连接点 (590,450) 应成为 T 形交点
    QVERIFY2(!scene->junctions().contains(QPointF(590, 410)),
             qPrintable(QStringLiteral("%1 旧位置残留圆点").arg(phase)));
    QVERIFY2(scene->junctions().contains(QPointF(590, 450)),
             qPrintable(QStringLiteral("%1 新位置缺少交点圆点").arg(phase)));
  };

  checkState("拖动未松手");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(from + QPointF(0, 40)));
  settle();
  checkState("松手后");
}

void UiWireTest::deletingBranchMergesRemainingCollinearWires()
{
  // 复刻 111.csm 右半边：C6 右引脚 → 竖直导线 → U4 输出，R7 右引脚经一小段横线搭在竖线上。
  // 删掉那段横线后，竖线上原来的 T 形接头消失，两段共线的竖线必须并回一条。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  QVERIFY(scene);

  Circuit circuit;
  const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref) {
    Component comp;
    comp.id = circuit.components.size() + 1;
    comp.type = type;
    comp.pos = pos;
    comp.refdes = ref;
    circuit.components.append(comp);
  };
  addComp(ComponentType::Capacitor, QPointF(780, 350), QStringLiteral("C6")); // 右引脚 (810,350)
  addComp(ComponentType::Resistor, QPointF(790, 430), QStringLiteral("R7"));  // 右引脚 (820,430)
  addComp(ComponentType::OpAmp, QPointF(780, 540), QStringLiteral("U4"));     // 输出 (810,540)
  circuit.wires = {
    Wire{{QPointF(810, 350), QPointF(840, 350), QPointF(840, 430)}},
    Wire{{QPointF(840, 430), QPointF(820, 430)}},   // 要删掉的横支路
    Wire{{QPointF(840, 430), QPointF(840, 540), QPointF(810, 540)}},
  };
  scene->load(circuit);
  settle();

  // 选中那段横支路并删除
  scene->clearSelection();
  WireItem * branch = nullptr;
  for(WireItem * w : scene->wireItems()) {
    const QVector<QPointF> pts = w->scenePoints();
    if(pts.size() == 2 && QLineF(pts.at(0), QPointF(840, 430)).length() < 0.5
       && QLineF(pts.at(1), QPointF(820, 430)).length() < 0.5)
      branch = w;
  }
  QVERIFY2(branch, "找不到要删的横支路");
  branch->setSelected(true);
  settle();
  scene->deleteSelection();
  settle();

  // 删掉支路后，剩下的两段竖线应当并成一条折线：(810,350)-(840,350)-(840,540)-(810,540)
  bool mergedFound = false;
  int wiresAtJunction = 0;
  for(WireItem * w : scene->wireItems()) {
    const QVector<QPointF> pts = w->scenePoints();
    if(pts.size() == 4
       && QLineF(pts.at(0), QPointF(810, 350)).length() < 0.5
       && QLineF(pts.at(1), QPointF(840, 350)).length() < 0.5
       && QLineF(pts.at(2), QPointF(840, 540)).length() < 0.5
       && QLineF(pts.at(3), QPointF(810, 540)).length() < 0.5)
      mergedFound = true;
    for(const QPointF & p : pts)
      if(QLineF(p, QPointF(840, 430)).length() < 0.5)
        ++wiresAtJunction;
  }
  QVERIFY2(mergedFound, "删掉横支路后，两段共线竖线应当合并成一条");
  QCOMPARE(wiresAtJunction, 0); // 旧的 T 形接头点不再残留成导线顶点
  QVERIFY2(!scene->junctions().contains(QPointF(840, 430)),
           "接头消失后不应残留交点圆点");
}

void UiWireTest::draggingVerticalWireWithPinEndMovesJunctionLive()
{
  // 复刻 22.csm：V1 负极的横线（260,420)-(390,420) 上搭着一根竖线 (300,420)-(300,510)，
  // 竖线下端接 R11 右引脚。把竖线往右拖：竖线滑到新位置，上端交点在拖动过程中就要实时
  // 跟到新位置（旧圆点立即消失），下端用一段水平短线接回 R11 引脚；再拖回去也一样。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  Circuit circuit;
  const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref,
                                  int rotation = 0) {
    Component comp;
    comp.id = circuit.components.size() + 1;
    comp.type = type;
    comp.pos = pos;
    comp.refdes = ref;
    comp.rotation = rotation;
    circuit.components.append(comp);
  };
  addComp(ComponentType::VoltageSource, QPointF(230, 420), QStringLiteral("V1"));
  addComp(ComponentType::Resistor, QPointF(190, 510), QStringLiteral("R10"));
  addComp(ComponentType::Resistor, QPointF(270, 510), QStringLiteral("R11"));
  addComp(ComponentType::Resistor, QPointF(300, 590), QStringLiteral("R13"), 270);
  addComp(ComponentType::VoltageSource, QPointF(250, 640), QStringLiteral("V2"), 180);
  addComp(ComponentType::Ground, QPointF(220, 680), QStringLiteral("GND"));
  circuit.wires = {
    Wire{{QPointF(260, 420), QPointF(390, 420)}},
    Wire{{QPointF(220, 510), QPointF(240, 510)}},
    Wire{{QPointF(220, 640), QPointF(220, 680)}},
    Wire{{QPointF(200, 420), QPointF(160, 420), QPointF(160, 510)}},
    Wire{{QPointF(300, 560), QPointF(300, 510)}},
    Wire{{QPointF(300, 620), QPointF(300, 640), QPointF(280, 640)}},
    Wire{{QPointF(220, 640), QPointF(220, 510)}},
    Wire{{QPointF(300, 510), QPointF(300, 420)}}, // 被拖的竖线
  };
  scene->load(circuit);
  settle();

  const auto hasWire = [&](const QVector<QPointF> & expect) {
    for(WireItem * w : scene->wireItems())
      if(w->scenePoints() == expect)
        return true;
    return false;
  };
  const auto nodeOfPinAt = [&](const QPointF & pos) {
    const Circuit c = scene->toCircuit();
    const Netlist net = c.buildNetlist();
    for(const Component & comp : c.components) {
      for(int i = 0; i < comp.pinPositions().size(); ++i)
        if(QLineF(comp.pinPosition(i), pos).length() < 0.5)
          return net.nodeOf(comp.id, i);
    }
    return -1;
  };
  const auto checkConnected = [&](const char * phase) {
    const int nV1 = nodeOfPinAt(QPointF(260, 420));
    const int nR11 = nodeOfPinAt(QPointF(300, 510));
    const int nR13 = nodeOfPinAt(QPointF(300, 560));
    QVERIFY2(nV1 > 0 && nV1 == nR11 && nV1 == nR13,
             qPrintable(QStringLiteral("%1 断开 V1=%2 R11=%3 R13=%4").arg(phase).arg(nV1).arg(nR11).arg(nR13)));
  };

  const QPointF start(300, 465);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
  settle();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
  QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(40, 0)));
  settle();
  // 拖动未松手：竖线已经滑到 x=340，上端交点实时跟过去，旧交点消失，下端有水平短线接回引脚
  QVERIFY2(hasWire({QPointF(340, 510), QPointF(340, 420)}), "拖动中竖线应已移到 x=340");
  QVERIFY2(hasWire({QPointF(300, 510), QPointF(340, 510)}), "拖动中下端应有水平短线接回 R11");
  QVERIFY2(scene->junctions().contains(QPointF(340, 420)), "拖动中上端新交点圆点应实时出现");
  QVERIFY2(!scene->junctions().contains(QPointF(300, 420)), "拖动中旧位置圆点应实时消失");
  checkConnected("拖动中");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(start + QPointF(40, 0)));
  settle();
  QVERIFY2(scene->junctions().contains(QPointF(340, 420)), "松手后上端新交点应保留");
  QVERIFY2(!scene->junctions().contains(QPointF(300, 420)), "松手后旧位置不应有圆点");
  checkConnected("松手后");

  // 再往左拖回原位：下端的水平短线退化消失，竖线回到 x=300
  const QPointF start2(340, 465);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start2));
  settle();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start2));
  QTest::mouseMove(view->viewport(), view->mapFromScene(start2 + QPointF(-40, 0)));
  settle();
  QVERIFY2(hasWire({QPointF(300, 510), QPointF(300, 420)}), "拖回原位后竖线应回到 x=300");
  QVERIFY2(!hasWire({QPointF(300, 510), QPointF(340, 510)}), "拖回原位后水平短线应收掉");
  QVERIFY2(scene->junctions().contains(QPointF(300, 420)), "拖回原位后旧交点圆点应回来");
  QVERIFY2(!scene->junctions().contains(QPointF(340, 420)), "拖回原位后新位置不应有圆点");
  checkConnected("拖回原位");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(start2 + QPointF(-40, 0)));
  settle();
  checkConnected("拖回松手后");
}

void UiWireTest::undoAfterWireMergeRestoresOriginalWires()
{
  // 画两条竖线，把第二条拖到第一条正下方 → 两条首尾相接自动合并成一条。
  // 这时按 Ctrl+Z 应当撤销整次拖动，回到原来两条线各自的位置（不能停在「合并前、
  // 两条线贴在一起」的中间状态）。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->addWire({QPointF(300, 300), QPointF(300, 400)}); // 竖线 1
  scene->addWire({QPointF(300, 500), QPointF(300, 600)}); // 竖线 2
  settle();

  // 点选竖线 2，往上拖 100 → 变成 (300,400)-(300,500)，与竖线 1 首尾相接并合并
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(300, 550)));
  settle();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(300, 550)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 450)));
  settle();
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(300, 450)));
  settle();

  const auto hasWire = [&](const QVector<QPointF> & expect) {
    for(WireItem * w : scene->wireItems())
      if(w->scenePoints() == expect)
        return true;
    return false;
  };
  QCOMPARE(scene->wireItems().size(), 1);
  QVERIFY2(hasWire({QPointF(300, 300), QPointF(300, 500)}), "拖动后两条竖线应合并成一条");

  // 点一下合并后的线，再撤销
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(300, 450)));
  settle();
  QAction * undoAction = nullptr;
  QAction * redoAction = nullptr;
  for(QAction * action : window.findChildren<QAction *>())
    if(action->text() == QStringLiteral("撤销"))
      undoAction = action;
  for(QAction * action : window.findChildren<QAction *>())
    if(action->text() == QStringLiteral("重做"))
      redoAction = action;
  QVERIFY(undoAction && redoAction);
  QVERIFY2(undoAction->isEnabled(), "撤销应当可用");
  undoAction->trigger();
  settle();
  QVERIFY2(hasWire({QPointF(300, 300), QPointF(300, 400)})
           && hasWire({QPointF(300, 500), QPointF(300, 600)}),
           "撤销后应回到原来两条竖线各自的位置");

  // 重做回到合并后的状态
  redoAction->trigger();
  settle();
  QVERIFY2(hasWire({QPointF(300, 300), QPointF(300, 500)}), "重做后应回到合并后的一条线");
}

void UiWireTest::draggingWireSegmentRefreshesJunctionsLive()
{
  // 复刻 3.csm：CT1 次级下端经 L 形线接到 GND，U1 的 + 输入也经一小段线接到 GND。
  // 点选 L 形线的水平段往上拖：拖动过程中交点圆点就要实时跟着重算
  // （新接头立即出现），不能等松手才刷新。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  Circuit circuit;
  const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref,
                                  bool mirrorY = false) {
    Component comp;
    comp.id = circuit.components.size() + 1;
    comp.type = type;
    comp.pos = pos;
    comp.refdes = ref;
    comp.mirrorY = mirrorY;
    circuit.components.append(comp);
  };
  addComp(ComponentType::OpAmp, QPointF(620, 440), QStringLiteral("U1"), true);
  addComp(ComponentType::Ground, QPointF(550, 470), QStringLiteral("GND"));
  addComp(ComponentType::Resistor, QPointF(510, 420), QStringLiteral("R2"));
  addComp(ComponentType::CurrentTransformer, QPointF(420, 430), QStringLiteral("CT1"));
  circuit.wires = {
    Wire{{QPointF(540, 420), QPointF(590, 420)}},
    Wire{{QPointF(590, 460), QPointF(550, 460), QPointF(550, 470)}},
    Wire{{QPointF(480, 420), QPointF(450, 420)}},
    Wire{{QPointF(450, 440), QPointF(450, 470), QPointF(550, 470)}}, // 被拖的 L 形线
  };
  scene->load(circuit);
  settle();
  QVERIFY2(scene->junctions().contains(QPointF(550, 470)), "初始 GND 处应有交点圆点");

  // 点选 L 形线的水平段，往上拖 30
  const QPointF start(500, 470);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
  settle();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
  QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, -30)));
  settle();

  // 拖动未松手：水平段抬到 y=440，CT1 引脚处和 (550,460) 处的新交点必须已经出现
  QVERIFY2(scene->junctions().contains(QPointF(450, 440)), "拖动中 CT1 引脚处的新交点应实时出现");
  QVERIFY2(scene->junctions().contains(QPointF(550, 460)), "拖动中 (550,460) 的新交点应实时出现");

  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(start + QPointF(0, -30)));
  settle();

  // 松手后：被拖线合并成 (450,440)-(550,440)-(550,470)，U1 那段重叠的竖线被剪掉
  bool movedWireFound = false;
  for(WireItem * w : scene->wireItems()) {
    const QVector<QPointF> pts = w->scenePoints();
    if(pts.size() == 3 && QLineF(pts.at(0), QPointF(450, 440)).length() < 0.5
       && QLineF(pts.at(1), QPointF(550, 440)).length() < 0.5
       && QLineF(pts.at(2), QPointF(550, 470)).length() < 0.5)
      movedWireFound = true;
  }
  QVERIFY2(movedWireFound, "松手后应得到 (450,440)-(550,440)-(550,470) 的走线");
  QVERIFY2(scene->junctions().contains(QPointF(550, 460)), "松手后 U1 接点圆点应在 (550,460)");
}

void UiWireTest::draggingHorizontalSegmentExtendsVerticalWire()
{
  // 复刻 test.csm：U1 的 + 输入经 (590,460)-(590,490)-(550,490) 接到 (550,490)，
  // 这里同时是 CT1 的 L 形线和通往 GND 引脚的短竖线 (550,490)-(550,500) 的端点。
  // 三根导线端点凑成的接头没有支路接头：点选水平段往上拖时，接头端要锚在竖线上
  // （竖线跟着延长），不能把端点一起拖走留下断开的线头。
  const auto buildCircuit = [](MainWindow & window, SchematicScene * scene) {
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    Circuit circuit;
    const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref,
                                    bool mirrorY = false) {
      Component comp;
      comp.id = circuit.components.size() + 1;
      comp.type = type;
      comp.pos = pos;
      comp.refdes = ref;
      comp.mirrorY = mirrorY;
      circuit.components.append(comp);
    };
    addComp(ComponentType::OpAmp, QPointF(620, 440), QStringLiteral("U1"), true);
    addComp(ComponentType::Ground, QPointF(550, 500), QStringLiteral("GND"));
    addComp(ComponentType::Resistor, QPointF(510, 420), QStringLiteral("R2"));
    addComp(ComponentType::CurrentTransformer, QPointF(420, 430), QStringLiteral("CT1"));
    circuit.wires = {
      Wire{{QPointF(480, 420), QPointF(450, 420)}},
      Wire{{QPointF(590, 460), QPointF(590, 490), QPointF(550, 490)}}, // 被拖的水平段
      Wire{{QPointF(540, 420), QPointF(590, 420)}},
      Wire{{QPointF(550, 490), QPointF(550, 500)}},                   // 通往 GND 引脚的竖线
      Wire{{QPointF(550, 490), QPointF(450, 490), QPointF(450, 440)}}, // CT1 的 L 形线
    };
    scene->load(circuit);
    settle();
  };
  const auto hasWire = [](SchematicScene * scene, const QVector<QPointF> & expect) {
    for(WireItem * w : scene->wireItems())
      if(w->scenePoints() == expect)
        return true;
    return false;
  };

  MainWindow window;
  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);
  buildCircuit(window, scene);
  QVERIFY2(scene->junctions().contains(QPointF(550, 490)), "初始交点应在 (550,490)");

  const QPointF start(570, 490);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
  settle();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
  QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, -20)));
  settle();
  QVERIFY2(hasWire(scene, {QPointF(590, 460), QPointF(590, 470), QPointF(550, 470)}),
           "拖动中水平段应升到 y=470");
  QVERIFY2(hasWire(scene, {QPointF(550, 470), QPointF(550, 500)}),
           "拖动中通往 GND 的竖线应延长到 y=470（接头不能断开）");
  QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(450, 490), QPointF(450, 440)}),
           "CT1 的 L 形线应保持原位");
  QVERIFY2(scene->junctions().contains(QPointF(550, 490)),
           "CT1 的 L 形线仍应接在竖线上（(550,490) 有交点）");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(start + QPointF(0, -20)));
  settle();
  QVERIFY2(hasWire(scene, {QPointF(590, 460), QPointF(590, 470), QPointF(550, 470)}),
           "松手后走线保持");
  QVERIFY2(hasWire(scene, {QPointF(550, 470), QPointF(550, 500)}),
           "松手后竖线保持延长");
  QVERIFY2(scene->junctions().contains(QPointF(550, 490)), "松手后 CT1 仍接在竖线上");

  // 再拖回 y=490：竖线要跟着收回去，不能多出一截悬空的线头
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(570, 470)));
  settle();
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(570, 470)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(570, 490)));
  settle();
  QVERIFY2(hasWire(scene, {QPointF(590, 460), QPointF(590, 490), QPointF(550, 490)}),
           "拖回 y=490 后水平段回到原位");
  QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
           "拖回后竖线应收回原位（不能多出一截线头）");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(570, 490)));
  settle();
  QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
           "松手后竖线保持原位");
  QVERIFY2(scene->junctions().contains(QPointF(550, 490)), "松手后交点回到 (550,490)");
}
void UiWireTest::draggingHorizontalSegmentLeavesNoStub()
{
  // 三个场景共用同一份初始电路：水平段在 y=470，通往 GND 的竖线是
  // (550,470)-(550,500)，CT1 的 L 形线接在 (550,490)。
  const auto loadScene = [](MainWindow & window) {
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    Circuit circuit;
    const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref,
                                    bool mirrorY = false) {
      Component comp;
      comp.id = circuit.components.size() + 1;
      comp.type = type;
      comp.pos = pos;
      comp.refdes = ref;
      comp.mirrorY = mirrorY;
      circuit.components.append(comp);
    };
    addComp(ComponentType::OpAmp, QPointF(620, 440), QStringLiteral("U1"), true);
    addComp(ComponentType::Ground, QPointF(550, 500), QStringLiteral("GND"));
    addComp(ComponentType::Resistor, QPointF(510, 420), QStringLiteral("R2"));
    addComp(ComponentType::CurrentTransformer, QPointF(420, 430), QStringLiteral("CT1"));
    circuit.wires = {
      Wire{{QPointF(480, 420), QPointF(450, 420)}},
      Wire{{QPointF(590, 460), QPointF(590, 470), QPointF(550, 470)}}, // 被拖的水平段
      Wire{{QPointF(540, 420), QPointF(590, 420)}},
      Wire{{QPointF(550, 470), QPointF(550, 500)}},                   // 通往 GND 的竖线
      Wire{{QPointF(550, 490), QPointF(450, 490), QPointF(450, 440)}}, // CT1 的 L 形线
    };
    currentScene(window)->load(circuit);
    settle();
  };
  const auto hasWire = [](SchematicScene * scene, const QVector<QPointF> & expect) {
    for(WireItem * w : scene->wireItems())
      if(w->scenePoints() == expect)
        return true;
    return false;
  };
  const auto hasPoint = [](SchematicScene * scene, const QPointF & point) {
    for(WireItem * w : scene->wireItems())
      for(const QPointF & p : w->scenePoints())
        if(QLineF(p, point).length() <= 0.5)
          return true;
    return false;
  };

  // 1) 往下拖过接头（y=470 → 500）：竖线端头要收到最近的连接点 (550,490)
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    const QPointF start(570, 470);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    settle();
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 30)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(590, 460), QPointF(590, 500), QPointF(550, 500)}),
             "拖动中水平段应降到 y=500");
    QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
             "拖动中 GND 竖线应收到 CT1 的接头处 (550,490)");
    QVERIFY2(!hasPoint(scene, QPointF(550, 470)), "拖动中不应再留着 (550,470) 的悬空线头");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, 30)));
    settle();
    QVERIFY2(!hasPoint(scene, QPointF(550, 470)), "松手后不应出现悬空线头");
    QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
             "松手后 GND 竖线仍接在 CT1 的接头与 GND 引脚之间");
    QVERIFY2(scene->junctions().contains(QPointF(550, 500)), "松手后 GND 引脚处应有交点");
  }

  // 2) 先点竖线（在 T 形接头 (550,490) 处切成两段），再把水平段拖回 y=490：
  //    上方那一段 (550,470)-(550,490) 已经多余，必须删掉
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(550, 480)));
    settle();
    const QPointF start(570, 470);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(590, 460), QPointF(590, 490), QPointF(550, 490)}),
             "拖动中水平段应回到 y=490");
    QVERIFY2(!hasPoint(scene, QPointF(550, 470)),
             "拖动中多余的 (550,470)-(550,490) 那一段应已删掉");
    QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
             "拖动中 GND 竖线应只剩 (550,490)-(550,500)");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(!hasPoint(scene, QPointF(550, 470)), "松手后不应留着悬空线头");
    QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
             "松手后 GND 竖线保持 (550,490)-(550,500)");
    QVERIFY2(scene->junctions().contains(QPointF(550, 490)), "松手后接头圆点在 (550,490)");
  }

  // 3) 同一次拖动里分两步（先到 480，再到 490）：每次都要从按下时的竖线形状重算，
  //    否则固定端 470 已经不在竖线上，滑动失效、退回折台阶而留下线头
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    const QPointF start(570, 470);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 10)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(550, 480), QPointF(550, 500)}),
             "拖到 y=480 时竖线应收到 (550,480)-(550,500)");
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(590, 460), QPointF(590, 490), QPointF(550, 490)}),
             "再拖到 y=490 时水平段应回到原位");
    QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}),
             "再拖到 y=490 时竖线应收到 (550,490)-(550,500)");
    QVERIFY2(!hasPoint(scene, QPointF(550, 470)), "拖动中不应留下 (550,470) 的线头");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(!hasPoint(scene, QPointF(550, 470)), "松手后不应留下 (550,470) 的线头");
    QVERIFY2(hasWire(scene, {QPointF(550, 490), QPointF(550, 500)}), "松手后竖线保持原位");
  }
}

void UiWireTest::draggingSegmentDownKeepsBranchConnected()
{
  // 复刻用户电路：U4 输出经 (610,610)-(670,610) 接 R9，R7 右端经 L 形线
  // (640,500)-(650,500)-(650,610) 搭在这段水平线中间 (650,610) 形成 T 形接头。
  // 把水平段往下拖 20：R7 的 L 形支路要跟着延长到 (650,630)，不能停在 610 让接头断开。
  const auto loadScene = [](MainWindow & window) {
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    Circuit circuit;
    const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref,
                                    bool mirrorY = false) {
      Component comp;
      comp.id = circuit.components.size() + 1;
      comp.type = type;
      comp.pos = pos;
      comp.refdes = ref;
      comp.mirrorY = mirrorY;
      circuit.components.append(comp);
    };
    addComp(ComponentType::Resistor, QPointF(610, 500), QStringLiteral("R7"));
    addComp(ComponentType::OpAmp, QPointF(580, 610), QStringLiteral("U4"), true);
    addComp(ComponentType::Resistor, QPointF(700, 610), QStringLiteral("R9"));
    circuit.wires = {
      Wire{{QPointF(580, 500), QPointF(550, 500), QPointF(550, 590)}}, // R7 左端 → U4 的 - 输入
      Wire{{QPointF(610, 610), QPointF(670, 610)}},                   // U4 输出 → R9，被拖的水平段
      Wire{{QPointF(640, 500), QPointF(650, 500), QPointF(650, 610)}}, // R7 右端下来的 L 形支路
    };
    currentScene(window)->load(circuit);
    settle();
  };
  const auto hasWire = [](SchematicScene * scene, const QVector<QPointF> & expect) {
    for(WireItem * w : scene->wireItems())
      if(w->scenePoints() == expect)
        return true;
    return false;
  };

  // 1) 按在接头左侧（(625,610)）往下拖：左边折到 y=630，支路延长到 (650,630)
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    const QPointF start(625, 610);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(610, 610), QPointF(610, 630), QPointF(650, 630)}),
             "拖动中左侧水平段应折到 y=630");
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 630)}),
             "拖动中 R7 的 L 形支路应延长到 (650,630)");
    QVERIFY2(hasWire(scene, {QPointF(650, 610), QPointF(670, 610)}), "R9 那一侧应保持不动");
    QVERIFY2(scene->junctions().contains(QPointF(650, 610)), "R9 一侧的接头仍在 (650,610)");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 630)}),
             "松手后支路保持延长，接头没有断开");
    QVERIFY2(scene->junctions().contains(QPointF(650, 610)), "松手后 R9 一侧的接头仍在");
  }

  // 2) 按在接头右侧（(660,610)）往下拖：右边折到 y=630，支路同样要延长
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    const QPointF start(660, 610);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(650, 630), QPointF(670, 630), QPointF(670, 610)}),
             "拖动中右侧水平段应折到 y=630");
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 630)}),
             "拖动中 R7 的 L 形支路应延长到 (650,630)");
    QVERIFY2(hasWire(scene, {QPointF(610, 610), QPointF(650, 610)}), "U4 那一侧应保持不动");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 630)}),
             "松手后支路保持延长，接头没有断开");
  }

  // 3) 按在接头左侧往左拖：接头端不能横向离开支路，导线不能被拖开
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    const QPointF start(625, 610);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(-20, 0)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(610, 610), QPointF(650, 610)}),
             "往左拖时 U4 输出到接头的水平段不能被拖短");
    QVERIFY2(hasWire(scene, {QPointF(650, 610), QPointF(670, 610)}), "R9 那一侧应保持不动");
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 610)}),
             "支路应保持原位");
    QVERIFY2(scene->junctions().contains(QPointF(650, 610)), "接头圆点仍在 (650,610)");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(-20, 0)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(610, 610), QPointF(650, 610)}), "松手后水平段仍完整");
    QVERIFY2(scene->junctions().contains(QPointF(650, 610)), "松手后接头仍在");
  }

  // 4) 按在接头附近（落在端点抓取半径内）往左拖：也不能把接头拉断
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    const QPointF start(645, 610);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(-20, 0)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(610, 610), QPointF(650, 610)}), "往左拖时水平段不能变短");
    QVERIFY2(hasWire(scene, {QPointF(650, 610), QPointF(670, 610)}), "R9 那一侧应保持不动");
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 610)}),
             "支路应保持原位");
    QVERIFY2(scene->junctions().contains(QPointF(650, 610)), "接头圆点仍在 (650,610)");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(-20, 0)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(610, 610), QPointF(650, 610)}), "松手后水平段仍完整");
  }

  // 5) 先往下拖（支路延长），再抓住接头处的端点往上、再往右下拖：
  //    端点要一直受支路约束，不能变成 R9 引脚上的一根竖线
  {
    MainWindow window;
    loadScene(window);
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(660, 610)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(660, 650)));
    settle();
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(660, 650)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(650, 650), QPointF(670, 650), QPointF(670, 610)}),
             "右边那段应先折到 y=650");
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 650)}),
             "支路应延长到 (650,650)");
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(650, 650)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(660, 640)));
    settle();
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(670, 650)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(650, 650), QPointF(670, 650), QPointF(670, 610)}),
             "端点被支路约束，不能变成 R9 引脚上的竖线");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(670, 650)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(650, 650), QPointF(670, 650), QPointF(670, 610)}),
             "松手后走线保持完整");
    QVERIFY2(hasWire(scene, {QPointF(640, 500), QPointF(650, 500), QPointF(650, 650)}),
             "支路保持延长");
  }
}
void UiWireTest::draggingHorizontalSegmentSlidesJunctionDot()
{
  // 复刻新版 3.csm：CT1 次级下端经 L 形线接到 GND 竖线上（竖线 (550,470)-(550,500) 下端是 GND），
  // 水平段 (450,490)-(550,490) 的右端搭在那根竖线中间。
  // 把水平段上下拖：端点要沿竖线滑动（拖动中只有一个圆点，不能旧位置还留一个）。
  const auto buildCircuit = [](MainWindow & window, SchematicScene * scene) {
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    Circuit circuit;
    const auto addComp = [&circuit](ComponentType type, const QPointF & pos, const QString & ref,
                                    bool mirrorY = false) {
      Component comp;
      comp.id = circuit.components.size() + 1;
      comp.type = type;
      comp.pos = pos;
      comp.refdes = ref;
      comp.mirrorY = mirrorY;
      circuit.components.append(comp);
    };
    addComp(ComponentType::OpAmp, QPointF(620, 440), QStringLiteral("U1"), true);
    addComp(ComponentType::Ground, QPointF(550, 500), QStringLiteral("GND"));
    addComp(ComponentType::Resistor, QPointF(510, 420), QStringLiteral("R2"));
    addComp(ComponentType::CurrentTransformer, QPointF(420, 430), QStringLiteral("CT1"));
    circuit.wires = {
      Wire{{QPointF(480, 420), QPointF(450, 420)}},
      Wire{{QPointF(590, 460), QPointF(550, 460), QPointF(550, 470)}},
      Wire{{QPointF(540, 420), QPointF(590, 420)}},
      Wire{{QPointF(550, 470), QPointF(550, 500)}},
      Wire{{QPointF(450, 440), QPointF(450, 490), QPointF(550, 490)}}, // 被拖的 L 形线
    };
    scene->load(circuit);
    settle();
  };
  const auto hasWire = [](SchematicScene * scene, const QVector<QPointF> & expect) {
    for(WireItem * w : scene->wireItems())
      if(w->scenePoints() == expect)
        return true;
    return false;
  };

  // 1) 往上拖 20：水平段滑到 y=470，圆点跟着滑到 (550,470)，旧位置 (550,490) 立刻消失
  {
    MainWindow window;
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    buildCircuit(window, scene);
    QVERIFY2(scene->junctions().contains(QPointF(550, 490)), "初始交点应在 (550,490)");
    const QPointF start(500, 490);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    settle();
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, -20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(450, 440), QPointF(450, 470), QPointF(550, 470)}),
             "拖动中水平段应滑到 y=470（端点沿竖线滑动）");
    QVERIFY2(scene->junctions().contains(QPointF(550, 470)), "拖动中圆点应在 (550,470)");
    QVERIFY2(!scene->junctions().contains(QPointF(550, 490)),
             "拖动中旧位置 (550,490) 不应还留着圆点");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, -20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(450, 440), QPointF(450, 470), QPointF(550, 470)}),
             "松手后走线保持");
    QVERIFY2(scene->junctions().contains(QPointF(550, 470)) && !scene->junctions().contains(QPointF(550, 490)),
             "松手后圆点只在 (550,470)");
  }

  // 2) 往下拖 20：拖出了竖线两端之外 —— 竖线延长到新位置，拖动中也只有一个圆点
  {
    MainWindow window;
    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);
    buildCircuit(window, scene);
    const QPointF start(500, 490);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    settle();
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(start));
    QTest::mouseMove(view->viewport(), view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(hasWire(scene, {QPointF(450, 440), QPointF(450, 510), QPointF(550, 510)}),
             "拖动中水平段应滑到 y=510");
    QVERIFY2(hasWire(scene, {QPointF(550, 470), QPointF(550, 510)}),
             "竖线应延长到新位置 y=510");
    QVERIFY2(scene->junctions().contains(QPointF(550, 500)),
             "拖动中 GND 引脚处应只有一个圆点");
    QVERIFY2(!scene->junctions().contains(QPointF(550, 490)), "拖动中旧位置不应有圆点");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(start + QPointF(0, 20)));
    settle();
    QVERIFY2(scene->junctions().contains(QPointF(550, 500)) && !scene->junctions().contains(QPointF(550, 490)),
             "松手后圆点位置与拖动中一致");
  }
}

void UiWireTest::pinHoverShowsCrosshair()
{
  // 选择模式下停在引脚上是十字、停在元件本体是手形、空白处是箭头；
  // 引脚上已经接了导线（甚至导线被选中）时也一样
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  // 从元件库拖进来的元件是选中的：选中态下引脚也要显示十字
  scene->componentItems().first()->setSelected(true);
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);

  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(270, 300)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 元件本体（不是引脚）→ 手形（原有的「可点 / 可拖」提示）
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 300)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::PointingHandCursor);

  // 从本体移到引脚（同一元件内）→ 也要变回十字
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(270, 300)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 空白处 → 箭头
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(500, 500)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::ArrowCursor);

  // 换到布线工具：哪里都是十字
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);
  view->setTool(SchematicView::Tool::Select);
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::ArrowCursor);

  // 转 90° 后引脚在上下两端：悬停仍应是十字
  scene->componentItems().first()->setRotationAngle(90);
  settle();
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 270)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);
  scene->componentItems().first()->setRotationAngle(0);
  settle();

  // 引脚本身上已经接了导线：鼠标停在上面仍应是十字、点下去仍能起笔
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(270, 300)));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(330, 300)));
  settle();
  QCOMPARE(scene->wireItems().size(), 1);

  // 回到选择工具，停在已经接了线的左引脚上；导线被选中时也一样
  view->setTool(SchematicView::Tool::Select);
  settle();
  scene->clearSelection();
  scene->wireItems().first()->setSelected(true);
  settle();
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(270, 300)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 导线端点抓手范围（离引脚 8 个单位）内也应该是十字
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(278, 300)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 点下去（稍微偏开引脚一点也算）仍应直接进入布线，而不是去选中 / 拖动元件
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(278, 300)));
  settle();
  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
}

void UiWireTest::wireOverComponentIsSelectable()
{
  // 导线从电阻的左引脚直接连到右引脚时，整条线都压在电阻本体上。
  // 导线要画在元件上面、能点中（否则怎么点都只选中电阻，删不掉这条线）。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  ComponentItem * resistor =
    scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  QVERIFY(resistor);
  WireItem * wire = scene->addWire({QPointF(270, 300), QPointF(330, 300)});
  QVERIFY(wire);
  settle();

  // 点在电阻正中（也是导线的中间）：选中的应当是导线
  scene->clearSelection();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 300)));
  settle();
  QVERIFY2(wire->isSelected(), "压在电阻上的导线应当能点中");
  QVERIFY2(!resistor->isSelected(), "点在导线上不该选中电阻");

  // 点在电阻本体上（避开导线）：仍然选中电阻
  scene->clearSelection();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 310)));
  settle();
  QVERIFY2(resistor->isSelected(), "避开导线的位置仍应选中电阻");
  QVERIFY2(!wire->isSelected(), "点在电阻本体上不该选中导线");
}

void UiWireTest::deletingWireSegmentKeepsRest()
{
  // 折线只高亮被点中的那一段：按 Delete 也应该只删这一段，剩下的段保留
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  WireItem * wire = scene->addWire({QPointF(200, 200), QPointF(400, 200),
                                    QPointF(400, 320), QPointF(200, 320)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  // 点右边的竖段（第 1 段）
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(400, 260)));
  settle();
  QVERIFY2(wire->isSelected(), "点导线应当选中它");
  QCOMPARE(wire->activeSegment(), 1);

  // 走真正的 Delete 键
  window.activateWindow();
  view->setFocus();
  settle();
  QTest::keyClick(&window, Qt::Key_Delete);
  settle();

  // 原来的四段折线变成两段：上面的横段和下面的横段
  QCOMPARE(scene->wireItems().size(), 2);
  bool top = false;
  bool bottom = false;
  for(WireItem * remaining : scene->wireItems()) {
    const QVector<QPointF> pts = remaining->scenePoints();
    if(pts == QVector<QPointF>({QPointF(200, 200), QPointF(400, 200)}))
      top = true;
    if(pts == QVector<QPointF>({QPointF(400, 320), QPointF(200, 320)}))
      bottom = true;
  }
  QVERIFY2(top, "上面的横段应当保留");
  QVERIFY2(bottom, "下面的横段应当保留");
}

void UiWireTest::ctrlClickMultiSelect()
{
  // 同一根折线按住 Ctrl 点不同线段可以多选 / 取消；Ctrl+点另一根导线
  // 也能把两根线一起选中
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  WireItem * first = scene->addWire({QPointF(200, 200), QPointF(400, 200),
                                     QPointF(400, 320), QPointF(200, 320)});
  WireItem * second = scene->addWire({QPointF(500, 200), QPointF(600, 200)});
  QVERIFY(first && second);
  settle();
  scene->clearSelection();
  settle();

  // 先点上面的横段
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 200)));
  settle();
  QVERIFY(first->isSelected());
  QCOMPARE(first->selectedSegments(), QSet<int>({0}));

  // Ctrl+点右边的竖段 → 两段都选中
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier,
                    view->mapFromScene(QPointF(400, 260)));
  settle();
  QVERIFY(first->isSelected());
  QCOMPARE(first->selectedSegments(), QSet<int>({0, 1}));

  // 再 Ctrl+点竖段 → 取消这一段，只剩横段
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier,
                    view->mapFromScene(QPointF(400, 260)));
  settle();
  QVERIFY(first->isSelected());
  QCOMPARE(first->selectedSegments(), QSet<int>({0}));

  // Ctrl+点横段 → 最后一段也取消，整条线取消选中
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier,
                    view->mapFromScene(QPointF(300, 200)));
  settle();
  QVERIFY(!first->isSelected());
  QVERIFY(first->selectedSegments().isEmpty());

  // Ctrl+点另一根导线：两根线一起选中；再点一次取消那一根
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 200)));
  settle();
  QVERIFY(first->isSelected());
  QCOMPARE(first->selectedSegments(), QSet<int>({0}));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier,
                    view->mapFromScene(QPointF(550, 200)));
  settle();
  QVERIFY2(first->isSelected(), "Ctrl+点另一根线不该把第一根取消");
  QVERIFY2(second->isSelected(), "Ctrl+点应当选中第二根线");
  QCOMPARE(second->selectedSegments(), QSet<int>({0}));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier,
                    view->mapFromScene(QPointF(550, 200)));
  settle();
  QVERIFY(first->isSelected());
  QVERIFY(!second->isSelected());

  // 多选后删除：只删选中的两段，剩下的竖段保留
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 200)));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier,
                    view->mapFromScene(QPointF(300, 320)));
  settle();
  QCOMPARE(first->selectedSegments(), QSet<int>({0, 2}));
  window.activateWindow();
  view->setFocus();
  settle();
  QTest::keyClick(&window, Qt::Key_Delete);
  settle();
  QCOMPARE(scene->wireItems().size(), 2);
  bool foundVertical = false;
  bool foundSecond = false;
  for(WireItem * wire : scene->wireItems()) {
    if(wire->scenePoints() == QVector<QPointF>({QPointF(400, 200), QPointF(400, 320)}))
      foundVertical = true;
    if(wire->scenePoints() == QVector<QPointF>({QPointF(500, 200), QPointF(600, 200)}))
      foundSecond = true;
  }
  QVERIFY2(foundVertical, "只删选中的两段，竖段应当保留");
  QVERIFY2(foundSecond, "另一根导线不应被删");
}

void UiWireTest::rubberBandSelectsWireSegments()
{
  // 框选只框住折线的一段时，只高亮（并只删除）框住的那一段
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  WireItem * wire = scene->addWire({QPointF(200, 200), QPointF(400, 200),
                                    QPointF(400, 320), QPointF(200, 320)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  // 框住上面的横段（不碰到左右竖段）
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(220, 180)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(380, 220)));
  settle();
  // 拖动过程中就只亮框住的段（不能等松手才收窄）
  QVERIFY2(wire->isSelected(), "框选拖动过程中就应当选中这根导线");
  QCOMPARE(wire->selectedSegments(), QSet<int>({0}));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(380, 220)));
  settle();

  QVERIFY2(wire->isSelected(), "框选应当选中这根导线");
  QCOMPARE(wire->selectedSegments(), QSet<int>({0}));

  window.activateWindow();
  view->setFocus();
  settle();
  QTest::keyClick(&window, Qt::Key_Delete);
  settle();

  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(scene->wireItems().first()->scenePoints(),
           QVector<QPointF>({QPointF(400, 200), QPointF(400, 320),
                             QPointF(200, 320)}));
}

void UiWireTest::clickingAnotherWireOrSegmentUpdatesHighlightImmediately()
{
  // 换到另一根导线、或同一根折线换到另一段（不按 Ctrl、也不移动鼠标）：
  // 新高亮应当立刻出现，旧的那段立刻恢复普通导线颜色
  const auto render = [](SchematicScene * scene, const QRectF & source) {
    QImage image(int(source.width()), int(source.height()), QImage::Format_ARGB32);
    image.fill(Qt::white);
    {
      QPainter painter(&image);
      painter.setRenderHint(QPainter::Antialiasing, true);
      scene->render(&painter, QRectF(0, 0, image.width(), image.height()), source);
    }
    return image;
  };
  const auto sample = [](const QImage & image, const QRectF & source,
                         const QPointF & scenePoint) {
    const int x = int(scenePoint.x() - source.left());
    const int y = int(scenePoint.y() - source.top());
    QColor best(Qt::white);
    double bestDist = -1.0;
    for(int dy = -4; dy <= 4; ++dy) {
      for(int dx = -4; dx <= 4; ++dx) {
        const QColor c = image.pixelColor(x + dx, y + dy);
        const double dist = 765.0 - (c.red() + c.green() + c.blue());
        if(dist > bestDist) {
          bestDist = dist;
          best = c;
        }
      }
    }
    return best;
  };
  const auto distance = [](const QColor & a, const QColor & b) {
    return std::abs(a.red() - b.red()) + std::abs(a.green() - b.green())
           + std::abs(a.blue() - b.blue());
  };
  const QColor selected = Theme::selected();
  const QColor wire = Theme::wire();
  const QRectF source(150, 150, 300, 200);

  // 场景 1：换到另一根导线
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    WireItem * first = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
    WireItem * second = scene->addWire({QPointF(200, 300), QPointF(400, 300)});
    QVERIFY(first && second);
    settle();
    scene->clearSelection();
    settle();

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(300, 200)));
    settle();
    QVERIFY(first->isSelected());

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(300, 300)));
    settle();
    QVERIFY2(second->isSelected(), "点另一根导线应当切换选中");
    QVERIFY2(!first->isSelected(), "原来那根导线应当取消选中");
    QCOMPARE(second->selectedSegments(), QSet<int>({0}));

    const QImage image = render(scene, source);
    const QColor secondColour = sample(image, source, QPointF(300, 300));
    const QColor firstColour = sample(image, source, QPointF(300, 200));
    QVERIFY2(distance(secondColour, selected) < distance(secondColour, wire),
             qPrintable(QStringLiteral("B 段颜色 %1 应当更接近选中色 %2")
                        .arg(secondColour.name(), selected.name())));
    QVERIFY2(distance(firstColour, wire) < distance(firstColour, selected),
             qPrintable(QStringLiteral("A 段颜色 %1 应当更接近导线色 %2")
                        .arg(firstColour.name(), wire.name())));
  }

  // 场景 2：同一根折线换到另一段
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    WireItem * wireItem = scene->addWire({QPointF(200, 200), QPointF(400, 200),
                                          QPointF(400, 320), QPointF(200, 320)});
    QVERIFY(wireItem);
    settle();
    scene->clearSelection();
    settle();

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(300, 200)));
    settle();
    QCOMPARE(wireItem->selectedSegments(), QSet<int>({0}));

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(400, 260)));
    settle();
    QCOMPARE(wireItem->selectedSegments(), QSet<int>({1}));

    const QImage image = render(scene, source);
    const QColor top = sample(image, source, QPointF(300, 200));
    const QColor right = sample(image, source, QPointF(400, 260));
    QVERIFY2(distance(top, wire) < distance(top, selected),
             qPrintable(QStringLiteral("上段颜色 %1 应当恢复普通导线色 %2")
                        .arg(top.name(), wire.name())));
    QVERIFY2(distance(right, selected) < distance(right, wire),
             qPrintable(QStringLiteral("右段颜色 %1 应当变成选中色 %2")
                        .arg(right.name(), selected.name())));
  }
}

void UiWireTest::doubleClickWireSelectsWholeWire()
{
  // 双击折线的任意一段：整条折线都选中（再按 Delete 删整条）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  WireItem * wire = scene->addWire({QPointF(200, 200), QPointF(400, 200),
                                    QPointF(400, 320), QPointF(200, 320)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  // 先单击选中其中一段
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 200)));
  settle();
  QCOMPARE(wire->selectedSegments(), QSet<int>({0}));

  // 双击另一段 → 整条线选中
  QTest::mouseDClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                     view->mapFromScene(QPointF(400, 260)));
  settle();
  QVERIFY2(wire->isSelected(), "双击后导线应当保持选中");
  QVERIFY2(wire->selectedSegments().isEmpty(), "双击应当选中整条折线，而不是某一段");

  window.activateWindow();
  view->setFocus();
  settle();
  QTest::keyClick(&window, Qt::Key_Delete);
  settle();
  QCOMPARE(scene->wireItems().size(), 0);
}

void UiWireTest::draggingRightSegmentExpandsOnlyRightSide()
{
  // 11.csm 里的回形导线：点右边竖段拖动，只让右边移动（右边扩大），左边不动
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  ComponentItem * resistor =
    scene->placeComponent(ComponentType::Resistor, QPointF(330, 300));
  QVERIFY(resistor);
  WireItem * wire = scene->addWire({QPointF(300, 300), QPointF(180, 300),
                                    QPointF(180, 420), QPointF(490, 420),
                                    QPointF(490, 300), QPointF(360, 300)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  const QPoint from = view->mapFromScene(QPointF(490, 360));
  const QPoint to = view->mapFromScene(QPointF(590, 360));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), to);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  const QVector<QPointF> expected = {
    QPointF(300, 300), QPointF(180, 300), QPointF(180, 420),
    QPointF(590, 420), QPointF(590, 300), QPointF(360, 300)
  };
  QCOMPARE(wire->scenePoints(), expected);
}

void UiWireTest::draggingBottomSegmentOnlyMovesVertically()
{
  // 拖回形导线的底边：横段只能上下拖，左右拖不动（否则两条竖边会被带歪）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(330, 300));
  WireItem * wire = scene->addWire({QPointF(300, 300), QPointF(180, 300),
                                    QPointF(180, 420), QPointF(490, 420),
                                    QPointF(490, 300), QPointF(360, 300)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  const QVector<QPointF> before = wire->scenePoints();

  // 左右拖：底边不动
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 420)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(400, 420)));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(400, 420)));
  settle();
  QCOMPARE(wire->scenePoints(), before);

  // 上下拖：底边向下移 50，左右竖边跟着拉长
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 420)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 470)));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(300, 470)));
  settle();
  const QVector<QPointF> expected = {
    QPointF(300, 300), QPointF(180, 300), QPointF(180, 470),
    QPointF(490, 470), QPointF(490, 300), QPointF(360, 300)
  };
  QCOMPARE(wire->scenePoints(), expected);
}

void UiWireTest::draggingTopRightSegmentCreatesStep()
{
  // 11.csm：右上角那条横线一端接着 R1 的引脚、另一端是右上角。
  // 向上拖，应当在**引脚位置**折出一个直角台阶：接引脚的一侧不动，
  // 右侧抬高（对应截图里的台阶形状）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(420, 210));
  WireItem * wire = scene->addWire({QPointF(390, 210), QPointF(210, 210),
                                    QPointF(210, 400), QPointF(670, 400),
                                    QPointF(670, 210), QPointF(450, 210)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  const QPoint from = view->mapFromScene(QPointF(570, 210));
  const QPoint to = view->mapFromScene(QPointF(570, 100));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), to);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  const QVector<QPointF> expected = {
    QPointF(390, 210), QPointF(210, 210), QPointF(210, 400),
    QPointF(670, 400), QPointF(670, 100), QPointF(450, 100),
    QPointF(450, 210)
  };
  QCOMPARE(wire->scenePoints(), expected);
}

void UiWireTest::wireToolKeepsCrosshair()
{
  // 连线模式下光标始终是十字：画完线、从元件上移到空白处都不能变回
  // 箭头 / 手形；切回选择模式后导线上的十字要清掉
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  settle();
  view->centerOn(QPointF(300, 300));
  window.activateWindow();
  settle();
  // 先把鼠标移到空白处，避免窗口刚显示时继承上一次的悬停状态
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(600, 500)));
  settle();

  // 选择模式下悬停在元件本体：手形
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 310)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::PointingHandCursor);

  // 不移动鼠标直接切到连线工具：旧的手形光标要马上清掉
  view->setTool(SchematicView::Tool::Wire);
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 移到元件外面的空白处 / 再移回元件上 / 再移出去：都要保持十字
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(600, 500)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 310)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(600, 500)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 画一条线：起点在元件上，终点在空白处，右键收尾
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 310)));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 400)));
  QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 400)));
  settle();

  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
  QCOMPARE(scene->wireItems().size(), 1);
  QVERIFY2(scene->wireItems().first()->cursor().shape() == Qt::CrossCursor,
           "刚画出来的导线也应当带十字光标");
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 画完后再从元件上移到空白处，仍然保持十字
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(600, 500)));
  settle();
  QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

  // 切回选择工具：导线上的十字要清掉
  view->setTool(SchematicView::Tool::Select);
  settle();
  QCOMPARE(scene->wireItems().first()->cursor().shape(), Qt::ArrowCursor);
}

void UiWireTest::wireEndsOnExistingWire()
{
  // 画一条线，终点落在已有的导线上：这一笔应当直接接完（T 形接头），
  // 不用再双击 / 右键收尾，并出现交点
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->addWire({QPointF(400, 200), QPointF(400, 400)});
  settle();
  view->setTool(SchematicView::Tool::Wire);
  settle();

  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(200, 300)));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(400, 300)));
  settle();

  QCOMPARE(view->tool(), SchematicView::Tool::Wire);
  QCOMPARE(scene->wireItems().size(), 2);
  bool found = false;
  for(WireItem * wire : scene->wireItems()) {
    if(wire->scenePoints() == QVector<QPointF>({QPointF(200, 300), QPointF(400, 300)}))
      found = true;
  }
  QVERIFY2(found, "应当得到 (200,300) → (400,300) 这条线");
  QVERIFY2(scene->junctions().contains(QPointF(400, 300)),
           "终点落在已有导线上应当出现交点");
}

void UiWireTest::draggingSingleSegmentWireMovesFreely()
{
  // 只有一段的导线（两个顶点）没有相邻段可歪，拖它应当能自由平移，
  // 包括沿着线段方向移动（竖线向上 / 向下）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  WireItem * wire = scene->addWire({QPointF(710, 600), QPointF(710, 500)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  const QPoint from = view->mapFromScene(QPointF(710, 550));
  const QPoint to = view->mapFromScene(QPointF(710, 450));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), to);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  const QVector<QPointF> expected = {
    QPointF(710, 500), QPointF(710, 400)
  };
  QCOMPARE(wire->scenePoints(), expected);
}

void UiWireTest::rubberBandMultiSegmentMovesTogether()
{
  // 框选一根折线的两段后，按住其中一段拖动应当整组一起动，
  // 不能因为按下就把选择收窄成一段
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  WireItem * wire = scene->addWire({QPointF(320, 500), QPointF(320, 300),
                                    QPointF(500, 300)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  // 框住竖段和横段
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(300, 280)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(520, 520)));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(520, 520)));
  settle();
  QCOMPARE(wire->selectedSegments(), QSet<int>({0, 1}));

  // 按住竖段拖动：整条折线一起右移 50
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(320, 400)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(370, 400)));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(370, 400)));
  settle();

  const QVector<QPointF> expected = {
    QPointF(370, 500), QPointF(370, 300), QPointF(550, 300)
  };
  QCOMPARE(wire->scenePoints(), expected);
}

void UiWireTest::draggingWireKeepsConnections()
{
  // 场景 1：横线右端接在竖线上，拖横线时右端留在竖线上、左端被延长
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    scene->addWire({QPointF(470, 560), QPointF(470, 400), QPointF(650, 400)});
    WireItem * left = scene->addWire({QPointF(290, 480), QPointF(470, 480)});
    QVERIFY(left);
    settle();
    scene->clearSelection();
    settle();

    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(380, 480)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(280, 480)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(280, 480)));
    settle();

    const QVector<QPointF> expected = {
      QPointF(190, 480), QPointF(470, 480)
    };
    QCOMPARE(left->scenePoints(), expected);
    QVERIFY2(scene->junctions().contains(QPointF(470, 480)),
             "右端应当仍然接在竖线上（T 形交点还在）");
  }

  // 场景 2：竖线中间接着横线，拖竖线时横线的连接端跟着走
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    WireItem * vertical = scene->addWire({QPointF(310, 270), QPointF(310, 590)});
    WireItem * branch = scene->addWire({QPointF(310, 510), QPointF(420, 510)});
    QVERIFY(vertical && branch);
    settle();
    scene->clearSelection();
    settle();

    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(310, 400)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(360, 400)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(360, 400)));
    settle();

    // 按下时在交点处切开：被按住的上面一侧移到右边，支路仍接在下面一侧。
    QCOMPARE(scene->wireItems().size(), 3);
    QCOMPARE(vertical->scenePoints(), QVector<QPointF>({QPointF(360, 270), QPointF(360, 510)}));
    QCOMPARE(branch->scenePoints(), QVector<QPointF>({QPointF(310, 510), QPointF(420, 510)}));
    bool lowerKept = false;
    for(WireItem * wire : scene->wireItems()) {
      if(wire->scenePoints() == QVector<QPointF>({QPointF(310, 510), QPointF(310, 590)}))
        lowerKept = true;
    }
    QVERIFY2(lowerKept, "交点下面那一侧应当留在原处");
  }
}

void UiWireTest::wireOverlapMerge()
{
  // 场景 1：整根线完全叠到已有导线上 → 重复线直接并掉
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    scene->placeComponent(ComponentType::Resistor, QPointF(510, 340));
    const QVector<QPointF> loop = {
      QPointF(480, 340), QPointF(380, 340), QPointF(380, 530),
      QPointF(680, 530), QPointF(680, 340), QPointF(540, 340)
    };
    WireItem * loopWire = scene->addWire(loop);
    WireItem * right = scene->addWire({QPointF(730, 440), QPointF(730, 490)});
    QVERIFY(loopWire && right);
    settle();
    scene->clearSelection();
    settle();

    // 抓住右边竖线中间往左拖 50，正好叠到回形导线的右边上
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(730, 465)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(680, 465)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(680, 465)));
    settle();

    QCOMPARE(scene->wireItems().size(), 1);
    QCOMPARE(scene->wireItems().first()->scenePoints(), loop);
  }

  // 场景 2：只有一段被盖住 → 只剪掉被盖住的那段，其余保留
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    QVERIFY(scene);

    const QVector<QPointF> big = {
      QPointF(420, 300), QPointF(420, 480),
      QPointF(740, 480), QPointF(740, 310)
    };
    WireItem * bigWire = scene->addWire(big);
    WireItem * small = scene->addWire({QPointF(490, 550), QPointF(490, 480),
                                       QPointF(550, 480)});
    QVERIFY(bigWire && small);
    settle();

    scene->mergeWireWithNeighbors(small);
    settle();

    QCOMPARE(scene->wireItems().size(), 2);
    bool foundVertical = false;
    bool foundBig = false;
    for(WireItem * wire : scene->wireItems()) {
      if(wire->scenePoints() == QVector<QPointF>({QPointF(490, 550), QPointF(490, 480)}))
        foundVertical = true;
      if(wire->scenePoints() == big)
        foundBig = true;
    }
    QVERIFY2(foundVertical, "被盖住的横段剪掉后，竖段应当保留");
    QVERIFY2(foundBig, "大 U 形线应当保持不变");
    QVERIFY2(scene->junctions().contains(QPointF(490, 480)),
             "竖段接在大横线上应当出现交点");
  }
}

void UiWireTest::draggingComponentPullsBranchAndMergesOverlap()
{
  // 场景 1：R2 右引脚落在回形导线竖段中间，往左拖 → 拉出分支线，原导线不动
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    scene->placeComponent(ComponentType::Resistor, QPointF(490, 290));
    ComponentItem * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(390, 350));
    QVERIFY(r2);
    WireItem * loop = scene->addWire({
      QPointF(520, 290), QPointF(570, 290), QPointF(570, 400),
      QPointF(420, 400), QPointF(420, 290), QPointF(460, 290)
    });
    QVERIFY(loop);
    settle();
    scene->clearSelection();
    settle();

    QVERIFY2(scene->junctions().contains(QPointF(420, 350)),
             "R2 右引脚落在导线中间时应当显示交点");

    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(390, 350)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(340, 350)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(340, 350)));
    settle();

    QCOMPARE(r2->pos(), QPointF(340, 350));
    QCOMPARE(loop->scenePoints(), QVector<QPointF>({
      QPointF(520, 290), QPointF(570, 290), QPointF(570, 400),
      QPointF(420, 400), QPointF(420, 290), QPointF(460, 290)
    }));
    QCOMPARE(scene->wireItems().size(), 2);
    bool foundBranch = false;
    for(WireItem * wire : scene->wireItems()) {
      if(wire == loop)
        continue;
      if(wire->scenePoints() == QVector<QPointF>({QPointF(420, 350), QPointF(370, 350)}))
        foundBranch = true;
    }
    QVERIFY2(foundBranch, "应当在 R2 右侧拉出一条到原连接点的线");
    QVERIFY2(scene->junctions().contains(QPointF(420, 350)),
             "原连接点应当保留交点");
  }

  // 场景 2：R2 往上拖 → 分支线和原竖段重叠，松手后应当合并
  {
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto * scene = currentScene(window);
    auto * view = currentView(window);
    QVERIFY(scene && view);

    scene->placeComponent(ComponentType::Resistor, QPointF(490, 290));
    ComponentItem * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(390, 350));
    QVERIFY(r2);
    WireItem * loop = scene->addWire({
      QPointF(520, 290), QPointF(570, 290), QPointF(570, 400),
      QPointF(420, 400), QPointF(420, 290), QPointF(460, 290)
    });
    QVERIFY(loop);
    settle();
    scene->clearSelection();
    settle();

    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(390, 350)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(390, 220)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(390, 220)));
    settle();

    QCOMPARE(r2->pos(), QPointF(390, 220));
    QCOMPARE(loop->scenePoints(), QVector<QPointF>({
      QPointF(520, 290), QPointF(570, 290), QPointF(570, 400),
      QPointF(420, 400), QPointF(420, 220)
    }));
    QCOMPARE(scene->wireItems().size(), 2);
    bool foundHorizontal = false;
    for(WireItem * wire : scene->wireItems()) {
      if(wire == loop)
        continue;
      if(wire->scenePoints() == QVector<QPointF>({QPointF(420, 290), QPointF(460, 290)}))
        foundHorizontal = true;
    }
    QVERIFY2(foundHorizontal, "接 R1 左引脚的横线应当保留");
    QVERIFY2(scene->junctions().contains(QPointF(420, 290)),
             "横线接在竖段上的连接点应当出现交点");
  }
}

void UiWireTest::pinAtWireCornerShowsJunctionAndPullsBranch()
{
  // 引脚在导线拐角上：先显示交点；把元件往左上拖时，从原拐角拉出
  // 一条新线连到引脚，回形导线本身不跟着变形
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  scene->placeComponent(ComponentType::Resistor, QPointF(490, 290));
  ComponentItem * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(390, 290));
  QVERIFY(r2);
  WireItem * loop = scene->addWire({
    QPointF(520, 290), QPointF(570, 290), QPointF(570, 400),
    QPointF(420, 400), QPointF(420, 290), QPointF(460, 290)
  });
  QVERIFY(loop);
  settle();
  scene->clearSelection();
  settle();

  QVERIFY2(scene->junctions().contains(QPointF(420, 290)),
           "引脚在导线拐角上时应当显示交点");
  QVERIFY2(!scene->junctions().contains(QPointF(520, 290)),
           "导线只在引脚处收尾（单分支）时不应多画交点");

  // 抓住 R2 往左上拖：左 50、上 70
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(QPointF(390, 290)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(340, 220)));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(340, 220)));
  settle();

  QCOMPARE(r2->pos(), QPointF(340, 220));
  QCOMPARE(scene->wireItems().size(), 2);
  bool foundMain = false;
  bool foundTop = false;
  for(WireItem * wire : scene->wireItems()) {
    if(wire->scenePoints() == QVector<QPointF>({
      QPointF(520, 290), QPointF(570, 290), QPointF(570, 400),
      QPointF(420, 400), QPointF(420, 220), QPointF(370, 220)}))
      foundMain = true;
    if(wire->scenePoints() == QVector<QPointF>({QPointF(420, 290), QPointF(460, 290)}))
      foundTop = true;
  }
  QVERIFY2(foundMain, "应当从原拐角拉出一条线连到 R2 新引脚");
  QVERIFY2(foundTop, "接 R1 左引脚的横线应当保留");
  QVERIFY2(scene->junctions().contains(QPointF(420, 290)),
           "原拐角处应当保留交点");
}

void UiWireTest::gndDragUpDoesNotLeaveStub()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);
  ComponentItem * gnd = scene->placeComponent(ComponentType::Ground, QPointF(360, 290));
  QVERIFY(gnd);
  scene->addWire({QPointF(230, 260), QPointF(530, 260)});
  scene->addWire({QPointF(360, 290), QPointF(360, 260)});
  settle();
  scene->clearSelection();
  settle();

  // 向上拖 20：竖直导线应当只缩短到 GND 新引脚与横线之间，不能把横线那一端
  // 也一起带上去，留下横线上方的一小截。
  QPoint start = view->mapFromScene(QPointF(360, 300));
  QPoint end = view->mapFromScene(QPointF(360, 280));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    start);
  QTest::mouseMove(view->viewport(), end);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      end);
  settle();
  QCOMPARE(gnd->component().pos, QPointF(360, 270));

  bool verticalOk = false;
  bool stub = false;
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> p = wire->scenePoints();
    if(p == QVector<QPointF>({QPointF(360, 270), QPointF(360, 260)})
       || p == QVector<QPointF>({QPointF(360, 260), QPointF(360, 270)}))
      verticalOk = true;
    for(const QPointF & point : p) {
      if(point.y() < 260.0 - 0.5)
        stub = true;
    }
  }
  QVERIFY2(verticalOk, "GND 向上拖 20 后，竖直导线应当只缩短到新引脚和横线之间");
  QVERIFY2(!stub, "横线上方不应多出导线");

  // 再拖 10，引脚正好落到横线上：竖直导线应当消失，只剩横线。
  start = view->mapFromScene(QPointF(360, 280));
  end = view->mapFromScene(QPointF(360, 270));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, start);
  QTest::mouseMove(view->viewport(), end);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, end);
  settle();
  QCOMPARE(gnd->component().pos, QPointF(360, 260));
  QCOMPARE(scene->wireItems().size(), 1);
  QCOMPARE(scene->wireItems().first()->scenePoints(),
           QVector<QPointF>({QPointF(230, 260), QPointF(530, 260)}));
}

void UiWireTest::gndDragThroughWireKeepsConnection()
{
  // 复现 111.csm：GND 在底部横线 (270,530)-(650,530) 下方，经短引线 (450,550)-(450,530) 接地。
  // 把 GND 往上拖过横线（中途会经过 y=530 让短引线缩成零长度）：
  // 连接不应断掉，GND 与左侧回路仍应在同一个地上。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  auto * view = currentView(window);
  QVERIFY(scene && view);

  Circuit circuit;
  Component r1;
  r1.id = 1;
  r1.refdes = QStringLiteral("R1");
  r1.type = ComponentType::Resistor;
  r1.value = 1000.0;
  r1.pos = QPointF(340, 350);
  circuit.components.append(r1);
  Component r2;
  r2.id = 2;
  r2.refdes = QStringLiteral("R2");
  r2.type = ComponentType::Resistor;
  r2.value = 1000.0;
  r2.pos = QPointF(530, 350);
  circuit.components.append(r2);
  Component gndComp;
  gndComp.id = 3;
  gndComp.refdes = QStringLiteral("GND");
  gndComp.type = ComponentType::Ground;
  gndComp.pos = QPointF(450, 550);
  circuit.components.append(gndComp);
  Wire loopWire;
  loopWire.points = {QPointF(310, 350), QPointF(270, 350), QPointF(270, 530),
                     QPointF(650, 530), QPointF(650, 350), QPointF(560, 350)
                    };
  circuit.wires.append(loopWire);
  circuit.wires.append(Wire{{QPointF(500, 350), QPointF(370, 350)}});
  circuit.wires.append(Wire{{QPointF(450, 550), QPointF(450, 530)}});
  scene->load(circuit);
  scene->clearSelection();
  settle();

  ComponentItem * gnd = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::Ground)
      gnd = item;
  }
  QVERIFY(gnd);

  const auto groundNet = [&]() {
    return scene->toCircuit().buildNetlist().nodeOf(1, 0); // R1 引脚所在节点号，接地则应为 0
  };
  QVERIFY2(groundNet() == 0, "初始状态回路应当接地");

  // 连续多步把 GND 从 y=550 往上拖过 y=530 到 y=500
  const QPoint grabStart = view->mapFromScene(gnd->component().pos + QPointF(0, 10));
  const QPoint grabEnd = view->mapFromScene(QPointF(450, 500) + QPointF(0, 10));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, grabStart);
  for(int step = 1; step <= 25; ++step) {
    const QPoint pt = grabStart + (grabEnd - grabStart) * (double(step) / 25.0);
    QTest::mouseMove(view->viewport(), pt);
    QApplication::processEvents();
  }
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, grabEnd);
  settle();

  QVERIFY2(gnd->component().pos.y() < 525.0,
           qPrintable(QStringLiteral("GND 应已越过横线，当前位置 %1").arg(gnd->component().pos.y())));
  QVERIFY2(groundNet() == 0,
           "把 GND 往上拖过原来连接的横线后，短引线不应消失导致回路脱离地");

  // 再拖回原位：照样连着，也不该多出残留的孤立短段
  const QPoint backStart = view->mapFromScene(gnd->component().pos + QPointF(0, 10));
  const QPoint backEnd = view->mapFromScene(QPointF(450, 550) + QPointF(0, 10));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, backStart);
  for(int step = 1; step <= 25; ++step) {
    const QPoint pt = backStart + (backEnd - backStart) * (double(step) / 25.0);
    QTest::mouseMove(view->viewport(), pt);
    QApplication::processEvents();
  }
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, backEnd);
  settle();

  QVERIFY2(groundNet() == 0, "把 GND 拖回原位后回路仍应接地");
}

void UiWireTest::pinCircleCoversWire()
{
  // 导线画在元件上面，但引脚白圈要盖住导线：导线端点落在引脚中心时，
  // 引脚中心应当是白圈的填充色，而不是导线色
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  QVERIFY(scene);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  WireItem * wire = scene->addWire({QPointF(330, 300), QPointF(430, 300)});
  QVERIFY(wire);
  settle();
  scene->clearSelection();
  settle();

  const QRectF source(280, 270, 100, 60);
  QImage image(100, 60, QImage::Format_ARGB32);
  image.fill(Qt::white);
  {
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    scene->render(&painter, QRectF(0, 0, image.width(), image.height()), source);
  }
  const QColor centre = image.pixelColor(330 - int(source.left()),
                                         300 - int(source.top()));
  const auto distance = [](const QColor & a, const QColor & b) {
    return std::abs(a.red() - b.red()) + std::abs(a.green() - b.green())
           + std::abs(a.blue() - b.blue());
  };
  QVERIFY2(distance(centre, Theme::symbolFill()) < distance(centre, Theme::wire()),
           qPrintable(QStringLiteral("引脚中心颜色 %1 应当更接近引脚填充色 %2")
                      .arg(centre.name(), Theme::symbolFill().name())));
}

int main(int argc, char * argv[])
{
  QApplication app(argc, argv);

  // QTest 的日志默认写 stdout，而 Windows CI 上**这个进程的 stdout 收不到**
  // （实测一行都没进 ctest 的日志，QTest 的 PASS/FAIL 和 qwarn 全丢）。
  // 所以让它写到文件，跑完原样倒到 stderr —— stderr 各平台都通。
  QStringList args;
  for(int i = 0; i < argc; ++i)
    args << QString::fromLocal8Bit(argv[i]);
  const QString logPath = QDir(QCoreApplication::applicationDirPath())
                          .filePath(QStringLiteral("test_ui_wire-qtest.log"));
  QFile::remove(logPath);
  args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

  UiWireTest testCase;
  const int failures = QTest::qExec(&testCase, args);

  QFile logFile(logPath);
  if(logFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
    const QByteArray data = logFile.readAll();
    logFile.close();
    std::fwrite(data.constData(), 1, size_t(data.size()), stderr);
    std::fflush(stderr);
  }
  QFile::remove(logPath);
  return failures;
}

#include "test_ui_wire.moc"
