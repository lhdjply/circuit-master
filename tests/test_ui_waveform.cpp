#include "core/Circuit.h"
#include "core/Netlist.h"
#include "csm_platform.h"
#include "csm_version.h"
#include "ui/ComponentItem.h"
#include "core/Language.h"
#include "ui/I18n.h"
#include "ui/MainWindow.h"
#include "ui/MultimeterWindow.h"
#include "ui/PropertyPanel.h"
#include "ui/SchematicScene.h"
#include "ui/SchematicView.h"
#include "ui/Symbols.h"
#include "ui/UpdateDialog.h"
#include "ui/WaveformWindow.h"
#include "ui/WireItem.h"

#include <QAbstractAxis>
#include <QAction>
#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGraphicsEllipseItem>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QLineSeries>
#include <QListWidget>
#include <QMimeData>
#include <QPushButton>
#include <QTabWidget>
#include <QTest>
#include <QValueAxis>
#include <QWidget>
#include <cmath>
#include <cstdio>

using namespace csm;

class UiWaveformTest : public QObject
{
    Q_OBJECT

  private slots:
    void initTestCase();
    void yAxisAlwaysCoversTheData();
    void meterIsNotListedInWaveformMonitor();
    void measureProbeIsNotListedInWaveforms();
    void waveformCsvUnitsFollowData();
    void liveExportButtonsEnabledOnlyWhenPaused();
    void currentProbeLabelMatchesAxisUnit();
    void voltageProbeLabelMatchesAxisUnit();
    void liveAxesUseDivUnits();
    void waveformHoverShowsCoordinates();
    void liveScopeKeepsManualScale();
    void autoScaleAlsoPicksTimeBase();
    void changingTimeBaseKeepsVoltageScale();
    void autoScaleLivesInTheLiveScope();
    void liveScopeKeepsSwitchingAtLargeTimeBase();
    void liveScopeWorksWithReferenceGround();
    void liveScopeShowsDifferentialProbe();
    void constantSignalKeepsUsableAxis();
    void scopeScalesAreRemembered();
    void analysisFieldsFollowFile();
    void liveScopePicksUsableRange();
    void liveStepRespectsStaticMaxStep();
    void liveScopeFromMenu();
    void captureAcSweep();
    void captureDiodeRectifier();
    void captureOpAmp();
    void fourierAnalysisPlotsFrequencySpectrum();

  private:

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

    static QTabWidget * waveTabs(MainWindow & window)
    {
      for(QTabWidget * tabs : window.findChildren<QTabWidget * >()) {
        if(tabs->count() == 2 && tabs->tabText(0) == QStringLiteral("静态波形"))
          return tabs;
      }
      return nullptr;
    }

    static void openMonitor(MainWindow & window, int tab)
    {
      for(QAction * action : window.findChildren<QAction * >()) {
        if(action->text() == QStringLiteral("波形监控")) {
          // 可勾选动作：setChecked 会触发 toggled，不要再 trigger 一次
          action->setChecked(true);
          settle();
          break;
        }
      }
      QTabWidget * tabs = waveTabs(window);
      if(!tabs)
        QFAIL("找不到波形监控面板");
      tabs->setCurrentIndex(tab);
      settle();
    }

    static void openStaticWave(MainWindow & window)
    {
      openMonitor(window, 0);
    }

    static WaveformWindow * plotPanel(MainWindow & window)
    {
      QTabWidget * tabs = waveTabs(window);
      return tabs ? qobject_cast<WaveformWindow *>(tabs->widget(0)) : nullptr;
    }

    static WaveformWindow * livePanel(MainWindow & window)
    {
      QTabWidget * tabs = waveTabs(window);
      return tabs ? qobject_cast<WaveformWindow *>(tabs->widget(1)) : nullptr;
    }

    static WaveformWindow * waitWaveWindow(MainWindow & window, int timeoutMs = 5000)
    {
      QElapsedTimer timer;
      timer.start();
      WaveformWindow * wave = nullptr;
      while(timer.elapsed() < timeoutMs) {
        wave = plotPanel(window);
        if(wave && wave->isVisible())
          break;
        QTest::qWait(5); // 只睡 5ms 并处理事件，条件一满足立刻返回
      }
      settle();
      return (wave && wave->isVisible()) ? wave : nullptr;
    }
};

void UiWaveformTest::initTestCase()
{
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言按中文写的
  // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
  // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
  // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::setvbuf(stderr, nullptr, _IONBF, 0);
  csm::installQtTranslations(qApp);
}

void UiWaveformTest::yAxisAlwaysCoversTheData()
{
  // applyFixedTicks 先按范围/6 取漂亮步长、再定上下限。以前上限写成
  // 「下限 + 步长×6」，不保证装得下数据：-891…587 mV 会得到 -1000…500 mV，
  // 波峰超出 500 的部分被图表裁平，看起来像「幅值不对」。
  // 现在上下限各自向外取整到刻度线，数据必须完整落在轴范围内。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  // 方波源 + 一级 RC（τ 与半周期同量级，波形会有明显的非对称峰谷）
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.enumRef<SourceFunction>("function") = SourceFunction::Pulse;
  src.number("pulseV1") = 0.0;
  src.number("pulseV2") = 3.3;
  src.number("pulsePeriod") = 0.001;
  src.number("pulseWidth") = 0.0005;
  source->setComponent(src);

  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r = resistor->component();
  r.number("value") = 5100.0;
  resistor->setComponent(r);

  auto * cap = scene->placeComponent(ComponentType::Capacitor, QPointF(250, 350));
  cap->setRotationAngle(270);
  Component cc = cap->component();
  cc.number("value") = 10e-6;
  cap->setComponent(cc);

  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 200));
  QVERIFY(probe);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 420));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200)});
  scene->addWire({QPointF(250, 230), QPointF(250, 320)});
  scene->addWire({QPointF(100, 330), QPointF(100, 420)});
  scene->addWire({QPointF(250, 380), QPointF(250, 420), QPointF(100, 420)});
  settle();

  window.runSimulation();
  settle();
  QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"));
  QVERIFY(monitor);
  monitor->setChecked(true);
  settle();
  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  tabs->setCurrentIndex(0);
  settle();

  auto * plot = qobject_cast<WaveformWindow *>(tabs->widget(0));
  QVERIFY(plot);
  auto * view = plot->findChild<QChartView *>();
  QChart * chart = view ? view->chart() : nullptr;
  QVERIFY(chart);

  // 数据范围（图内单位已乘工程倍率，与轴一致，可直接比较）
  double lo = std::numeric_limits<double>::max();
  double hi = -std::numeric_limits<double>::max();
  const QList<QAbstractSeries *> seriesList = chart->series();
  QVERIFY2(!seriesList.isEmpty(), "应当画出了波形");
  for(QAbstractSeries * series : seriesList) {
    auto * line = qobject_cast<QLineSeries *>(series);
    if(!line)
      continue;
    for(int i = 0; i < line->count(); ++i) {
      const double v = line->at(i).y();
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
  }
  QVERIFY2(hi > lo, "波形应当有起伏");

  for(QAbstractAxis * axis : chart->axes()) {
    auto * value = qobject_cast<QValueAxis *>(axis);
    if(!value)
      continue;
    if(axis->alignment() != Qt::AlignLeft && axis->alignment() != Qt::AlignRight)
      continue;
    QVERIFY2(value->min() <= lo + std::abs(lo) * 1e-9,
             qPrintable(QStringLiteral("轴下限 %1 高于数据 %2")
                        .arg(value->min())
                        .arg(lo)));
    QVERIFY2(value->max() >= hi - std::abs(hi) * 1e-9,
             qPrintable(QStringLiteral("轴上限 %1 低于数据 %2（波峰被裁掉）")
                        .arg(value->max())
                        .arg(hi)));
  }
}

void UiWaveformTest::meterIsNotListedInWaveformMonitor()
{
  // 波形页只列电压测试点（TP）与电流测试点（IP）。万用表的读数交给它自己的
  // 七段码窗口，不进波形列表 —— 否则一个 10 MΩ 内阻的支路混在时域曲线上，
  // 既占地方又容易被误读。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 10.0;
  source->setComponent(src);

  scene->placeComponent(ComponentType::Resistor, QPointF(300, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(300, 120));   // TP1
  scene->placeComponent(ComponentType::Multimeter, QPointF(300, 360));
  scene->placeComponent(ComponentType::Ground, QPointF(100, 500));

  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(270, 200)});
  scene->addWire({QPointF(300, 150), QPointF(300, 200)});           // TP1 引脚接到 R1 左
  scene->addWire({QPointF(270, 200), QPointF(270, 360)});           // 表 +
  scene->addWire({QPointF(330, 200), QPointF(330, 460), QPointF(100, 460), QPointF(100, 500)});
  scene->addWire({QPointF(100, 330), QPointF(100, 500)});
  settle();

  window.runSimulation();
  settle();
  openMonitor(window, 0);
  settle();

  auto * plot = plotPanel(window);
  QVERIFY(plot);
  auto * list = plot->findChild<QListWidget *>();
  QVERIFY(list);
  QVERIFY2(list->count() > 0, "波形页应当有信号");

  bool hasProbe = false;
  bool hasTypedLabel = false;
  for(int i = 0; i < list->count(); ++i) {
    const QString text = list->item(i)->text();
    QVERIFY2(!text.contains(QStringLiteral("XMM")),
             qPrintable(QStringLiteral("万用表不该出现在波形页：%1").arg(text)));
    if(text.contains(QStringLiteral("TP1")))
      hasProbe = true;
    if(text == QStringLiteral("TP1 [电压(V)]"))
      hasTypedLabel = true;
  }
  QVERIFY2(hasProbe, "电压测试点应当出现在波形页");
  QVERIFY2(hasTypedLabel, "测试点标签应当显示类型和单位，而不是节点号");
}

