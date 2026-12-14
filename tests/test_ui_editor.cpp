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

class UiEditorTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void componentLabelsCanBeDragged();
    void logicGatePinsStayOnGrid();
    void alignAndDistributeDoTheExpectedThing();
    void selectedTextBoxUsesSelectionColour();
    void selectedComponentValueUsesSelectionColour();
    void selectedWireColoursItsJunction();
    void drawingToolKeepsCrosshairOverShapes();
    void switchTogglesOnClickOnlyWhileSimulating();
    void pushButtonActsOnlyWhileHeld();
    void hitAreaFollowsRotation();
    void probeStaysClickableWhenRotated();
    void splitDrawnWiresKeepJunction();
    void crossingCanBecomeJunction();
    void pasteKeepsWiresStraight();
    void snapWiresRepairsSkewedGeometry();
    void pastedWiresSnapToPins();
    void spaceRotatesSelection();
    void undoRedoEdits();
    void dragComponentFromLibrary();
    void copyPasteAndMirror();
    void multiSelectionDrag();
    void movingComponentDragsItsWires();
    void draggingAnchoredWireStretchesInsteadOfDetaching();
    void clickingWireHighlightsOnlyThatSegment();
    void clickingWireKeepsItSelected();
    void drawnWireMergesWithNeighbour();
    void cutCopyPasteFromEditMenu();
    void wireCanBeSelectedAndDeleted();
    void dragWireEndpointKeepsOtherEnd();
    void drawWireWithMouse();
    void wireDrawingStaysOrthogonal();
    void wireElbowFollowsMousePath();
    void wireRightClickByStage();
    void wirePreviewTurnsSolidAfterClick();
    void everyComponentTypeHasASymbol();
    void textBoxPlacesEditsAndPersists();
    void textBoxEnterConfirmsAltEnterWraps();
    void contextMenuOffersCopyForAnySelection();
    void rectangleAndLineToolsDrawAnnotations();
    void potentiometerSliderChangesWiper();
    void circleToolDrawsAnEllipse();
    void shapeToolRightClickCancelsAndReturnsToSelect();
    void shiftConstrainsShapes();
    void shapeCanBeResizedByItsCorner();
    void shapeStyleIsEditableAndPersisted();
    void textStyleIsEditableAndPersisted();
    void themeSwitchKeepsToolbarMetrics();
    void opensFileWithOnlyAnnotations();
    void spaceRotatesAnnotationsAndWires();
    void draggingAwayFromATouchingPinAddsAWire();
    void escapeKeepsTheWireBeingDrawn();
    void openingAFileFitsThePage();
    void escCancelsWireThroughTheAction();
    void measureProbeReadsTheWire();
    void measureProbeUsesTheNearerWireEnd();
    void measureProbeSumsTheSegmentCurrent();
    void measureProbeBoxStaysReadableWhenRotated();
    void shortcutsWorkOnANewTab();
    void draggingAComponentDoesNotPullUnrelatedWires();
    void rightButtonDragPansTheCanvas();
    void emptyCanvasMenuHasPageSetup();
    void pageDrawsNothingOutsideTheSheet();
    void pdfExportFitsTheSheet();
    void printPlanSplitsAndFitsCorrectly();
    void printGrayscaleHasNoColour();
    void printRendersTheSheet();

private:

    /// 「波形监控」面板里的动态示波器页
    static WaveformWindow* livePanel(MainWindow& window)
    {
        for (QTabWidget* tabs : window.findChildren<QTabWidget*>()) {
            if (tabs->count() == 2 && tabs->tabText(0) == QStringLiteral("静态波形"))
                return qobject_cast<WaveformWindow*>(tabs->widget(1));
        }
        return nullptr;
    }


    /// 当前标签页对应的画布。
    /// 「新建」「打开」都是开新标签页，而 findChild 拿到的是第一个（可能已在后台），
    /// 所以要按「当前可见的 view」反查它自己的 scene。
    static SchematicScene* currentScene(MainWindow& window)
    {
        SchematicView* view = currentView(window);
        return view ? qobject_cast<SchematicScene*>(view->scene()) : nullptr;
    }

    static SchematicView* currentView(MainWindow& window)
    {
        for (QTabWidget* tabs : window.findChildren<QTabWidget*>()) {
            if (tabs->count() > 0 && tabs->tabText(0) != QStringLiteral("静态波形")) {
                auto* view = qobject_cast<SchematicView*>(tabs->currentWidget());
                if (view)
                    return view;
            }
        }
        return nullptr;
    }


    /// 把窗口截图存到 build/shots/ 下（目录不存在就建出来）。
    /// 拆成独立可执行文件后，不能再指望「别的用例先建好了目录」——
    /// 干净构建时 shots/ 并不存在，grab().save() 会直接失败。
    static bool saveShot(QWidget* widget, const QString& fileName)
    {
        QDir dir(QCoreApplication::applicationDirPath());
        if (!dir.mkpath(QStringLiteral("shots")))
            return false;
        return widget->grab().save(dir.filePath(QStringLiteral("shots/") + fileName));
    }

    // 下面几个是本文件自用的界面操作辅助。为了每个测试文件彻底独立
    // （删掉别的文件也不影响自己），各留一份，不再共用头文件。
    static void settle(int rounds = 3)
    {
        for (int i = 0; i < rounds; ++i)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }

    static void waitShown(MainWindow& window)
    {
        QTRY_VERIFY_WITH_TIMEOUT(window.isVisible(), 3000);
        settle();
    }
};

void UiEditorTest::initTestCase()
{
    csm::saveLanguage(csm::Language::Chinese);   // 断言按中文写的
    // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
    // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
    // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    csm::installQtTranslations(qApp);
}

void UiEditorTest::pushButtonActsOnlyWhileHeld()
{
    // 按钮开关是瞬时的：按住才动作，松手立刻回到静止状态。
    // 电路和开关那条用例一样（5 V → R1 → 按钮 → 地，测点在 R1 与按钮之间）
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    SchematicScene* scene = currentScene(window);
    SchematicView* view = currentView(window);
    QVERIFY(scene);
    QVERIFY(view);

    auto* source = scene->placeComponent(ComponentType::VoltageSource, QPointF(150, 300));
    source->setRotationAngle(90);
    Component src = source->component();
    src.dcValue = 5.0;
    source->setComponent(src);

    scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
    auto* button = scene->placeComponent(ComponentType::PushButton, QPointF(450, 200));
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
    QVERIFY(!button->component().closed);
    QCOMPARE(button->component().displayValue(), QStringLiteral("常开"));

    const QPoint clickPos = view->mapFromScene(button->pos());

    // 没跑仿真：按住也不动作
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY2(!button->component().closed, "没在仿真时按住按钮不该接通");
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();

    window.runSimulation();
    settle();
    WaveformWindow* live = livePanel(window);
    if (!live || !live->isLive())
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
    QVERIFY2(button->component().closed, "仿真中按住按钮应当接通");
    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);

    // 松手 → 回到常开状态 → 恢复 5 V
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY2(!button->component().closed, "松手后按钮应当回到常开状态");
    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

    // 常闭型：静止就通，按住才断开
    Component comp = button->component();
    comp.normallyClosed = true;
    comp.closed = true;
    button->setComponent(comp);
    settle();
    QCOMPARE(button->component().displayValue(), QStringLiteral("常闭"));

    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);

    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY2(!button->component().closed, "常闭型按住应当断开");
    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY2(button->component().closed, "常闭型松手应当恢复接通");
    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);
}

void UiEditorTest::switchTogglesOnClickOnlyWhileSimulating()
{
    // 仿真运行中左键点开关 = 拨动它；没跑仿真时点击还是普通的选中 / 拖动
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    SchematicScene* scene = currentScene(window);
    SchematicView* view = currentView(window);
    QVERIFY(scene);
    QVERIFY(view);

    // 5 V → R1 → 开关 → 地；测试点接在 R1 与开关之间：
    // 开关闭合时这一点是 0 V，断开时等于 5 V，正好用来验证仿真真的跟着变了
    auto* source = scene->placeComponent(ComponentType::VoltageSource, QPointF(150, 300));
    source->setRotationAngle(90);
    Component src = source->component();
    src.dcValue = 5.0;
    source->setComponent(src);

    scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
    auto* toggle = scene->placeComponent(ComponentType::Switch, QPointF(450, 200));
    scene->placeComponent(ComponentType::Probe, QPointF(330, 140));
    scene->placeComponent(ComponentType::Ground, QPointF(150, 500));

    scene->addWire({QPointF(150, 270), QPointF(150, 200), QPointF(270, 200)});
    scene->addWire({QPointF(330, 200), QPointF(330, 140)});                  // 测试点引脚
    scene->addWire({QPointF(330, 200), QPointF(420, 200)});
    scene->addWire({QPointF(480, 200), QPointF(560, 200), QPointF(560, 480),
                    QPointF(150, 480), QPointF(150, 500)});
    scene->addWire({QPointF(150, 330), QPointF(150, 500)});
    settle();

    QVERIFY(toggle->component().closed);
    const QPoint clickPos = view->mapFromScene(toggle->pos());

    // 1) 没跑仿真：点一下不拨动
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY2(toggle->component().closed, "没在仿真时点开关不该拨动它");

    // 2) 跑起来：点一下拨动
    const int node = scene->toCircuit().buildNetlist().nodeOf(toggle->component().id, 0);
    QVERIFY(node > 0);

    window.runSimulation();
    settle();
    WaveformWindow* live = livePanel(window);
    if (!live || !live->isLive())
        QSKIP("本机没能进入实时仿真，跳过");

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY2(!toggle->component().closed, "仿真运行中点开关应当把它断开");

    // 3) 实时引擎要跟着换拓扑：等去抖定时器（200 ms）过去
    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) > 4.0, 3000);

    // 4) 再点一次，闭合回去
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, clickPos);
    settle();
    QVERIFY(toggle->component().closed);
    QTRY_VERIFY_WITH_TIMEOUT(live->liveValue(QStringLiteral("V(%1)").arg(node)) < 0.5, 3000);
}

void UiEditorTest::alignAndDistributeDoTheExpectedThing()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    SchematicScene* scene = currentScene(window);
    QVERIFY(scene);

    // 三个同样的电阻，位置错开
    QVector<ComponentItem*> items;
    const QVector<QPointF> spots = {QPointF(200, 200), QPointF(400, 260), QPointF(620, 380)};
    for (const QPointF& spot : spots) {
        auto* item = scene->placeComponent(ComponentType::Resistor, spot);
        QVERIFY(item);
        item->setSelected(true);
        items.append(item);
    }
    settle();

    // 左对齐：三块的左缘应当一模一样（同尺寸元件，网格吸附后仍然对齐）
    scene->alignSelection(SchematicScene::AlignMode::Left);
    settle();
    const double left = items.first()->symbolRect().left();
    for (ComponentItem* item : items)
        QVERIFY2(std::abs(item->symbolRect().left() - left) < 0.01,
                 qPrintable(QStringLiteral("%1 的左缘 %2 ≠ %3")
                                .arg(item->component().refdes)
                                .arg(item->symbolRect().left())
                                .arg(left)));

    // 垂直等距：首尾不动，中间的按中心线平均分开
    scene->distributeSelection(Qt::Vertical);
    settle();
    QVector<double> centers;
    for (ComponentItem* item : items)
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
    for (ComponentItem* item : items)
        xs.append(item->symbolRect().center().x());
    std::sort(xs.begin(), xs.end());
    const double dx1 = xs.at(1) - xs.at(0);
    const double dx2 = xs.at(2) - xs.at(1);
    QVERIFY2(std::abs(dx1 - dx2) < 0.01,
             qPrintable(QStringLiteral("间距不匀：%1 / %2").arg(dx1).arg(dx2)));

    // 菜单项可用性：对齐 ≥2 个，分布 ≥3 个
    QMenu* arrange = window.findChild<QMenu*>(QStringLiteral("menuArrange"));
    QVERIFY2(arrange, "编辑菜单里应当有「对齐与分布」子菜单");

    auto actionsByText = [arrange](const QString& text) -> QAction* {
        for (QAction* action : arrange->actions()) {
            if (action->text() == text)
                return action;
        }
        return nullptr;
    };
    QAction* alignLeft = actionsByText(QStringLiteral("左对齐"));
    QAction* distributeH = actionsByText(QStringLiteral("水平等距"));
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

