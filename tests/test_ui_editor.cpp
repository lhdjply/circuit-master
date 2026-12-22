#include "core/Circuit.h"
#include "core/ComponentLibrary.h"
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
#include <QFontMetricsF>
#include <QGraphicsPathItem>
#include <QKeyEvent>
#include <QTextCursor>
#include <QGraphicsSceneMouseEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QImage>
#include <QLayout>
#include <QMenu>
#include <QToolBar>
#include <QToolButton>
#include <QMouseEvent>
#include <QScrollBar>
#include <QSettings>
#include <QMimeData>
#include <QSet>
#include <QTabWidget>
#include <QtTest/QTest>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QPainter>
#include <QPushButton>
#include <QTest>
#include <QTimer>
#include <QWidget>
#include <cmath>
#include <cstdio>

using namespace csm;

class UiEditorTest : public QObject
{
    Q_OBJECT

  private slots:
    void initTestCase();
    void componentLabelsCanBeDragged();
    void gndLabelCanBeDragged();
    void logicGatePinsStayOnGrid();
    void alignAndDistributeDoTheExpectedThing();
    void selectedComponentValueUsesSelectionColour();
    void switchTogglesOnClickOnlyWhileSimulating();
    void pushButtonActsOnlyWhileHeld();
    void rotationHitArea();
    void spaceRotatesSelection();
    void undoRedoEdits();
    void dragComponentFromLibrary();
    void copyPasteAndMirror();
    void multiSelectionDrag();
    void cutCopyPasteFromEditMenu();
    void copyPasteAcrossTabs();
    void everyComponentTypeHasASymbol();
    void currentSourceShowsItsWaveformMark();
    void measureProbeIconShowsLeadLine();
    void netLabelIconIsCentred();
    void rotatedNetLabelHitArea();
    void probeCirclesMatchVoltageSource();
    void contextMenuOffersCopyForAnySelection();
    void potentiometerSliderChangesWiper();
    void themeSwitchKeepsToolbarMetrics();
    void measureProbeReadsTheWire();
    void measureProbeUsesTheNearerWireEnd();
    void measureProbeSumsTheSegmentCurrent();
    void measureProbeBoxStaysReadableWhenRotated();
    void shortcutsWorkOnANewTab();
    void rightButtonDragPansTheCanvas();
    void rotatedLabelsSitCloseToTheSymbol();
    void zoomHudUsesResourceIcons();
    void customComponentLibraryDefinition();
    void customLibraryAppearsInLibrary();
    void builtinSymbolsComeFromJson();
    void builtinDefaultsComeFromJson();
    void allBuiltinComponentsHaveJsonSymbols();
    void componentTypeTagsComeFromJson();
    void labelLayoutComesFromJson();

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

void UiEditorTest::initTestCase()
{
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言按中文写的
  // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
  // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
  // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::setvbuf(stderr, nullptr, _IONBF, 0);
  csm::installQtTranslations(qApp);
}

void UiEditorTest::componentLabelsCanBeDragged()
{
  // 标号与数值可以单独拖动，拖完之后元件本身不动、连线也不动
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  auto * item = scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  QVERIFY(item);
  settle();
  const QPointF before = item->pos();
  QCOMPARE(item->component().refLabelOffset, QPointF());

  // 标号只有在元件选中之后才算进命中区（否则周围一大片空白都能点中）
  item->setSelected(true);
  settle();

  // 在标号上按下并拖动
  const QRectF refRect = item->refLabelRect();
  QVERIFY(!refRect.isEmpty());
  const QPointF from = item->mapToScene(refRect.center());
  const QPointF to = from + QPointF(40.0, -50.0);

  auto * press = new QGraphicsSceneMouseEvent(QEvent::GraphicsSceneMousePress);
  press->setButton(Qt::LeftButton);
  press->setButtons(Qt::LeftButton);
  press->setPos(from);
  press->setScenePos(from);
  press->setScreenPos(view->mapFromScene(from));
  press->setButtonDownScenePos(Qt::LeftButton, from);
  QApplication::sendEvent(scene, press);
  delete press;

  auto * move = new QGraphicsSceneMouseEvent(QEvent::GraphicsSceneMouseMove);
  move->setButton(Qt::LeftButton);
  move->setButtons(Qt::LeftButton);
  move->setPos(to);
  move->setScenePos(to);
  move->setScreenPos(view->mapFromScene(to));
  move->setButtonDownScenePos(Qt::LeftButton, from);
  QApplication::sendEvent(scene, move);
  delete move;

  auto * release = new QGraphicsSceneMouseEvent(QEvent::GraphicsSceneMouseRelease);
  release->setButton(Qt::LeftButton);
  release->setButtons(Qt::NoButton);
  release->setPos(to);
  release->setScenePos(to);
  release->setScreenPos(view->mapFromScene(to));
  release->setButtonDownScenePos(Qt::LeftButton, from);
  QApplication::sendEvent(scene, release);
  delete release;
  settle();

  // 标号被挪走了，元件位置没变
  QVERIFY2(item->component().refLabelOffset != QPointF(), "标号应当被拖动");
  QCOMPARE(item->pos(), before);
  QCOMPARE(item->component().valueLabelOffset, QPointF());

  // 旋转之后标签位置要还原 —— 旋转会换掉默认摆放位置，旧偏移没意义了
  item->setRotationAngle(90);
  settle();
  QCOMPARE(item->component().refLabelOffset, QPointF());
  QCOMPARE(item->component().valueLabelOffset, QPointF());

  // 手动「还原标签位置」同样有效
  Component c = item->component();
  c.refLabelOffset = QPointF(30.0, 30.0);
  item->setComponent(c);
  QVERIFY(item->component().refLabelOffset != QPointF());
  item->resetLabelOffsets();
  settle();
  QCOMPARE(item->component().refLabelOffset, QPointF());
}

void UiEditorTest::gndLabelCanBeDragged()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  auto * item = scene->placeComponent(ComponentType::Ground, QPointF(300, 300));
  QVERIFY(item);
  settle();
  item->setSelected(true);
  settle();

  const QPointF before = item->pos();
  const QRectF textRect = item->valueLabelRect();
  QVERIFY(!textRect.isEmpty());
  QVERIFY2(item->refLabelRect().isEmpty(), "接地没有位号标签");
  const QPointF from = item->mapToScene(textRect.center());
  const QPointF to = from + QPointF(40.0, -50.0);

  auto sendMouse = [&](QEvent::Type type, const QPointF & pos, Qt::MouseButtons buttons) {
    auto * event = new QGraphicsSceneMouseEvent(type);
    event->setButton(Qt::LeftButton);
    event->setButtons(buttons);
    event->setPos(pos);
    event->setScenePos(pos);
    event->setScreenPos(view->mapFromScene(pos));
    event->setButtonDownScenePos(Qt::LeftButton, from);
    QApplication::sendEvent(scene, event);
    delete event;
  };
  sendMouse(QEvent::GraphicsSceneMousePress, from, Qt::LeftButton);
  sendMouse(QEvent::GraphicsSceneMouseMove, to, Qt::LeftButton);
  sendMouse(QEvent::GraphicsSceneMouseRelease, to, Qt::NoButton);
  settle();

  QVERIFY2(item->component().valueLabelOffset != QPointF(), "接地文字应当被拖动");
  QCOMPARE(item->pos(), before);
  QCOMPARE(item->component().refLabelOffset, QPointF());
  QVERIFY2(QLineF(item->valueLabelRect().center(), textRect.center() + QPointF(40.0, -50.0))
           .length() <= 0.5,
           "接地文字的命中区应当跟着偏移");
}

void UiEditorTest::logicGatePinsStayOnGrid()
{
  // 逻辑门的引脚数随门类型变（非门 2 个、其余 3 个），引脚位置也必须落在
  // 10 px 网格上 —— 否则斜放或旋转之后导线接不上去
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = currentScene(window);
  QVERIFY(scene);

  const QVector<QPair<GateKind, int>> expected = {
    {GateKind::And, 3}, {GateKind::Or, 3}, {GateKind::Not, 2},
    {GateKind::Xor, 3}, {GateKind::Xnor, 3}
  };

  int index = 0;
  for(const auto & entry : expected) {
    auto * item = scene->placeComponent(ComponentType::LogicGate,
                                        QPointF(200 + index * 120, 200));
    QVERIFY(item);
    Component comp = item->component();
    comp.enumRef<GateKind>("gateKind") = entry.first;
    QCOMPARE(gateInputCount(entry.first) + 1, entry.second);
    item->setComponent(comp);
    settle();

    // 直角旋转：位置在网格上时引脚也在网格上
    for(int rotation : {
      0, 90, 180, 270
    }) {
      Component c = item->component();
      c.rotation = rotation;
      item->setComponent(c);
      settle();

      const QVector<QPointF> pins = item->component().pinPositions();
      QCOMPARE(pins.size(), entry.second);
      for(const QPointF & pin : pins) {
        QVERIFY2(std::abs(pin.x() / 10.0 - std::round(pin.x() / 10.0)) < 1e-9
                 && std::abs(pin.y() / 10.0 - std::round(pin.y() / 10.0)) < 1e-9,
                 qPrintable(QStringLiteral("%1 的引脚没在网格上：(%2, %3)")
                            .arg(gateKindName(entry.first))
                            .arg(pin.x())
                            .arg(pin.y())));
      }
    }

    // 非直角：引脚按精确值转，不再取整到网格。取整会把整体旋转拆散 ——
    // 图形按精确值转、引脚被吸到最近的网格点，两者错开几个像素就成了「断开」
    {
      Component c = item->component();
      c.rotation = 45;
      item->setComponent(c);
      settle();
      const QVector<QPointF> pins = item->component().pinPositions();
      QCOMPARE(pins.size(), entry.second);
      bool anyOffGrid = false;
      for(const QPointF & pin : pins)
        if(std::abs(pin.x() / 10.0 - std::round(pin.x() / 10.0)) > 1e-9
           || std::abs(pin.y() / 10.0 - std::round(pin.y() / 10.0)) > 1e-9)
          anyOffGrid = true;
      QVERIFY2(anyOffGrid, "45° 时引脚应当按精确值转，不再取整");
    }
    ++index;
  }
}

void UiEditorTest::alignAndDistributeDoTheExpectedThing()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = currentScene(window);
  QVERIFY(scene);

  // 三个同样的电阻，位置错开
  QVector<ComponentItem *> items;
  const QVector<QPointF> spots = {QPointF(200, 200), QPointF(400, 260), QPointF(620, 380)};
  for(const QPointF & spot : spots) {
    auto * item = scene->placeComponent(ComponentType::Resistor, spot);
    QVERIFY(item);
    item->setSelected(true);
    items.append(item);
  }
  settle();

  // 左对齐：三块的左缘应当一模一样（同尺寸元件，网格吸附后仍然对齐）
  scene->alignSelection(SchematicScene::AlignMode::Left);
  settle();
  const double left = items.first()->symbolRect().left();
  for(ComponentItem * item : items)
    QVERIFY2(std::abs(item->symbolRect().left() - left) < 0.01,
             qPrintable(QStringLiteral("%1 的左缘 %2 ≠ %3")
                        .arg(item->component().text("refdes"))
                        .arg(item->symbolRect().left())
                        .arg(left)));

  // 垂直等距：首尾不动，中间的按中心线平均分开
  scene->distributeSelection(Qt::Vertical);
  settle();
  QVector<double> centers;
  for(ComponentItem * item : items)
    centers.append(item->symbolRect().center().y());
  std::sort(centers.begin(), centers.end());
  QCOMPARE(centers.size(), 3);
  const double gap1 = centers.at(1) - centers.at(0);
  const double gap2 = centers.at(2) - centers.at(1);
  QVERIFY2(gap1 > 1.0, qPrintable(QString::number(gap1)));
  QVERIFY2(std::abs(gap1 - gap2) < 0.01,
           qPrintable(QStringLiteral("间距不匀：%1 / %2").arg(gap1).arg(gap2)));

  // 水平等距同理
  scene->distributeSelection(Qt::Horizontal);
  settle();
  QVector<double> xs;
  for(ComponentItem * item : items)
    xs.append(item->symbolRect().center().x());
  std::sort(xs.begin(), xs.end());
  const double dx1 = xs.at(1) - xs.at(0);
  const double dx2 = xs.at(2) - xs.at(1);
  QVERIFY2(std::abs(dx1 - dx2) < 0.01,
           qPrintable(QStringLiteral("间距不匀：%1 / %2").arg(dx1).arg(dx2)));

  // 菜单项可用性：对齐 ≥2 个，分布 ≥3 个
  QMenu * arrange = window.findChild<QMenu *>(QStringLiteral("menuArrange"));
  QVERIFY2(arrange, "编辑菜单里应当有「对齐与分布」子菜单");

  auto actionsByText = [arrange](const QString & text) -> QAction * {
    for(QAction * action : arrange->actions())
    {
      if(action->text() == text)
        return action;
    }
    return nullptr;
  };
  QAction * alignLeft = actionsByText(QStringLiteral("左对齐"));
  QAction * distributeH = actionsByText(QStringLiteral("水平等距"));
  QVERIFY(alignLeft);
  QVERIFY(distributeH);
  QVERIFY(alignLeft->isEnabled());
  QVERIFY(distributeH->isEnabled());

  // 只留一个选中：两者都该灰掉
  items.at(1)->setSelected(false);
  items.at(2)->setSelected(false);
  settle();
  QVERIFY2(!alignLeft->isEnabled(), "只选一个时对齐不该可用");
  QVERIFY2(!distributeH->isEnabled(), "只选一个时分布不该可用");

  items.at(1)->setSelected(true);
  settle();
  QVERIFY2(alignLeft->isEnabled(), "选两个时对齐应当可用");
  QVERIFY2(!distributeH->isEnabled(), "选两个时分布还不够");
}