void UiWaveformTest::measureProbeIsNotListedInWaveforms()
{
  // 测量探针的读数由它自己的读数框显示，不应该混进静态 / 动态波形列表。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);
  scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(400, 200));       // TP1
  auto * measure = scene->placeComponent(ComponentType::MeasureProbe, QPointF(400, 300));
  QVERIFY(measure);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));

  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(330, 200), QPointF(330, 400), QPointF(100, 400)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  scene->addWire({QPointF(400, 200), QPointF(400, 100), QPointF(220, 100), QPointF(220, 200)});
  scene->addWire({QPointF(400, 300), QPointF(220, 300), QPointF(220, 200)});
  settle();

  const QString measureRef = measure->component().text("refdes");
  QVERIFY(!measureRef.isEmpty());

  window.runSimulation();
  settle();

  openMonitor(window, 0);
  settle();
  auto * plot = plotPanel(window);
  QVERIFY(plot);
  auto * staticList = plot->findChild<QListWidget *>();
  QVERIFY(staticList);
  bool staticHasProbe = false;
  bool staticHasTypedLabel = false;
  for(int i = 0; i < staticList->count(); ++i) {
    const QString text = staticList->item(i)->text();
    QVERIFY2(!text.contains(measureRef),
             qPrintable(QStringLiteral("测量探针不该出现在静态波形：%1").arg(text)));
    if(text.contains(QStringLiteral("TP1")))
      staticHasProbe = true;
    if(text == QStringLiteral("TP1 [电压(V)]"))
      staticHasTypedLabel = true;
  }
  QVERIFY2(staticHasProbe, "电压测试点应当出现在静态波形");
  QVERIFY2(staticHasTypedLabel, "静态波形标签应当显示类型和单位");

  openMonitor(window, 1);
  settle();
  auto * live = livePanel(window);
  QVERIFY(live);
  QTRY_VERIFY_WITH_TIMEOUT(live->isLive(), 20000);
  auto * liveList = live->findChild<QListWidget *>();
  QVERIFY(liveList);
  bool liveHasProbe = false;
  bool liveHasTypedLabel = false;
  for(int i = 0; i < liveList->count(); ++i) {
    const QString text = liveList->item(i)->text();
    QVERIFY2(!text.contains(measureRef),
             qPrintable(QStringLiteral("测量探针不该出现在动态波形：%1").arg(text)));
    if(text.contains(QStringLiteral("TP1")))
      liveHasProbe = true;
    if(text == QStringLiteral("TP1 [电压(V)]"))
      liveHasTypedLabel = true;
  }
  QVERIFY2(liveHasProbe, "电压测试点应当出现在动态波形");
  QVERIFY2(liveHasTypedLabel, "动态波形标签应当显示类型和单位");
}

void UiWaveformTest::waveformCsvUnitsFollowData()
{
  // 瞬态时间：按数据范围自动选 µs / ms，列名和 x 值同步换算
  {
    SimulationResult result;
    result.kind = AnalysisKind::Transient;
    Signal a;
    a.name = QStringLiteral("TP1 [电压(V)]");
    a.x = {0.0, 1e-5, 2e-5, 1.3e-4};
    a.y = {0.0, 5.0, 5.0, 5.0};
    Signal b;
    b.name = QStringLiteral("TP2 [电压(V)]");
    b.x = a.x;
    b.y = {0.0, 0.05, 0.05, 0.05};
    result.waves = {a, b};

    const QString csv = waveformCsv(result, {0, 1});
    const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    QCOMPARE(lines.size(), 5);
    QCOMPARE(lines.at(0), QStringLiteral("时间(µs),TP1 [电压(V)],TP2 [电压(V)]"));
    QCOMPARE(lines.at(1).section(QLatin1Char(','), 0, 0), QStringLiteral("0"));
    QCOMPARE(lines.at(2).section(QLatin1Char(','), 0, 0), QStringLiteral("10"));
    QCOMPARE(lines.at(3).section(QLatin1Char(','), 0, 0), QStringLiteral("20"));
    QCOMPARE(lines.at(4).section(QLatin1Char(','), 0, 0), QStringLiteral("130"));

    const QString onlySecond = waveformCsv(result, {1});
    QVERIFY(onlySecond.startsWith(QStringLiteral("时间(µs),TP2 [电压(V)]\n")));
  }

  // 毫秒范围
  {
    SimulationResult result;
    result.kind = AnalysisKind::Transient;
    Signal s;
    s.name = QStringLiteral("TP1 [电压(V)]");
    s.x = {0.0, 0.005};
    s.y = {0.0, 1.0};
    result.waves = {s};

    const QString csv = waveformCsv(result, {0});
    QVERIFY(csv.startsWith(QStringLiteral("时间(ms),TP1 [电压(V)]\n")));
    const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    QCOMPARE(lines.at(2).section(QLatin1Char(','), 0, 0), QStringLiteral("5"));
  }

  // 傅里叶：频率按范围选 kHz，x 值同步换算
  {
    SimulationResult result;
    result.kind = AnalysisKind::Fourier;
    Signal s;
    s.name = QStringLiteral("TP1 [电压(V)]");
    s.x = {100.0, 1000.0};
    s.y = {0.0, 1.0};
    result.waves = {s};

    const QString csv = waveformCsv(result, {0});
    QVERIFY(csv.startsWith(QStringLiteral("频率(kHz),TP1 [电压(V)]\n")));
    const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    QCOMPARE(lines.at(1).section(QLatin1Char(','), 0, 0), QStringLiteral("0.1"));
    QCOMPARE(lines.at(2).section(QLatin1Char(','), 0, 0), QStringLiteral("1"));
  }

  // 交流：x 本来就是 Hz，不换算
  {
    SimulationResult result;
    result.kind = AnalysisKind::AC;
    Signal s;
    s.name = QStringLiteral("TP1 [电压(V)]");
    s.x = {10.0, 1000.0};
    s.y = {0.0, 1.0};
    result.waves = {s};

    const QString csv = waveformCsv(result, {0});
    QVERIFY(csv.startsWith(QStringLiteral("频率(Hz),TP1 [电压(V)]\n")));
    const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    QCOMPARE(lines.at(1).section(QLatin1Char(','), 0, 0), QStringLiteral("10"));
    QCOMPARE(lines.at(2).section(QLatin1Char(','), 0, 0), QStringLiteral("1000"));
  }

  QVERIFY(waveformCsv(SimulationResult(), {}).isEmpty());
}