void UiEditorTest::logicGatePinsStayOnGrid()
{
    // 逻辑门的引脚数随门类型变（非门 2 个、其余 3 个），引脚位置也必须落在
    // 10 px 网格上 —— 否则斜放或旋转之后导线接不上去
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    SchematicScene* scene = currentScene(window);
    QVERIFY(scene);

    const QVector<QPair<GateKind, int>> expected = {
        {GateKind::And, 3}, {GateKind::Or, 3}, {GateKind::Not, 2},
        {GateKind::Xor, 3}, {GateKind::Xnor, 3}};

    int index = 0;
    for (const auto& entry : expected) {
        auto* item = scene->placeComponent(ComponentType::LogicGate,
                                           QPointF(200 + index * 120, 200));
        QVERIFY(item);
        Component comp = item->component();
        comp.gateKind = entry.first;
        QCOMPARE(gateInputCount(entry.first) + 1, entry.second);
        item->setComponent(comp);
        settle();

        // 直角旋转：位置在网格上时引脚也在网格上
        for (int rotation : {0, 90, 180, 270}) {
            Component c = item->component();
            c.rotation = rotation;
            item->setComponent(c);
            settle();

            const QVector<QPointF> pins = item->component().pinPositions();
            QCOMPARE(pins.size(), entry.second);
            for (const QPointF& pin : pins) {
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
            for (const QPointF& pin : pins)
                if (std::abs(pin.x() / 10.0 - std::round(pin.x() / 10.0)) > 1e-9
                    || std::abs(pin.y() / 10.0 - std::round(pin.y() / 10.0)) > 1e-9)
                    anyOffGrid = true;
            QVERIFY2(anyOffGrid, "45° 时引脚应当按精确值转，不再取整");
        }
        ++index;
    }
}

void UiEditorTest::componentLabelsCanBeDragged()
{
    // 标号与数值可以单独拖动，拖完之后元件本身不动、连线也不动
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    auto* view = window.findChild<SchematicView*>();
    QVERIFY(scene && view);

    auto* item = scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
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

    auto* press = new QGraphicsSceneMouseEvent(QEvent::GraphicsSceneMousePress);
    press->setButton(Qt::LeftButton);
    press->setButtons(Qt::LeftButton);
    press->setPos(from);
    press->setScenePos(from);
    press->setScreenPos(view->mapFromScene(from));
    press->setButtonDownScenePos(Qt::LeftButton, from);
    QApplication::sendEvent(scene, press);
    delete press;

    auto* move = new QGraphicsSceneMouseEvent(QEvent::GraphicsSceneMouseMove);
    move->setButton(Qt::LeftButton);
    move->setButtons(Qt::LeftButton);
    move->setPos(to);
    move->setScenePos(to);
    move->setScreenPos(view->mapFromScene(to));
    move->setButtonDownScenePos(Qt::LeftButton, from);
    QApplication::sendEvent(scene, move);
    delete move;

    auto* release = new QGraphicsSceneMouseEvent(QEvent::GraphicsSceneMouseRelease);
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

void UiEditorTest::hitAreaFollowsRotation()
{
    // paint() 里整块符号是被 painter->rotate() 转过去的，shape() 必须套同一套
    // 变换。否则元件一转，画出来的图形和可点范围就错开了：
    // 测试点最明显 —— 小圈画到 +x 方向，命中区却还在 -y 方向。
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    auto* item = scene->placeComponent(ComponentType::Probe, QPointF(400, 400));
    QVERIFY(item);
    settle();

    // 符号在 item 坐标里的位置：0° 时小圈在 (0, -16) 附近
    const QPointF localProbe(0.0, -16.0);

    for (int rot : {0, 90, 180, 270}) {
        item->setRotationAngle(rot);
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
        QGraphicsItem* hit = scene->itemAt(inScene, QTransform());
        QVERIFY2(hit == item,
                 qPrintable(QStringLiteral("%1°：符号位置拾取到的是 %2")
                                .arg(rot)
                                .arg(hit ? hit->type() : -1)));
    }
}

void UiEditorTest::probeStaysClickableWhenRotated()
{
    // 测试点的标号写在符号外几十像素处。两条要求同时成立：
    //  · 点「TP1」这行字能选中元件（不是一片空白都能点中）
    //  · 旋转之后，按符号本体绝不能变成拖标号
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    auto* item = scene->placeComponent(ComponentType::Probe, QPointF(400, 400));
    QVERIFY(item);
    item->setComponent([&] {
        Component c = item->component();
        c.refdes = QStringLiteral("TP1");
        return c;
    }());
    settle();

    for (int rot : {0, 90, 180, 270}) {
        item->setRotationAngle(rot);
        item->setSelected(false);
        settle();

        const QRectF label = item->refLabelRect();
        QVERIFY2(!label.isEmpty(), "标号矩形不该是空的");

        // 1) 点标号中心能选中元件
        const QPointF labelScene = item->mapToScene(label.center());
        QVERIFY2(scene->itemAt(labelScene, QTransform()) == item,
                 qPrintable(QStringLiteral("%1°：点标号应当选中元件").arg(rot)));

        // 2) 标号矩形不能盖住符号 —— 否则按本体就变成拖标号
        QTransform t;
        t.rotate(double(rot));
        for (const QPointF& body : {t.map(QPointF(0.0, -16.0)),   // 小圈
                                    t.map(QPointF(0.0, -4.0)),    // 短棍
                                    QPointF(0.0, 0.0)}) {         // 引脚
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

void UiEditorTest::splitDrawnWiresKeepJunction()
{
    // 竖线一次穿过、横线分两次画到同一点：这里应当是一个交点，
    // 不能把两段横线自动并成一条（并掉顶点交点就没了）
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    const auto draw = [scene](QVector<QPointF> pts) {
        WireItem* wire = scene->addWire(pts);
        scene->mergeWireWithNeighbors(wire);
    };

    draw({QPointF(250, 100), QPointF(250, 300)}); // 竖线直接穿过
    draw({QPointF(150, 200), QPointF(250, 200)}); // 横线左半段
    draw({QPointF(250, 200), QPointF(350, 200)}); // 横线右半段
    settle();

    bool hasJunction = false;
    for (const QPointF& p : scene->junctions())
        if (QLineF(p, QPointF(250, 200)).length() < 0.01)
            hasJunction = true;
    QVERIFY2(hasJunction, "分开画出来的交点应当保留");

    // 左半段和右半段不能被合成一条（否则顶点消失、交点也就没了）
    int horizontalPieces = 0;
    for (WireItem* wire : scene->wireItems()) {
        const QVector<QPointF> pts = wire->scenePoints();
        if (qAbs(pts.first().y() - 200.0) < 0.01 && qAbs(pts.last().y() - 200.0) < 0.01)
            ++horizontalPieces;
    }
    QVERIFY2(horizontalPieces >= 2,
             qPrintable(QStringLiteral("横线被并成了 %1 段").arg(horizontalPieces)));

    // 交点处一共三条线：竖线直穿（没有顶点）+ 两段横线各收一个端点，
    // 电气上仍然连在一起（网表会把「端点落在别的线中间」也算作连接）
    const Circuit circuit = scene->toCircuit();
    int endsAtPoint = 0;
    for (const Wire& wire : circuit.wires)
        for (const QPointF& p : wire.points)
            if (QLineF(p, QPointF(250, 200)).length() < 0.01)
                ++endsAtPoint;
    QVERIFY2(endsAtPoint >= 2, qPrintable(QStringLiteral("交点处线端 %1 个").arg(endsAtPoint)));
}

void UiEditorTest::crossingCanBecomeJunction()
{
    // 两条线十字交叉：默认不相连（不画交点）；打上交点后才连起来
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    // 水平线 y=200，x 100→400；竖直线上 x=250，y 100→300（两者只在 (250,200) 交叉）
    scene->addWire({QPointF(100, 200), QPointF(400, 200)});
    scene->addWire({QPointF(250, 100), QPointF(250, 300)});
    settle();
    QCOMPARE(scene->wireItems().size(), 2);
    QCOMPARE(scene->junctions().size(), 0); // 交叉处不画交点

    auto* source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 400));
    source->setRotationAngle(90);
    scene->placeComponent(ComponentType::Ground, QPointF(100, 500));
    scene->addWire({QPointF(100, 430), QPointF(100, 500)});
    settle();

    QVERIFY(scene->hasCrossingAt(QPointF(250, 200)));
    scene->connectWiresAt(QPointF(250, 200));
    settle();

    // 切开之后四条线共点 → 画交点
    bool hasJunction = false;
    for (const QPointF& p : scene->junctions())
        if (QLineF(p, QPointF(250, 200)).length() < 0.01)
            hasJunction = true;
    QVERIFY2(hasJunction, "打上交点后应当画出交点");

    // 电气上也连起来了
    const Circuit circuit = scene->toCircuit();
    const Netlist net = circuit.buildNetlist();
    QVERIFY2(net.valid, qPrintable(net.error));
    int nodeAtCrossing = -1;
    int count = 0;
    for (const Wire& wire : circuit.wires)
        for (const QPointF& p : wire.points)
            if (QLineF(p, QPointF(250, 200)).length() < 0.01)
                ++count;
    Q_UNUSED(nodeAtCrossing);
    QVERIFY2(count >= 4, qPrintable(QStringLiteral("交点处只有 %1 个线端").arg(count)));
}

void UiEditorTest::pasteKeepsWiresStraight()
{
    // 粘贴的偏移量必须是 10 px 整数倍：否则元件被 snap 到网格、导线只做平移，
    // 两者步长不一致，粘出来的线就歪了
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    auto* source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
    source->setRotationAngle(90);
    auto* resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
    QVERIFY(source && resistor);
    scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
    settle();

    for (QGraphicsItem* item : scene->items())
        item->setSelected(true);
    settle();
    scene->copySelection();
    // 故意给一个「不整齐」的光标位置
    scene->setCursorScenePos(QPointF(1237, 763));
    scene->pasteClipboard();
    settle();

    // 每条导线的每一段都必须是水平或竖直，且所有顶点都在网格上
    for (WireItem* wire : scene->wireItems()) {
        const QVector<QPointF> pts = wire->scenePoints();
        for (int i = 1; i < pts.size(); ++i) {
            const QPointF d = pts.at(i) - pts.at(i - 1);
            QVERIFY2(qAbs(d.x()) < 1e-6 || qAbs(d.y()) < 1e-6,
                     qPrintable(QStringLiteral("出现斜段 (%1,%2)→(%3,%4)")
                                    .arg(pts.at(i-1).x()).arg(pts.at(i-1).y())
                                    .arg(pts.at(i).x()).arg(pts.at(i).y())));
        }
        for (const QPointF& p : pts) {
            QVERIFY2(qAbs(p.x() - qRound(p.x() / 10.0) * 10.0) < 1e-6
                         && qAbs(p.y() - qRound(p.y() / 10.0) * 10.0) < 1e-6,
                     qPrintable(QStringLiteral("顶点 (%1,%2) 不在网格上")
                                    .arg(p.x()).arg(p.y())));
        }
    }
}

void UiEditorTest::snapWiresRepairsSkewedGeometry()
{
    // 老版本粘贴留下的歪线：菜单「导线对齐网格」应当能修好
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);
    scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
    // 造一条歪线（终点偏 5 px）
    scene->addWire({QPointF(200, 230), QPointF(200, 305), QPointF(280, 305)});
    settle();
    QCOMPARE(scene->wireItems().size(), 1);

    scene->snapWiresToGrid();
    settle();
    for (WireItem* wire : scene->wireItems()) {
        for (const QPointF& p : wire->scenePoints()) {
            QVERIFY2(qAbs(p.x() - qRound(p.x() / 10.0) * 10.0) < 1e-6
                         && qAbs(p.y() - qRound(p.y() / 10.0) * 10.0) < 1e-6,
                     qPrintable(QStringLiteral("顶点 (%1,%2) 不在网格上")
                                    .arg(p.x()).arg(p.y())));
        }
    }
}

void UiEditorTest::pastedWiresSnapToPins()
{
    // 斜放元件的引脚原本带小数，复制粘贴后导线端点会对不上（看着像「连错」）
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    // 一对 45° 斜放二极管 + 一条连接它们的导线
    auto* d1 = scene->placeComponent(ComponentType::Diode, QPointF(300, 300));
    auto* d2 = scene->placeComponent(ComponentType::Diode, QPointF(400, 300));
    QVERIFY(d1 && d2);
    d1->setRotationAngle(45);
    d2->setRotationAngle(225);
    settle();
    scene->addWire({d1->pinScenePositions().at(1), d2->pinScenePositions().at(0)});
    settle();

    QCOMPARE(scene->wireItems().size(), 1);
    QCOMPARE(scene->componentItems().size(), 2);

    // 全选 → 复制 → 光标放到别处 → 粘贴
    for (QGraphicsItem* item : scene->items())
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
    for (ComponentItem* comp : scene->componentItems())
        for (const QPointF& p : comp->pinScenePositions())
            pins.append(p);
    for (WireItem* wire : scene->wireItems()) {
        for (const QPointF& end : {wire->scenePoints().first(), wire->scenePoints().last()}) {
            double best = 1e9;
            for (const QPointF& pin : pins)
                best = std::min(best, QLineF(end, pin).length());
            QVERIFY2(best < 0.01, qPrintable(QStringLiteral("导线端点离引脚 %1 px").arg(best)));
        }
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
    QAction* rotate = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().contains(QStringLiteral("旋转 90°")))
            rotate = action;
    }
    QVERIFY(rotate);
    QCOMPARE(rotate->shortcut(), QKeySequence(Qt::Key_Space));

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);
    ComponentItem* item = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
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
    QLineEdit* valueEdit = nullptr;
    for (QLineEdit* edit : window.findChildren<QLineEdit*>()) {
        if (edit->placeholderText().contains(QStringLiteral("10kΩ")))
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

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);
    QCOMPARE(scene->componentItems().size(), 0);

    QAction* undoAction = nullptr;
    QAction* redoAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text() == QStringLiteral("撤销"))
            undoAction = action;
        if (action->text() == QStringLiteral("重做"))
            redoAction = action;
    }
    QVERIFY(undoAction && redoAction);
    QVERIFY(!undoAction->isEnabled());
    QVERIFY(!redoAction->isEnabled());

    // 放置两个元件 → 两次历史
    ComponentItem* r1 = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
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
    ComponentItem* moved = nullptr;
    for (ComponentItem* item : scene->componentItems()) {
        if (item->component().type == ComponentType::Resistor)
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
    ComponentItem* restored = nullptr;
    for (ComponentItem* item : scene->componentItems()) {
        if (item->component().type == ComponentType::Resistor)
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

    auto* scene = window.findChild<SchematicScene*>();
    auto* view = window.findChild<SchematicView*>();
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
    ComponentItem* item = scene->componentItems().first();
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

    QAction* rcExample = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().contains(QStringLiteral("RC 充电")))
            rcExample = action;
    }
    QVERIFY(rcExample);
    rcExample->trigger();
    settle();

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    ComponentItem* resistor = nullptr;
    for (ComponentItem* item : scene->componentItems()) {
        if (item->component().refdes == QLatin1String("R1"))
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
    ComponentItem* pasted = nullptr;
    for (ComponentItem* item : scene->componentItems()) {
        if (item->component().refdes == QLatin1String("R2"))
            pasted = item;
    }
    QVERIFY(pasted);
    QCOMPARE(pasted->component().value, 1000.0);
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
    const Component* saved = circuit.find(resistor->component().id);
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

    QAction* rcExample = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().contains(QStringLiteral("RC 充电")))
            rcExample = action;
    }
    QVERIFY(rcExample);
    rcExample->trigger();
    settle();

    auto* scene = window.findChild<SchematicScene*>();
    auto* view = window.findChild<SchematicView*>();
    QVERIFY(scene && view);

    ComponentItem* r1 = nullptr;
    ComponentItem* c1 = nullptr;
    for (ComponentItem* item : scene->componentItems()) {
        if (item->component().refdes == QLatin1String("R1"))
            r1 = item;
        if (item->component().refdes == QLatin1String("C1"))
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

    WireItem* wire = scene->wireItems().first();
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

    // 也可以直接抓导线拖动整组
    const QPointF wireBefore = wire->scenePoints().first();
    const QPoint wirePress = view->mapFromScene(wire->scenePoints().first());
    const QPoint wireTo = view->mapFromScene(wire->scenePoints().first() + QPointF(0, 30));
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, wirePress);
    QTest::mouseMove(view->viewport(), wireTo, 20);
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, wireTo);
    settle();
    QCOMPARE(wire->scenePoints().first(), wireBefore + QPointF(0, 30));
}