void UiEditorTest::selectedComponentValueUsesSelectionColour()
{
  // 选中元件时，位号和数值要一个颜色 —— 原来位号变橙、数值还是灰的，看着像半选中
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  QVERIFY(scene);

  auto * item = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  QVERIFY(item);
  settle();

  const QColor target = Theme::selected();

  item->setSelected(true);
  settle();

  // 把两个标签所在的区域映射到渲染出来的图上
  const QRectF refRect = item->mapToScene(item->refLabelRect()).boundingRect();
  const QRectF valueRect = item->mapToScene(item->valueLabelRect()).boundingRect();
  QVERIFY(!refRect.isEmpty());
  QVERIFY(!valueRect.isEmpty());

  const QRectF source = item->sceneBoundingRect().adjusted(-10, -10, 10, 10);
  QImage image(400, 300, QImage::Format_ARGB32);
  image.fill(Qt::white);
  QPainter painter(&image);
  painter.setRenderHint(QPainter::Antialiasing, true);
  scene->render(&painter, QRectF(0, 0, image.width(), image.height()), source);
  painter.end();

  const auto toImage = [&](const QRectF & sceneRect) {
    const double sx = image.width() / source.width();
    const double sy = image.height() / source.height();
    return QRectF((sceneRect.left() - source.left()) * sx,
                  (sceneRect.top() - source.top()) * sy,
                  sceneRect.width() * sx, sceneRect.height() * sy);
  };

  // 细体字的笔画是抗锯齿的，别要求纯色：数一数「更像选中色」还是「更像常规文字色」
  const QColor plainText = Theme::textSecondary();
  const auto closerToSelection = [&](const QRectF & where) {
    int orange = 0, grey = 0;
    for(int y = int(where.top()); y < int(where.bottom()); ++y) {
      for(int x = int(where.left()); x < int(where.right()); ++x) {
        if(x < 0 || y < 0 || x >= image.width() || y >= image.height())
          continue;
        const QColor c = image.pixelColor(x, y);
        if(c.red() > 245 && c.green() > 245 && c.blue() > 245)
          continue;   // 底
        const auto distance = [&](const QColor & a) {
          return std::hypot(std::hypot(c.red() - a.red(), c.green() - a.green()),
                            c.blue() - a.blue());
        };
        if(distance(target) < distance(plainText))
          ++orange;
        else
          ++grey;
      }
    }
    return std::make_pair(orange, grey);
  };

  const auto refInk = closerToSelection(toImage(refRect));
  const auto valueInk = closerToSelection(toImage(valueRect));
  QVERIFY2(refInk.first > refInk.second,
           qPrintable(QStringLiteral("位号：选中色 %1 / 常规色 %2")
                      .arg(refInk.first).arg(refInk.second)));
  QVERIFY2(valueInk.first > valueInk.second,
           qPrintable(QStringLiteral("数值：选中色 %1 / 常规色 %2，没跟上位号")
                      .arg(valueInk.first).arg(valueInk.second)));

  // 接地的那行「GND」是单独画的，也要跟着变
  auto * ground = scene->placeComponent(ComponentType::Ground, QPointF(200, 400));
  QVERIFY(ground);
  ground->setSelected(true);
  settle();

  const QRectF groundSource = ground->sceneBoundingRect();
  QImage groundImage(200, 200, QImage::Format_ARGB32);
  groundImage.fill(Qt::white);
  QPainter groundPainter(&groundImage);
  groundPainter.setRenderHint(QPainter::Antialiasing, true);
  scene->render(&groundPainter, QRectF(0, 0, groundImage.width(), groundImage.height()),
                groundSource);
  groundPainter.end();

  int orange = 0, grey = 0;
  for(int y = 0; y < groundImage.height(); ++y) {
    for(int x = 0; x < groundImage.width(); ++x) {
      const QColor c = groundImage.pixelColor(x, y);
      if(c.red() > 245 && c.green() > 245 && c.blue() > 245)
        continue;
      const auto distance = [&](const QColor & a) {
        return std::hypot(std::hypot(c.red() - a.red(), c.green() - a.green()),
                          c.blue() - a.blue());
      };
      if(distance(target) < distance(plainText))
        ++orange;
      else
        ++grey;
    }
  }
  QVERIFY2(orange > grey,
           qPrintable(QStringLiteral("接地：选中色 %1 / 常规色 %2").arg(orange).arg(grey)));
}

void UiEditorTest::switchTogglesOnClickOnlyWhileSimulating()
{
  // 仿真运行中左键点开关 = 拨动它；没跑仿真时点击还是普通的选中 / 拖动
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = currentScene(window);
  SchematicView * view = currentView(window);
  QVERIFY(scene);
  QVERIFY(view);

  // 5 V → R1 → 开关 → 地；测试点接在 R1 与开关之间：
  // 开关闭合时这一点是 0 V，断开时等于 5 V，正好用来验证仿真真的跟着变了
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(150, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
  auto * toggle = scene->placeComponent(ComponentType::Switch, QPointF(450, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(330, 140));
  scene->placeComponent(ComponentType::Ground, QPointF(150, 500));

  scene->addWire({QPointF(150, 270), QPointF(150, 200), QPointF(270, 200)});
  scene->addWire({QPointF(330, 200), QPointF(330, 140)});                  // 测试点引脚
  scene->addWire({QPointF(330, 200), QPointF(420, 200)});
  scene->addWire({QPointF(480, 200), QPointF(560, 200), QPointF(560, 480),
                  QPointF(150, 480), QPointF(150, 500)});
  scene->addWire({QPointF(150, 330), QPointF(150, 500)});
  settle();

  QVERIFY(toggle->component().flag("closed"));
  const QPoint clickPos = view->mapFromScene(toggle->pos());

  // 1) 没跑仿真：点一下不拨动
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(toggle->component().flag("closed"), "没在仿真时点开关不该拨动它");

  // 2) 跑起来：点一下拨动
  const int node = scene->toCircuit().buildNetlist().nodeOf(toggle->component().id, 0);
  QVERIFY(node > 0);

  window.runSimulation();
  settle();
  WaveformWindow * live = livePanel(window);
  if(!live || !live->isLive())
    QSKIP("本机没能进入实时仿真，跳过");

  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(!toggle->component().flag("closed"), "仿真运行中点开关应当把它断开");

  // 3) 实时引擎要跟着换拓扑：等去抖定时器（200 ms）过去
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

  // 4) 再点一次，闭合回去
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY(toggle->component().flag("closed"));
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);
}

void UiEditorTest::pushButtonActsOnlyWhileHeld()
{
  // 按钮开关是瞬时的：按住才动作，松手立刻回到静止状态。
  // 电路和开关那条用例一样（5 V → R1 → 按钮 → 地，测点在 R1 与按钮之间）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = currentScene(window);
  SchematicView * view = currentView(window);
  QVERIFY(scene);
  QVERIFY(view);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(150, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
  auto * button = scene->placeComponent(ComponentType::PushButton, QPointF(450, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(330, 140));
  scene->placeComponent(ComponentType::Ground, QPointF(150, 500));

  scene->addWire({QPointF(150, 270), QPointF(150, 200), QPointF(270, 200)});
  scene->addWire({QPointF(330, 200), QPointF(330, 140)});
  scene->addWire({QPointF(330, 200), QPointF(420, 200)});
  scene->addWire({QPointF(480, 200), QPointF(560, 200), QPointF(560, 480),
                  QPointF(150, 480), QPointF(150, 500)});
  scene->addWire({QPointF(150, 330), QPointF(150, 500)});
  settle();

  // 常开：放下来就不通
  QVERIFY(!button->component().flag("closed"));
  QCOMPARE(button->component().displayValue(), QStringLiteral("常开"));

  const QPoint clickPos = view->mapFromScene(button->pos());

  // 没跑仿真：按住也不动作
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(!button->component().flag("closed"), "没在仿真时按住按钮不该接通");
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();

  window.runSimulation();
  settle();
  WaveformWindow * live = livePanel(window);
  if(!live || !live->isLive())
    QSKIP("本机没能进入实时仿真，跳过");

  // 测点在 R1 与按钮之间，也就是按钮的 0 号引脚（1 号引脚已经接到地了）
  const int node = scene->toCircuit().buildNetlist().nodeOf(button->component().id, 0);
  QVERIFY(node > 0);

  // 测点在 R1 与按钮之间：按钮断开时没有电流，这一点被 R1 抬到 5 V；
  // 接通时等于地的电位。
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

  // 按住 → 接通 → 测点被拉到 0 V
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(button->component().flag("closed"), "仿真中按住按钮应当接通");
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);

  // 松手 → 回到常开状态 → 恢复 5 V
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(!button->component().flag("closed"), "松手后按钮应当回到常开状态");
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

  // 常闭型：静止就通，按住才断开
  Component comp = button->component();
  comp.flag("normallyClosed") = true;
  comp.flag("closed") = true;
  button->setComponent(comp);
  settle();
  QCOMPARE(button->component().displayValue(), QStringLiteral("常闭"));

  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);

  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(!button->component().flag("closed"), "常闭型按住应当断开");
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
  settle();
  QVERIFY2(button->component().flag("closed"), "常闭型松手应当恢复接通");
  QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);
}

void UiEditorTest::rotationHitArea()
{
  // paint() 里整块符号是被 painter->rotate() 转过去的，shape() 必须套同一套
  // 变换。否则元件一转，画出来的图形和可点范围就错开了。
  // 测试点的标号写在符号外几十像素处，也要保证：
  //  · 点「TP1」这行字能选中元件（不是一片空白都能点中）
  //  · 旋转之后，按符号本体绝不能变成拖标号
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * item = scene->placeComponent(ComponentType::Probe, QPointF(400, 400));
  QVERIFY(item);
  item->setComponent([&] {
    Component c = item->component();
    c.text("refdes") = QStringLiteral("TP1");
    return c;
  }());
  settle();

  // 符号在 item 坐标里的位置：0° 时小圈在 (0, -16) 附近
  const QPointF localProbe(0.0, -16.0);

  for(int rot : {
    0, 90, 180, 270
  }) {
    item->setRotationAngle(rot);
    item->setSelected(false);
    settle();

    // 按 paint() 的变换把「画出来的位置」算出来
    QTransform t;
    t.scale(item->mirroredX() ? -1.0 : 1.0, item->mirroredY() ? -1.0 : 1.0);
    t.rotate(double(rot));
    const QPointF drawn = t.map(localProbe);

    QVERIFY2(item->contains(drawn),
             qPrintable(QStringLiteral("%1°：画出来的符号在 (%2, %3)，却点不中")
                        .arg(rot)
                        .arg(drawn.x())
                        .arg(drawn.y())));

    const QPointF inScene = item->mapToScene(drawn);
    QGraphicsItem * hit = scene->itemAt(inScene, QTransform());
    QVERIFY2(hit == item,
             qPrintable(QStringLiteral("%1°：符号位置拾取到的是 %2")
                        .arg(rot)
                        .arg(hit ? hit->type() : -1)));

    const QRectF label = item->refLabelRect();
    QVERIFY2(!label.isEmpty(), "标号矩形不该是空的");

    // 1) 点标号中心能选中元件
    const QPointF labelScene = item->mapToScene(label.center());
    QVERIFY2(scene->itemAt(labelScene, QTransform()) == item,
             qPrintable(QStringLiteral("%1°：点标号应当选中元件").arg(rot)));

    // 2) 标号矩形不能盖住符号 —— 否则按本体就变成拖标号
    for(const QPointF & body : {
      t.map(QPointF(0.0, -16.0)),   // 小圈
      t.map(QPointF(0.0, -4.0)),    // 短棍
      QPointF(0.0, 0.0)
    }) {         // 引脚
      QVERIFY2(!label.contains(body),
               qPrintable(QStringLiteral("%1°：标号矩形盖住了符号 (%2, %3)")
                          .arg(rot)
                          .arg(body.x())
                          .arg(body.y())));
    }

    // 3) 符号本体仍然点得中
    const QPointF circle = t.map(QPointF(0.0, -16.0));
    QVERIFY2(scene->itemAt(item->mapToScene(circle), QTransform()) == item,
             qPrintable(QStringLiteral("%1°：符号本体点不中").arg(rot)));

    // 4) 包围盒装得下标号
    QVERIFY2(item->boundingRect().contains(label),
             qPrintable(QStringLiteral("%1° 时标号露出包围盒").arg(rot)));
  }
}