void UiWaveformTest::liveExportButtonsEnabledOnlyWhenPaused()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);
  scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(150, 100));
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(330, 200), QPointF(330, 400), QPointF(100, 400)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  scene->addWire({QPointF(150, 100), QPointF(150, 200)});
  settle();

  window.runSimulation();
  settle();
  auto * live = livePanel(window);
  QVERIFY(live);
  QTRY_VERIFY_WITH_TIMEOUT(live->isLive(), 20000);
  openMonitor(window, 1);
  settle();

  int comboCount = 0;
  for(QComboBox * box : live->findChildren<QComboBox *>()) {
    if(box->count() < 10)
      continue;
    ++comboCount;
    QVERIFY2(box->width() >= box->sizeHint().width(),
             qPrintable(QStringLiteral("%1 显示不全：宽 %2，需要 %3")
                        .arg(box->currentText())
                        .arg(box->width())
                        .arg(box->sizeHint().width())));
  }
  QVERIFY2(comboCount >= 3, "找不到动态示波器的量程下拉框");

  auto * view = live->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  const QPointF chartCenter = view->chart()->plotArea().center();
  const QPoint viewPoint = view->mapFromScene(view->chart()->mapToScene(chartCenter));
  QGraphicsEllipseItem * marker = nullptr;
  for(QGraphicsItem * item : view->chart()->childItems()) {
    auto * ellipse = dynamic_cast<QGraphicsEllipseItem *>(item);
    if(ellipse && ellipse->zValue() >= 1000.0) {
      marker = ellipse;
      break;
    }
  }
  QVERIFY(marker);
  QLabel * hoverLabel = live->findChild<QLabel *>(QStringLiteral("waveHoverLabel"));
  QVERIFY(hoverLabel);

  QPushButton * csvButton = nullptr;
  QPushButton * imageButton = nullptr;
  QPushButton * pauseButton = nullptr;
  for(QPushButton * button : live->findChildren<QPushButton * >()) {
    if(button->text() == QStringLiteral("导出 CSV"))
      csvButton = button;
    else if(button->text() == QStringLiteral("导出图片"))
      imageButton = button;
    else if(button->text() == QStringLiteral("暂停"))
      pauseButton = button;
  }
  QVERIFY2(csvButton, "找不到动态波形的导出 CSV 按钮");
  QVERIFY2(imageButton, "找不到动态波形的导出图片按钮");
  QVERIFY2(pauseButton, "找不到暂停按钮");

  QVERIFY2(!csvButton->isEnabled(), "动态波形运行中导出按钮应当禁用");
  QVERIFY2(!imageButton->isEnabled(), "动态波形运行中导出图片按钮应当禁用");
  QVERIFY2(live->csvText().isEmpty(), "运行中不应导出动态波形");
  QVERIFY2(live->hoverTextAt(viewPoint).isEmpty(), "动态波形运行中不应显示悬停坐标");
  QVERIFY2(!marker->isVisible(), "动态波形运行中不应显示悬停圆点");
  QVERIFY2(!hoverLabel->isVisible(), "动态波形运行中不应显示悬停提示");

  const double liveWindow = live->liveTimeDiv() * 10.0;
  QTRY_VERIFY_WITH_TIMEOUT(live->liveTime() > liveWindow * 1.5, 20000);

  pauseButton->click();
  settle();
  QVERIFY2(csvButton->isEnabled(), "暂停后导出按钮应当可用");
  QVERIFY2(imageButton->isEnabled(), "暂停后导出图片按钮应当可用");
  QLineSeries * hoveredSeries = nullptr;
  for(QAbstractSeries * abstractSeries : view->chart()->series()) {
    auto * line = qobject_cast<QLineSeries *>(abstractSeries);
    if(line && line->isVisible() && line->count() > 0) {
      hoveredSeries = line;
      break;
    }
  }
  QVERIFY(hoveredSeries);
  const QPointF hoverChartPoint =
    view->chart()->mapToPosition(hoveredSeries->at(hoveredSeries->count() / 2),
                                 hoveredSeries);
  const QPoint hoverViewPoint =
    view->mapFromScene(view->chart()->mapToScene(hoverChartPoint));
  const QRectF plotArea = view->chart()->plotArea();
  const double awayY = hoverChartPoint.y() < plotArea.center().y()
                       ? plotArea.bottom() - 2.0 : plotArea.top() + 2.0;
  const QPointF awayChart(hoverChartPoint.x(), awayY);
  const QPoint awayViewPoint =
    view->mapFromScene(view->chart()->mapToScene(awayChart));
  const QString hover = live->hoverTextAt(hoverViewPoint);
  QVERIFY2(!hover.isEmpty(), "暂停后应当显示悬停坐标");
  QVERIFY2(hover.contains(hoveredSeries->name()), qPrintable(hover));
  QVERIFY2(hover.contains(QStringLiteral("(")), qPrintable(hover));
  QVERIFY2(marker->isVisible(), "暂停后悬停到曲线上应当显示圆点");
  QMouseEvent hoverEvent(QEvent::MouseMove, QPointF(hoverViewPoint), Qt::NoButton,
                         Qt::NoButton, Qt::NoModifier);
  QApplication::sendEvent(view->viewport(), &hoverEvent);
  settle();
  QVERIFY2(hoverLabel->isVisible(), "暂停后悬停到曲线上应当显示坐标提示");
  QCOMPARE(hoverLabel->text(), hover);
  QMouseEvent awayEvent(QEvent::MouseMove, QPointF(awayViewPoint), Qt::NoButton, Qt::NoButton,
                        Qt::NoModifier);
  QApplication::sendEvent(view->viewport(), &awayEvent);
  settle();
  QVERIFY2(!hoverLabel->isVisible(), "离开曲线时提示应当隐藏");
  QVERIFY2(live->hoverTextAt(awayViewPoint).isEmpty(), "不在曲线上时不应显示坐标");
  QVERIFY2(!marker->isVisible(), "离开曲线时圆点应当隐藏");
  const QString csv = live->csvText();
  QVERIFY2(!csv.isEmpty(), "暂停后应当能导出动态波形");
  QVERIFY(csv.startsWith(QStringLiteral("时间(")));
  QVERIFY2(csv.contains(QStringLiteral("TP1 [电压(V)]")), qPrintable(csv));
  const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
  const QString header = lines.value(0);
  const int open = header.indexOf(QLatin1Char('('));
  const int close = header.indexOf(QLatin1Char(')'));
  QVERIFY(open > 0 && close > open);
  const QString unit = header.mid(open + 1, close - open - 1);
  double scale = 1.0;
  if(unit == QStringLiteral("ns"))
    scale = 1e9;
  else if(unit == QStringLiteral("µs"))
    scale = 1e6;
  else if(unit == QStringLiteral("ms"))
    scale = 1e3;
  double maxX = 0.0;
  for(int i = 1; i < lines.size(); ++i) {
    bool ok = false;
    const double x = lines.at(i).section(QLatin1Char(','), 0, 0).toDouble(&ok);
    QVERIFY(ok);
    maxX = std::max(maxX, x);
  }
  QVERIFY2(maxX <= liveWindow * scale + 1e-6,
           qPrintable(QStringLiteral("动态导出应当只包含当前窗口，最大 x=%1").arg(maxX)));
  // 暂停期间数据必须保持不动，导出的就是当前暂停状态的快照
  QTest::qWait(200);
  settle();
  QCOMPARE(live->csvText(), csv);

  QPushButton * resumeButton = nullptr;
  for(QPushButton * button : live->findChildren<QPushButton * >()) {
    if(button->text() == QStringLiteral("继续"))
      resumeButton = button;
  }
  QVERIFY2(resumeButton, "暂停后应当出现继续按钮");
  resumeButton->click();
  settle();
  QVERIFY2(!csvButton->isEnabled(), "继续运行后导出按钮应当重新禁用");
  QVERIFY2(!imageButton->isEnabled(), "继续运行后导出图片按钮应当重新禁用");
  QVERIFY2(live->csvText().isEmpty(), "继续运行后不应导出动态波形");
  QVERIFY2(live->hoverTextAt(viewPoint).isEmpty(), "继续运行后不应显示悬停坐标");
  QVERIFY2(!marker->isVisible(), "继续运行后不应显示悬停圆点");
  QVERIFY2(!hoverLabel->isVisible(), "继续运行后不应显示悬停提示");
}

void UiWaveformTest::currentProbeLabelMatchesAxisUnit()
{
  // 与 11.csm 相同的串联回路：5 V / 11 kΩ ≈ 0.45 mA，
  // 波形页的电流轴会选 mA，IP1 的标签也必须用 mA。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * r1 = scene->placeComponent(ComponentType::Resistor, QPointF(440, 210));
  Component c = r1->component();
  c.number("value") = 10000.0;
  r1->setComponent(c);
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(440, 320));
  c = source->component();
  c.number("dcValue") = 5.0;
  source->setComponent(c);
  auto * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(540, 210));
  c = r2->component();
  c.number("value") = 1000.0;
  r2->setComponent(c);
  auto * ip = scene->placeComponent(ComponentType::CurrentProbe, QPointF(350, 270));
  ip->setRotationAngle(270);
  scene->placeComponent(ComponentType::Probe, QPointF(490, 210));
  scene->placeComponent(ComponentType::Ground, QPointF(600, 320));

  scene->addWire({QPointF(350, 240), QPointF(350, 210), QPointF(410, 210)});
  scene->addWire({QPointF(410, 320), QPointF(350, 320), QPointF(350, 300)});
  scene->addWire({QPointF(510, 210), QPointF(470, 210)});
  scene->addWire({QPointF(470, 320), QPointF(610, 320), QPointF(610, 210), QPointF(570, 210)});
  settle();

  window.runSimulation();
  settle();
  openMonitor(window, 0);
  settle();
  auto * plot = plotPanel(window);
  QVERIFY(plot);
  auto * list = plot->findChild<QListWidget *>();
  QVERIFY(list);

  bool hasIp = false;
  for(int i = 0; i < list->count(); ++i) {
    const QString text = list->item(i)->text();
    if(text.startsWith(QStringLiteral("IP1"))) {
      QCOMPARE(text, QStringLiteral("IP1 [电流(mA)]"));
      hasIp = true;
    }
  }
  QVERIFY2(hasIp, "波形列表里应当有 IP1");

  auto * view = plot->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  QString currentTitle;
  for(QAbstractAxis * axis : view->chart()->axes()) {
    if(auto * value = qobject_cast<QValueAxis *>(axis)) {
      const QString title = value->titleText();
      if(title.contains(QStringLiteral("电流")))
        currentTitle = title;
    }
  }
  QVERIFY2(currentTitle.contains(QStringLiteral("mA")), qPrintable(currentTitle));

  const QString csv = plot->csvText();
  const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
  QVERIFY(lines.size() > 1);
  const QStringList header = lines.at(0).split(QLatin1Char(','));
  const int ipCol = header.indexOf(QStringLiteral("IP1 [电流(mA)]"));
  const int tpCol = header.indexOf(QStringLiteral("TP1 [电压(mV)]"));
  QVERIFY2(ipCol >= 0 && tpCol >= 0, qPrintable(lines.at(0)));
  const QStringList row = lines.at(1).split(QLatin1Char(','));
  QVERIFY(row.size() > std::max(ipCol, tpCol));
  const double ipValue = row.at(ipCol).toDouble();
  const double tpValue = row.at(tpCol).toDouble();
  QVERIFY2(std::abs(ipValue - 0.4545454545) < 1e-3, qPrintable(row.at(ipCol)));
  QVERIFY2(std::abs(tpValue - 454.5454545) < 1.0, qPrintable(row.at(tpCol)));
}