void UiEditorTest::movingComponentDragsItsWires()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    // 电阻 R1 在 (200,200)，导线从它的引脚引出到右下角
    ComponentItem* resistor = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
    QVERIFY(resistor);
    const QVector<QPointF> pins = resistor->pinScenePositions();
    QCOMPARE(pins.size(), 2);
    WireItem* wire = scene->addWire({pins.at(1), QPointF(pins.at(1).x() + 80, pins.at(1).y())});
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
    for (int i = 1; i < after.size(); ++i) {
        const QPointF d = after.at(i) - after.at(i - 1);
        QVERIFY2(std::abs(d.x()) < 0.5 || std::abs(d.y()) < 0.5,
                 qPrintable(QStringLiteral("第 %1 段是斜线").arg(i)));
    }
}

void UiEditorTest::draggingAnchoredWireStretchesInsteadOfDetaching()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    // 两个电阻之间接一条导线，两端都落在引脚上
    ComponentItem* left = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
    ComponentItem* right = scene->placeComponent(ComponentType::Resistor, QPointF(400, 200));
    QVERIFY(left && right);
    const QPointF a = left->pinScenePositions().at(1);
    const QPointF b = right->pinScenePositions().at(0);
    WireItem* wire = scene->addWire({a, b});
    QVERIFY(wire);
    settle();

    auto* view = window.findChild<SchematicView*>();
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
    for (const QPointF& p : after)
        lowest = std::max(lowest, p.y());
    QVERIFY2(lowest >= mid.y() + 50, qPrintable(QString::number(lowest)));

    QVERIFY(saveShot(&window, QStringLiteral("wire_orthogonal.png")));

    // 走线必须是直角：每段要么水平要么竖直
    for (int i = 1; i < after.size(); ++i) {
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

void UiEditorTest::clickingWireHighlightsOnlyThatSegment()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    auto* view = window.findChild<SchematicView*>();
    QVERIFY(scene && view);

    // 一条带拐点的折线：横段 + 竖段
    WireItem* wire = scene->addWire({QPointF(200, 200), QPointF(400, 200), QPointF(400, 320)});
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

void UiEditorTest::clickingWireKeepsItSelected()
{
    // 电路里有分叉点时，整理导线会重建图元；点击之后的 commitEdit
    // 不应该把刚选中的导线弄丢（否则界面上会「红一下就消失」）
    SchematicScene scene;
    WireItem* vertical = scene.addWire({QPointF(0, 0), QPointF(0, 200)});
    scene.addWire({QPointF(0, 100), QPointF(100, 100)}); // T 型支路
    QVERIFY(vertical);

    scene.clearSelection();
    vertical->setSelected(true);
    QVERIFY(vertical->isSelected());

    scene.commitEdit(); // 相当于松开鼠标
    // 可能因为整理而重建图元：选中状态要跟到新的那根线上，不能凭空消失
    bool stillSelected = false;
    for (WireItem* wire : scene.wireItems())
        stillSelected = stillSelected || wire->isSelected();
    QVERIFY2(stillSelected, "commitEdit 之后选中状态应当保留");
    QCOMPARE(scene.wireItems().size(), 2); // 竖线 + 支路

    // 真的改了几何之后才需要整理，并且整理完仍然选中
    vertical->setScenePoints({QPointF(0, 0), QPointF(0, 220)});
    scene.commitEdit();
    bool anySelected = false;
    for (WireItem* wire : scene.wireItems())
        anySelected = anySelected || wire->isSelected();
    QVERIFY2(anySelected, "整理后仍应保留选中状态");
}

void UiEditorTest::drawnWireMergesWithNeighbour()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    auto* view = window.findChild<SchematicView*>();
    QVERIFY(scene && view);

    // 已有导线：(200,200) → (400,200)
    WireItem* first = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
    QVERIFY(first);
    settle();
    QCOMPARE(scene->wireItems().size(), 1);

    // 画一条接着它往右延伸的线：应当并成一条
    WireItem* second = scene->addWire({QPointF(400, 200), QPointF(600, 200)});
    QVERIFY(second);
    scene->mergeWireWithNeighbors(second);
    settle();
    QCOMPARE(scene->wireItems().size(), 1);
    const QVector<QPointF> merged = scene->wireItems().first()->scenePoints();
    QCOMPARE(merged.size(), 2);
    QCOMPARE(merged.first(), QPointF(200, 200));
    QCOMPARE(merged.last(), QPointF(600, 200));

    // 再画一条垂直的线接在末端：拐角相接，并成一条折线（文件里同样是一条线）
    WireItem* third = scene->addWire({QPointF(600, 200), QPointF(600, 320)});
    QVERIFY(third);
    scene->mergeWireWithNeighbors(third);
    settle();
    QCOMPARE(scene->wireItems().size(), 1);
    QCOMPARE(scene->wireItems().first()->scenePoints().size(), 3);

    // 先画 C 形（上、左、下三段），再画中间支路：左边那条竖线应当并成一条
    {
        SchematicScene scene;
        // 分三次画：上横、左竖、下横（各自独立导线）
        WireItem* top = scene.addWire({QPointF(0, 0), QPointF(200, 0)});
        WireItem* left = scene.addWire({QPointF(0, 0), QPointF(0, 100)});
        WireItem* lower = scene.addWire({QPointF(0, 100), QPointF(0, 200)});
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
        WireItem* branch = scene.addWire({QPointF(0, 100), QPointF(150, 100)});
        QVERIFY(branch);
        scene.mergeWireWithNeighbors(branch);

        QCOMPARE(scene.wireItems().size(), 2); // C 形一条 + 支路一条
        int withVerticalRun = 0;
        for (WireItem* w : scene.wireItems()) {
            const QVector<QPointF> pts = w->scenePoints();
            bool spans = false;
            for (const QPointF& p : pts) {
                if (QPointF(p) == QPointF(0, 0) || QPointF(p) == QPointF(0, 200))
                    spans = true;
            }
            if (spans)
                ++withVerticalRun;
        }
        QCOMPARE(withVerticalRun, 1); // 左边那条竖线整条在同一根导线里
    }

    // 用户给的例子：第一笔画「上横+左竖到中点+中横」，第二笔从该点继续往下，
    // 画完后左边竖线应当是一条（中横保持独立）
    {
        SchematicScene scene;
        WireItem* first = scene.addWire({QPointF(100, 50), QPointF(0, 50),
                                         QPointF(0, 150), QPointF(100, 150)});
        QVERIFY(first);
        scene.mergeWireWithNeighbors(first);
        WireItem* second = scene.addWire({QPointF(0, 150), QPointF(0, 250),
                                          QPointF(100, 250)});
        QVERIFY(second);
        scene.mergeWireWithNeighbors(second);

        const Circuit drawn = scene.toCircuit();
        QCOMPARE(drawn.wires.size(), 2);

        bool verticalWhole = false;
        bool branchAlone = false;
        for (const Wire& wire : drawn.wires) {
            if (wire.points.size() == 4 && wire.points.first() == QPointF(100, 50)
                && wire.points.last() == QPointF(100, 250))
                verticalWhole = true;
            if (wire.points.size() == 2 && wire.points.contains(QPointF(0, 150))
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
        WireItem* first = scene.addWire({QPointF(100, 50), QPointF(0, 50), QPointF(0, 150)});
        QVERIFY(first);
        scene.mergeWireWithNeighbors(first);
        WireItem* second = scene.addWire({QPointF(100, 250), QPointF(0, 250),
                                          QPointF(0, 150), QPointF(100, 150)});
        QVERIFY(second);
        scene.mergeWireWithNeighbors(second);

        const Circuit drawn = scene.toCircuit();
        QCOMPARE(drawn.wires.size(), 2);
        bool verticalWhole = false;
        bool branchAlone = false;
        for (const Wire& wire : drawn.wires) {
            if (wire.points.size() == 4 && wire.points.first() == QPointF(100, 50)
                && wire.points.last() == QPointF(100, 250))
                verticalWhole = true;
            if (wire.points.size() == 2 && wire.points.contains(QPointF(0, 150))
                && wire.points.contains(QPointF(100, 150)))
                branchAlone = true;
        }
        QVERIFY2(verticalWhole, "竖线应当合成一条");
        QVERIFY2(branchAlone, "中间横线应当独立");
    }

    // test2 → 往左拖动 → test1：拖动后共线相接的两段自动并成一条
    {
        SchematicScene scene;
        WireItem* top = scene.addWire({QPointF(150, 200), QPointF(120, 200),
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
        for (const Wire& wire : after.wires) {
            if (wire.points.size() == 4 && wire.points.first() == QPointF(150, 200)
                && wire.points.last() == QPointF(150, 400))
                verticalWhole = true;
            if (wire.points.size() == 2 && wire.points.contains(QPointF(100, 300))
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

void UiEditorTest::cutCopyPasteFromEditMenu()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    QAction* cut = nullptr;
    QAction* copyAction = nullptr;
    QAction* paste = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text() == QStringLiteral("剪切"))
            cut = action;
        else if (action->text() == QStringLiteral("复制"))
            copyAction = action;
        else if (action->text() == QStringLiteral("粘贴"))
            paste = action;
    }
    QVERIFY(cut && copyAction && paste);
    QCOMPARE(cut->shortcut(), QKeySequence(QKeySequence::Cut));
    QVERIFY(!cut->isEnabled());
    QVERIFY(!paste->isEnabled());

    ComponentItem* resistor = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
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

void UiEditorTest::wireCanBeSelectedAndDeleted()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    auto* view = window.findChild<SchematicView*>();
    QVERIFY(scene && view);

    WireItem* wire = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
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

void UiEditorTest::dragWireEndpointKeepsOtherEnd()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = window.findChild<SchematicScene*>();
    QVERIFY(scene);

    WireItem* wire = scene->addWire({QPointF(200, 200), QPointF(400, 200)});
    QVERIFY(wire);
    settle();

    const QVector<QPointF> before = wire->scenePoints();
    QCOMPARE(before.size(), 2);

    // 抓末端（400,200）往上拖到 (400,120)
    auto* view = window.findChild<SchematicView*>();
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
    QCOMPARE(after.size(), 2);
    // 首点不动，末点跟到新位置
    QCOMPARE(after.first(), before.first());
    QCOMPARE(after.last(), QPointF(400, 120));

    // 电路数据也跟着变
    const Circuit circuit = scene->toCircuit();
    QCOMPARE(circuit.wires.size(), 1);
    QCOMPARE(circuit.wires.first().points.last(), QPointF(400, 120));

    // 抓住中间整体平移：两个端点一起动（中点要在导线上）
    const QPointF midpoint = (after.first() + after.last()) / 2.0;
    const QPoint mid = view->mapFromScene(midpoint);
    const QPoint shifted = view->mapFromScene(midpoint + QPointF(40, 0));
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, mid);
    QCOMPARE(wire->draggedEndpoint(), -1);
    QMouseEvent drag(QEvent::MouseMove, QPointF(shifted), view->viewport()->mapToGlobal(shifted),
                     Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(view->viewport(), &drag);
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, shifted);
    settle();

    const QVector<QPointF> moved2 = wire->scenePoints();
    QCOMPARE(moved2.first(), after.first() + QPointF(40, 0));
    QCOMPARE(moved2.last(), after.last() + QPointF(40, 0));
}

void UiEditorTest::drawWireWithMouse()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    // 「新建」是开一个新标签页，画面已经换成新文档 —— 得重新取当前的 scene / view，
    // 抓着新建之前那个已经在后台了
    auto* scene = currentScene(window);
    auto* view = currentView(window);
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


void UiEditorTest::wireDrawingStaysOrthogonal()
{
    // 走线只走直角：斜着点两下，落笔的折线必须由水平 / 竖直段组成，
    // 中间自动补拐点（拐点坐标来自两个端点，所以仍在网格上）
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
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

    for (int i = 1; i < points.size(); ++i) {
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

    for (WireItem* wire : scene->wireItems()) {
        const QVector<QPointF> pts = wire->scenePoints();
        for (int i = 1; i < pts.size(); ++i) {
            const QPointF a = pts.at(i - 1);
            const QPointF b = pts.at(i);
            QVERIFY(std::abs(a.y() - b.y()) < 0.5 || std::abs(a.x() - b.x()) < 0.5);
        }
    }
}


void UiEditorTest::wireElbowFollowsMousePath()
{
    // 拐点跟着鼠标滑过的路径走：先往下滑再往右滑，画出来就是先竖后横
    // （拐点在下面），反过来就先横后竖（拐点在右边）。
    // path 是鼠标依次滑过的位置，最后一个是落点
    const auto drawWithPath = [](const QPointF& start, const QVector<QPointF>& path) {
        MainWindow window;
        window.resize(1200, 800);
        window.show();
        waitShown(window);

        QAction* newAction = nullptr;
        for (QAction* action : window.findChildren<QAction*>()) {
            if (action->text().startsWith(QStringLiteral("新建")))
                newAction = action;
        }
        if (!newAction)
            return QVector<QPointF>();
        newAction->trigger();
        settle();

        auto* scene = currentScene(window);
        auto* view = currentView(window);
        if (!scene || !view)
            return QVector<QPointF>();

        view->setTool(SchematicView::Tool::Wire);
        settle();

        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          view->mapFromScene(start));
        for (const QPointF& step : path)
            QTest::mouseMove(view->viewport(), view->mapFromScene(step));
        const QPointF end = path.last();
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          view->mapFromScene(end));
        QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier,
                          view->mapFromScene(end));
        settle();

        if (scene->wireItems().size() != 1)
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
        drawWithPath(QPointF(200, 200),
                     {QPointF(400, 200), QPointF(400, 400), QPointF(200, 400),
                      QPointF(300, 400)});
    QCOMPARE(foldBackAndRight.size(), 3);
    QCOMPARE(foldBackAndRight.at(1), QPointF(200, 400));
    QCOMPARE(foldBackAndRight.at(2), QPointF(300, 400));
}


void UiEditorTest::wireRightClickByStage()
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

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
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


void UiEditorTest::wirePreviewTurnsSolidAfterClick()
{
    // 点了左键落下一点之后，已经确定的那几段要变成实线，只有橡皮筋还是虚线。
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    // 画线时用两件临时图元：实线的已落段、虚线的橡皮筋
    const auto countPaths = [scene](Qt::PenStyle style) {
        int count = 0;
        for (QGraphicsItem* item : scene->items()) {
            auto* path = dynamic_cast<QGraphicsPathItem*>(item);
            if (!path || path->pen().style() != style)
                continue;
            if (path->path().isEmpty() || path->path().length() < 1.0)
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

    for (const auto& entry : types) {
        Component comp;
        comp.id = 1;
        comp.type = entry.first;
        comp.value = 1000.0;
        comp.refdes = QStringLiteral("X1");
        comp.netLabel = QStringLiteral("NET");

        QImage image(240, 240, QImage::Format_ARGB32);
        image.fill(Qt::white);
        {
            QPainter painter(&image);
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.translate(120.0, 120.0);
            paintSymbol(&painter, comp, false, false);
        }

        int ink = 0;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (image.pixelColor(x, y) != QColor(Qt::white))
                    ++ink;

        QVERIFY2(ink > 60, qPrintable(QStringLiteral("%1 没有画出符号（非白像素只有 %2）")
                                          .arg(entry.second)
                                          .arg(ink)));
    }
}


void UiEditorTest::textBoxPlacesEditsAndPersists()
{
    // 文本框不是元件：插进去、能改字、能存盘读回，而且不参与网表
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* textAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("文本框"))
            textAction = action;
    }
    QVERIFY(newAction);
    QVERIFY2(textAction, "工具栏 / 编辑菜单里应当有「文本框」");
    QCOMPARE(textAction->shortcut(), QKeySequence(Qt::Key_T));

    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    QVERIFY(scene);
    QCOMPARE(scene->textItems().size(), 0);

    // 点工具栏只是进入「放置」状态：文本框跟着光标走，还没落到图纸里
    textAction->trigger();
    settle();
    auto* view = currentView(window);
    QVERIFY(view);
    QCOMPARE(view->tool(), SchematicView::Tool::Text);
    QCOMPARE(scene->textItems().size(), 0);

    // 移动鼠标：预览跟着走，仍然没有真正的文本框
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(300, 240)));
    settle();
    QCOMPARE(scene->textItems().size(), 0);

    // 左键落下：这才创建，并直接进入编辑
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(300, 240)));
    settle();
    QCOMPARE(scene->textItems().size(), 1);
    TextItem* item = scene->textItems().first();
    QVERIFY(item);
    QVERIFY2(item->editing(), "放下之后应当直接开始编辑");
    QVERIFY(item->isSelected());
    QCOMPARE(item->pos(), QPointF(300, 240));
    QCOMPARE(view->tool(), SchematicView::Tool::Select);

    item->setPlainText(QStringLiteral("输入级：分压偏置"));
    item->endEditing();
    settle();

    // 存盘往返：文字与位置都要留着
    const Circuit saved = scene->toCircuit();
    QCOMPARE(saved.texts.size(), 1);
    QCOMPARE(saved.texts.first().text, QStringLiteral("输入级：分压偏置"));
    const Circuit back = Circuit::fromJson(saved.toJson());
    QCOMPARE(back.texts.size(), 1);
    QCOMPARE(back.texts.first().text, QStringLiteral("输入级：分压偏置"));
    QCOMPARE(back.texts.first().pos, saved.texts.first().pos);

    // 文本框没有引脚，不该给网表添节点：拿同一份电路加一条文字前后比节点数
    Circuit plain = back;
    plain.texts.clear();
    Circuit withText = plain;
    TextNote note;
    note.text = QStringLiteral("注释");
    note.pos = QPointF(100, 100);
    withText.texts.append(note);
    QCOMPARE(withText.buildNetlist().nodeCount, plain.buildNetlist().nodeCount);

    // 读回来之后场景里也应当有这一条
    scene->load(back);
    QCOMPARE(scene->textItems().size(), 1);
    QCOMPARE(scene->textItems().first()->toPlainText(), QStringLiteral("输入级：分压偏置"));
}