void UiEditorTest::spaceRotatesSelection()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  window.activateWindow();
  settle();

  // 快捷键应当绑定在空格上
  QAction * rotate = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("旋转 90°")))
      rotate = action;
  }
  QVERIFY(rotate);
  QCOMPARE(rotate->shortcut(), QKeySequence(Qt::Key_Space));

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  ComponentItem * item = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  QVERIFY(item);
  item->setSelected(true);
  settle();

  const int before = item->component().rotation;
  QTest::keyClick(&window, Qt::Key_Space);
  settle();
  // 旋转是逆时针：角度减 90
  QCOMPARE(item->component().rotation, ((before - 90) % 360 + 360) % 360);

  QTest::keyClick(&window, Qt::Key_Space);
  settle();
  QCOMPARE(item->component().rotation, ((before - 180) % 360 + 360) % 360);

  // 在数值输入框里按空格必须输入空格，不能触发旋转
  QLineEdit * valueEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->placeholderText().contains(QStringLiteral("10kΩ")))
      valueEdit = edit;
  }
  QVERIFY(valueEdit);
  valueEdit->setFocus();
  settle();
  valueEdit->setText(QStringLiteral("2.2k"));
  const int beforeTyping = item->component().rotation;
  QTest::keyClick(valueEdit, Qt::Key_Space);
  settle();
  QVERIFY2(valueEdit->text().contains(QLatin1Char(' ')),
           qPrintable(valueEdit->text()));
  QCOMPARE(item->component().rotation, beforeTyping);
}

void UiEditorTest::undoRedoEdits()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  QCOMPARE(scene->componentItems().size(), 0);

  QAction * undoAction = nullptr;
  QAction * redoAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text() == QStringLiteral("撤销"))
      undoAction = action;
    if(action->text() == QStringLiteral("重做"))
      redoAction = action;
  }
  QVERIFY(undoAction && redoAction);
  QVERIFY(!undoAction->isEnabled());
  QVERIFY(!redoAction->isEnabled());

  // 放置两个元件 → 两次历史
  ComponentItem * r1 = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  QVERIFY(r1);
  QCOMPARE(scene->componentItems().size(), 1);
  QVERIFY(undoAction->isEnabled());

  scene->placeComponent(ComponentType::Capacitor, QPointF(300, 300));
  QCOMPARE(scene->componentItems().size(), 2);

  undoAction->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 1);
  QVERIFY(redoAction->isEnabled());

  undoAction->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 0);
  QVERIFY(!undoAction->isEnabled());

  redoAction->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 1);

  redoAction->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 2);

  // 移动后撤销应回到原位
  ComponentItem * moved = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::Resistor)
      moved = item;
  }
  QVERIFY(moved);
  const QPointF original = moved->pos();
  moved->setPos(QPointF(420, 420));
  scene->commitEdit();
  settle();
  QCOMPARE(moved->pos(), QPointF(420, 420));

  undoAction->trigger();
  settle();
  ComponentItem * restored = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::Resistor)
      restored = item;
  }
  QVERIFY(restored);
  QCOMPARE(restored->pos(), original);

  // 删除后撤销应恢复
  scene->clearSelection();
  restored->setSelected(true);
  scene->deleteSelection();
  settle();
  QCOMPARE(scene->componentItems().size(), 1);

  undoAction->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 2);
}

void UiEditorTest::dragComponentFromLibrary()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);
  QCOMPARE(scene->componentItems().size(), 0);

  QMimeData mime;
  mime.setData(QStringLiteral("application/x-csm-component"),
               QByteArray::number(int(ComponentType::Resistor)));

  const QPoint targetInView = view->mapFromScene(QPointF(200, 200));
  const QPointF target = view->viewport()->mapFrom(view, targetInView);
  // Qt 6.16 起 QPoint 版构造被标为废弃，那边用 QPointF 版；
  // 更早的 Qt（本项目最低支持 6.5）只有 QPoint 版，只是不产生警告
#if QT_VERSION >= QT_VERSION_CHECK(6, 16, 0)
  QDragEnterEvent enter(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
  QDropEvent drop(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
#else
  QT_WARNING_PUSH
  QT_WARNING_DISABLE_DEPRECATED
  QDragEnterEvent enter(target.toPoint(), Qt::CopyAction, &mime, Qt::LeftButton,
                        Qt::NoModifier);
  QDropEvent drop(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
  QT_WARNING_POP
#endif
  QApplication::sendEvent(view->viewport(), &enter);
  QApplication::sendEvent(view->viewport(), &drop);
  settle();

  QCOMPARE(scene->componentItems().size(), 1);
  ComponentItem * item = scene->componentItems().first();
  QCOMPARE(item->component().type, ComponentType::Resistor);
  QCOMPARE(item->pos(), QPointF(200, 200));
  QVERIFY(item->isSelected());
}

void UiEditorTest::copyPasteAndMirror()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * rcExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("RC 充电")))
      rcExample = action;
  }
  QVERIFY(rcExample);
  rcExample->trigger();
  settle();

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  ComponentItem * resistor = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().text("refdes") == QLatin1String("R1"))
      resistor = item;
  }
  QVERIFY(resistor);

  scene->clearSelection();
  resistor->setSelected(true);
  const int before = scene->componentItems().size();
  scene->copySelection();
  scene->pasteClipboard();
  settle();

  QCOMPARE(scene->componentItems().size(), before + 1);
  ComponentItem * pasted = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().text("refdes") == QLatin1String("R2"))
      pasted = item;
  }
  QVERIFY(pasted);
  QCOMPARE(pasted->component().number("value"), 1000.0);
  // 按相对位置断言：示例里的坐标以后还会调（改纸张时整张图会重新摆），
  // 写死绝对坐标的话每挪一次示例就要改一次测试
  const QPointF origin = resistor->pos();
  QCOMPARE(pasted->pos(), origin + QPointF(20, 20));
  QVERIFY(pasted->isSelected());

  // 水平翻转：左右引脚交换（横向电阻的引脚在 ±30 处）
  resistor->setMirrored(true, false);
  QCOMPARE(resistor->pinScenePositions().at(0), origin + QPointF(30, 0));
  QCOMPARE(resistor->pinScenePositions().at(1), origin + QPointF(-30, 0));
  QCOMPARE(resistor->component().rotation, 0);

  // 翻转后再旋转
  resistor->setRotationAngle(90);
  QCOMPARE(resistor->pinScenePositions().at(0), origin + QPointF(0, -30));

  const Circuit circuit = scene->toCircuit();
  const Component * saved = circuit.find(resistor->component().id);
  QVERIFY(saved);
  QVERIFY(saved->mirrorX);
  QCOMPARE(saved->rotation, 90);
}

void UiEditorTest::multiSelectionDrag()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * rcExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("RC 充电")))
      rcExample = action;
  }
  QVERIFY(rcExample);
  rcExample->trigger();
  settle();

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  ComponentItem * r1 = nullptr;
  ComponentItem * c1 = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().text("refdes") == QLatin1String("R1"))
      r1 = item;
    if(item->component().text("refdes") == QLatin1String("C1"))
      c1 = item;
  }
  QVERIFY(r1 && c1);

  // 框选整块电路：按示例的实际范围框，别写死坐标（换纸张时示例会整体挪）
  const QRectF bounds = scene->itemsBoundingRect().adjusted(-20, -20, 20, 20);
  const QPoint from = view->mapFromScene(bounds.topLeft());
  const QPoint to = view->mapFromScene(bounds.bottomRight());
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
  QTest::mouseMove(view->viewport(), to, 20);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
  settle();

  QVERIFY(r1->isSelected());
  QVERIFY(c1->isSelected());

  WireItem * wire = scene->wireItems().first();
  QVERIFY(wire->isSelected());

  const QPointF r1Start = r1->pos();
  const QPointF c1Start = c1->pos();
  const QPointF wireStart = wire->scenePoints().first();

  // 拖动 R1：整组（含导线）一起移动
  const QPoint pressPoint = view->mapFromScene(r1->scenePos());
  const QPoint dragTo = view->mapFromScene(r1->pos() + QPointF(60, 0));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, pressPoint);
  QTest::mouseMove(view->viewport(), dragTo, 20);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, dragTo);
  settle();

  QCOMPARE(r1->pos(), r1Start + QPointF(60, 0));
  QCOMPARE(c1->pos(), c1Start + QPointF(60, 0));
  QCOMPARE(wire->scenePoints().first(), wireStart + QPointF(60, 0));

  // 移动后连接关系仍保持
  const Netlist net = scene->toCircuit().buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeCount, 2);
  QVERIFY2(net.warnings.isEmpty(), qPrintable(net.warnings.join(QStringLiteral("; "))));

  // 连续第二次拖动
  const QPointF r1Mid = r1->pos();
  const QPointF c1Mid = c1->pos();
  const QPoint secondPress = view->mapFromScene(r1->scenePos());
  const QPoint secondTo = view->mapFromScene(r1->pos() + QPointF(40, 0));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, secondPress);
  QTest::mouseMove(view->viewport(), secondTo, 20);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, secondTo);
  settle();
  QCOMPARE(r1->pos(), r1Mid + QPointF(40, 0));
  QCOMPARE(c1->pos(), c1Mid + QPointF(40, 0));

  // 也可以直接抓导线拖动整组。抓线身（拐点）而不是端点 —— 端点压在引脚上，
  // 现在点引脚会直接起笔布线（见 UiWireTest::clickingPinStartsContinuousWiring）
  const QPointF wireBefore = wire->scenePoints().first();
  const QPointF wireGrab = wire->scenePoints().at(1);
  const QPoint wirePress = view->mapFromScene(wireGrab);
  const QPoint wireTo = view->mapFromScene(wireGrab + QPointF(0, 30));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, wirePress);
  QTest::mouseMove(view->viewport(), wireTo, 20);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, wireTo);
  settle();
  QCOMPARE(wire->scenePoints().first(), wireBefore + QPointF(0, 30));
}

void UiEditorTest::cutCopyPasteFromEditMenu()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  QAction * cut = nullptr;
  QAction * copyAction = nullptr;
  QAction * paste = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text() == QStringLiteral("剪切"))
      cut = action;
    else if(action->text() == QStringLiteral("复制"))
      copyAction = action;
    else if(action->text() == QStringLiteral("粘贴"))
      paste = action;
  }
  QVERIFY(cut && copyAction && paste);
  QCOMPARE(cut->shortcut(), QKeySequence(QKeySequence::Cut));
  QVERIFY(!cut->isEnabled());
  QVERIFY(!paste->isEnabled());

  ComponentItem * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
  QVERIFY(resistor);
  scene->clearSelection();
  resistor->setSelected(true);
  settle();
  QVERIFY(cut->isEnabled());
  QVERIFY(copyAction->isEnabled());

  // 剪切：元件消失，但剪贴板里有东西
  cut->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 0);
  QVERIFY(scene->hasClipboard());
  QVERIFY(paste->isEnabled());

  // 粘贴回来：落点应当在鼠标位置附近
  scene->setCursorScenePos(QPointF(500, 400));
  paste->trigger();
  settle();
  QCOMPARE(scene->componentItems().size(), 1);
  const QPointF where = scene->componentItems().first()->pos();
  QVERIFY2(QLineF(where, QPointF(500, 400)).length() < 15.0,
           qPrintable(QStringLiteral("粘贴到 (%1,%2)").arg(where.x()).arg(where.y())));
}

void UiEditorTest::copyPasteAcrossTabs()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * newAction = nullptr;
  QAction * copyAction = nullptr;
  QAction * pasteAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
    else if(action->text() == QStringLiteral("复制"))
      copyAction = action;
    else if(action->text() == QStringLiteral("粘贴"))
      pasteAction = action;
  }
  QVERIFY(newAction && copyAction && pasteAction);

  auto * firstScene = currentScene(window);
  QVERIFY(firstScene);
  ComponentItem * resistor = firstScene->placeComponent(ComponentType::Resistor,
                                                        QPointF(200, 200));
  QVERIFY(resistor);
  firstScene->clearSelection();
  resistor->setSelected(true);
  settle();
  copyAction->trigger();
  settle();
  QVERIFY(pasteAction->isEnabled());

  // 新建标签页后，剪贴板内容应当还能粘到新画布
  newAction->trigger();
  settle();
  auto * secondScene = currentScene(window);
  QVERIFY(secondScene);
  QVERIFY(secondScene != firstScene);
  QCOMPARE(secondScene->componentItems().size(), 0);
  QVERIFY2(pasteAction->isEnabled(), "新标签页应当能粘贴上一个标签页复制的内容");

  pasteAction->trigger();
  settle();
  QCOMPARE(secondScene->componentItems().size(), 1);
  QCOMPARE(secondScene->componentItems().first()->component().type, ComponentType::Resistor);
  QCOMPARE(secondScene->componentItems().first()->component().number("value"), 1000.0);
  QCOMPARE(firstScene->componentItems().size(), 1);
}