void UiWaveformTest::voltageProbeLabelMatchesAxisUnit()
{
  // 10 mV 的测试点：电压轴会选 mV，TP 标签也必须用 mV。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 0.01;
  source->setComponent(src);
  scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(400, 250));
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200), QPointF(400, 250)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  settle();

  window.runSimulation();
  settle();
  openMonitor(window, 0);
  settle();
  auto * plot = plotPanel(window);
  QVERIFY(plot);
  auto * list = plot->findChild<QListWidget *>();
  QVERIFY(list);

  bool hasTp = false;
  for(int i = 0; i < list->count(); ++i) {
    const QString text = list->item(i)->text();
    if(text.startsWith(QStringLiteral("TP1"))) {
      QCOMPARE(text, QStringLiteral("TP1 [电压(mV)]"));
      hasTp = true;
    }
  }
  QVERIFY2(hasTp, "波形列表里应当有 TP1");

  auto * view = plot->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  QString voltageTitle;
  for(QAbstractAxis * axis : view->chart()->axes()) {
    if(auto * value = qobject_cast<QValueAxis *>(axis)) {
      const QString title = value->titleText();
      if(title.contains(QStringLiteral("电压")))
        voltageTitle = title;
    }
  }
  QVERIFY2(voltageTitle.contains(QStringLiteral("mV")), qPrintable(voltageTitle));
}

void UiWaveformTest::liveAxesUseDivUnits()
{
  // 5 V / 11 kΩ ≈ 0.45 mA；动态示波器选 200 µA/格时，
  // 电流轴、IP 标签和暂停导出的 CSV 都应该用 µA。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * r1 = scene->placeComponent(ComponentType::Resistor, QPointF(440, 210));
  Component c = r1->component();
  c.number("value") = 10000.0;
  r1->setComponent(c);
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(440, 320));
  c = source->component();
  c.number("dcValue") = 5.0;
  source->setComponent(c);
  auto * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(540, 210));
  c = r2->component();
  c.number("value") = 1000.0;
  r2->setComponent(c);
  auto * ip = scene->placeComponent(ComponentType::CurrentProbe, QPointF(350, 270));
  ip->setRotationAngle(270);
  scene->placeComponent(ComponentType::Probe, QPointF(490, 210));
  scene->placeComponent(ComponentType::Ground, QPointF(600, 320));
  scene->addWire({QPointF(350, 240), QPointF(350, 210), QPointF(410, 210)});
  scene->addWire({QPointF(410, 320), QPointF(350, 320), QPointF(350, 300)});
  scene->addWire({QPointF(510, 210), QPointF(470, 210)});
  scene->addWire({QPointF(470, 320), QPointF(610, 320), QPointF(610, 210), QPointF(570, 210)});
  settle();

  window.runSimulation();
  settle();
  auto * live = livePanel(window);
  QVERIFY(live);
  QTRY_VERIFY_WITH_TIMEOUT(live->isLive(), 20000);
  openMonitor(window, 1);
  settle();

  QComboBox * ampBox = nullptr;
  for(QComboBox * box : live->findChildren<QComboBox *>()) {
    for(int i = 0; i < box->count(); ++i) {
      if(box->itemText(i) == QStringLiteral("200 µA")) {
        ampBox = box;
        box->setCurrentIndex(i);
        break;
      }
    }
    if(ampBox)
      break;
  }
  QVERIFY2(ampBox, "找不到电流/格的 200 µA 档");

  QComboBox * voltBox = nullptr;
  for(QComboBox * box : live->findChildren<QComboBox *>()) {
    for(int i = 0; i < box->count(); ++i) {
      if(box->itemText(i) == QStringLiteral("500 mV")) {
        voltBox = box;
        box->setCurrentIndex(i);
        break;
      }
    }
    if(voltBox)
      break;
  }
  QVERIFY2(voltBox, "找不到电压/格的 500 mV 档");
  settle();

  auto * list = live->findChild<QListWidget *>();
  QVERIFY(list);
  bool hasIp = false;
  bool hasTp = false;
  for(int i = 0; i < list->count(); ++i) {
    const QString text = list->item(i)->text();
    if(text.startsWith(QStringLiteral("IP1"))) {
      QCOMPARE(text, QStringLiteral("IP1 [电流(µA)]"));
      hasIp = true;
    }
    else if(text.startsWith(QStringLiteral("TP1"))) {
      QCOMPARE(text, QStringLiteral("TP1 [电压(mV)]"));
      hasTp = true;
    }
  }
  QVERIFY2(hasIp, "动态波形列表里应当有 IP1");
  QVERIFY2(hasTp, "动态波形列表里应当有 TP1");

  auto * view = live->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  QString currentTitle;
  QString voltageTitle;
  double currentMax = 0.0;
  double voltageMax = 0.0;
  for(QAbstractAxis * axis : view->chart()->axes()) {
    if(auto * value = qobject_cast<QValueAxis *>(axis)) {
      const QString title = value->titleText();
      if(title.contains(QStringLiteral("电流"))) {
        currentTitle = title;
        currentMax = value->max();
      }
      else if(title.contains(QStringLiteral("电压"))) {
        voltageTitle = title;
        voltageMax = value->max();
      }
    }
  }
  QVERIFY2(currentTitle.contains(QStringLiteral("µA")), qPrintable(currentTitle));
  QVERIFY2(std::abs(currentMax - 600.0) < 1.0,
           qPrintable(QStringLiteral("电流轴上限=%1").arg(currentMax)));
  QVERIFY2(voltageTitle.contains(QStringLiteral("mV")), qPrintable(voltageTitle));
  QVERIFY2(std::abs(voltageMax - 1500.0) < 1.0,
           qPrintable(QStringLiteral("电压轴上限=%1").arg(voltageMax)));

  QPushButton * pauseButton = nullptr;
  for(QPushButton * button : live->findChildren<QPushButton * >()) {
    if(button->text() == QStringLiteral("暂停"))
      pauseButton = button;
  }
  QVERIFY(pauseButton);
  pauseButton->click();
  settle();

  const QString csv = live->csvText();
  const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
  QVERIFY(lines.size() > 1);
  const QStringList header = lines.at(0).split(QLatin1Char(','));
  const int ipCol = header.indexOf(QStringLiteral("IP1 [电流(µA)]"));
  const int tpCol = header.indexOf(QStringLiteral("TP1 [电压(mV)]"));
  QVERIFY2(ipCol >= 0 && tpCol >= 0, qPrintable(lines.at(0)));
  const QStringList row = lines.at(1).split(QLatin1Char(','));
  const double ipValue = row.at(ipCol).toDouble();
  const double tpValue = row.at(tpCol).toDouble();
  QVERIFY2(std::abs(ipValue - 454.5454545) < 1.0, qPrintable(lines.at(1)));
  QVERIFY2(std::abs(tpValue - 454.5454545) < 1.0, qPrintable(lines.at(1)));
}