void UiEditorTest::textBoxEnterConfirmsAltEnterWraps()
{
    // 编辑状态下：Enter 确认（结束编辑），Alt+Enter 换行，Esc 也收工。
    // 按键必须经过 scene 派发才会走到 TextItem::keyPressEvent，所以放在真场景里测。
    QGraphicsScene scene;
    auto* item = new TextItem(QStringLiteral("第一行"));
    scene.addItem(item);
    QGraphicsView view(&scene);
    view.resize(400, 300);
    view.show();
    settle();

    item->setSelected(true);
    item->beginEditing();
    view.setFocus();
    settle();
    QVERIFY(item->editing());

    QTest::keyClick(&view, Qt::Key_Return, Qt::AltModifier);
    settle();
    QVERIFY2(item->editing(), "Alt+Enter 应当继续编辑");
    QVERIFY2(item->toPlainText().contains(QLatin1Char('\n')),
             qPrintable(QStringLiteral("Alt+Enter 应当换行，实际是「%1」").arg(item->toPlainText())));

    QTest::keyClick(&view, Qt::Key_Return, Qt::NoModifier);
    settle();
    QVERIFY2(!item->editing(), "Enter 应当结束编辑");

    // 再进编辑，Esc 也能收工
    item->beginEditing();
    view.setFocus();
    settle();
    QTest::keyClick(&view, Qt::Key_Escape, Qt::NoModifier);
    settle();
    QVERIFY(!item->editing());
}


void UiEditorTest::contextMenuOffersCopyForAnySelection()
{
    // 右键菜单以前只在「点在元件上」时才有剪切 / 复制，点在导线或文本框上就没有。
    // 现在只要有选中内容就给出来。
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    const auto menuLabels = [view](const QPoint& pos) {
        QScopedPointer<QMenu> menu(view->buildContextMenu(pos));
        QStringList labels;
        for (QAction* action : menu->actions()) {
            if (action->isSeparator())
                continue;
            labels << QString(action->text()).remove(QLatin1Char('&'));
        }
        return labels;
    };

    // 菜单项都带图标（和工具栏同一套 SVG），一条也不能漏
    const auto iconsMissing = [view](const QPoint& pos) {
        QScopedPointer<QMenu> menu(view->buildContextMenu(pos));
        QStringList missing;
        for (QAction* action : menu->actions()) {
            if (action->isSeparator() || action->isEnabled() == false)
                continue;
            if (action->icon().isNull())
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
    for (WireItem* wire : scene->wireItems())
        wire->setSelected(true);
    settle();
    labels = menuLabels(blank);
    QVERIFY2(labels.contains(QStringLiteral("复制")), qPrintable(labels.join(QStringLiteral(" / "))));
    QVERIFY2(labels.contains(QStringLiteral("剪切")), qPrintable(labels.join(QStringLiteral(" / "))));
    QVERIFY2(labels.contains(QStringLiteral("删除")), qPrintable(labels.join(QStringLiteral(" / "))));

    // ③ 右键点在文本框上：先选中它，菜单里同样有复制
    TextItem* text = scene->addText(QPointF(240, 300), QStringLiteral("注释"));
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
    ShapeItem* shape = scene->addShape(ShapeNote::Kind::Rect, QPointF(600, 200),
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
    ShapeItem* shape2 = scene->addShape(ShapeNote::Kind::Circle, QPointF(600, 300),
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
    ComponentItem* resistor = scene->placeComponent(ComponentType::Resistor, QPointF(400, 400));
    scene->clearSelection();
    settle();
    labels = menuLabels(view->mapFromScene(resistor->sceneBoundingRect().center()));
    for (const QString& expected : {QStringLiteral("旋转 90°"), QStringLiteral("复制"),
                                    QStringLiteral("粘贴"), QStringLiteral("编辑参数…"),
                                    QStringLiteral("删除")})
        QVERIFY2(labels.contains(expected),
                 qPrintable(QStringLiteral("缺 %1：%2").arg(expected, labels.join(QStringLiteral(" / ")))));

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


void UiEditorTest::rectangleAndLineToolsDrawAnnotations()
{
    // 矩形框 / 直线是标注，不是元件：拖出来、能存盘、不进网表
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* rectAction = nullptr;
    QAction* lineAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("矩形框"))
            rectAction = action;
        else if (text == QStringLiteral("直线"))
            lineAction = action;
    }
    QVERIFY(newAction);
    QVERIFY2(rectAction, "工具栏里应当有「矩形框」");
    QVERIFY2(lineAction, "工具栏里应当有「直线」");
    QCOMPARE(rectAction->shortcut(), QKeySequence(Qt::Key_R));
    QCOMPARE(lineAction->shortcut(), QKeySequence(Qt::Key_L));

    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);
    QCOMPARE(scene->shapeItems().size(), 0);

    // 点两下：第一下起点、移动预览、第二下确认
    const auto drag = [view](const QPointF& from, const QPointF& to) {
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          view->mapFromScene(from));
        QTest::mouseMove(view->viewport(), view->mapFromScene(to));
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          view->mapFromScene(to));
    };

    // 矩形框
    rectAction->trigger();
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Rect);
    drag(QPointF(200, 200), QPointF(360, 300));
    settle();
    QCOMPARE(scene->shapeItems().size(), 1);
    QCOMPARE(scene->shapeItems().first()->kind(), ShapeNote::Kind::Rect);
    QCOMPARE(scene->shapeItems().first()->note().start, QPointF(200, 200));
    QCOMPARE(scene->shapeItems().first()->note().end, QPointF(360, 300));
    // 画好之后就是选中状态：接着能按空格转、拖角改大小
    QVERIFY2(scene->shapeItems().first()->isSelected(), "画完的矩形应当处于选中状态");

    // 直线
    lineAction->trigger();
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Line);
    drag(QPointF(200, 400), QPointF(400, 460));
    settle();
    QCOMPARE(scene->shapeItems().size(), 2);
    const ShapeNote line = scene->shapeItems().at(1)->note();
    QCOMPARE(line.kind, ShapeNote::Kind::Line);
    QVERIFY2(scene->shapeItems().at(1)->isSelected(), "画完的直线应当处于选中状态");
    QVERIFY2(!scene->shapeItems().at(0)->isSelected(), "上一条不该还选着");
    QCOMPARE(line.start, QPointF(200, 400));
    QCOMPARE(line.end, QPointF(400, 460));

    // 存盘往返
    const Circuit saved = scene->toCircuit();
    QCOMPARE(saved.shapes.size(), 2);
    const Circuit back = Circuit::fromJson(saved.toJson());
    QCOMPARE(back.shapes.size(), 2);
    QCOMPARE(back.shapes.at(0).kind, ShapeNote::Kind::Rect);
    QCOMPARE(back.shapes.at(1).kind, ShapeNote::Kind::Line);
    QCOMPARE(back.shapes.at(1).end, QPointF(400, 460));

    // 标注不进网表
    Circuit plain = back;
    plain.shapes.clear();
    QCOMPARE(back.buildNetlist().nodeCount, plain.buildNetlist().nodeCount);

    // Esc 退出工具
    view->setTool(SchematicView::Tool::Rect);
    QTest::keyClick(view, Qt::Key_Escape);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Select);
}


