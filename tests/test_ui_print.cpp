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

class UiPrintTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void openingAFileFitsThePage();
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

void UiPrintTest::initTestCase()
{
    csm::saveLanguage(csm::Language::Chinese);   // 断言按中文写的
    // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
    // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
    // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    csm::installQtTranslations(qApp);
}

void UiPrintTest::openingAFileFitsThePage()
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




void UiPrintTest::emptyCanvasMenuHasPageSetup()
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


void UiPrintTest::pageDrawsNothingOutsideTheSheet()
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


void UiPrintTest::pdfExportFitsTheSheet()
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


void UiPrintTest::printRendersTheSheet()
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


void UiPrintTest::printPlanSplitsAndFitsCorrectly()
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


void UiPrintTest::printGrayscaleHasNoColour()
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
                                .filePath(QStringLiteral("test_ui_print-qtest.log"));
    QFile::remove(logPath);
    args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

    UiPrintTest testCase;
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

#include "test_ui_print.moc"