void UiWaveformTest::waveformHoverShowsCoordinates()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);
  scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(400, 250));
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200), QPointF(400, 250)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  settle();

  window.runSimulation();
  settle();
  openMonitor(window, 0);
  settle();
  auto * plot = plotPanel(window);
  QVERIFY(plot);
  auto * view = plot->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  QLineSeries * series = nullptr;
  for(QAbstractSeries * abstractSeries : view->chart()->series()) {
    auto * line = qobject_cast<QLineSeries *>(abstractSeries);
    if(line && line->isVisible() && line->count() > 0) {
      series = line;
      break;
    }
  }
  QVERIFY(series);
  const QPointF chartPoint =
    view->chart()->mapToPosition(series->at(series->count() / 2), series);
  const QPoint viewPoint = view->mapFromScene(view->chart()->mapToScene(chartPoint));
  const QString hover = plot->hoverTextAt(viewPoint);
  QVERIFY2(!hover.isEmpty(), "静态波形悬停应当显示坐标");
  QVERIFY2(hover.contains(series->name()), qPrintable(hover));
  QVERIFY2(hover.contains(QStringLiteral("(")), qPrintable(hover));
  QVERIFY2(hover.contains(QStringLiteral("V")), qPrintable(hover));
  QGraphicsEllipseItem * marker = nullptr;
  for(QGraphicsItem * item : view->chart()->childItems()) {
    auto * ellipse = dynamic_cast<QGraphicsEllipseItem *>(item);
    if(ellipse && ellipse->zValue() >= 1000.0) {
      marker = ellipse;
      break;
    }
  }
  QVERIFY(marker);
  QVERIFY2(marker->isVisible(), "悬停到曲线上时应当显示圆点");

  const QRectF plotArea = view->chart()->plotArea();
  const double farY = chartPoint.y() < plotArea.center().y()
                      ? plotArea.bottom() - 2.0 : plotArea.top() + 2.0;
  const QPointF farChart(chartPoint.x(), farY);
  const QPoint farView = view->mapFromScene(view->chart()->mapToScene(farChart));
  QVERIFY2(plot->hoverTextAt(farView).isEmpty(), "不在曲线上时不应显示坐标");
  QVERIFY2(!marker->isVisible(), "离开曲线时圆点应当隐藏");

  QMouseEvent moveEvent(QEvent::MouseMove, QPointF(viewPoint), Qt::NoButton, Qt::NoButton,
                        Qt::NoModifier);
  QApplication::sendEvent(view->viewport(), &moveEvent);
  settle();
  QLabel * hoverLabel = plot->findChild<QLabel *>(QStringLiteral("waveHoverLabel"));
  QVERIFY(hoverLabel);
  QTRY_COMPARE(hoverLabel->text(), hover);
  QVERIFY(hoverLabel->isVisible());
  // 鼠标停在曲线上时提示不会自己消失
  QTest::qWait(1500);
  QVERIFY(hoverLabel->isVisible());
  QCOMPARE(hoverLabel->text(), hover);

  QMouseEvent farEvent(QEvent::MouseMove, QPointF(farView), Qt::NoButton, Qt::NoButton,
                       Qt::NoModifier);
  QApplication::sendEvent(view->viewport(), &farEvent);
  settle();
  QVERIFY(!hoverLabel->isVisible());
}

void UiWaveformTest::liveScopeKeepsManualScale()
{
  // 手动选「电压/格」之后，自动换挡必须让位：否则选 500 mV/格，
  // 信号一超过 ±1.5 V 就被自动跳到 2 V/格，用户的选择形同虚设。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  // 5 V 源 + 分压，峰值约 2.5 V：用 500 mV/格 必然超出 ±1.5 V
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);
  auto * r1 = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component c1 = r1->component();
  c1.number("value") = 1000.0;
  r1->setComponent(c1);
  auto * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(250, 350));
  r2->setRotationAngle(270);
  Component c2 = r2->component();
  c2.number("value") = 1000.0;
  r2->setComponent(c2);
  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 200));
  QVERIFY(probe);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 420));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200)});
  scene->addWire({QPointF(250, 230), QPointF(250, 320)});
  scene->addWire({QPointF(100, 330), QPointF(100, 420)});
  scene->addWire({QPointF(250, 380), QPointF(250, 420), QPointF(100, 420)});
  settle();

  window.runSimulation();
  settle();
  QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"));
  QVERIFY(monitor);
  monitor->setChecked(true);
  settle();
  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  tabs->setCurrentIndex(1); // 动态示波器
  settle();

  auto * live = qobject_cast<WaveformWindow *>(tabs->widget(1));
  QVERIFY(live);

  // 找到「电压/格」下拉框
  QComboBox * voltDiv = nullptr;
  for(QComboBox * box : live->findChildren<QComboBox * >()) {
    for(int i = 0; i < box->count(); ++i) {
      if(box->itemText(i).contains(QStringLiteral("mV"))) {
        voltDiv = box;
        break;
      }
    }
    if(voltDiv)
      break;
  }
  QVERIFY2(voltDiv, "找不到「电压/格」下拉框");

  // 手动选 500 mV/格
  int target = -1;
  for(int i = 0; i < voltDiv->count(); ++i) {
    if(std::abs(voltDiv->itemData(i).toDouble() - 0.5) < 1e-9) {
      target = i;
      break;
    }
  }
  QVERIFY2(target >= 0, "下拉框里应当有 500 mV 档");
  voltDiv->setCurrentIndex(target);

  // 让实时仿真推进几拍（信号峰值 2.5 V，远超 0.5×3 = 1.5 V）。
  // 用 qWait 真正跑事件循环，processEvents 循环里定时器很难被触发。
  QTest::qWait(1500);

  QCOMPARE(live->liveVoltDiv(), 0.5);
  QCOMPARE(voltDiv->currentIndex(), target);
}

void UiWaveformTest::autoScaleAlsoPicksTimeBase()
{
  // 「自动缩放」不能只缩放电压，时基也得跟着走：
  // 1 Hz 的方波用 5 ms/格 只能看到一小段，点一下应当跳到能看几个周期的档位。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.enumRef<SourceFunction>("function") = SourceFunction::Pulse;
  src.number("pulseV1") = 0.0;
  src.number("pulseV2") = 5.0;
  src.number("pulsePeriod") = 1.0;   // 1 Hz
  src.number("pulseWidth") = 0.5;
  source->setComponent(src);
  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r = resistor->component();
  r.number("value") = 1000.0;
  resistor->setComponent(r);
  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 200));
  QVERIFY(probe);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 420));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200)});
  scene->addWire({QPointF(100, 330), QPointF(100, 420)});
  settle();

  window.runSimulation();
  settle();
  QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"));
  QVERIFY(monitor);
  monitor->setChecked(true);
  settle();
  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  tabs->setCurrentIndex(1);
  QTest::qWait(400);

  auto * live = qobject_cast<WaveformWindow *>(tabs->widget(1));
  QVERIFY(live);
  QVERIFY2(live->isLive(), "动态示波器应当在运行");

  // 手动把时基调到很小
  QComboBox * timeBox = nullptr;
  for(QComboBox * box : live->findChildren<QComboBox * >()) {
    for(int i = 0; i < box->count(); ++i) {
      if(box->itemText(i).contains(QStringLiteral("/div"))
         && !box->itemText(i).contains(QStringLiteral("V"))) {
        timeBox = box;
        break;
      }
    }
    if(timeBox)
      break;
  }
  QVERIFY2(timeBox, "找不到「时间/格」下拉框");

  int tiny = -1;
  for(int i = 0; i < timeBox->count(); ++i) {
    if(std::abs(timeBox->itemData(i).toDouble() - 5e-3) < 1e-12) {
      tiny = i;
      break;
    }
  }
  QVERIFY2(tiny >= 0, "下拉框里应当有 5 ms/div");
  timeBox->setCurrentIndex(tiny);
  QTest::qWait(200);
  QCOMPARE(live->liveTimeDiv(), 5e-3);

  // 点「自动缩放」
  QPushButton * autoBtn = nullptr;
  for(QPushButton * button : live->findChildren<QPushButton * >()) {
    if(button->text() == QStringLiteral("自动缩放") && button->isVisible())
      autoBtn = button;
  }
  QVERIFY2(autoBtn, "动态示波器里应当有「自动缩放」");
  autoBtn->click();
  QTest::qWait(300);

  // 1 Hz 信号：时基应当跳到能看见若干个周期的档位（≥ 0.1 s/格）
  QVERIFY2(live->liveTimeDiv() >= 0.1,
           qPrintable(QStringLiteral("时基没跟着缩放：%1 s/div").arg(live->liveTimeDiv())));
}

void UiWaveformTest::changingTimeBaseKeepsVoltageScale()
{
  // 点完「自动缩放」再手动换时基，电压档不该被重新自动选一遍。
  // 根因是改时基会 restartLiveEngine()，那里以前把 m_liveAutoScaled
  // 重置成 false，下一拍就当成「初次量程」又跑了一次自动选档。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.enumRef<SourceFunction>("function") = SourceFunction::Pulse;
  src.number("pulseV1") = 0.0;
  src.number("pulseV2") = 5.0;
  src.number("pulsePeriod") = 0.02; // 50 Hz：很快就能定下量程
  src.number("pulseWidth") = 0.01;
  source->setComponent(src);
  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r = resistor->component();
  r.number("value") = 1000.0;
  resistor->setComponent(r);
  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 200));
  QVERIFY(probe);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 420));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200)});
  scene->addWire({QPointF(100, 330), QPointF(100, 420)});
  settle();

  window.runSimulation();
  settle();
  QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"));
  QVERIFY(monitor);
  monitor->setChecked(true);
  settle();
  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  tabs->setCurrentIndex(1);
  QTest::qWait(700);

  auto * live = qobject_cast<WaveformWindow *>(tabs->widget(1));
  QVERIFY(live && live->isLive());

  // 等自动量程跑过一次
  QTRY_VERIFY_WITH_TIMEOUT(live->liveAutoScaled(), 5000);
  const double volts = live->liveVoltDiv();

  // 手动换时基
  QComboBox * timeBox = nullptr;
  for(QComboBox * box : live->findChildren<QComboBox * >()) {
    for(int i = 0; i < box->count(); ++i) {
      if(box->itemText(i).contains(QStringLiteral("/div"))
         && !box->itemText(i).contains(QStringLiteral("V"))) {
        timeBox = box;
        break;
      }
    }
    if(timeBox)
      break;
  }
  QVERIFY(timeBox);
  const int other = (timeBox->currentIndex() + 3) % timeBox->count();
  timeBox->setCurrentIndex(other);

  // setCurrentIndex 的槽是同步执行的，此刻还没跑任何一拍：
  // 换时基只是换时间窗，「已自动定过量程」的状态不该被清掉，
  // 否则下一拍会当成「初次量程」把电压档重选一遍
  QVERIFY2(live->liveAutoScaled(),
           "换时基后不该退回到「未自动量程」，否则电压档会被重选一遍");
  QCOMPARE(live->liveVoltDiv(), volts);

  // 再跑一会儿也不该变
  QTest::qWait(400);
  QCOMPARE(live->liveVoltDiv(), volts);
}