void UiEditorTest::circleToolDrawsAnEllipse()
{
    // 圆形：按住拖出来的矩形里内接一个椭圆
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* circleAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("圆形"))
            circleAction = action;
    }
    QVERIFY(newAction);
    QVERIFY2(circleAction, "工具栏里应当有「圆形」");
    QCOMPARE(circleAction->shortcut(), QKeySequence(Qt::Key_C));

    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    circleAction->trigger();
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Circle);

    const QPoint from = view->mapFromScene(QPointF(200, 200));
    const QPoint to = view->mapFromScene(QPointF(360, 320));
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(view->viewport(), to);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, to);
    settle();

    QCOMPARE(scene->shapeItems().size(), 1);
    const ShapeNote note = scene->shapeItems().first()->note();
    QCOMPARE(note.kind, ShapeNote::Kind::Circle);
    QCOMPARE(note.start, QPointF(200, 200));
    QCOMPARE(note.end, QPointF(360, 320));

    // 存盘往返
    const Circuit back = Circuit::fromJson(scene->toCircuit().toJson());
    QCOMPARE(back.shapes.size(), 1);
    QCOMPARE(back.shapes.first().kind, ShapeNote::Kind::Circle);
    QCOMPARE(back.shapes.first().end, QPointF(360, 320));

    // 圆是标注：不进网表
    Circuit plain = back;
    plain.shapes.clear();
    QCOMPARE(back.buildNetlist().nodeCount, plain.buildNetlist().nodeCount);
}


void UiEditorTest::shapeToolRightClickCancelsAndReturnsToSelect()
{
    // 画到一半右键：放弃了这一笔，并且回到选择工具
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* rectAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("矩形框"))
            rectAction = action;
    }
    QVERIFY(newAction);
    QVERIFY(rectAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    rectAction->trigger();
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Rect);

    // 点下第一下（还没确认）就右键
    const QPoint first = view->mapFromScene(QPointF(200, 200));
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, first);
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(360, 300)));
    settle();
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, first);
    settle();

    QCOMPARE(scene->shapeItems().size(), 0);           // 没留下任何图形
    QCOMPARE(view->tool(), SchematicView::Tool::Select); // 回到选择

    // 再点一下也不该继续画
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, first);
    settle();
    QCOMPARE(scene->shapeItems().size(), 0);

    // ② 一个都没在画时右键同样回到选择（以前这时会弹菜单、工具还停在矩形框）
    rectAction->trigger();
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Rect);
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, first);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Select);
    QCOMPARE(scene->shapeItems().size(), 0);

    // ③ 画完一个之后再右键：工具回到选择（画完是留在工具里的）
    rectAction->trigger();
    settle();
    const QPoint a = view->mapFromScene(QPointF(200, 400));
    const QPoint b = view->mapFromScene(QPointF(360, 480));
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, a);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, b);
    settle();
    QCOMPARE(scene->shapeItems().size(), 1);
    QCOMPARE(view->tool(), SchematicView::Tool::Rect);
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, a);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Select);
    QCOMPARE(scene->shapeItems().size(), 1);   // 已经画好的不会被删掉

    // ④ 右键落在**元件**上：只取消当前这一笔，留在工具里（多半是想重来一笔）
    ComponentItem* resistor = scene->placeComponent(ComponentType::Resistor, QPointF(500, 300));
    settle();
    rectAction->trigger();
    settle();
    const QPoint onDevice = view->mapFromScene(resistor->sceneBoundingRect().center());
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, onDevice);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Rect);
    QCOMPARE(scene->shapeItems().size(), 1);

    // 画到一半在元件上右键：放弃这一笔，工具不变
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, a);
    QTest::mouseMove(view->viewport(), onDevice);
    settle();
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier, onDevice);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Rect);
    QCOMPARE(scene->shapeItems().size(), 1);
}


void UiEditorTest::shiftConstrainsShapes()
{
    // 按住 Shift：矩形 / 圆变正方形（圆就是正圆），直线只走横或竖
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* rectAction = nullptr;
    QAction* circleAction = nullptr;
    QAction* lineAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("矩形框"))
            rectAction = action;
        else if (text == QStringLiteral("圆形"))
            circleAction = action;
        else if (text == QStringLiteral("直线"))
            lineAction = action;
    }
    QVERIFY(newAction && rectAction && circleAction && lineAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    // 两次点击，第二次带 Shift
    const auto draw = [view](const QPointF& a, const QPointF& b, bool shift) {
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          view->mapFromScene(a));
        QTest::mouseClick(view->viewport(), Qt::LeftButton,
                          shift ? Qt::ShiftModifier : Qt::NoModifier, view->mapFromScene(b));
    };
    const auto last = [scene]() {
        return scene->shapeItems().last()->note();
    };

    // 矩形 + Shift → 正方形（取较大的边）
    rectAction->trigger();
    settle();
    draw(QPointF(100, 100), QPointF(400, 260), true);
    settle();
    QCOMPARE(scene->shapeItems().size(), 1);
    QCOMPARE(last().kind, ShapeNote::Kind::Rect);
    QCOMPARE(std::abs(last().end.x() - last().start.x()),
             std::abs(last().end.y() - last().start.y()));
    QCOMPARE(std::abs(last().end.x() - last().start.x()), 300.0);

    // 矩形不带 Shift → 保持原样
    draw(QPointF(500, 100), QPointF(700, 260), false);
    settle();
    QCOMPARE(scene->shapeItems().size(), 2);
    QVERIFY(std::abs(last().end.x() - last().start.x())
            != std::abs(last().end.y() - last().start.y()));

    // 圆 + Shift → 正圆
    circleAction->trigger();
    settle();
    draw(QPointF(100, 320), QPointF(300, 460), true);
    settle();
    QCOMPARE(last().kind, ShapeNote::Kind::Circle);
    QCOMPARE(std::abs(last().end.x() - last().start.x()),
             std::abs(last().end.y() - last().start.y()));

    // 直线 + Shift → 正交（横向跨得多 → 水平）
    lineAction->trigger();
    settle();
    draw(QPointF(400, 320), QPointF(620, 380), true);
    settle();
    QCOMPARE(last().kind, ShapeNote::Kind::Line);
    QCOMPARE(last().end.y(), last().start.y());

    // 直线 + Shift → 纵向跨得多 → 竖直
    draw(QPointF(700, 320), QPointF(760, 520), true);
    settle();
    QCOMPARE(last().end.x(), last().start.x());
}


void UiEditorTest::shapeCanBeResizedByItsCorner()
{
    // 画好的标注选中后，拖它的角就能改大小；拖本体还是整体移动
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* rectAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("矩形框"))
            rectAction = action;
    }
    QVERIFY(newAction && rectAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    const QPointF a(120, 120);
    const QPointF b(320, 260);
    ShapeItem* item = scene->addShape(ShapeNote::Kind::Rect, a, b);
    QVERIFY(item);
    settle();
    QCOMPARE(item->note().kind, ShapeNote::Kind::Rect);

    // 选中它（手柄只在选中时出现）
    view->setTool(SchematicView::Tool::Select);
    scene->clearSelection();
    item->setSelected(true);
    settle();

    const auto size = [item]() {
        return QSizeF(std::abs(item->endPoint().x() - item->startPoint().x()),
                      std::abs(item->endPoint().y() - item->startPoint().y()));
    };
    QCOMPARE(size(), QSizeF(200.0, 140.0));

    // 拖右下角手柄
    const QPointF corner = item->endPoint() + item->pos();
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(corner));
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(520, 420)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(QPointF(520, 420)));
    settle();

    QCOMPARE(size(), QSizeF(400.0, 300.0));      // 从 (120,120) 拉到 (520,420)
    QCOMPARE(item->startPoint(), QPointF(120, 120));   // 另一个角没动
    QCOMPARE(item->pos(), QPointF(0.0, 0.0));          // 也没有整体平移

    // 拖本体（矩形中间）→ 整体移动，尺寸不变
    const QPointF body = item->pos() + QPointF(320, 250);
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(body));
    QTest::mouseMove(view->viewport(), view->mapFromScene(body + QPointF(100, 60)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(body + QPointF(100, 60)));
    settle();
    QCOMPARE(size(), QSizeF(400.0, 300.0));      // 尺寸没变
}


void UiEditorTest::shapeStyleIsEditableAndPersisted()
{
    // 图形标注的线宽 / 颜色 / 填充可以在属性面板里改，并且存盘读回不丢
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    QVERIFY(scene);

    ShapeNote note;
    note.kind = ShapeNote::Kind::Rect;
    note.start = QPointF(120, 120);
    note.end = QPointF(320, 260);
    note.penWidth = 4.0;
    note.stroke = QStringLiteral("#dc2626");
    note.filled = true;
    note.fill = QStringLiteral("#fee2e2");
    ShapeItem* item = scene->addShape(note);
    QVERIFY(item);
    settle();

    // 存盘往返：外观跟着走
    const Circuit back = Circuit::fromJson(scene->toCircuit().toJson());
    QCOMPARE(back.shapes.size(), 1);
    QCOMPARE(back.shapes.first().penWidth, 4.0);
    QCOMPARE(back.shapes.first().stroke, QStringLiteral("#dc2626"));
    QCOMPARE(back.shapes.first().filled, true);
    QCOMPARE(back.shapes.first().fill, QStringLiteral("#fee2e2"));

    // 选中它：属性面板切到「图形」页，能看到线宽与颜色
    scene->clearSelection();
    item->setSelected(true);
    settle();
    QLineEdit* widthEdit = nullptr;
    for (QLineEdit* edit : window.findChildren<QLineEdit*>())
        if (edit->isVisible() && edit->text() == QStringLiteral("4"))
            widthEdit = edit;
    QVERIFY2(widthEdit, "属性面板应当显示图形的线宽");

    // 改线宽 → 回到图元
    widthEdit->setText(QStringLiteral("7"));
    emit widthEdit->editingFinished();
    settle();
    QCOMPARE(item->note().penWidth, 7.0);

    // 直线没有填充
    const ShapeNote lineNote = scene->addShape(ShapeNote::Kind::Line, QPointF(400, 120),
                                               QPointF(600, 200))->note();
    QCOMPARE(lineNote.kind, ShapeNote::Kind::Line);
    QCOMPARE(lineNote.filled, false);
}


