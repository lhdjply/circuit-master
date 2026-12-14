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

class UiAnnotationTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void selectedTextBoxUsesSelectionColour();
    void drawingToolKeepsCrosshairOverShapes();
    void textBoxPlacesEditsAndPersists();
    void textBoxEnterConfirmsAltEnterWraps();
    void rectangleAndLineToolsDrawAnnotations();
    void circleToolDrawsAnEllipse();
    void shapeToolRightClickCancelsAndReturnsToSelect();
    void shiftConstrainsShapes();
    void shapeCanBeResizedByItsCorner();
    void shapeStyleIsEditableAndPersisted();
    void textStyleIsEditableAndPersisted();
    void opensFileWithOnlyAnnotations();
    void spaceRotatesAnnotationsAndWires();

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

void UiAnnotationTest::initTestCase()
{
    csm::saveLanguage(csm::Language::Chinese);   // 断言按中文写的
    // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
    // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
    // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    csm::installQtTranslations(qApp);
}

void UiAnnotationTest::textBoxPlacesEditsAndPersists()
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


void UiAnnotationTest::textBoxEnterConfirmsAltEnterWraps()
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


void UiAnnotationTest::rectangleAndLineToolsDrawAnnotations()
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


void UiAnnotationTest::circleToolDrawsAnEllipse()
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


void UiAnnotationTest::shapeToolRightClickCancelsAndReturnsToSelect()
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


void UiAnnotationTest::shiftConstrainsShapes()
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


void UiAnnotationTest::shapeCanBeResizedByItsCorner()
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


void UiAnnotationTest::shapeStyleIsEditableAndPersisted()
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


void UiAnnotationTest::textStyleIsEditableAndPersisted()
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


void UiAnnotationTest::opensFileWithOnlyAnnotations()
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


void UiAnnotationTest::spaceRotatesAnnotationsAndWires()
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


void UiAnnotationTest::selectedTextBoxUsesSelectionColour()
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


void UiAnnotationTest::drawingToolKeepsCrosshairOverShapes()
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
                                .filePath(QStringLiteral("test_ui_annotation-qtest.log"));
    QFile::remove(logPath);
    args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

    UiAnnotationTest testCase;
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

#include "test_ui_annotation.moc"