void UiWaveformTest::autoScaleLivesInTheLiveScope()
{
  // 静态页有框选放大 + 右键复位，不需要「自动缩放」；「示波器」按钮也多余
  //（切标签页就行）。这两个都撤掉，只把「自动缩放」放进动态示波器。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 200));
  QVERIFY(probe);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 420));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200)});
  scene->addWire({QPointF(100, 330), QPointF(100, 420)});
  settle();

  window.runSimulation();
  settle();
  QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"));
  QVERIFY(monitor);
  monitor->setChecked(true);
  settle();

  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  auto * staticPage = qobject_cast<WaveformWindow *>(tabs->widget(0));
  auto * livePage = qobject_cast<WaveformWindow *>(tabs->widget(1));
  QVERIFY(staticPage && livePage);

  // 两页共用同一个类，控件都在树里；这里看的是「当前是否露出来」
  auto hasVisibleButton = [](WaveformWindow * page, const QString & text) {
    for(QPushButton * button : page->findChildren<QPushButton * >()) {
      if(button->text() == text && button->isVisible())
        return true;
    }
    return false;
  };

  // 静态页：两个都撤掉
  QVERIFY2(!hasVisibleButton(staticPage, QStringLiteral("自动缩放")),
           "静态波形页不该再有「自动缩放」");
  QVERIFY2(!hasVisibleButton(staticPage, QStringLiteral("示波器")),
           "静态波形页不该再有「示波器」按钮（切标签页即可）");
  // 导出还留着
  QVERIFY(hasVisibleButton(staticPage, QStringLiteral("导出 CSV")));

  // 动态示波器：有「自动缩放」
  tabs->setCurrentIndex(1);
  settle();
  QVERIFY2(hasVisibleButton(livePage, QStringLiteral("自动缩放")),
           "动态示波器里应当有「自动缩放」");
}

void UiWaveformTest::liveScopeKeepsSwitchingAtLargeTimeBase()
{
  // 20 ms/格 时窗口 200 ms，若步长被放大到 10 µs，50 kHz 的开关过程会被整个跨过去，
  // 仿真结果直接是 0 V —— 看起来就是「大时基下没有波形」
  QFile file(QStringLiteral(CSM_SOURCE_DIR "/resources/examples/08_ac_dc_supply.csm"));
  QVERIFY2(file.open(QIODevice::ReadOnly), "示例文件缺失");
  QString error;
  const Circuit circuit = Circuit::fromJson(QJsonDocument::fromJson(file.readAll()).object(),
                                            &error);
  QVERIFY2(error.isEmpty(), qPrintable(error));
  const Netlist net = circuit.buildNetlist();

  int probeId = -1;
  for(const Component & comp : circuit.components)
    if(comp.text("refdes") == QStringLiteral("TP1"))
      probeId = comp.id;
  QVERIFY(probeId > 0);

  WaveformWindow live;
  live.resize(1000, 600);
  live.show();
  live.setLiveScalePreferences(0.02, 10.0, 0.001); // 20 ms/格
  settle();
  live.startLive(circuit, {{
      QStringLiteral("TP1"),
      QStringLiteral("V(%1)").arg(net.nodeOf(probeId, 0))
    }
  });
  QVERIFY(live.isLive());

  // 推进到至少 10 ms 仿真时间
  QTRY_VERIFY_WITH_TIMEOUT(live.liveTime() > 0.01, 30000);

  auto * view = live.findChild<QChartView *>();
  QVERIFY(view && view->chart());
  double last = 0.0;
  for(QAbstractSeries * series : view->chart()->series())
    if(auto * line = qobject_cast<QLineSeries * >(series))
      if(!line->points().isEmpty())
        last = line->points().last().y();
  QVERIFY2(last > 5.0, qPrintable(QStringLiteral("输出 %1 V").arg(last)));
}

void UiWaveformTest::liveScopeWorksWithReferenceGround()
{
  // 测试点以 AGND 为参考时，实时示波器也要有波形（信号名是 V(a,b)）
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);
  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r = resistor->component();
  r.number("value") = 1000.0;
  resistor->setComponent(r);
  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 200));
  QVERIFY(probe);
  Component p = probe->component();
  p.enumRef<GroundKind>("groundKind") = GroundKind::Agnd;
  probe->setComponent(p);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  auto * agnd = scene->placeComponent(ComponentType::Ground, QPointF(400, 400));
  Component g = agnd->component();
  g.enumRef<GroundKind>("groundKind") = GroundKind::Agnd;
  agnd->setComponent(g);

  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200), QPointF(400, 300)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  scene->addWire({QPointF(400, 300), QPointF(400, 400)});
  settle();

  QAction * run = window.findChild<QAction *>(QStringLiteral("actRun"));
  QVERIFY(run);
  run->trigger();
  settle();

  auto * live = livePanel(window);
  QVERIFY(live);
  QVERIFY(live->isLive());
  QTRY_VERIFY_WITH_TIMEOUT(live->liveTime() > 0.005, 20000);

  auto * probeList = live->findChild<QListWidget *>();
  QVERIFY(probeList);
  bool hasTypedLabel = false;
  for(int i = 0; i < probeList->count(); ++i) {
    if(probeList->item(i)->text() == QStringLiteral("TP1 [电压(V)]"))
      hasTypedLabel = true;
  }
  QVERIFY2(hasTypedLabel, "带参考地的测试点标签也应当显示类型和单位");

  auto * view = live->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  int points = 0;
  for(QAbstractSeries * series : view->chart()->series())
    if(auto * line = qobject_cast<QLineSeries * >(series))
      points = std::max(points, int(line->count()));
  QVERIFY2(points > 5, qPrintable(QStringLiteral("点数=%1").arg(points)));

  run->trigger();
  settle();
}

void UiWaveformTest::liveScopeShowsDifferentialProbe()
{
  // 差分电压测试点要能被动态示波器认出来：名字配对（显示名, 信号名）以前写反过，
  // 结果波形页里看得见条目、却一条曲线也画不出来
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 260));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);

  auto * r1 = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  r1->setRotationAngle(90);
  Component upper = r1->component();
  upper.number("value") = 1000.0;
  r1->setComponent(upper);

  auto * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(250, 320));
  r2->setRotationAngle(90);
  Component lower = r2->component();
  lower.number("value") = 1000.0;
  r2->setComponent(lower);

  QVERIFY(scene->placeComponent(ComponentType::DiffProbe, QPointF(420, 200)));
  // 按类型找，别用 last()：componentItems() 的顺序不是插入顺序
  ComponentItem * probe = nullptr;
  for(ComponentItem * item : scene->componentItems())
    if(item->component().type == ComponentType::DiffProbe)
      probe = item;
  QVERIFY(probe);
  probe->setRotationAngle(90);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 420));

  scene->addWire({QPointF(100, 230), QPointF(100, 170), QPointF(250, 170)});
  scene->addWire({QPointF(250, 230), QPointF(250, 290)});
  scene->addWire({QPointF(250, 350), QPointF(250, 420), QPointF(100, 420)});
  scene->addWire({QPointF(100, 290), QPointF(100, 420)});
  // 测试点跨在上面那个电阻上：+ 端接 5 V，− 端接中点
  scene->addWire({QPointF(420, 170), QPointF(350, 170), QPointF(250, 170)});
  scene->addWire({QPointF(420, 230), QPointF(350, 230), QPointF(250, 230)});
  settle();

  QAction * run = window.findChild<QAction *>(QStringLiteral("actRun"));
  QVERIFY(run);
  run->trigger();
  settle();

  auto * live = livePanel(window);
  QVERIFY(live);
  QVERIFY(live->isLive());
  QTRY_VERIFY_WITH_TIMEOUT(live->liveTime() > 0.005, 20000);

  auto * probeList = live->findChild<QListWidget *>();
  QVERIFY(probeList);
  bool hasDiffLabel = false;
  for(int i = 0; i < probeList->count(); ++i) {
    if(probeList->item(i)->text() == QStringLiteral("DP1 [电压(V)]"))
      hasDiffLabel = true;
  }
  QVERIFY2(hasDiffLabel, "差分测试点标签应当显示类型和单位");

  auto * view = live->findChild<QChartView *>();
  QVERIFY(view && view->chart());
  double last = 0.0;
  for(QAbstractSeries * series : view->chart()->series())
    if(auto * line = qobject_cast<QLineSeries * >(series))
      if(!line->points().isEmpty())
        last = std::max(last, std::abs(line->points().last().y()));
  QVERIFY2(std::abs(last - 2.5) < 0.3,
           qPrintable(QStringLiteral("差分曲线末值 %1 V（期望 2.5 V）").arg(last)));

  run->trigger();
  settle();
}