void UiEditorTest::textStyleIsEditableAndPersisted()
{
    // 文本框可以设字体 / 字号 / 颜色，并且存盘读回不丢
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    QVERIFY(scene);

    TextNote note;
    note.text = QStringLiteral("备注");
    note.pos = QPointF(200, 200);
    note.fontFamily = QStringLiteral("Noto Sans");
    note.fontSize = 14.0;
    note.color = QStringLiteral("#dc2626");
    TextItem* item = scene->addText(note);
    QVERIFY(item);
    settle();

    // 图元上生效
    QCOMPARE(item->font().family(), QStringLiteral("Noto Sans"));
    QCOMPARE(item->font().pointSizeF(), 14.0);
    QCOMPARE(item->defaultTextColor().name(), QStringLiteral("#dc2626"));

    // 存盘往返
    const Circuit back = Circuit::fromJson(scene->toCircuit().toJson());
    QCOMPARE(back.texts.size(), 1);
    QCOMPARE(back.texts.first().fontFamily, QStringLiteral("Noto Sans"));
    QCOMPARE(back.texts.first().fontSize, 14.0);
    QCOMPARE(back.texts.first().color, QStringLiteral("#dc2626"));

    // 选中它：属性面板出现「字号」输入框，改了就写回图元
    scene->clearSelection();
    item->setSelected(true);
    settle();
    QLineEdit* sizeEdit = nullptr;
    for (QLineEdit* edit : window.findChildren<QLineEdit*>())
        if (edit->isVisible() && edit->text() == QStringLiteral("14"))
            sizeEdit = edit;
    QVERIFY2(sizeEdit, "属性面板应当显示字号");
    sizeEdit->setText(QStringLiteral("20"));
    emit sizeEdit->editingFinished();
    settle();
    QCOMPARE(item->font().pointSizeF(), 20.0);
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

    const QList<QToolBar*> bars = window.findChildren<QToolBar*>();
    QVERIFY2(bars.size() >= 2, "应当有两行工具栏");

    const auto heights = [&bars]() {
        QList<int> out;
        for (QToolBar* bar : bars)
            out << bar->height();
        return out;
    };
    const QList<int> before = heights();

    const auto check = [&bars, &before](const char* when) {
        for (int i = 0; i < bars.size(); ++i) {
            QLayout* layout = bars.at(i)->layout();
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


void UiEditorTest::opensFileWithOnlyAnnotations()
{
    // 只放了文字 / 图形的图纸是正常文件，不该被当成「没有元件」挡在门外
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("notes.csm"));

    Circuit circuit;
    TextNote note;
    note.text = QStringLiteral("这一页只有说明");
    note.pos = QPointF(120, 120);
    circuit.texts.append(note);
    ShapeNote shape;
    shape.kind = ShapeNote::Kind::Rect;
    shape.start = QPointF(100, 160);
    shape.end = QPointF(400, 320);
    circuit.shapes.append(shape);
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.write(QJsonDocument(circuit.toJson()).toJson());
    file.close();

    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    // openPath 返回 true 表示打开了；没有「没有元件」的警告框
    QVERIFY2(window.openPath(path), "只含标注的文件应当能打开");

    auto* scene = currentScene(window);
    QVERIFY(scene);
    QCOMPARE(scene->textItems().size(), 1);
    QCOMPARE(scene->textItems().first()->toPlainText(), QStringLiteral("这一页只有说明"));
    QCOMPARE(scene->shapeItems().size(), 1);
    QCOMPARE(scene->shapeItems().first()->note().kind, ShapeNote::Kind::Rect);

    // 完全空白的文件同样要能打开：新建之后过几天再画是正常用法
    const QString blankPath = dir.filePath(QStringLiteral("blank.csm"));
    QFile blank(blankPath);
    QVERIFY(blank.open(QIODevice::WriteOnly | QIODevice::Text));
    blank.write(QJsonDocument(Circuit().toJson()).toJson());
    blank.close();
    QVERIFY2(window.openPath(blankPath), "空白图纸也应当能打开");
    auto* blankScene = currentScene(window);
    QVERIFY(blankScene);
    QCOMPARE(blankScene->textItems().size(), 0);
    QCOMPARE(blankScene->shapeItems().size(), 0);
    QVERIFY(blankScene->isEmptyDocument());
}


void UiEditorTest::spaceRotatesAnnotationsAndWires()
{
    // 空格 = 逆时针 90°，矩形、直线、圆形、文本框、导线都能转
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* rotateAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (action->objectName() == QStringLiteral("actRotate"))
            rotateAction = action;
    }
    QVERIFY(newAction);
    QVERIFY(rotateAction);
    QCOMPARE(rotateAction->shortcut(), QKeySequence(Qt::Key_Space));
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    ShapeItem* rect = scene->addShape(ShapeNote::Kind::Rect, QPointF(100, 100), QPointF(300, 180));
    ShapeItem* line = scene->addShape(ShapeNote::Kind::Line, QPointF(100, 260), QPointF(300, 260));
    TextItem* text = scene->addText(QPointF(360, 260), QStringLiteral("说明"));
    WireItem* wire = scene->addWire({QPointF(120, 360), QPointF(120, 440), QPointF(280, 440)});
    settle();

    const auto sizeOf = [](ShapeItem* item) {
        return QSizeF(std::abs(item->endPoint().x() - item->startPoint().x()),
                      std::abs(item->endPoint().y() - item->startPoint().y()));
    };
    QCOMPARE(sizeOf(rect), QSizeF(200.0, 80.0));
    QCOMPARE(text->rotationAngle(), 0);

    scene->clearSelection();
    rect->setSelected(true);
    line->setSelected(true);
    text->setSelected(true);
    wire->setSelected(true);
    settle();

    // 旋转动作对标注也要可用
    QVERIFY2(rotateAction->isEnabled(), "选中标注后「旋转 90°」应当可用");

    // 按空格走真实快捷键
    QTest::keyClick(view, Qt::Key_Space);
    settle();

    QCOMPARE(sizeOf(rect), QSizeF(80.0, 200.0));      // 长宽互换 = 转了 90°
    QCOMPARE(line->startPoint().x(), line->endPoint().x());   // 横线转成竖线
    QCOMPARE(text->rotationAngle(), 270);             // 逆时针 90°
    QCOMPARE(wire->points().size(), 3);               // 导线顶点不变，坐标被转过

    // 再按一次回到原样
    QTest::keyClick(view, Qt::Key_Space);
    settle();
    QCOMPARE(sizeOf(rect), QSizeF(200.0, 80.0));
    QCOMPARE(text->rotationAngle(), 180);

    // 多选时是整体转，不是各自绕自身中心打转：并排的两个矩形转完应当上下堆叠，
    // 且中心间距不变
    scene->clearSelection();
    ShapeItem* left = scene->addShape(ShapeNote::Kind::Rect, QPointF(100, 100), QPointF(200, 160));
    ShapeItem* right = scene->addShape(ShapeNote::Kind::Rect, QPointF(400, 100), QPointF(500, 160));
    settle();
    const QPointF leftBefore = (left->note().start + left->note().end) / 2.0;
    const QPointF rightBefore = (right->note().start + right->note().end) / 2.0;
    const double gapBefore = rightBefore.x() - leftBefore.x();

    left->setSelected(true);
    right->setSelected(true);
    settle();
    rotateAction->trigger();
    settle();

    const QPointF leftAfter = (left->note().start + left->note().end) / 2.0;
    const QPointF rightAfter = (right->note().start + right->note().end) / 2.0;
    QVERIFY2(qAbs(leftAfter.x() - rightAfter.x()) < 0.5, "转完两个矩形应当在同一条竖线上");
    QVERIFY2(qAbs(qAbs(leftAfter.y() - rightAfter.y()) - gapBefore) < 0.5,
             "转完中心间距应当与转前相同");

    // 整体旋转必须保住连线：元件引脚转完仍要正好落在导线端点上
    // （曾经因为元件位置被吸到网格、导线端点按精确值转，错开 5 px 而断开）
    scene->clearSelection();
    ComponentItem* cap = scene->placeComponent(ComponentType::Capacitor, QPointF(450, 470));
    ComponentItem* res = scene->placeComponent(ComponentType::Resistor, QPointF(550, 520));
    WireItem* link = scene->addWire({QPointF(480, 470), QPointF(520, 470), QPointF(520, 520)});
    settle();
    const QPointF originCentre = cap->symbolRect().center();   // 旋转前的位置
    for (QGraphicsItem* item : {static_cast<QGraphicsItem*>(cap),
                                static_cast<QGraphicsItem*>(res),
                                static_cast<QGraphicsItem*>(link)})
        item->setSelected(true);
    settle();
    rotateAction->trigger();
    settle();

    const QVector<QPointF> capPins = cap->pinScenePositions();
    const QVector<QPointF> resPins = res->pinScenePositions();
    const QVector<QPointF> wirePoints = link->scenePoints();
    QVERIFY(!wirePoints.isEmpty());
    const auto onAnyPin = [](const QPointF& p, const QVector<QPointF>& pins) {
        for (const QPointF& pin : pins)
            if (QLineF(pin, p).length() < 0.5)
                return true;
        return false;
    };
    QVERIFY2(onAnyPin(wirePoints.first(), capPins), "导线起点应当仍在电容引脚上");
    QVERIFY2(onAnyPin(wirePoints.last(), resPins), "导线终点应当仍在电阻引脚上");

    // 连转四次必须回到原样：以前旋转中心被吸到网格，每转四次整体偏移一次
    for (int i = 0; i < 3; ++i) {
        rotateAction->trigger();
        settle();
    }
    QVERIFY2(qAbs(cap->symbolRect().center().x() - originCentre.x()) < 0.5
                 && qAbs(cap->symbolRect().center().y() - originCentre.y()) < 0.5,
             qPrintable(QStringLiteral("转四次后回到原处：现在 (%1,%2)，原本 (%3,%4)")
                            .arg(cap->symbolRect().center().x())
                            .arg(cap->symbolRect().center().y())
                            .arg(originCentre.x())
                            .arg(originCentre.y())));

    // 文字角度随文件保存
    scene->clearSelection();
    text->setSelected(true);
    const Circuit back = Circuit::fromJson(scene->toCircuit().toJson());
    QCOMPARE(back.texts.size(), 1);
    QCOMPARE(back.texts.first().rotation, 180);
}


void UiEditorTest::draggingAwayFromATouchingPinAddsAWire()
{
    // 两个元件的引脚直接贴在一起（中间没有导线）时，把其中一个拖走应当自动补一根线，
    // 而不是悄悄断开
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    // 两个电阻首尾相接：R1 右引脚 (330,200) 正好是 R2 左引脚
    ComponentItem* left = scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
    ComponentItem* right = scene->placeComponent(ComponentType::Resistor, QPointF(360, 200));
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
    for (WireItem* wire : scene->wireItems())
        QVERIFY2(wire->scenePoints().size() >= 2, "不该留下零长度的导线");
}


void UiEditorTest::escapeKeepsTheWireBeingDrawn()
{
    // 布线时按 Esc 只是退出工具，已经点出来的那条线要留下（和右键退出一致）；
    // 以前 Esc 会把线一起丢掉
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    QAction* wireAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.startsWith(QStringLiteral("新建")))
            newAction = action;
        else if (text == QStringLiteral("连线"))
            wireAction = action;
    }
    QVERIFY(newAction && wireAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    const auto click = [view](const QPointF& p) {
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          view->mapFromScene(p));
    };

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
}


void UiEditorTest::openingAFileFitsThePage()
{
    // 打开图纸后应当把整张纸铺满视图（「适应图纸」），而不是停在 100%
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QVERIFY(window.openPath(QStringLiteral(CSM_SOURCE_DIR "/resources/examples/01_rc_charge.csm")));
    settle();
    settle();   // 适配是在事件循环下一轮做的

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    const QRectF page = scene->pageSetup().sceneRect();
    const QRectF visible = view->mapToScene(view->viewport()->rect()).boundingRect();
    QVERIFY2(visible.contains(page),
             qPrintable(QStringLiteral("整张纸应当可见：纸 %1×%2，可见 %3×%4")
                            .arg(page.width()).arg(page.height())
                            .arg(visible.width()).arg(visible.height())));
    // 也别为了装下纸就把内容缩得看不见
    QVERIFY2(view->transform().m11() > 0.2,
             qPrintable(QStringLiteral("缩放只有 %1").arg(view->transform().m11())));
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // QTest 的日志默认写 stdout，而 Windows CI 上**这个进程的 stdout 收不到**
    // （实测一行都没进 ctest 的日志，QTest 的 PASS/FAIL 和 qwarn 全丢）。
    // 所以让它写到文件，跑完原样倒到 stderr —— stderr 各平台都通。
    QStringList args;
    for (int i = 0; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);
    const QString logPath = QDir(QCoreApplication::applicationDirPath())
                                .filePath(QStringLiteral("editor-qtest.log"));
    QFile::remove(logPath);
    args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

    UiEditorTest testCase;
    const int failures = QTest::qExec(&testCase, args);

    QFile logFile(logPath);
    if (logFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QByteArray data = logFile.readAll();
        logFile.close();
        std::fwrite(data.constData(), 1, size_t(data.size()), stderr);
        std::fflush(stderr);
    }
    QFile::remove(logPath);
    return failures;
}