void UiEditorTest::everyComponentTypeHasASymbol()
{
  // 每种元件都必须真的画出符号。以前重画 MOSFET 时用区间替换，把夹在中间的
  // 变压器 / 光耦 / TL431 / OB2362 四个绘制分支一起删了 —— 画布上只剩引脚和
  // 标号，符号是空的，而且测试全绿（没人检查「有没有画东西」）。
  // 这里直接调 paintSymbol（不画引脚），数非白像素。
  const QVector<QPair<ComponentType, QString>> types = {
    {ComponentType::Resistor, QStringLiteral("Resistor")},
    {ComponentType::Capacitor, QStringLiteral("Capacitor")},
    {ComponentType::Inductor, QStringLiteral("Inductor")},
    {ComponentType::Diode, QStringLiteral("Diode")},
    {ComponentType::Zener, QStringLiteral("Zener")},
    {ComponentType::Led, QStringLiteral("Led")},
    {ComponentType::Npn, QStringLiteral("Npn")},
    {ComponentType::Pnp, QStringLiteral("Pnp")},
    {ComponentType::Nmos, QStringLiteral("Nmos")},
    {ComponentType::Pmos, QStringLiteral("Pmos")},
    {ComponentType::Igbt, QStringLiteral("Igbt")},
    {ComponentType::Optocoupler, QStringLiteral("Optocoupler")},
    {ComponentType::Tl431, QStringLiteral("Tl431")},
    {ComponentType::Transformer, QStringLiteral("Transformer")},
    {ComponentType::Ob2362, QStringLiteral("Ob2362")},
    {ComponentType::OpAmp, QStringLiteral("OpAmp")},
    {ComponentType::Switch, QStringLiteral("Switch")},
    {ComponentType::PushButton, QStringLiteral("PushButton")},
    {ComponentType::SpdtSwitch, QStringLiteral("SpdtSwitch")},
    {ComponentType::DpdtSwitch, QStringLiteral("DpdtSwitch")},
    {ComponentType::VoltageSource, QStringLiteral("VoltageSource")},
    {ComponentType::CurrentSource, QStringLiteral("CurrentSource")},
    {ComponentType::Probe, QStringLiteral("Probe")},
    {ComponentType::MeasureProbe, QStringLiteral("MeasureProbe")},
    {ComponentType::CurrentProbe, QStringLiteral("CurrentProbe")},
    {ComponentType::Multimeter, QStringLiteral("Multimeter")},
    {ComponentType::NetLabel, QStringLiteral("NetLabel")},
    {ComponentType::LogicGate, QStringLiteral("LogicGate")},
    {ComponentType::Ground, QStringLiteral("Ground")},
    {ComponentType::SignalGenerator, QStringLiteral("SignalGenerator")},
    {ComponentType::Vcvs, QStringLiteral("Vcvs")},
    {ComponentType::Vccs, QStringLiteral("Vccs")},
    {ComponentType::Ccvs, QStringLiteral("Ccvs")},
    {ComponentType::Cccs, QStringLiteral("Cccs")},
  };

  for(const auto & entry : types) {
    Component comp;
    comp.id = 1;
    comp.type = entry.first;
    applyBuiltinDefaults(&comp);
    comp.number("value") = 1000.0;
    comp.text("refdes") = QStringLiteral("X1");
    comp.text("netLabel") = QStringLiteral("NET");

    QImage image(240, 240, QImage::Format_ARGB32);
    image.fill(Qt::white);
    {
      QPainter painter(&image);
      painter.setRenderHint(QPainter::Antialiasing, true);
      painter.translate(120.0, 120.0);
      paintSymbol(&painter, comp, false, false);
    }

    int ink = 0;
    for(int y = 0; y < image.height(); ++y)
      for(int x = 0; x < image.width(); ++x)
        if(image.pixelColor(x, y) != QColor(Qt::white))
          ++ink;

    QVERIFY2(ink > 60, qPrintable(QStringLiteral("%1 没有画出符号（非白像素只有 %2）")
                                  .arg(entry.second)
                                  .arg(ink)));
  }
}