void UiWaveformTest::constantSignalKeepsUsableAxis()
{
  // 纯直流电路：波形是水平直线，Y 轴不能塌成一条线
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.number("dcValue") = 5.0;
  source->setComponent(src);

  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r = resistor->component();
  r.number("value") = 1000.0;
  resistor->setComponent(r);

  auto * probe = scene->placeComponent(ComponentType::Probe, QPointF(400, 250));
  QVERIFY(probe);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200), QPointF(400, 250)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  settle();

  window.runSimulation();
  settle();
  QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"));
  QVERIFY(monitor);
  monitor->setChecked(true);
  settle();

  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  tabs->setCurrentIndex(0);
  settle();

  auto * plot = qobject_cast<WaveformWindow *>(tabs->widget(0));
  QVERIFY(plot);
  auto * view = plot->findChild<QChartView *>();
  QVERIFY(view);
  QChart * chart = view->chart();
  QVERIFY(chart);

  // 找出纵向数值轴：上下限必须拉开，否则曲线会贴着底边
  bool foundVertical = false;
  // Qt6 里 QChart::axes() 无参版本返回全部轴，带参数版本按方位筛选
  const QList<QAbstractAxis *> all = chart->axes();
  for(QAbstractAxis * axis : all) {
    if(axis->type() != QAbstractAxis::AxisTypeValue)
      continue;
    if(axis->alignment() != Qt::AlignLeft && axis->alignment() != Qt::AlignRight)
      continue; // 跳过横轴
    auto * value = static_cast<QValueAxis *>(axis);
    foundVertical = true;
    QVERIFY2(value->max() > value->min(),
             qPrintable(QStringLiteral("Y 轴塌成一条线: %1..%2")
                        .arg(value->min())
                        .arg(value->max())));
    QVERIFY2(value->max() - value->min() > 0.5,
             qPrintable(QStringLiteral("Y 轴范围过窄: %1..%2")
                        .arg(value->min())
                        .arg(value->max())));
  }
  QVERIFY2(foundVertical, "应当有纵向数值轴");
}

void UiWaveformTest::scopeScalesAreRemembered()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("RC 充电"))) {
      action->trigger();
      break;
    }
  }
  settle();

  QAction * run = window.findChild<QAction *>(QStringLiteral("actRun"));
  QVERIFY(run);
  run->trigger();
  settle();

  auto * live = livePanel(window);
  QVERIFY(live);
  QVERIFY(live->isLive());

  QComboBox * timeDiv = nullptr;
  for(QComboBox * box : live->findChildren<QComboBox * >()) {
    if(box->count() > 0 && box->itemText(0).startsWith(QStringLiteral("5 ns")))
      timeDiv = box;
  }
  QVERIFY(timeDiv);

  // 改成 1 ms/div
  int target = -1;
  for(int i = 0; i < timeDiv->count(); ++i) {
    if(timeDiv->itemText(i) == QStringLiteral("1 ms/div"))
      target = i;
  }
  QVERIFY(target >= 0);
  timeDiv->setCurrentIndex(target);
  settle();
  QCOMPARE(live->liveTimeDiv(), 1e-3);

  // 停止再启动，刻度应当沿用（已经存进工程参数里）
  run->trigger();
  settle();
  QVERIFY(!live->isLive());
  run->trigger();
  settle();
  QVERIFY(live->isLive());
  QCOMPARE(live->liveTimeDiv(), 1e-3);
  QCOMPARE(timeDiv->currentText(), QStringLiteral("1 ms/div"));

  run->trigger();
  settle();
}

void UiWaveformTest::analysisFieldsFollowFile()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  // 载入示例：示例文件里的 analysis 段应当反映到静态波形页的输入框
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("RC 充电"))) {
      action->trigger();
      break;
    }
  }
  settle();

  QTabWidget * tabs = waveTabs(window);
  QVERIFY(tabs);
  auto * plot = qobject_cast<WaveformWindow *>(tabs->widget(0));
  QVERIFY(plot);

  // 示例文件里 tStop = 5 ms、tStep = 10 µs
  QLineEdit * stopEdit = nullptr;
  QLineEdit * stepEdit = nullptr;
  for(QLineEdit * edit : plot->findChildren<QLineEdit * >()) {
    if(edit->text().contains(QStringLiteral("5 ms")) || edit->text().contains(QStringLiteral("5ms")))
      stopEdit = edit;
    if(edit->text().contains(QStringLiteral("10 µs")) || edit->text().contains(QStringLiteral("10µs")))
      stepEdit = edit;
  }
  QVERIFY2(stopEdit, "停止时间应从文件读取");
  QVERIFY2(stepEdit, "最大步长应从文件读取");

  // 分析类型也应当是文件里的瞬态
  QComboBox * kind = nullptr;
  for(QComboBox * box : plot->findChildren<QComboBox * >()) {
    if(box->count() == 4 && box->itemText(0) == QStringLiteral("瞬态"))
      kind = box;
  }
  QVERIFY(kind);
  QCOMPARE(kind->currentText(), QStringLiteral("瞬态"));
  QVERIFY2(kind->findText(QStringLiteral("傅里叶")) >= 0, "分析类型里应当有傅里叶分析");
}

void UiWaveformTest::liveScopePicksUsableRange()
{
  // 220 V 正弦整流：默认 5 V/格 会把波形顶出屏幕，启动时应自动选到合适档位
  Circuit circuit;
  Component v;
  v.id = 1;
  v.type = ComponentType::VoltageSource;
  v.pos = QPointF(100, 300);
  v.rotation = 90;
  v.text("refdes") = QStringLiteral("V1");
  v.enumRef<SourceFunction>("function") = SourceFunction::Sine;
  v.number("amplitude") = 220.0 / std::sqrt(2.0); // 峰值 220.0 V
  v.number("frequency") = 50.0;
  circuit.components.append(v);

  Component r;
  r.id = 2;
  r.type = ComponentType::Resistor;
  r.pos = QPointF(200, 200);
  r.text("refdes") = QStringLiteral("R1");
  r.number("value") = 1000.0;
  circuit.components.append(r);

  Component r2 = r;
  r2.id = 3;
  r2.pos = QPointF(300, 300);
  r2.rotation = 90;
  r2.text("refdes") = QStringLiteral("R2");
  r2.number("value") = 1000.0;
  circuit.components.append(r2);

  Component g;
  g.id = 4;
  g.type = ComponentType::Ground;
  g.pos = QPointF(200, 400);
  g.text("refdes") = QStringLiteral("GND");
  circuit.components.append(g);

  circuit.wires.append(Wire{{QPointF(100, 270), QPointF(100, 200), QPointF(170, 200)}});
  circuit.wires.append(Wire{{QPointF(230, 200), QPointF(300, 200), QPointF(300, 270)}});
  circuit.wires.append(Wire{{
    QPointF(300, 330), QPointF(300, 400), QPointF(100, 400),
    QPointF(100, 330)
  }});

  const Netlist net = circuit.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  const int node = net.nodeOf(2, 1);
  QVERIFY(node > 0);

  WaveformWindow wave;
  wave.resize(1000, 600);
  wave.startLive(circuit,
  {{QStringLiteral("TP1 (V(%1))").arg(node), QStringLiteral("V(%1)").arg(node)}});
  wave.show();
  settle();
  QVERIFY(wave.isLive());

  QComboBox * voltDiv = nullptr;
  for(QComboBox * box : wave.findChildren<QComboBox * >()) {
    if(box->count() > 0 && box->itemText(0) == QStringLiteral("1 mV"))
      voltDiv = box;
  }
  QVERIFY(voltDiv);
  // 峰值约 110 V，需要 3 格能容下。
  // 量程要等实时仿真攒够采样点才会自动选定，这里轮询而不是固定睡眠。
  QTRY_VERIFY_WITH_TIMEOUT(voltDiv->currentData().toDouble() * 3.0 >= 110.0, 5000);
}