void UiEditorTest::measureProbeReadsTheWire()
{
    // 测量探针：贴在导线上就立刻有黄框（未仿真时是横杠），
    // 跑完瞬态后填上峰峰值 / 有效值 / 直流，并沿导线给一个方向箭头。
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    window.openPath(QStringLiteral(":/examples/01_rc_charge.csm"));
    settle();

    auto* scene = currentScene(window);
    QVERIFY(scene);

    // 把探针放在 R1 右侧引脚引出的那条横导线上 —— 按元件位置算，
    // 不写死坐标（示例换纸张时会整体平移）
    ComponentItem* r1 = nullptr;
    for (ComponentItem* candidate : scene->componentItems())
        if (candidate->component().refdes == QLatin1String("R1"))
            r1 = candidate;
    QVERIFY(r1);

    QPointF onWire;
    const QVector<QPointF> pins = r1->pinScenePositions();
    for (WireItem* wire : scene->wireItems()) {
        const QVector<QPointF> points = wire->scenePoints();
        for (const QPointF& pin : pins) {
            for (int i = 0; i + 1 < points.size(); ++i) {
                if ((points.at(i) - pin).manhattanLength() > 1.0)
                    continue;
                const QPointF a = points.at(i);
                const QPointF b = points.at(i + 1);
                if (std::abs(a.y() - b.y()) < 0.5 && std::abs(a.x() - b.x()) > 40.0)
                    onWire = (a + b) / 2.0;
                break;
            }
        }
        if (!onWire.isNull())
            break;
    }
    QVERIFY2(!onWire.isNull(), "R1 引脚上应当接着一条横导线");

    Component probe;
    probe.type = ComponentType::MeasureProbe;
    probe.refdes = scene->nextRefdes(ComponentType::MeasureProbe);
    probe.pos = onWire;
    ComponentItem* item = scene->addComponent(probe);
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
    for (const QString& line : lines)
        QVERIFY2(!line.contains(QStringLiteral("--")), qPrintable(line));

    // 挪到空白处：不再算「贴在导线上」，但黄框要留着（行数不变，值是横杠）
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
    auto* scene = currentScene(window);
    QVERIFY(scene);

    Component v;
    v.type = ComponentType::VoltageSource;
    v.id = 1;
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Constant;
    v.value = 10.0;
    v.pos = QPointF(100.0, 300.0);
    QVERIFY(scene->addComponent(v));

    Component r1;
    r1.type = ComponentType::Resistor;
    r1.id = 2;
    r1.refdes = QStringLiteral("R1");
    r1.value = 1000.0;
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
    nearSource.refdes = QStringLiteral("MP1");
    nearSource.pos = QPointF(plus.x(), 260.0);
    ComponentItem* mp1 = scene->addComponent(nearSource);
    // 靠 R1 一侧 → 读 R1
    Component nearLoad;
    nearLoad.type = ComponentType::MeasureProbe;
    nearLoad.refdes = QStringLiteral("MP2");
    nearLoad.pos = QPointF(left.x(), 260.0);
    ComponentItem* mp2 = scene->addComponent(nearLoad);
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
    auto* scene = currentScene(window);
    QVERIFY(scene);

    Component v;
    v.type = ComponentType::VoltageSource;
    v.id = 1;
    v.refdes = QStringLiteral("V1");
    v.function = SourceFunction::Constant;
    v.value = 10.0;
    v.pos = QPointF(100.0, 300.0);
    QVERIFY(scene->addComponent(v));

    auto addResistor = [scene](int id, const char* refdes, const QPointF& pos) {
        Component r;
        r.type = ComponentType::Resistor;
        r.id = id;
        r.refdes = QString::fromLatin1(refdes);
        r.value = 1000.0;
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
    probe.refdes = QStringLiteral("MP1");
    probe.pos = QPointF(400.0, 430.0);   // R2 抽头与 R3 抽头之间
    ComponentItem* mp = scene->addComponent(probe);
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
    for (int angle : {0, 90, 180, 270}) {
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
    probe.refdes = QStringLiteral("MP1");
    probe.pos = QPointF(400.0, 300.0);
    for (int angle : {0, 90, 180, 270}) {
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

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* view = currentView(window);
    auto* scene = currentScene(window);
    QVERIFY(view && scene);
    view->setFocus();
    settle();

    ComponentItem* item = scene->placeComponent(ComponentType::Resistor, QPointF(300.0, 300.0));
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

    SchematicView* view = currentView(window);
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
    for (int step = 1; step <= 4; ++step) {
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


void UiEditorTest::emptyCanvasMenuHasPageSetup()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    settle();

    SchematicView* view = currentView(window);
    QVERIFY(view);
    SchematicScene* scene = currentScene(window);
    QVERIFY(scene);

    // 空白处右键：菜单里应当有「页面设置…」，并且能改画布范围
    QStringList actions;
    QTimer::singleShot(200, [&actions] {
        auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
        if (!menu)
            return;
        for (QAction* action : menu->actions())
            actions << action->text();
        menu->close();
    });
    QTest::mouseClick(view->viewport(), Qt::RightButton, Qt::NoModifier,
                      view->viewport()->rect().center());
    settle();

    QVERIFY2(!actions.isEmpty(), "右键菜单没弹出来");
    bool found = false;
    for (const QString& text : actions)
        if (text.contains(QStringLiteral("页面设置")))
            found = true;
    QVERIFY2(found, qPrintable(QStringLiteral("菜单里没有页面设置：") + actions.join(QLatin1Char('|'))));

    // 换一张纸：画布范围跟着变
    PageSetup page = scene->pageSetup();
    page.size = PaperSize::A3;
    page.landscape = true;
    scene->setPageSetup(page);
    settle();
    QCOMPARE(qRound(scene->sceneRect().width()), qRound(420.0 * 96.0 / 25.4));
    QCOMPARE(qRound(scene->sceneRect().height()), qRound(297.0 * 96.0 / 25.4));
}


void UiEditorTest::pageDrawsNothingOutsideTheSheet()
{
    // 网格只能画在纸上。横线的循环曾经按「整个可视区域」收边，于是纸下面
    // 会拉出一条条横线，看着像纸外多了一块网格 —— 这条用例守住它。
    SchematicScene scene;
    PageSetup page;
    page.size = PaperSize::A4;
    page.landscape = true;
    scene.setPageSetup(page);

    const QRectF sheet = scene.sceneRect();
    QVERIFY(sheet.isValid());

    // 渲染一块比纸大很多的区域：纸下面也画进来
    const QRectF area(sheet.left() - 30.0, sheet.top() - 30.0,
                      sheet.width() + 60.0, sheet.height() + 300.0);
    QImage image(int(area.width()), int(area.height()), QImage::Format_ARGB32);
    image.fill(Theme::canvas());
    QPainter painter(&image);
    scene.render(&painter, QRectF(0, 0, image.width(), image.height()), area);
    painter.end();

    // 纸底以下（留 6 px 给虚线边框）不该有任何东西
    const QColor background = Theme::canvas();
    const int y0 = int(sheet.bottom() - area.top()) + 6;
    int stray = 0;
    for (int y = y0; y < image.height() - 2; ++y)
        for (int x = 2; x < image.width() - 2; ++x)
            if (image.pixelColor(x, y) != background)
                ++stray;
    QVERIFY2(stray == 0, qPrintable(QStringLiteral("纸外有 %1 个非背景像素").arg(stray)));

    // 图框外面那一圈留白也不该有网格：纸边往里 1~4 mm（外框在 5 mm 处）
    const double mm = PageSetup::pixelsPerMm();
    const int left = int(sheet.left() - area.left() + 1.0 * mm);
    const int right = int(sheet.left() - area.left() + 4.0 * mm);
    const int top = int(sheet.top() - area.top() + 1.0 * mm);
    const int bottom = int(sheet.bottom() - area.top() - 1.0 * mm);
    int gridInMargin = 0;
    for (int y = top; y <= bottom; ++y)
        for (int x = left; x <= right; ++x)
            if (image.pixelColor(x, y) != background)
                ++gridInMargin;
    QVERIFY2(gridInMargin == 0,
             qPrintable(QStringLiteral("图框外的留白里有 %1 个网格像素").arg(gridInMargin)));
}


void UiEditorTest::pdfExportFitsTheSheet()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* rcExample = nullptr;
    for (QAction* action : window.findChildren<QAction*>())
        if (action->text().contains(QStringLiteral("RC 充电")))
            rcExample = action;
    QVERIFY(rcExample);
    rcExample->trigger();
    settle();

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("sheet.pdf"));

    QVERIFY2(window.exportSchematicPdf(path), "PDF 导出失败");

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray data = file.readAll();
    file.close();

    // 是个像样的 PDF：对得上文件头，也有实打实的页内容
    QVERIFY2(data.startsWith("%PDF-"), "导出结果不是 PDF");
    QVERIFY2(data.size() > 10000,
             qPrintable(QStringLiteral("PDF 只有 %1 字节，像是空页").arg(data.size())));

    // 导出不该动文档状态：路径还是空的、也不算「已修改」
    QVERIFY(!window.isWindowModified());
}


void UiEditorTest::printRendersTheSheet()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* rcExample = nullptr;
    QAction* printAction = nullptr;
    bool hasPreviewCommand = false;
    for (QAction* action : window.findChildren<QAction*>()) {
        const QString text = QString(action->text()).remove(QLatin1Char('&'));
        if (text.contains(QStringLiteral("RC 充电")))
            rcExample = action;
        else if (text.contains(QStringLiteral("打印")) && text.contains(QStringLiteral("预览")))
            hasPreviewCommand = true;
        else if (text.contains(QStringLiteral("打印")))
            printAction = action;
    }
    QVERIFY(rcExample);
    QVERIFY2(printAction, "文件菜单里应当有「打印」");
    // 预览已经并进打印对话框（右边那一半），不再单开一条命令
    QVERIFY2(!hasPreviewCommand, "文件菜单里不该再有单独的「打印预览」");
    QCOMPARE(printAction->shortcut(), QKeySequence(QKeySequence::Print));

    rcExample->trigger();
    settle();

    auto* scene = currentScene(window);
    QVERIFY(scene);

    // 打印走的是「整张纸」的位图：尺寸等于纸张毫米数按 300 dpi 换算
    const QSizeF mm = scene->pageSetup().sizeMm();
    const QImage sheet = window.renderSheetImage();
    QVERIFY(!sheet.isNull());
    QCOMPARE(sheet.width(), int(std::lround(mm.width() * 300 / 25.4)));
    QCOMPARE(sheet.height(), int(std::lround(mm.height() * 300 / 25.4)));

    // 纸是白的，图上有内容：抽查中间那块不该全是纯白
    bool hasInk = false;
    for (int y = sheet.height() / 4; y < sheet.height() * 3 / 4 && !hasInk; y += 7)
        for (int x = sheet.width() / 4; x < sheet.width() * 3 / 4; x += 7)
            if (sheet.pixelColor(x, y) != QColor(Qt::white)) { hasInk = true; break; }
    QVERIFY2(hasInk, "打印用的位图是空白的");
}


void UiEditorTest::printPlanSplitsAndFitsCorrectly()
{
    // A4 横向：纸 297×210、可打印区 288.6×201.6（打印机每边约 4.2 mm），位图 300 dpi
    const QSizeF image(3508.0, 2480.0);          // A4 @300dpi
    const QSizeF page(14031.0, 9933.0);          // A4 @1200dpi
    const QSizeF printable(13699.0, 9582.0);
    const double exact = 1200.0 / 300.0;

    // ① 纸 = 图纸：适应图纸与 1:1 必须是同一种方案（一页、同一位置、同一比例）
    const PrintPlan fit = planPrint(image, page, printable, 0, exact);
    const PrintPlan one = planPrint(image, page, printable, 1, exact);
    QCOMPARE(fit.pages.size(), 1);
    QCOMPARE(one.pages.size(), 1);
    QCOMPARE(fit.scale, one.scale);
    QCOMPARE(fit.pages.first().dst, one.pages.first().dst);
    QCOMPARE(fit.pages.first().dst.topLeft(), QPointF(0.0, 0.0));

    // ② A3 图纸（420×297）打 A4：适应图纸缩到一页，1:1 分成多页
    const QSizeF a3Image(4961.0, 3508.0);
    const PrintPlan a3Fit = planPrint(a3Image, page, printable, 0, exact);
    const PrintPlan a3One = planPrint(a3Image, page, printable, 1, exact);
    QCOMPARE(a3Fit.pages.size(), 1);
    QVERIFY2(a3Fit.scale < exact, "适应图纸应当缩小");
    QVERIFY2(a3One.pages.size() > 1,
             qPrintable(QStringLiteral("1:1 应当分页，实际 %1 页").arg(a3One.pages.size())));

    // ③ 分页要无缝：相邻两页的落笔位置正好差一个可打印区宽度
    //    （差应该由「可打印区」决定，用整页的话页间会漏一条）
    if (a3One.pages.size() >= 2) {
        const qreal step = a3One.pages.at(1).dst.left() - a3One.pages.at(0).dst.left();
        QCOMPARE(step, -printable.width());
    }

    // ④ 自定义 50%：图纸与纸张相同时只有一页
    const PrintPlan half = planPrint(image, page, printable, 2, exact, 50.0);
    QCOMPARE(half.pages.size(), 1);
    QVERIFY(half.scale < one.scale);

    // ⑤ A4 图纸按 1:1 打在 A3 纸上：一页，并且**居中**（以前摆在可打印区左上角）
    const QSizeF a3Page(19843.0, 14033.0);      // A3 @1200dpi
    const QSizeF a3Printable(19484.0, 13642.0);
    const PrintPlan a4OnA3 = planPrint(image, a3Page, a3Printable, 1, exact);
    QCOMPARE(a4OnA3.pages.size(), 1);
    const QRectF placed = a4OnA3.pages.first().dst;
    QCOMPARE(placed.size(), QSizeF(image.width() * exact, image.height() * exact));
    // 左右、上下的留白要相等
    QVERIFY2(std::abs(placed.left() - (a3Page.width() - placed.width() - placed.left())) < 1.0,
             qPrintable(QStringLiteral("左右留白不等：左 %1").arg(placed.left())));
    QVERIFY2(std::abs(placed.top() - (a3Page.height() - placed.height() - placed.top())) < 1.0,
             qPrintable(QStringLiteral("上下留白不等：上 %1").arg(placed.top())));
}


void UiEditorTest::printGrayscaleHasNoColour()
{
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* example = nullptr;
    for (QAction* action : window.findChildren<QAction*>())
        if (QString(action->text()).remove(QLatin1Char('&'))
                .contains(QStringLiteral("RC 充电")))
            example = action;
    QVERIFY(example);
    example->trigger();
    settle();

    PrintOptions options;
    const QImage color = window.sheetImageForPrint(options);
    QVERIFY(!color.isNull());

    // 彩色图里应该有蓝色（导线），否则这个用例证明不了什么
    bool hasColour = false;
    for (int y = 0; y < color.height() && !hasColour; y += 3)
        for (int x = 0; x < color.width(); x += 3) {
            const QColor c = color.pixelColor(x, y);
            if (c.red() != c.green() || c.green() != c.blue()) {
                hasColour = true;
                break;
            }
        }
    QVERIFY2(hasColour, "彩色出图里找不到彩色，用例前提不成立");

    // 黑白：整张图必须是灰的
    options.grayscale = true;
    const QImage gray = window.sheetImageForPrint(options);
    QVERIFY(!gray.isNull());
    QCOMPARE(gray.size(), color.size());
    int colored = 0;
    for (int y = 0; y < gray.height(); y += 3)
        for (int x = 0; x < gray.width(); x += 3) {
            const QColor c = gray.pixelColor(x, y);
            if (c.red() != c.green() || c.green() != c.blue())
                ++colored;
        }
    QCOMPARE(colored, 0);
}

void UiEditorTest::draggingAComponentDoesNotPullUnrelatedWires()
{
    // 拖动元件时，只有「一开始就接着它的引脚」的导线才跟着走。
    // 早先是每步重新判断「有没有导线顶点压在引脚上」，于是元件扫过一根线时
    // 那根线的顶点会被临时认领、被一路拖走 —— 看起来就是「线被吸过来了」。
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);
    auto* view = currentView(window);
    auto* scene = currentScene(window);
    QVERIFY(view && scene);

    // 一根与元件无关的悬空竖线，自由端正好在元件拖过去要经过的位置
    WireItem* wire = scene->addWire({QPointF(400.0, 600.0), QPointF(400.0, 400.0)});
    QVERIFY(wire);
    ComponentItem* resistor = scene->placeComponent(ComponentType::Resistor, QPointF(430.0, 340.0));
    QVERIFY(resistor);
    scene->clearSelection();
    resistor->setSelected(true);
    settle();

    const QVector<QPointF> before = wire->scenePoints();

    // 往下拖：中途引脚正好压过导线自由端 (400,400)
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(QPointF(430.0, 340.0)));
    for (int y = 360; y <= 520; y += 20) {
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
    for (int i = 0; i < before.size(); ++i) {
        QVERIFY2(QLineF(before.at(i), after.at(i)).length() <= 0.5,
                 qPrintable(QStringLiteral("导线第 %1 个点被拖动了").arg(i)));
    }
}