void UiEditorTest::currentSourceShowsItsWaveformMark()
{
  // 交流 / 脉冲电流源：圆圈里已经有箭头，波形图案放到圆圈右上方的外面
  // （保持正立）；直流电流源不带波形，还是只有圆圈 + 箭头
  const auto render = [](SourceFunction fn) {
    Component comp;
    comp.id = 1;
    comp.type = ComponentType::CurrentSource;
    comp.enumRef<SourceFunction>("function") = fn;
    QImage image(240, 240, QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(120.0, 120.0);
    paintSymbol(&painter, comp, false, false);
    paintVoltageSourceOverlay(&painter, comp, Theme::symbol());
    return image;
  };

  // 数「圆圈右上方外面」的墨迹：符号坐标 x 4..20、y -24..-10，且离圆心
  // 超过 16（圆半径 14 + 线宽）—— 那里本应只有波形图案
  const auto waveInk = [](const QImage & image) {
    int ink = 0;
    for(int y = 120 - 24; y <= 120 - 10; ++y) {
      for(int x = 120 + 4; x <= 120 + 20; ++x) {
        const int ux = x - 120, uy = y - 120;
        if(ux * ux + uy * uy <= 16 * 16)
          continue;
        if(image.pixelColor(x, y) != QColor(Qt::white))
          ++ink;
      }
    }
    return ink;
  };

  const QImage dc = render(SourceFunction::Constant);
  const QImage sine = render(SourceFunction::Sine);
  const QImage pulse = render(SourceFunction::Pulse);

  QCOMPARE(waveInk(dc), 0);
  QVERIFY2(waveInk(sine) > 30, "交流电流源应当在圆圈右上画出正弦波");
  QVERIFY2(waveInk(pulse) > 30, "脉冲电流源应当在圆圈右上画出脉冲波");
  QVERIFY2(sine != pulse, "正弦 / 脉冲的图案应当不一样");
}

void UiEditorTest::measureProbeIconShowsLeadLine()
{
  // 元件库里的测量探针图标也要有「读数框 → 接点」的那一段引线（以前漏画）
  const QIcon icon = componentIcon(ComponentType::MeasureProbe, QSize(84, 60));
  QVERIFY(!icon.isNull());
  const QImage image = icon.pixmap(QSize(84, 60)).toImage();
  QVERIFY(!image.isNull());

  // componentIcon 按实际墨迹居中：读数框在图标上半、接点在下半，
  // 中间的引线大约落在像素 y 33..40；取这一段检查
  bool ink = false;
  for(int y = 33; y <= 40 && !ink; ++y) {
    for(int x = 40; x <= 44; ++x) {
      if(image.pixelColor(x, y).alpha() > 0) {
        ink = true;
        break;
      }
    }
  }
  QVERIFY2(ink, "测量探针图标里应当画出了读数框到接点的引线");

  // 读数框里也要有占位文字（框内部以前是空的）
  bool textInk = false;
  for(int y = 6; y <= 25 && !textInk; ++y) {
    for(int x = 20; x <= 40; ++x) {
      if(image.pixelColor(x, y).alpha() > 0) {
        textInk = true;
        break;
      }
    }
  }
  QVERIFY2(textInk, "测量探针图标的读数框里应当有文字");
}

void UiEditorTest::netLabelIconIsCentred()
{
  // 网络标签的旗标从 x = 6 起向右伸：图标要按旗标本体居中，不能偏到格子右边
  Component comp;
  comp.type = ComponentType::NetLabel;
  const QImage image = componentIcon(comp, QSize(84, 60)).pixmap(QSize(84, 60)).toImage();
  QVERIFY(!image.isNull());

  int minX = image.width(), maxX = -1;
  int minY = image.height(), maxY = -1;
  for(int y = 0; y < image.height(); ++y) {
    for(int x = 0; x < image.width(); ++x) {
      if(image.pixelColor(x, y).alpha() == 0)
        continue;
      minX = std::min(minX, x);
      maxX = std::max(maxX, x);
      minY = std::min(minY, y);
      maxY = std::max(maxY, y);
    }
  }
  QVERIFY2(minX <= maxX, "网络标签图标应当画出东西");
  const double centerX = (minX + maxX) / 2.0;
  const double centerY = (minY + maxY) / 2.0;
  QVERIFY2(std::abs(centerX - image.width() / 2.0) <= 2.0,
           qPrintable(QStringLiteral("图标横向中心 %1，应为 %2").arg(centerX)
                      .arg(image.width() / 2.0)));
  QVERIFY2(std::abs(centerY - image.height() / 2.0) <= 2.0,
           qPrintable(QStringLiteral("图标纵向中心 %1，应为 %2").arg(centerY)
                      .arg(image.height() / 2.0)));
}

void UiEditorTest::rotatedNetLabelHitArea()
{
  // 网络标签的旗标画在引脚的一侧，旋转后旗标会朝上 / 下 / 左 / 右伸。
  // 命中区必须跟着旗标走，否则只能点到引脚附近，旗标本身点不中。
  SchematicScene scene;
  Component comp;
  comp.type = ComponentType::NetLabel;
  comp.pos = QPointF(300, 300);
  comp.text("netLabel") = QStringLiteral("VCC_12V");
  comp.rotation = 0;
  ComponentItem * item = scene.addComponent(comp);
  QVERIFY(item);

  const struct {
    int rotation;
    QPointF point;
  } cases[] = {
    {0, QPointF(45, 0)},
    {90, QPointF(0, 45)},
    {180, QPointF(-45, 0)},
    {270, QPointF(0, -45)},
  };
  for(const auto & c : cases) {
    comp.rotation = c.rotation;
    item->setComponent(comp);
    QVERIFY2(item->shape().contains(c.point),
             qPrintable(QStringLiteral("旋转 %1° 后旗标上的点 (%2,%3) 应当能点中")
                        .arg(c.rotation).arg(c.point.x()).arg(c.point.y())));
  }

  // 旗标末端之外的空位不应被命中：按字符数粗估会让命中区比可见旗标长一截
  const QString narrow = QStringLiteral("IIIIII");
  comp.text("netLabel") = narrow;
  comp.rotation = 0;
  item->setComponent(comp);
  QFont font = scene.font();
  font.setPointSizeF(7.5);
  font.setBold(true);
  const QFontMetricsF metrics(font);
  const qreal flagEnd = 18.0 + metrics.horizontalAdvance(narrow);
  QVERIFY2(!item->shape().contains(QPointF(flagEnd + 2.0, 0.0)),
           "旗标末端之外的空位不应被网络标签命中");
}

void UiEditorTest::probeCirclesMatchVoltageSource()
{
  // 差分电压测试点（V）/ 电流测试点（A）的圆圈要和交流电压源的圆圈
  // 一样大、一样粗（半径 14，线宽同默认的 2.0）
  const auto render = [](ComponentType type, SourceFunction function) {
    QImage image(240, 240, QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(120.0, 120.0);
    Component comp;
    comp.id = 1;
    comp.type = type;
    comp.enumRef<SourceFunction>("function") = function;
    paintSymbol(&painter, comp, false, false);
    return image;
  };
  const auto inkHeight = [](const QImage & image) {
    int minY = image.height(), maxY = -1;
    for(int y = 0; y < image.height(); ++y) {
      for(int x = 0; x < image.width(); ++x) {
        if(image.pixelColor(x, y) == QColor(Qt::white))
          continue;
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
      }
    }
    return maxY - minY + 1;
  };
  // 圆顶处的竖线厚度（从最上面一行连续数下去）就是圆的线宽
  const auto circlePen = [](const QImage & image) {
    const int x = image.width() / 2;
    int y = 0;
    while(y < image.height() && image.pixelColor(x, y) == QColor(Qt::white))
      ++y;
    int n = 0;
    while(y < image.height() && image.pixelColor(x, y) != QColor(Qt::white)) {
      ++n;
      ++y;
    }
    return n;
  };

  const QImage ac = render(ComponentType::VoltageSource, SourceFunction::Sine);
  const QImage diff = render(ComponentType::DiffProbe, SourceFunction::Constant);
  const QImage current = render(ComponentType::CurrentProbe, SourceFunction::Constant);

  const int acH = inkHeight(ac);
  QVERIFY2(std::abs(inkHeight(diff) - acH) <= 1,
           qPrintable(QStringLiteral("差分电压测试点圆圈 %1，电压源 %2")
                      .arg(inkHeight(diff)).arg(acH)));
  QVERIFY2(std::abs(inkHeight(current) - acH) <= 1,
           qPrintable(QStringLiteral("电流测试点圆圈 %1，电压源 %2")
                      .arg(inkHeight(current)).arg(acH)));

  const int acPen = circlePen(ac);
  QVERIFY2(std::abs(circlePen(diff) - acPen) <= 1,
           qPrintable(QStringLiteral("差分电压测试点线宽 %1，电压源 %2")
                      .arg(circlePen(diff)).arg(acPen)));
  QVERIFY2(std::abs(circlePen(current) - acPen) <= 1,
           qPrintable(QStringLiteral("电流测试点线宽 %1，电压源 %2")
                      .arg(circlePen(current)).arg(acPen)));
}

void UiEditorTest::contextMenuOffersCopyForAnySelection()
{
  // 右键菜单以前只在「点在元件上」时才有剪切 / 复制，点在导线或文本框上就没有。
  // 现在只要有选中内容就给出来。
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

  const auto menuLabels = [view](const QPoint & pos) {
    QScopedPointer<QMenu> menu(view->buildContextMenu(pos));
    QStringList labels;
    for(QAction * action : menu->actions()) {
      if(action->isSeparator())
        continue;
      labels << QString(action->text()).remove(QLatin1Char('&'));
    }
    return labels;
  };

  // 菜单项都带图标（和工具栏同一套 SVG），一条也不能漏
  const auto iconsMissing = [view](const QPoint & pos) {
    QScopedPointer<QMenu> menu(view->buildContextMenu(pos));
    QStringList missing;
    for(QAction * action : menu->actions()) {
      if(action->isSeparator() || action->isEnabled() == false)
        continue;
      if(action->icon().isNull())
        missing << QString(action->text()).remove(QLatin1Char('&'));
    }
    return missing;
  };

  // ① 空白处、什么都没选：没有复制，但有粘贴
  QCOMPARE(scene->selectedItems().size(), 0);
  const QPoint blank = view->mapFromScene(QPointF(600, 500));
  QStringList labels = menuLabels(blank);
  QVERIFY2(!labels.contains(QStringLiteral("复制")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(labels.contains(QStringLiteral("粘贴")), qPrintable(labels.join(QStringLiteral(" / "))));

  // ② 选中一条导线后右键空白处：应当有剪切 / 复制 / 删除
  scene->addWire({QPointF(200, 200), QPointF(320, 200)});
  scene->clearSelection();
  for(WireItem * wire : scene->wireItems())
    wire->setSelected(true);
  settle();
  labels = menuLabels(blank);
  QVERIFY2(labels.contains(QStringLiteral("复制")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(labels.contains(QStringLiteral("剪切")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(labels.contains(QStringLiteral("删除")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(labels.indexOf(QStringLiteral("删除")) == labels.indexOf(QStringLiteral("粘贴")) + 1,
           qPrintable(labels.join(QStringLiteral(" / "))));

  // ③ 右键点在文本框上：先选中它，菜单里同样有复制
  TextItem * text = scene->addText(QPointF(240, 300), QStringLiteral("注释"));
  scene->clearSelection();
  settle();
  const QPoint onText = view->mapFromScene(text->sceneBoundingRect().center());
  labels = menuLabels(onText);
  QVERIFY2(text->isSelected(), "右键点在文本框上应当先选中它");
  QVERIFY2(labels.contains(QStringLiteral("复制")), qPrintable(labels.join(QStringLiteral(" / "))));

  // ③b 右键点在图形标注上：能复制，但没有「加连接点」「页面设置」——
  //     那两项只对空白画布有意义
  labels = menuLabels(blank);   // 先确认空白处确实有这两项
  QVERIFY2(labels.contains(QStringLiteral("页面设置…")),
           qPrintable(labels.join(QStringLiteral(" / "))));
  ShapeItem * shape = scene->addShape(ShapeNote::Kind::Rect, QPointF(600, 200),
                                      QPointF(700, 260));
  scene->clearSelection();
  settle();
  labels = menuLabels(view->mapFromScene(shape->note().end - QPointF(50, 30)));
  QVERIFY2(labels.contains(QStringLiteral("复制")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(!labels.contains(QStringLiteral("页面设置…")),
           qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(!labels.contains(QStringLiteral("在这里加连接点")),
           qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(labels.contains(QStringLiteral("对齐与分布")),
           qPrintable(labels.join(QStringLiteral(" / "))));

  // 两个图形一起选中 → 对齐真的能用（顶对齐 + 左对齐）
  ShapeItem * shape2 = scene->addShape(ShapeNote::Kind::Circle, QPointF(600, 300),
                                       QPointF(700, 380));
  scene->clearSelection();
  shape->setSelected(true);
  shape2->setSelected(true);
  settle();
  QCOMPARE(scene->arrangeableSelectionCount(), 2);
  scene->alignSelection(SchematicScene::AlignMode::Left);
  settle();
  QCOMPARE(shape2->note().start.x(), shape->note().start.x());

  // ④ 右键点在元件上：旋转 / 翻转 + 剪切 / 复制 / 粘贴 + 编辑参数 / 删除
  ComponentItem * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(400, 400));
  scene->clearSelection();
  settle();
  labels = menuLabels(view->mapFromScene(resistor->sceneBoundingRect().center()));
  for(const QString & expected : {
    QStringLiteral("旋转 90°"), QStringLiteral("复制"),
    QStringLiteral("粘贴"), QStringLiteral("编辑参数…"),
    QStringLiteral("删除")
  })
    QVERIFY2(labels.contains(expected),
             qPrintable(QStringLiteral("缺 %1：%2").arg(expected, labels.join(QStringLiteral(" / ")))));
  QVERIFY2(labels.indexOf(QStringLiteral("删除")) == labels.indexOf(QStringLiteral("粘贴")) + 1,
           qPrintable(labels.join(QStringLiteral(" / "))));

  // 元件菜单与空白菜单的可用项都要有图标
  const QStringList missingOnComponent =
    iconsMissing(view->mapFromScene(resistor->sceneBoundingRect().center()));
  QVERIFY2(missingOnComponent.isEmpty(),
           qPrintable(QStringLiteral("这些项没有图标：%1")
                      .arg(missingOnComponent.join(QStringLiteral(" / ")))));
  const QStringList missingOnBlank = iconsMissing(blank);
  QVERIFY2(missingOnBlank.isEmpty(),
           qPrintable(QStringLiteral("空白处这些项没有图标：%1")
                      .arg(missingOnBlank.join(QStringLiteral(" / ")))));
}

void UiEditorTest::potentiometerSliderChangesWiper()
{
  // 电位器符号下方有一根滑臂条：点一下、拖一下就能改百分比，
  // 而且不会把元件本身拖走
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

  ComponentItem * pot = scene->placeComponent(ComponentType::Potentiometer, QPointF(200, 200));
  QVERIFY(pot);
  settle();
  QCOMPARE(pot->component().number("wiper"), 0.5);
  const QPointF origin = pot->pos();

  // 点滑臂条 3/4 处（滑臂条在符号下方 y≈36，x = +10）
  const QPointF spot = origin + QPointF(10.0, 36.0);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(spot));
  settle();
  QVERIFY2(std::abs(pot->component().number("wiper") - 0.75) < 0.05,
           qPrintable(QStringLiteral("点击后滑臂 %1").arg(pot->component().number("wiper"))));

  // 拖到最左端
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                    view->mapFromScene(origin + QPointF(-18.0, 36.0)));
  QTest::mouseMove(view->viewport(), view->mapFromScene(origin + QPointF(-40.0, 36.0)));
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(origin + QPointF(-40.0, 36.0)));
  settle();
  QCOMPARE(pot->component().number("wiper"), 0.0);
  QCOMPARE(pot->pos(), origin);   // 元件本身没被拖走
}

void UiEditorTest::themeSwitchKeepsToolbarMetrics()
{
  // 切主题会重新应用全局样式表，工具栏的布局边距会被样式重置回 6 px ——
  // 两行之间突然多出一截空白（实测 31 px 变 43 px），得重启才恢复。
  // 这里守住「边距仍是 0、高度基本不变」。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  const QList<QToolBar *> bars = window.findChildren<QToolBar *>();
  QVERIFY2(bars.size() >= 2, "应当有两行工具栏");

  const auto heights = [&bars]() {
    QList<int> out;
    for(QToolBar * bar : bars)
      out << bar->height();
    return out;
  };
  const QList<int> before = heights();

  const auto check = [&bars, &before](const char * when) {
    for(int i = 0; i < bars.size(); ++i) {
      QLayout * layout = bars.at(i)->layout();
      QVERIFY2(layout, "工具栏应当有布局");
      QCOMPARE(layout->contentsMargins().top(), 0);
      QVERIFY2(std::abs(bars.at(i)->height() - before.at(i)) <= 2,
               qPrintable(QStringLiteral("%1：第 %2 行高度 %3（原 %4）")
                          .arg(QString::fromLatin1(when)).arg(i)
                          .arg(bars.at(i)->height()).arg(before.at(i))));
    }
  };

  Theme::save(Theme::Mode::Dark);
  Theme::apply(*qApp);
  window.applyTheme();
  settle();
  check("切深色后");

  Theme::save(Theme::Mode::Light);
  Theme::apply(*qApp);
  window.applyTheme();
  settle();
  check("切回浅色后");
}

void UiEditorTest::measureProbeReadsTheWire()
{
  // 测量探针：贴在导线上就立刻有读数框（未仿真时是横杠），
  // 跑完瞬态后填上峰峰值 / 有效值 / 直流，并沿导线给一个方向箭头。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  window.openPath(QStringLiteral(":/examples/01_rc_charge.csm"));
  settle();

  auto * scene = currentScene(window);
  QVERIFY(scene);

  // 把探针放在 R1 右侧引脚引出的那条横导线上 —— 按元件位置算，
  // 不写死坐标（示例换纸张时会整体平移）
  ComponentItem * r1 = nullptr;
  for(ComponentItem * candidate : scene->componentItems())
    if(candidate->component().text("refdes") == QLatin1String("R1"))
      r1 = candidate;
  QVERIFY(r1);

  QPointF onWire;
  const QVector<QPointF> pins = r1->pinScenePositions();
  for(WireItem * wire : scene->wireItems()) {
    const QVector<QPointF> points = wire->scenePoints();
    for(const QPointF & pin : pins) {
      for(int i = 0; i + 1 < points.size(); ++i) {
        if((points.at(i) - pin).manhattanLength() > 1.0)
          continue;
        const QPointF a = points.at(i);
        const QPointF b = points.at(i + 1);
        if(std::abs(a.y() - b.y()) < 0.5 && std::abs(a.x() - b.x()) > 40.0)
          onWire = (a + b) / 2.0;
        break;
      }
    }
    if(!onWire.isNull())
      break;
  }
  QVERIFY2(!onWire.isNull(), "R1 引脚上应当接着一条横导线");

  Component probe;
  probe.type = ComponentType::MeasureProbe;
  probe.text("refdes") = scene->nextRefdes(ComponentType::MeasureProbe);
  probe.pos = onWire;
  ComponentItem * item = scene->addComponent(probe);
  QVERIFY(item);
  settle();

  QVERIFY2(item->probeOnWire(), "放在导线上应当识别为已连接");
  QVERIFY2(item->probeReadout().size() >= 6, "未仿真时也该有占位框");
  QVERIFY(item->probeReadout().first().contains(QStringLiteral("--")));
  // 箭头沿导线（这一段是水平的）
  QVERIFY2(std::abs(item->probeArrowDir().x()) > 0.9,
           qPrintable(QStringLiteral("箭头方向 = (%1, %2)")
                      .arg(item->probeArrowDir().x())
                      .arg(item->probeArrowDir().y())));

  window.runSimulation();
  settle(20);

  QVERIFY(item->probeTargetId() > 0);
  const QStringList lines = item->probeReadout();
  QVERIFY2(lines.size() >= 6, "仿真后应填满 V 与 I 两组");
  for(const QString & line : lines)
    QVERIFY2(!line.contains(QStringLiteral("--")), qPrintable(line));

  // 挪到空白处：不再算「贴在导线上」，但读数框要留着（行数不变，值是横杠）
  item->setPos(QPointF(250.0, 420.0));
  settle();
  QVERIFY(!item->probeOnWire());
  QCOMPARE(item->probeReadout().size(), 6);
}

void UiEditorTest::measureProbeUsesTheNearerWireEnd()
{
  // 一根导线两端接着不同元件时，探针取「离自己更近」那一端的元件当电流来源。
  // 否则一根长线（中途还有 T 型分支）会把末端支路的电流当成整根线的电流。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  QVERIFY(scene);

  Component v;
  v.type = ComponentType::VoltageSource;
  v.id = 1;
  v.text("refdes") = QStringLiteral("V1");
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("value") = 10.0;
  v.pos = QPointF(100.0, 300.0);
  QVERIFY(scene->addComponent(v));

  Component r1;
  r1.type = ComponentType::Resistor;
  r1.id = 2;
  r1.text("refdes") = QStringLiteral("R1");
  r1.number("value") = 1000.0;
  r1.pos = QPointF(600.0, 300.0);
  QVERIFY(scene->addComponent(r1));

  // 一根长线把 V1 正极和 R1 左端连起来。
  // 注意要绕开 V1 自己的另一个引脚 —— 直着连过去会从它身上穿过，
  // 网表按坐标合并节点，等于把电源短路了。
  const QPointF plus = v.pinPosition(0);
  const QPointF left = r1.pinPosition(0);
  scene->addWire({plus, QPointF(plus.x(), 200.0), QPointF(left.x(), 200.0), left});
  settle();

  // 靠 V1 一侧 → 读 V1
  Component nearSource;
  nearSource.type = ComponentType::MeasureProbe;
  nearSource.text("refdes") = QStringLiteral("MP1");
  nearSource.pos = QPointF(plus.x(), 260.0);
  ComponentItem * mp1 = scene->addComponent(nearSource);
  // 靠 R1 一侧 → 读 R1
  Component nearLoad;
  nearLoad.type = ComponentType::MeasureProbe;
  nearLoad.text("refdes") = QStringLiteral("MP2");
  nearLoad.pos = QPointF(left.x(), 260.0);
  ComponentItem * mp2 = scene->addComponent(nearLoad);
  QVERIFY(mp1 && mp2);
  settle();

  QVERIFY(mp1->probeOnWire());
  QVERIFY(mp2->probeOnWire());
  QCOMPARE(mp1->probeTargetId(), 1);
  QCOMPARE(mp2->probeTargetId(), 2);
}

void UiEditorTest::measureProbeSumsTheSegmentCurrent()
{
  // 一根导线上有 T 型分支时，分支前后的电流不同 —— 不能取某个元件顶替，
  // 要在探针处切开、把这一侧注入的元件电流加起来。
  // 场景：竖线两端各接 V1 / R1，中间两处抽头接 R2 / R3，探针夹在两个抽头之间。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  auto * scene = currentScene(window);
  QVERIFY(scene);

  Component v;
  v.type = ComponentType::VoltageSource;
  v.id = 1;
  v.text("refdes") = QStringLiteral("V1");
  v.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  v.number("value") = 10.0;
  v.pos = QPointF(100.0, 300.0);
  QVERIFY(scene->addComponent(v));

  auto addResistor = [scene](int id, const char * refdes, const QPointF & pos) {
    Component r;
    r.type = ComponentType::Resistor;
    r.id = id;
    r.text("refdes") = QString::fromLatin1(refdes);
    r.number("value") = 1000.0;
    r.pos = pos;
    QVERIFY(scene->addComponent(r));
  };
  addResistor(2, "R1", QPointF(600.0, 600.0));
  addResistor(3, "R2", QPointF(500.0, 400.0));
  addResistor(4, "R3", QPointF(500.0, 520.0));

  // 主干竖线 + 两处 T 型抽头
  scene->addWire({QPointF(130.0, 300.0), QPointF(400.0, 300.0)});
  scene->addWire({QPointF(400.0, 300.0), QPointF(400.0, 600.0)});
  scene->addWire({QPointF(400.0, 400.0), QPointF(470.0, 400.0)});
  scene->addWire({QPointF(400.0, 520.0), QPointF(470.0, 520.0)});
  scene->addWire({QPointF(400.0, 600.0), QPointF(570.0, 600.0)});
  settle();

  Component probe;
  probe.type = ComponentType::MeasureProbe;
  probe.text("refdes") = QStringLiteral("MP1");
  probe.pos = QPointF(400.0, 430.0);   // R2 抽头与 R3 抽头之间
  ComponentItem * mp = scene->addComponent(probe);
  QVERIFY(mp);
  settle();

  QVERIFY(mp->probeOnWire());
  // 上下两侧各有两个元件贡献，取较近的一侧（V1 + R2）
  const auto weights = mp->probeCurrentWeights();
  QCOMPARE(weights.size(), 2);
  // 多个元件合成时不标来源
  QCOMPARE(mp->probeTargetId(), -1);
}

void UiEditorTest::measureProbeBoxStaysReadableWhenRotated()
{
  // 读数框里是横排的一行行文字，旋转只该改变框摆在哪一侧，
  // 不能把框转成竖条 —— 否则一行字就会被裁掉（曾经就是这样）。
  const QRectF base = probeReadoutBox();
  QSet<QString> centers;
  for(int angle : {
    0, 90, 180, 270
  }) {
    const QRectF box = probeReadoutBoxFor(angle);
    QCOMPARE(box.size(), base.size());          // 尺寸不变
    centers.insert(QStringLiteral("%1,%2").arg(qRound(box.center().x()))
                   .arg(qRound(box.center().y())));
  }
  // 四个方位各不相同（都摊在原点同一侧就没意义了）
  QCOMPARE(centers.size(), 4);

  // 0° 在上、90° 在右、180° 在下、270° 在左
  QVERIFY(probeReadoutBoxFor(0).center().y() < 0);
  QVERIFY(probeReadoutBoxFor(90).center().x() > 0);
  QVERIFY(probeReadoutBoxFor(180).center().y() > 0);
  QVERIFY(probeReadoutBoxFor(270).center().x() < 0);

  // 标号不能被框压住 —— 90° / 270° 时曾经整个被盖掉
  Component probe;
  probe.type = ComponentType::MeasureProbe;
  probe.text("refdes") = QStringLiteral("MP1");
  probe.pos = QPointF(400.0, 300.0);
  for(int angle : {
    0, 90, 180, 270
  }) {
    probe.rotation = angle;
    ComponentItem item(probe);
    item.setProbeAttachment(true, QPointF(1.0, 0.0));
    const QRectF label = item.refLabelRect();
    const QRectF box = probeReadoutBoxFor(angle);
    QVERIFY2(!label.isEmpty() && !label.intersects(box),
             qPrintable(QStringLiteral("%1° 时标号与读数框重叠").arg(angle)));
  }
}

void UiEditorTest::shortcutsWorkOnANewTab()
{
  // 「新建」会开一个新标签页，每张图纸有自己的视图。编辑类快捷键
  // （空格旋转、Delete…）是挂到视图上的，新视图没挂上就整个失效 ——
  // 早先就是这样：第一个标签能转，新建的图纸按空格没反应。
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

  auto * view = currentView(window);
  auto * scene = currentScene(window);
  QVERIFY(view && scene);
  view->setFocus();
  settle();

  ComponentItem * item = scene->placeComponent(ComponentType::Resistor, QPointF(300.0, 300.0));
  QVERIFY(item);
  scene->clearSelection();
  item->setSelected(true);
  settle();

  const int before = item->component().rotation;
  QTest::keyClick(view, Qt::Key_Space);
  settle();
  QCOMPARE(item->component().rotation, ((before - 90) % 360 + 360) % 360);

  // Delete 也应当在新标签页上生效
  QTest::keyClick(view, Qt::Key_Delete);
  settle();
  QVERIFY(scene->componentItems().isEmpty());
}

void UiEditorTest::rightButtonDragPansTheCanvas()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  settle();

  SchematicView * view = currentView(window);
  QVERIFY(view);

  // 默认纸张可能整页都放得下（没有滚动条）——先换一张大纸，平移才有空间
  view->scene()->setSceneRect(0.0, 0.0, 12000.0, 9000.0);
  view->centerOn(6000.0, 4500.0);
  settle();

  view->horizontalScrollBar()->setValue(view->horizontalScrollBar()->maximum() / 2);
  view->verticalScrollBar()->setValue(view->verticalScrollBar()->maximum() / 2);
  settle();
  const int h0 = view->horizontalScrollBar()->value();
  const int v0 = view->verticalScrollBar()->value();
  QVERIFY2(view->horizontalScrollBar()->maximum() > 0, "画布要先能滚动才能测平移");

  const QPoint from = view->viewport()->rect().center();
  const QPoint to = from + QPoint(-120, -80);

  QTest::mousePress(view->viewport(), Qt::RightButton, Qt::NoModifier, from);
  settle();
  // 按下就变成小手
  QCOMPARE(view->viewport()->cursor().shape(), Qt::ClosedHandCursor);

  // 分几步移动，模拟真实拖动
  for(int step = 1; step <= 4; ++step) {
    const QPoint p = from + (to - from) * step / 4;
    QMouseEvent move(QEvent::MouseMove, p, view->viewport()->mapToGlobal(p),
                     Qt::NoButton, Qt::RightButton, Qt::NoModifier);
    QApplication::sendEvent(view->viewport(), &move);
  }
  settle();

  QTest::mouseRelease(view->viewport(), Qt::RightButton, Qt::NoModifier, to);
  settle();

  // 画布跟着走了 120 / 80 像素（视图里没有可滚动范围时贴边，所以只要求变化方向对）
  QVERIFY2(view->horizontalScrollBar()->value() > h0,
           qPrintable(QStringLiteral("h: %1 → %2").arg(h0).arg(view->horizontalScrollBar()->value())));
  QVERIFY2(view->verticalScrollBar()->value() > v0,
           qPrintable(QStringLiteral("v: %1 → %2").arg(v0).arg(view->verticalScrollBar()->value())));
  // 松手后光标恢复成箭头，不是一直握着
  QCOMPARE(view->viewport()->cursor().shape(), Qt::ArrowCursor);
}

void UiEditorTest::rotatedLabelsSitCloseToTheSymbol()
{
  // 转 90° 之后标签要贴着竖起来的符号。原来按「躺着的」宽度（±30）算，
  // 竖起来只剩 ±12 宽，中间空出一大截
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = currentScene(window);
  QVERIFY(scene);

  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  QVERIFY(resistor);
  resistor->setRotationAngle(90);
  settle();

  const QRectF ref = resistor->mapToScene(resistor->refLabelRect()).boundingRect();
  const QRectF value = resistor->mapToScene(resistor->valueLabelRect()).boundingRect();
  const double centreX = resistor->pos().x();
  QVERIFY2(ref.left() - centreX <= 20.0,
           qPrintable(QStringLiteral("位号离中心 %1 px").arg(ref.left() - centreX)));
  QVERIFY2(centreX - value.right() <= 20.0,
           qPrintable(QStringLiteral("数值离中心 %1 px").arg(centreX - value.right())));
  QVERIFY2(ref.left() - centreX >= 10.0, "位号压到符号上了");
  QVERIFY2(centreX - value.right() >= 10.0, "数值压到符号上了");

  // TL431 的阴极 / 阳极引线伸到 ±30、末端还有小圆点，标签要让开
  auto * reference = scene->placeComponent(ComponentType::Tl431, QPointF(600, 300));
  QVERIFY(reference);
  reference->setRotationAngle(90);
  settle();

  const QRectF tlRef = reference->mapToScene(reference->refLabelRect()).boundingRect();
  const QRectF tlValue = reference->mapToScene(reference->valueLabelRect()).boundingRect();
  const double tlX = reference->pos().x();
  QVERIFY2(tlRef.left() - tlX >= 35.0,
           qPrintable(QStringLiteral("TL431 位号离中心只有 %1 px").arg(tlRef.left() - tlX)));
  QVERIFY2(tlX - tlValue.right() >= 35.0,
           qPrintable(QStringLiteral("TL431 数值离中心只有 %1 px").arg(tlX - tlValue.right())));

  // OB2362 竖起来后引脚伸到 ±30，标签不能让引脚盖住
  auto * ob = scene->placeComponent(ComponentType::Ob2362, QPointF(750, 300));
  QVERIFY(ob);
  for(int rot : {
    90, 270
  }) {
    ob->setRotationAngle(rot);
    settle();
    const QRectF obRef = ob->mapToScene(ob->refLabelRect()).boundingRect();
    const QRectF obValue = ob->mapToScene(ob->valueLabelRect()).boundingRect();
    const double obX = ob->pos().x();
    QVERIFY2(obRef.left() - obX >= 33.0,
             qPrintable(QStringLiteral("OB2362 %1° 位号离中心只有 %2 px")
                        .arg(rot).arg(obRef.left() - obX)));
    QVERIFY2(obX - obValue.right() >= 33.0,
             qPrintable(QStringLiteral("OB2362 %1° 数值离中心只有 %2 px")
                        .arg(rot).arg(obX - obValue.right())));
  }
  // 普通双绕组变压器竖放后横向只到 ±26，标签不能按三绕组的 ±60 去让
  auto * transformer = scene->placeComponent(ComponentType::Transformer, QPointF(1050, 300));
  QVERIFY(transformer);
  transformer->setRotationAngle(90);
  settle();
  const QRectF trRef = transformer->mapToScene(transformer->refLabelRect()).boundingRect();
  const QRectF trValue = transformer->mapToScene(transformer->valueLabelRect()).boundingRect();
  const double trX = transformer->pos().x();
  QVERIFY2(trRef.left() - trX >= 27.0,
           qPrintable(QStringLiteral("变压器位号压到符号（%1 px）").arg(trRef.left() - trX)));
  QVERIFY2(trRef.left() - trX <= 34.0,
           qPrintable(QStringLiteral("变压器位号离得太远（%1 px）").arg(trRef.left() - trX)));
  QVERIFY2(trX - trValue.right() >= 27.0,
           qPrintable(QStringLiteral("变压器数值压到符号（%1 px）").arg(trX - trValue.right())));
  QVERIFY2(trX - trValue.right() <= 34.0,
           qPrintable(QStringLiteral("变压器数值离得太远（%1 px）").arg(trX - trValue.right())));
  // 电位器竖起来后两边都有东西（右边滑臂箭头、左边滑臂条），标签要各让各的
  auto * pot = scene->placeComponent(ComponentType::Potentiometer, QPointF(900, 300));
  QVERIFY(pot);
  pot->setRotationAngle(90);
  settle();

  const QRectF potRef = pot->mapToScene(pot->refLabelRect()).boundingRect();
  const QRectF potValue = pot->mapToScene(pot->valueLabelRect()).boundingRect();
  const double potX = pot->pos().x();
  QVERIFY2(potRef.left() - potX >= 35.0,
           qPrintable(QStringLiteral("电位器位号压住滑臂箭头（%1 px）").arg(potRef.left() - potX)));
  QVERIFY2(potX - potValue.right() >= 44.0,
           qPrintable(QStringLiteral("电位器数值压住滑臂条（%1 px）").arg(potX - potValue.right())));

  // 转 270° 时滑臂条跑到右边，两侧要让的距离正好反过来
  pot->setRotationAngle(270);
  settle();
  const QRectF potRef270 = pot->mapToScene(pot->refLabelRect()).boundingRect();
  const QRectF potValue270 = pot->mapToScene(pot->valueLabelRect()).boundingRect();
  QVERIFY2(potRef270.left() - potX >= 44.0,
           qPrintable(QStringLiteral("270° 时位号压住滑臂条（%1 px）").arg(potRef270.left() - potX)));
  QVERIFY2(potX - potValue270.right() >= 35.0,
           qPrintable(QStringLiteral("270° 时数值压住滑臂箭头（%1 px）").arg(potX - potValue270.right())));
}

void UiEditorTest::zoomHudUsesResourceIcons()
{
  // 画布右下角的悬浮缩放按钮用资源里的 SVG 图标，不再用「− / + / ⤢」字符
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicView * view = currentView(window);
  QVERIFY(view);
  QWidget * hud = view->findChild<QWidget *>(QStringLiteral("canvasZoomHud"));
  QVERIFY(hud);

  const QList<QToolButton *> buttons =
    hud->findChildren<QToolButton *>(QStringLiteral("hudButton"));
  QCOMPARE(buttons.size(), 2);
  QSet<qint64> keys;
  for(QToolButton * button : buttons) {
    QVERIFY2(button->text().isEmpty(), "缩放按钮不该再用字符当图标");
    QVERIFY2(!button->icon().isNull(), "缩放按钮应当有资源图标");
    keys.insert(button->icon().cacheKey());
  }
  // 缩小 / 放大各用一个图标
  QCOMPARE(keys.size(), 2);

  // 百分比可以直接输入：全选后敲 150 回车，视图就缩放到 150%
  QLineEdit * zoomEdit = hud->findChild<QLineEdit *>(QStringLiteral("hudZoomEdit"));
  QVERIFY(zoomEdit);
  zoomEdit->setFocus();
  zoomEdit->selectAll();
  QTest::keyClicks(zoomEdit, QStringLiteral("150"));
  QTest::keyClick(zoomEdit, Qt::Key_Return);
  QVERIFY2(std::abs(view->transform().m11() - 1.5) < 1e-6,
           qPrintable(QStringLiteral("输入 150%% 后缩放是 %1").arg(view->transform().m11())));
}

void UiEditorTest::customComponentLibraryDefinition()
{
  const QByteArray json = R"JSON({
    "format": "circuit-master-library",
    "version": 1,
    "components": [{
      "id": "my_sensor",
      "name": "My Sensor",
      "category": "Custom",
      "prefix": "S",
      "model": "resistor",
      "defaultValue": 1000,
      "pins": [
        {"x": -30, "y": 0},
        {"x": 30, "y": 0}
      ],
      "symbol": [
        {"type": "rect", "x": -20, "y": -12, "w": 40, "h": 24},
        {"type": "line", "x1": -30, "y1": 0, "x2": -20, "y2": 0},
        {"type": "line", "x1": 20, "y1": 0, "x2": 30, "y2": 0},
        {"type": "text", "x": 0, "y": 0, "text": "SENSOR"}
      ]
    }]
  })JSON";
  QJsonParseError parseError;
  const QJsonObject root = QJsonDocument::fromJson(json, &parseError).object();
  QVERIFY(parseError.error == QJsonParseError::NoError);

  QVector<ComponentDefinition> definitions;
  QString error;
  QVERIFY2(parseComponentLibrary(root, &definitions, &error), qPrintable(error));
  QCOMPARE(definitions.size(), 1);
  const ComponentDefinition & definition = definitions.first();
  QCOMPARE(definition.id, QStringLiteral("my_sensor"));
  QCOMPARE(definition.modelType, ComponentType::Resistor);
  QCOMPARE(definition.pins.size(), 2);
  QVector<ComponentDefinition> exported;
  QVERIFY2(parseComponentLibrary(
             QJsonObject{{QStringLiteral("components"),
                          QJsonArray{componentDefinitionToJson(definition)}
                         }},
             &exported, &error),
           qPrintable(error));
  QCOMPARE(exported.size(), 1);
  QCOMPARE(exported.first().id, QStringLiteral("my_sensor"));
  QCOMPARE(exported.first().symbol.size(), definition.symbol.size());

  SchematicScene scene;
  ComponentItem * item =
    scene.placeComponent(componentFromDefinition(definition), QPointF(100, 100));
  QVERIFY(item);
  QCOMPARE(item->component().customId, QStringLiteral("my_sensor"));
  QCOMPARE(item->component().number("value"), 1000.0);
  QCOMPARE(pinCount(item->component()), 2);
  QCOMPARE(pinOffsets(item->component()).at(0), QPointF(-30.0, 0.0));
  QCOMPARE(pinOffsets(item->component()).at(1), QPointF(30.0, 0.0));

  const Circuit circuit = scene.toCircuit();
  SchematicScene loaded;
  loaded.load(circuit);
  QCOMPARE(loaded.componentItems().size(), 1);
  const Component loadedComponent = loaded.componentItems().first()->component();
  QCOMPARE(loadedComponent.customId, QStringLiteral("my_sensor"));
  QCOMPARE(loadedComponent.customPins.size(), 2);
  QCOMPARE(loadedComponent.customSymbol.size(), 4);

  QImage image(120, 120, QImage::Format_ARGB32);
  image.fill(Qt::white);
  QPainter painter(&image);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.translate(60.0, 60.0);
  paintSymbol(&painter, loadedComponent, false, false);
  painter.end();
  int ink = 0;
  for(int y = 0; y < image.height(); ++y)
    for(int x = 0; x < image.width(); ++x)
      if(image.pixelColor(x, y) != QColor(Qt::white))
        ++ink;
  QVERIFY2(ink > 20, qPrintable(QStringLiteral("自定义符号没有画出来，非白像素 %1").arg(ink)));
}

void UiEditorTest::customLibraryAppearsInLibrary()
{
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  const QString path = dir.filePath(QStringLiteral("custom.csmmodel"));
  QFile file(path);
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(R"JSON({
    "format": "circuit-master-component",
    "version": 1,
    "id": "my_sensor",
    "name": "My Sensor",
    "category": "Custom",
    "prefix": "S",
    "model": "resistor",
    "defaultValue": 1000,
    "pins": [{"x": -30, "y": 0}, {"x": 30, "y": 0}],
    "symbol": [
      {"type": "rect", "x": -20, "y": -12, "w": 40, "h": 24},
      {"type": "text", "x": 0, "y": 0, "text": "SENSOR"}
    ]
  })JSON");
  file.close();

  QSettings settings;
  const QVariant previous = settings.value(QStringLiteral("componentLibraries"));
  settings.setValue(QStringLiteral("componentLibraries"), QStringList{path});

  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  if(previous.isValid())
    settings.setValue(QStringLiteral("componentLibraries"), previous);
  else
    settings.remove(QStringLiteral("componentLibraries"));

  QPushButton * importButton =
    window.findChild<QPushButton *>(QStringLiteral("libraryImportButton"));
  QVERIFY(importButton);

  bool found = false;
  for(QListWidget * list : window.findChildren<QListWidget *>()) {
    for(int i = 0; i < list->count(); ++i) {
      if(list->item(i)->text() == QStringLiteral("My Sensor")) {
        found = true;
        break;
      }
    }
    if(found)
      break;
  }
  QVERIFY2(found, "导入的 JSON 元件应当出现在元件库列表里");
}

void UiEditorTest::builtinSymbolsComeFromJson()
{
  const BuiltinSymbolDefinition * resistor = builtinSymbolFor(ComponentType::Resistor);
  QVERIFY(resistor);
  QVERIFY(!resistor->symbol.isEmpty());
  QCOMPARE(resistor->pins.size(), 2);
  QCOMPARE(pinOffsets(ComponentType::Resistor).size(), 2);

  const BuiltinSymbolDefinition * diode = builtinSymbolFor(ComponentType::Diode);
  QVERIFY(diode);
  QVERIFY(!diode->symbol.isEmpty());

  Component plainCapacitor;
  plainCapacitor.type = ComponentType::Capacitor;
  applyBuiltinDefaults(&plainCapacitor);
  Component polarizedCapacitor;
  polarizedCapacitor.type = ComponentType::Capacitor;
  polarizedCapacitor.flag("polarized") = true;
  applyBuiltinDefaults(&polarizedCapacitor);
  const BuiltinSymbolDefinition * plainSymbol = builtinSymbolFor(plainCapacitor);
  const BuiltinSymbolDefinition * polarizedSymbol = builtinSymbolFor(polarizedCapacitor);
  QVERIFY(plainSymbol);
  QVERIFY(polarizedSymbol);
  QVERIFY(plainSymbol != polarizedSymbol);
  QVERIFY(plainSymbol->symbol != polarizedSymbol->symbol);

  Component andGate;
  andGate.type = ComponentType::LogicGate;
  andGate.enumRef<GateKind>("gateKind") = GateKind::And;
  applyBuiltinDefaults(&andGate);
  Component orGate;
  orGate.type = ComponentType::LogicGate;
  orGate.enumRef<GateKind>("gateKind") = GateKind::Or;
  applyBuiltinDefaults(&orGate);
  const BuiltinSymbolDefinition * andSymbol = builtinSymbolFor(andGate);
  const BuiltinSymbolDefinition * orSymbol = builtinSymbolFor(orGate);
  QVERIFY(andSymbol);
  QVERIFY(orSymbol);
  QVERIFY(andSymbol != orSymbol);
  QVERIFY(andSymbol->symbol != orSymbol->symbol);

  for(ComponentType type : {ComponentType::Npn, ComponentType::Pnp, ComponentType::Nmos,
                            ComponentType::Pmos, ComponentType::Igbt
                           }) {
    const BuiltinSymbolDefinition * transistorSymbol = builtinSymbolFor(type);
    QVERIFY(transistorSymbol);
    QVERIFY(!transistorSymbol->symbol.isEmpty());
    QCOMPARE(transistorSymbol->pins.size(), 3);
  }
  for(ComponentType type : {ComponentType::Potentiometer, ComponentType::Tl431}) {
    const BuiltinSymbolDefinition * threePinSymbol = builtinSymbolFor(type);
    QVERIFY(threePinSymbol);
    QVERIFY(!threePinSymbol->symbol.isEmpty());
    QCOMPARE(threePinSymbol->pins.size(), 3);
  }

  const BuiltinSymbolDefinition * opampSymbol = builtinSymbolFor(ComponentType::OpAmp);
  QVERIFY(opampSymbol);
  QCOMPARE(opampSymbol->pins.size(), 3);
  Component poweredOpamp;
  poweredOpamp.type = ComponentType::OpAmp;
  poweredOpamp.flag("opampPowerPins") = true;
  applyBuiltinDefaults(&poweredOpamp);
  const BuiltinSymbolDefinition * poweredOpampSymbol = builtinSymbolFor(poweredOpamp);
  QVERIFY(poweredOpampSymbol);
  QCOMPARE(poweredOpampSymbol->pins.size(), 5);

  for(ComponentType type : {ComponentType::Vcvs, ComponentType::Vccs,
                            ComponentType::Ccvs, ComponentType::Cccs
                           }) {
    const BuiltinSymbolDefinition * controlledSymbol = builtinSymbolFor(type);
    QVERIFY(controlledSymbol);
    QCOMPARE(controlledSymbol->pins.size(), 4);
  }

  const BuiltinSymbolDefinition * optocouplerSymbol =
    builtinSymbolFor(ComponentType::Optocoupler);
  QVERIFY(optocouplerSymbol);
  QCOMPARE(optocouplerSymbol->pins.size(), 4);

  for(ComponentType type : {ComponentType::Switch, ComponentType::PushButton}) {
    Component closedSwitch;
    closedSwitch.type = type;
    closedSwitch.flag("closed") = true;
    Component openSwitch;
    openSwitch.type = type;
    openSwitch.flag("closed") = false;
    const BuiltinSymbolDefinition * closedSymbol = builtinSymbolFor(closedSwitch);
    const BuiltinSymbolDefinition * openSymbol = builtinSymbolFor(openSwitch);
    QVERIFY(closedSymbol);
    QVERIFY(openSymbol);
    QVERIFY(closedSymbol != openSymbol);
    QVERIFY(closedSymbol->symbol != openSymbol->symbol);
  }
  for(ComponentType type : {ComponentType::SpdtSwitch, ComponentType::DpdtSwitch}) {
    Component closedSwitch;
    closedSwitch.type = type;
    closedSwitch.flag("closed") = true;
    Component openSwitch;
    openSwitch.type = type;
    openSwitch.flag("closed") = false;
    QVERIFY(builtinSymbolFor(closedSwitch));
    QVERIFY(builtinSymbolFor(openSwitch));
    QVERIFY(builtinSymbolFor(closedSwitch) != builtinSymbolFor(openSwitch));
  }

  Component dcSource;
  dcSource.type = ComponentType::VoltageSource;
  dcSource.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  applyBuiltinDefaults(&dcSource);
  Component acSource;
  acSource.type = ComponentType::VoltageSource;
  acSource.enumRef<SourceFunction>("function") = SourceFunction::Sine;
  applyBuiltinDefaults(&acSource);
  QVERIFY(builtinSymbolFor(dcSource));
  QVERIFY(builtinSymbolFor(acSource));
  QVERIFY(builtinSymbolFor(dcSource) != builtinSymbolFor(acSource));
  QVERIFY(builtinSymbolFor(ComponentType::SignalGenerator));

  const BuiltinSymbolDefinition * ob2362Symbol =
    builtinSymbolFor(ComponentType::Ob2362);
  QVERIFY(ob2362Symbol);
  QCOMPARE(ob2362Symbol->pins.size(), 6);

  const BuiltinSymbolDefinition * voltageProbe = builtinSymbolFor(ComponentType::Probe);
  QVERIFY(voltageProbe);
  QCOMPARE(voltageProbe->pins.size(), 1);
  const BuiltinSymbolDefinition * measurementProbe =
    builtinSymbolFor(ComponentType::MeasureProbe);
  QVERIFY(measurementProbe);
  QCOMPARE(measurementProbe->pins.size(), 1);
  for(ComponentType type : {ComponentType::CurrentProbe, ComponentType::DiffProbe}) {
    const BuiltinSymbolDefinition * twoPinProbe = builtinSymbolFor(type);
    QVERIFY(twoPinProbe);
    QCOMPARE(twoPinProbe->pins.size(), 2);
  }

  QVERIFY(builtinSymbolFor(ComponentType::Led));
  QVERIFY(builtinSymbolFor(ComponentType::Multimeter));

  Component singleTransformer;
  singleTransformer.type = ComponentType::Transformer;
  singleTransformer.enumRef<TransformerKind>("transformerKind") = TransformerKind::Single;
  applyBuiltinDefaults(&singleTransformer);
  Component dualTransformer;
  dualTransformer.type = ComponentType::Transformer;
  dualTransformer.enumRef<TransformerKind>("transformerKind") = TransformerKind::PrimaryAuxSecondary;
  applyBuiltinDefaults(&dualTransformer);
  Component invertedTransformer = singleTransformer;
  invertedTransformer.integer("secondaryInverted") = true;
  const BuiltinSymbolDefinition * singleSymbol = builtinSymbolFor(singleTransformer);
  const BuiltinSymbolDefinition * dualSymbol = builtinSymbolFor(dualTransformer);
  const BuiltinSymbolDefinition * invertedSymbol = builtinSymbolFor(invertedTransformer);
  QVERIFY(singleSymbol);
  QVERIFY(dualSymbol);
  QVERIFY(invertedSymbol);
  QCOMPARE(singleSymbol->pins.size(), 4);
  QCOMPARE(dualSymbol->pins.size(), 6);
  QVERIFY(singleSymbol != dualSymbol);
  QVERIFY(singleSymbol->symbol != invertedSymbol->symbol);

  QImage image(120, 120, QImage::Format_ARGB32);
  image.fill(Qt::white);
  QPainter painter(&image);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.translate(60.0, 60.0);
  Component component;
  component.type = ComponentType::Diode;
  applyBuiltinDefaults(&component);
  component.number("value") = 0.7;
  paintSymbol(&painter, component, false, false);
  painter.end();
  int ink = 0;
  for(int y = 0; y < image.height(); ++y)
    for(int x = 0; x < image.width(); ++x)
      if(image.pixelColor(x, y) != QColor(Qt::white))
        ++ink;
  QVERIFY2(ink > 20, qPrintable(QStringLiteral("JSON 内置符号没有画出来，非白像素 %1").arg(ink)));
}

void UiEditorTest::builtinDefaultsComeFromJson()
{
  SchematicScene scene;
  ComponentItem * resistor = scene.placeComponent(ComponentType::Resistor, QPointF(100, 100));
  QVERIFY(resistor);
  QCOMPARE(resistor->component().number("value"), 1000.0);

  ComponentItem * igbt = scene.placeComponent(ComponentType::Igbt, QPointF(200, 100));
  QVERIFY(igbt);
  QCOMPARE(igbt->component().number("vth"), 5.0);
  QCOMPARE(igbt->component().number("k"), 0.05);
  QCOMPARE(igbt->component().number("vf"), 0.7);

  ComponentItem * mosfet = scene.placeComponent(ComponentType::Nmos, QPointF(300, 100));
  QVERIFY(mosfet);
  QCOMPARE(mosfet->component().number("vth"), 2.0);
  QCOMPARE(mosfet->component().number("rdsOn"), 0.1);

  ComponentItem * signal = scene.placeComponent(ComponentType::SignalGenerator,
                                                QPointF(400, 100));
  QVERIFY(signal);
  QCOMPARE(signal->component().enumRef<Waveform>("waveform"), Waveform::Sine);
  QCOMPARE(signal->component().number("amplitude"), 1.0);
  QCOMPARE(signal->component().number("frequency"), 1000.0);
  QCOMPARE(signal->component().number("duty"), 0.5);

  ComponentItem * voltageSource = scene.placeComponent(ComponentType::VoltageSource,
                                                       QPointF(500, 100));
  QVERIFY(voltageSource);
  QCOMPARE(voltageSource->component().enumRef<SourceFunction>("function"), SourceFunction::Constant);
  QCOMPARE(voltageSource->component().number("dcValue"), 5.0);

  ComponentItem * pushButton = scene.placeComponent(ComponentType::PushButton,
                                                    QPointF(600, 100));
  QVERIFY(pushButton);
  QCOMPARE(pushButton->component().flag("closed"), pushButton->component().flag("normallyClosed"));
}

void UiEditorTest::allBuiltinComponentsHaveJsonSymbols()
{
  QVector<BuiltinComponentEntry> entries;
  QString error;
  QVERIFY2(loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"), &entries, &error),
           qPrintable(error));
  QCOMPARE(entries.size(), 43);
  for(const BuiltinComponentEntry & entry : entries) {
    Component component;
    component.type = entry.type;
    component.flag("polarized") = entry.polarized;
    component.enumRef<GateKind>("gateKind") = entry.gateKind;
    component.enumRef<SourceFunction>("function") = entry.function;
    component.enumRef<TransformerKind>("transformerKind") = entry.transformerKind;
    component.integer("secondaryInverted") = entry.secondaryInverted;
    component.flag("opampPowerPins") = entry.opampPowerPins;
    applyBuiltinDefaults(&component);
    const BuiltinSymbolDefinition * symbol = builtinSymbolFor(component);
    QVERIFY2(symbol, qPrintable(QStringLiteral("%1 没有 JSON 符号").arg(entry.name)));
    QVERIFY2(!symbol->symbol.isEmpty(),
             qPrintable(QStringLiteral("%1 的 JSON 符号为空").arg(entry.name)));
    QVERIFY2(!symbol->pins.isEmpty(),
             qPrintable(QStringLiteral("%1 的 JSON 引脚为空").arg(entry.name)));
  }
}

void UiEditorTest::componentTypeTagsComeFromJson()
{
  QCOMPARE(componentTypeTag(ComponentType::Resistor), QStringLiteral("R"));
  QCOMPARE(componentTypeTag(ComponentType::Ground), QStringLiteral("GND"));
  QCOMPARE(componentTypeTag(ComponentType::NetLabel), QStringLiteral("NET"));

  bool known = false;
  QCOMPARE(componentTypeForTag(QStringLiteral("NET"), &known), ComponentType::NetLabel);
  QVERIFY(known);
  QCOMPARE(componentTypeForTag(QStringLiteral("VCVS"), &known), ComponentType::Vcvs);
  QVERIFY(known);
  known = true;
  QCOMPARE(componentTypeForTag(QStringLiteral("NOT_A_TYPE"), &known), ComponentType::Resistor);
  QVERIFY(!known);

  QCOMPARE(componentTypeName(ComponentType::Resistor), QStringLiteral("Resistor"));
  QCOMPARE(componentTypeName(ComponentType::Nmos), QStringLiteral("N-MOSFET"));
  QVERIFY(!typeName(ComponentType::Ground).isEmpty());
  QVERIFY(!typeName(ComponentType::NetLabel).isEmpty());
  QCOMPARE(componentTypeName(ComponentType::Vcvs),
           QStringLiteral("Voltage-controlled voltage source"));

  Component xnorGate;
  xnorGate.type = ComponentType::LogicGate;
  xnorGate.enumRef<GateKind>("gateKind") = GateKind::Xnor;
  QCOMPARE(componentTypeName(xnorGate), QStringLiteral("XNOR gate"));

  Component dcSource;
  dcSource.type = ComponentType::VoltageSource;
  dcSource.enumRef<SourceFunction>("function") = SourceFunction::Constant;
  QCOMPARE(componentTypeName(dcSource), QStringLiteral("DC voltage source"));
  Component acCurrent;
  acCurrent.type = ComponentType::CurrentSource;
  acCurrent.enumRef<SourceFunction>("function") = SourceFunction::Sine;
  QCOMPARE(componentTypeName(acCurrent), QStringLiteral("AC current source"));

  Component vcvsComponent;
  vcvsComponent.type = ComponentType::Vcvs;
  QCOMPARE(componentTypeName(vcvsComponent),
           QStringLiteral("Voltage-controlled voltage source"));

  Component resistor;
  resistor.type = ComponentType::Resistor;
  QCOMPARE(resistor.unitName(), QStringLiteral("Ω"));
  Component npn;
  npn.type = ComponentType::Npn;
  QCOMPARE(npn.unitName(), QStringLiteral("A/A"));
  Component vcvs;
  vcvs.type = ComponentType::Vcvs;
  QCOMPARE(vcvs.unitName(), QStringLiteral("V/V"));
  Component opamp;
  opamp.type = ComponentType::OpAmp;
  QVERIFY(opamp.unitName().isEmpty());

  QVERIFY(componentSaveFields(resistor).contains(QJsonValue(QStringLiteral("value"))));
  QVERIFY(componentSaveFields(opamp).contains(QJsonValue(QStringLiteral("gbw"))));
  const QJsonArray resistorFields = componentFields(resistor);
  QVERIFY(!resistorFields.isEmpty());
  QCOMPARE(resistorFields.first().toObject().value(QStringLiteral("key")).toString(),
           QStringLiteral("refdes"));
  QVERIFY(!componentFieldDefinitions().isEmpty());
  QCOMPARE(componentFieldDefinitions().value(QStringLiteral("value")).toObject()
           .value(QStringLiteral("type")).toString(),
           QStringLiteral("number"));
  Component pushButton;
  pushButton.type = ComponentType::PushButton;
  for(const QJsonValue & field : componentFields(pushButton))
    QVERIFY(field.toObject().value(QStringLiteral("key")).toString()
            != QStringLiteral("closed"));

  applyBuiltinDefaults(&npn);
  QCOMPARE(npn.number("beta"), 100.0);
  Component nmos;
  nmos.type = ComponentType::Nmos;
  applyBuiltinDefaults(&nmos);
  QCOMPARE(nmos.number("vth"), 2.0);
  QCOMPARE(nmos.number("rdsOn"), 0.1);
  Component diode;
  diode.type = ComponentType::Diode;
  applyBuiltinDefaults(&diode);
  QCOMPARE(diode.number("vf"), 0.7);
  Component opto;
  opto.type = ComponentType::Optocoupler;
  applyBuiltinDefaults(&opto);
  QCOMPARE(opto.number("ctr"), 3.0);
  QCOMPARE(opto.number("vceSat"), 0.2);
}

void UiEditorTest::labelLayoutComesFromJson()
{
  Component tl431;
  tl431.type = ComponentType::Tl431;
  applyBuiltinDefaults(&tl431);
  const BuiltinSymbolDefinition * tl431Symbol = builtinSymbolFor(tl431);
  QVERIFY(tl431Symbol);
  QVERIFY(tl431Symbol->hasLabelTopBottom);
  QCOMPARE(tl431Symbol->labelTop, -54.0);
  QCOMPARE(tl431Symbol->labelBottom, 40.0);
  QVERIFY(tl431Symbol->hasVerticalLabel);
  QCOMPARE(tl431Symbol->verticalLabelLeft, 36.0);

  Component singleTransformer;
  singleTransformer.type = ComponentType::Transformer;
  applyBuiltinDefaults(&singleTransformer);
  const BuiltinSymbolDefinition * singleSymbol = builtinSymbolFor(singleTransformer);
  QVERIFY(singleSymbol);
  QVERIFY(!singleSymbol->hasLabelTopBottom);
  QVERIFY(singleSymbol->hasVerticalLabel);
  QCOMPARE(singleSymbol->verticalLabelLeft, 28.0);

  Component dualTransformer;
  dualTransformer.type = ComponentType::Transformer;
  dualTransformer.enumRef<TransformerKind>("transformerKind") = TransformerKind::PrimaryAuxSecondary;
  applyBuiltinDefaults(&dualTransformer);
  const BuiltinSymbolDefinition * dualSymbol = builtinSymbolFor(dualTransformer);
  QVERIFY(dualSymbol);
  QVERIFY(dualSymbol->hasLabelTopBottom);
  QCOMPARE(dualSymbol->labelTop, -76.0);
  QCOMPARE(dualSymbol->labelBottom, 62.0);
  QCOMPARE(dualSymbol->verticalLabelLeft, 66.0);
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
                          .filePath(QStringLiteral("test_ui_editor-qtest.log"));
  QFile::remove(logPath);
  args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

  UiEditorTest testCase;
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

#include "test_ui_editor.moc"