void UiWaveformTest::liveStepRespectsStaticMaxStep()
{
  // 16 kHz SPWM 的自动步长是 1.25 µs；静态 Max Step 设成 1 µs 时，
  // 动态示波器不能再按 1.25 µs 走，否则动态波形会比静态更粗。
  Circuit circuit;
  Component sg;
  sg.id = 1;
  sg.type = ComponentType::SignalGenerator;
  sg.text("refdes") = QStringLiteral("FG1");
  sg.pos = QPointF(100, 200);
  sg.enumRef<Waveform>("waveform") = Waveform::Spwm;
  sg.number("frequency") = 50.0;
  sg.number("carrierFrequency") = 16000.0;
  circuit.components.append(sg);

  Component r;
  r.id = 2;
  r.type = ComponentType::Resistor;
  r.text("refdes") = QStringLiteral("R1");
  r.number("value") = 1000.0;
  r.pos = QPointF(300, 200);
  circuit.components.append(r);

  Component g;
  g.id = 3;
  g.type = ComponentType::Ground;
  g.text("refdes") = QStringLiteral("GND");
  g.pos = QPointF(100, 300);
  circuit.components.append(g);

  circuit.wires.append(Wire{{QPointF(130, 200), QPointF(130, 300), QPointF(100, 300)}});
  circuit.wires.append(Wire{{QPointF(70, 200), QPointF(70, 100), QPointF(300, 100),
                             QPointF(270, 200)
                            }});
  circuit.wires.append(Wire{{QPointF(330, 200), QPointF(330, 300), QPointF(100, 300)}});

  const Netlist net = circuit.buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  const double suggested = circuit.suggestedMaxStep();
  QVERIFY(suggested > 0.0);

  WaveformWindow wave;
  wave.resize(1000, 600);
  wave.setLivePreferredStep(1e-6);
  wave.startLive(circuit, {});
  QVERIFY(wave.isLive());
  QVERIFY2(std::abs(wave.liveStep() - 1e-6) < 1e-12,
           qPrintable(QStringLiteral("动态步长 %1 s").arg(wave.liveStep())));

  // 静态 Max Step 比自动步长更粗时，不能把动态步长放粗到超过自动步长。
  wave.setLivePreferredStep(2e-6);
  wave.startLive(circuit, {});
  QVERIFY(wave.isLive());
  QVERIFY2(std::abs(wave.liveStep() - suggested) < 1e-12,
           qPrintable(QStringLiteral("动态步长 %1 s，自动步长 %2 s")
                      .arg(wave.liveStep()).arg(suggested)));
}

void UiWaveformTest::liveScopeFromMenu()
{
  MainWindow window;
  window.resize(1400, 880);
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

  // 「波形监控」面板里切到动态示波器标签页
  openMonitor(window, 1);

  auto * wave = livePanel(window);
  QVERIFY(wave);
  QVERIFY(wave->isVisible());
  QVERIFY(wave->isLive());
  // 实时仿真的定时器每 33ms 推进一步。等它攒到半个窗口（约 2ms）再截图，
  // 否则截出来是一张空图；轮询在条件满足后立刻返回，不会多等。
  QTRY_VERIFY_WITH_TIMEOUT(wave->liveTime() > 2e-3, 5000);
  QVERIFY(saveShot(wave, QStringLiteral("live_scope.png")));

  // 时间窗下拉应覆盖 5 ns ~ 100 s
  QComboBox * windowBox = nullptr;
  for(QComboBox * box : wave->findChildren<QComboBox * >()) {
    if(box->count() > 0 && box->itemText(0).startsWith(QStringLiteral("5 ns")))
      windowBox = box;
  }
  QVERIFY(windowBox);
  QCOMPARE(windowBox->count(), 32);
  windowBox->setCurrentIndex(windowBox->count() - 1);
  settle();
  QVERIFY(wave->isLive());
}

void UiWaveformTest::captureAcSweep()
{
  MainWindow window;
  window.resize(1400, 880);
  window.show();
  waitShown(window);

  QAction * acExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("低通")))
      acExample = action;
  }
  QVERIFY(acExample);
  acExample->trigger();
  settle();

  window.runSimulation();
  openStaticWave(window);
  auto * wave = waitWaveWindow(window);
  QVERIFY(saveShot(wave, QStringLiteral("waveform_ac.png")));
}

void UiWaveformTest::captureDiodeRectifier()
{
  MainWindow window;
  window.resize(1400, 880);
  window.show();
  waitShown(window);

  QAction * diodeExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("整流")))
      diodeExample = action;
  }
  QVERIFY(diodeExample);
  diodeExample->trigger();
  settle();

  window.runSimulation();
  openStaticWave(window);
  auto * wave = waitWaveWindow(window);
  QVERIFY(saveShot(wave, QStringLiteral("waveform_diode.png")));
}

void UiWaveformTest::captureOpAmp()
{
  MainWindow window;
  window.resize(1400, 880);
  window.show();
  waitShown(window);

  QAction * opAmpExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("运放")))
      opAmpExample = action;
  }
  QVERIFY(opAmpExample);
  opAmpExample->trigger();
  settle();

  const QString dir = QCoreApplication::applicationDirPath();
  QVERIFY(saveShot(&window, QStringLiteral("opamp_schematic.png")));

  // 选中运放后，属性面板应显示“开环增益”
  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::OpAmp)
      item->setSelected(true);
  }
  settle();
  bool gainLabelFound = false;
  for(QLabel * label : window.findChildren<QLabel * >()) {
    if(label->text() == QStringLiteral("开环增益"))
      gainLabelFound = true;
  }
  QVERIFY2(gainLabelFound, "属性面板缺少开环增益字段");

  window.runSimulation();
  openStaticWave(window);
  auto * wave = waitWaveWindow(window);

  auto * list = wave->findChild<QListWidget *>();
  QVERIFY(list);
  QCOMPARE(list->count(), 4);
  QCOMPARE(list->item(0)->text(), QStringLiteral("TP1 [电压(V)]"));
  QCOMPARE(list->item(1)->text(), QStringLiteral("TP2 [电压(V)]"));
  QCOMPARE(list->item(2)->text(), QStringLiteral("TP3 [电压(V)]"));
  QCOMPARE(list->item(3)->text(), QStringLiteral("IP1 [电流(mA)]"));
  for(int i = 0; i < list->count(); ++i) {
    QCOMPARE(list->item(i)->checkState(), Qt::Checked);
    QVERIFY2(!list->item(i)->text().startsWith(QStringLiteral("V(")),
             qPrintable(list->item(i)->text()));
  }

  QVERIFY(saveShot(wave, QStringLiteral("waveform_opamp.png")));
}

void UiWaveformTest::fourierAnalysisPlotsFrequencySpectrum()
{
  MainWindow window;
  window.resize(1400, 880);
  window.show();
  waitShown(window);

  QAction * diodeExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("整流")))
      diodeExample = action;
  }
  QVERIFY(diodeExample);
  diodeExample->trigger();
  settle();

  openStaticWave(window);
  WaveformWindow * wave = waitWaveWindow(window);
  QVERIFY(wave);
  QComboBox * kind = nullptr;
  for(QComboBox * box : wave->findChildren<QComboBox *>()) {
    if(box->count() == 4 && box->itemText(0) == QStringLiteral("瞬态"))
      kind = box;
  }
  QVERIFY(kind);
  kind->setCurrentIndex(kind->findText(QStringLiteral("傅里叶")));
  QCOMPARE(kind->currentText(), QStringLiteral("傅里叶"));
  settle();
  auto * windowBox = wave->findChild<QComboBox *>(QStringLiteral("fftWindowBox"));
  auto * segmentsEdit = wave->findChild<QLineEdit *>(QStringLiteral("fftSegmentsEdit"));
  QVERIFY2(windowBox, "傅里叶分析应当有窗函数下拉框");
  QVERIFY2(segmentsEdit, "傅里叶分析应当有分段平均输入框");
  QVERIFY2(windowBox->isVisible(), "选傅里叶时窗函数下拉框应当可见");
  QVERIFY2(segmentsEdit->isVisible(), "选傅里叶时分段数应当可见");
  QVERIFY(windowBox->findText(QStringLiteral("矩形窗")) >= 0);
  QVERIFY(windowBox->findText(QStringLiteral("汉宁窗")) >= 0);
  QVERIFY(windowBox->findText(QStringLiteral("汉明窗")) >= 0);
  QVERIFY(windowBox->findText(QStringLiteral("布莱克曼窗")) >= 0);
  windowBox->setCurrentIndex(windowBox->findText(QStringLiteral("矩形窗")));
  segmentsEdit->setText(QStringLiteral("4"));
  QPushButton * run = nullptr;
  for(QPushButton * button : wave->findChildren<QPushButton *>()) {
    if(button->text() == QStringLiteral("重新仿真"))
      run = button;
  }
  QVERIFY(run);
  run->click();
  settle();
  QCOMPARE(wave->options().fftWindow, FftWindow::Rectangular);
  QCOMPARE(wave->options().fftSegments, 4);

  auto * chartView = wave->findChild<QChartView *>();
  QVERIFY(chartView && chartView->chart());
  QChart * chart = chartView->chart();
  QTRY_VERIFY_WITH_TIMEOUT(chart->series().size() >= 1, 5000);
  bool frequencyAxis = false;
  for(QAbstractAxis * axis : chart->axes()) {
    if(axis->titleText().contains(QStringLiteral("频率")))
      frequencyAxis = true;
  }
  QVERIFY2(frequencyAxis, "傅里叶分析的横轴应当是频率");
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
                          .filePath(QStringLiteral("waveform-qtest.log"));
  QFile::remove(logPath);
  args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

  UiWaveformTest testCase;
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

#include "test_ui_waveform.moc"