void UiEditorTest::escCancelsWireThroughTheAction()
{
    // Esc 现在是可改键的动作（「取消 / 取消选择」），不再是画布里写死的按键
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* cancel = window.findChild<QAction*>(QStringLiteral("actCancel"));
    QVERIFY(cancel);
    QCOMPARE(cancel->shortcut(), QKeySequence(Qt::Key_Escape));

    auto* view = currentView(window);
    QVERIFY(view);
    view->setTool(SchematicView::Tool::Wire);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Wire);

    // 连线模式下按 Esc：取消连线并回到选择工具
    view->setFocus();
    settle();
    QTest::keyClick(view, Qt::Key_Escape);
    settle();
    QCOMPARE(view->tool(), SchematicView::Tool::Select);

    // 选择模式下按 Esc：取消选择
    auto* scene = currentScene(window);
    QVERIFY(scene);
    ComponentItem* item = scene->placeComponent(ComponentType::Resistor, QPointF(300.0, 300.0));
    QVERIFY(item);
    item->setSelected(true);
    settle();
    QVERIFY(!scene->selectedItems().isEmpty());
    QTest::keyClick(view, Qt::Key_Escape);
    settle();
    QVERIFY2(scene->selectedItems().isEmpty(), "Esc 应当取消选择");
}


void UiEditorTest::potentiometerSliderChangesWiper()
{
    // 电位器符号下方有一根滑臂条：点一下、拖一下就能改百分比，
    // 而且不会把元件本身拖走
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    QAction* newAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text().startsWith(QStringLiteral("新建")))
            newAction = action;
    }
    QVERIFY(newAction);
    newAction->trigger();
    settle();

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    ComponentItem* pot = scene->placeComponent(ComponentType::Potentiometer, QPointF(200, 200));
    QVERIFY(pot);
    settle();
    QCOMPARE(pot->component().wiper, 0.5);
    const QPointF origin = pot->pos();

    // 点滑臂条 3/4 处（滑臂条在符号下方 y≈36，x = +10）
    const QPointF spot = origin + QPointF(10.0, 36.0);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(spot));
    settle();
    QVERIFY2(std::abs(pot->component().wiper - 0.75) < 0.05,
             qPrintable(QStringLiteral("点击后滑臂 %1").arg(pot->component().wiper)));

    // 拖到最左端
    QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->mapFromScene(origin + QPointF(-18.0, 36.0)));
    QTest::mouseMove(view->viewport(), view->mapFromScene(origin + QPointF(-40.0, 36.0)));
    QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                        view->mapFromScene(origin + QPointF(-40.0, 36.0)));
    settle();
    QCOMPARE(pot->component().wiper, 0.0);
    QCOMPARE(pot->pos(), origin);   // 元件本身没被拖走
}


void UiEditorTest::selectedTextBoxUsesSelectionColour()
{
    // 选中后文本框要和矩形 / 圆一样变成选中色；就地编辑时也一样是选中色，
    // 但不能糊成一整块实心色 —— 那样一个字都看不见
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = currentScene(window);
    QVERIFY(scene);

    auto* text = scene->addText(QPointF(100, 100), QStringLiteral("文字"));
    QVERIFY(text);
    text->endEditing();
    settle();

    const QColor target = Theme::selected();
    const auto render = [&] {
        settle();
        QImage image(240, 140, QImage::Format_ARGB32);
        image.fill(Qt::white);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF box = text->sceneBoundingRect().adjusted(-10, -10, 10, 10);
        scene->render(&painter, QRectF(0, 0, image.width(), image.height()), box);
        painter.end();
        return image;
    };
    const auto countNear = [&](const QImage& image, const QColor& want) {
        int n = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                if (std::abs(c.red() - want.red()) < 40
                    && std::abs(c.green() - want.green()) < 40
                    && std::abs(c.blue() - want.blue()) < 40) {
                    ++n;
                }
            }
        }
        return n;
    };

    // 未选中：不是选中色
    text->setSelected(false);
    const int plain = countNear(render(), target);

    // 选中：明显是选中色
    text->setSelected(true);
    const int highlighted = countNear(render(), target);
    QVERIFY2(highlighted > plain + 20,
             qPrintable(QStringLiteral("选中前 %1 个选中色像素，选中后 %2 个")
                            .arg(plain).arg(highlighted)));

    // 就地编辑：仍然是选中色（不能退回原来的颜色），而且是橙底白字
    text->beginEditing();
    const QImage editingImage = render();
    text->endEditing();
    const int editing = countNear(editingImage, target);
    QVERIFY2(editing > plain + 20,
             qPrintable(QStringLiteral("编辑时只有 %1 个选中色像素（未选中 %2 个）")
                            .arg(editing).arg(plain)));

    // 选中（不编辑）时也要有虚线框：颜色跟选中色走，和编辑时一致
    {
        const QImage framed = render();
        // 框画在文字外框上，四条边各取中点，附近应当有选中色的像素
        const QRectF box = text->sceneBoundingRect();
        Q_UNUSED(box);
        int edge = 0;
        for (int x = 0; x < framed.width(); ++x) {
            const QColor c = framed.pixelColor(x, framed.height() / 2);
            if (std::abs(c.red() - target.red()) < 60
                && std::abs(c.green() - target.green()) < 60
                && std::abs(c.blue() - target.blue()) < 60) {
                ++edge;
            }
        }
        QVERIFY2(edge > 0, "选中（不编辑）时没有画出边框");
    }

    // 橙色底上要透出白字 —— 整块实心的话一个字也看不见
    int left = editingImage.width(), right = -1, top = editingImage.height(), bottom = -1;
    for (int y = 0; y < editingImage.height(); ++y) {
        for (int x = 0; x < editingImage.width(); ++x) {
            const QColor c = editingImage.pixelColor(x, y);
            const bool orange = std::abs(c.red() - target.red()) < 40
                && std::abs(c.green() - target.green()) < 40
                && std::abs(c.blue() - target.blue()) < 40;
            if (!orange)
                continue;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    }
    QVERIFY(right > left && bottom > top);
    int whiteInside = 0;
    for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            const QColor c = editingImage.pixelColor(x, y);
            if (c.red() > 240 && c.green() > 240 && c.blue() > 240)
                ++whiteInside;
        }
    }
    QVERIFY2(whiteInside > 20,
             qPrintable(QStringLiteral("橙底上只有 %1 个白字像素，字被盖住了").arg(whiteInside)));
}


void UiEditorTest::selectedComponentValueUsesSelectionColour()
{
    // 选中元件时，位号和数值要一个颜色 —— 原来位号变橙、数值还是灰的，看着像半选中
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = currentScene(window);
    QVERIFY(scene);

    auto* item = scene->placeComponent(ComponentType::Resistor, QPointF(200, 200));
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

    const auto toImage = [&](const QRectF& sceneRect) {
        const double sx = image.width() / source.width();
        const double sy = image.height() / source.height();
        return QRectF((sceneRect.left() - source.left()) * sx,
                      (sceneRect.top() - source.top()) * sy,
                      sceneRect.width() * sx, sceneRect.height() * sy);
    };

    // 细体字的笔画是抗锯齿的，别要求纯色：数一数「更像选中色」还是「更像常规文字色」
    const QColor plainText = Theme::textSecondary();
    const auto closerToSelection = [&](const QRectF& where) {
        int orange = 0, grey = 0;
        for (int y = int(where.top()); y < int(where.bottom()); ++y) {
            for (int x = int(where.left()); x < int(where.right()); ++x) {
                if (x < 0 || y < 0 || x >= image.width() || y >= image.height())
                    continue;
                const QColor c = image.pixelColor(x, y);
                if (c.red() > 245 && c.green() > 245 && c.blue() > 245)
                    continue;   // 底
                const auto distance = [&](const QColor& a) {
                    return std::hypot(std::hypot(c.red() - a.red(), c.green() - a.green()),
                                      c.blue() - a.blue());
                };
                if (distance(target) < distance(plainText))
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
    auto* ground = scene->placeComponent(ComponentType::Ground, QPointF(200, 400));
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
    for (int y = 0; y < groundImage.height(); ++y) {
        for (int x = 0; x < groundImage.width(); ++x) {
            const QColor c = groundImage.pixelColor(x, y);
            if (c.red() > 245 && c.green() > 245 && c.blue() > 245)
                continue;
            const auto distance = [&](const QColor& a) {
                return std::hypot(std::hypot(c.red() - a.red(), c.green() - a.green()),
                                  c.blue() - a.blue());
            };
            if (distance(target) < distance(plainText))
                ++orange;
            else
                ++grey;
        }
    }
    QVERIFY2(orange > grey,
             qPrintable(QStringLiteral("接地：选中色 %1 / 常规色 %2").arg(orange).arg(grey)));
}


void UiEditorTest::selectedWireColoursItsJunction()
{
    // 交点画在导线上面，选中导线时它也得跟着变橙，否则中间留一个蓝点
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = currentScene(window);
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
        for (int dy = -6; dy <= 6; ++dy) {
            for (int dx = -6; dx <= 6; ++dx) {
                const int x = cx + dx, y = cy + dy;
                if (x < 0 || y < 0 || x >= image.width() || y >= image.height())
                    continue;
                const QColor c = image.pixelColor(x, y);
                if (c.lightness() < darkest.lightness())
                    darkest = c;
            }
        }
        return darkest;
    };

    const QColor plain = junctionColour();
    const auto distance = [](const QColor& a, const QColor& b) {
        return std::hypot(std::hypot(a.red() - b.red(), a.green() - b.green()),
                          a.blue() - b.blue());
    };
    QVERIFY2(distance(plain, wire) < distance(plain, selected),
             qPrintable(QStringLiteral("没选中时交点颜色 %1 不该像选中色").arg(plain.name())));

    for (QGraphicsItem* item : scene->items())
        if (item->type() == WireItem::Type)
            item->setSelected(true);

    const QColor highlighted = junctionColour();
    QVERIFY2(distance(highlighted, selected) < distance(highlighted, wire),
             qPrintable(QStringLiteral("选中后交点颜色还是 %1").arg(highlighted.name())));
}


void UiEditorTest::drawingToolKeepsCrosshairOverShapes()
{
    // 用矩形工具在一个已有矩形上再画一个时，鼠标不能变回箭头 ——
    // 那样看着像工具被取消了
    MainWindow window;
    window.resize(1200, 800);
    window.show();
    waitShown(window);

    auto* scene = currentScene(window);
    auto* view = currentView(window);
    QVERIFY(scene && view);

    scene->addShape(ShapeNote::Kind::Rect, QPointF(100, 100), QPointF(260, 200));
    settle();

    // 选中工具：悬停在已有图形上，光标是箭头（可以拖）
    view->setTool(SchematicView::Tool::Select);
    settle();
    const QPoint onShape = view->mapFromScene(QPointF(180, 150));
    QTest::mouseMove(view->viewport(), onShape);
    settle();
    QCOMPARE(view->viewport()->cursor().shape(), Qt::ArrowCursor);

    // 换成矩形工具：同一个位置，光标必须是十字
    view->setTool(SchematicView::Tool::Rect);
    settle();
    QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

    // 鼠标划过已有图形之后仍然是十字
    QTest::mouseMove(view->viewport(), onShape);
    QTest::mouseMove(view->viewport(), view->mapFromScene(QPointF(200, 160)));
    settle();
    QCOMPARE(view->viewport()->cursor().shape(), Qt::CrossCursor);

    view->setTool(SchematicView::Tool::Select);
    settle();
}

#include "test_ui_editor.moc"
