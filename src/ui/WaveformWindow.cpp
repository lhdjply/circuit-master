#include "ui/WaveformWindow.h"
#include "core/Language.h"

#include "ui/SafeWrite.h"
#include "ui/Theme.h"

#include "core/Circuit.h"

#include "core/Units.h"
#include "ui/Dialogs.h"

#include <QChart>
#include <QCloseEvent>
#include <QComboBox>
#include <QChartView>
#include <QFontDatabase>
#include <QGraphicsEllipseItem>
#include <QPlainTextEdit>
#include <QStackedWidget>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QLineSeries>
#include <QListWidget>
#include <QCategoryAxis>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSplitter>
#include <QTimer>
#include <QTextStream>
#include <QValueAxis>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <cmath>
#include <limits>

namespace csm
{

namespace
{

/// 动态示波器每窗口的采样点数（显示用，靠抽稀维持）
constexpr double kLiveSamples = 500.0;
/// 每个窗口最多积分多少步：步长再细也不超这个预算，否则大时基会卡死
constexpr double kLiveStepBudget = 400000.0;
/// 动态示波器每次进事件循环最多占用 UI 线程的时间（毫秒）。
/// 求解按小时间片推进，放大 / 拖动图纸时不必等一整个 4000 步的长任务。
constexpr double kLiveStepSliceMs = 4.0;
/// 图表 / LED / 探针的刷新间隔（毫秒，约 30 Hz）。求解可以更频繁地让出事件循环。
constexpr int kLiveDisplayIntervalMs = 33;
/// 求解时间片的定时器间隔：设得比时间片短，切片结束后立刻重新调度；
/// 事件循环会在两次定时器之间处理输入与重绘。
constexpr int kLiveStepIntervalMs = 1;
/// 后台文档的实时仿真只占很小一片：否则两个仿真同时跑时，
/// 当前文档的波形会被后台那份抢走一半 UI 时间。
constexpr double kLiveBackgroundSliceMs = 1.0;
constexpr int kLiveBackgroundIntervalMs = 20;


// 示波器通道配色：沿用原有那套高对比通道色。
const QColor kColors[] = {
  QColor(0x25, 0x63, 0xeb), QColor(0xdc, 0x26, 0x26), QColor(0x16, 0xa3, 0x4a),
  QColor(0x93, 0x33, 0xea), QColor(0xea, 0x58, 0x0c), QColor(0x08, 0x91, 0xb2),
  QColor(0xbe, 0x12, 0x3c), QColor(0x4d, 0x7c, 0x0f), QColor(0x7c, 0x3a, 0xed),
  QColor(0xb4, 0x53, 0x09),
};

QColor colorFor(int index)
{
  return kColors[index % int(sizeof(kColors) / sizeof(kColors[0]))];
}

QIcon swatch(const QColor & color)
{
  QPixmap pm(14, 14);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setPen(Qt::NoPen);
  p.setBrush(color);
  p.drawRoundedRect(QRectF(1.0, 1.0, 12.0, 12.0), 3.0, 3.0);
  p.end();
  return QIcon(pm);
}

/// 从坐标轴标题里取出单位，例如 "Time (ms)" → "ms"、"Magnitude (dB)" → "dB"。
QString axisUnitLabel(const QAbstractAxis * axis)
{
  if(!axis)
    return QString();
  const QString title = axis->titleText();
  const int open = title.lastIndexOf(QLatin1Char('('));
  const int close = title.lastIndexOf(QLatin1Char(')'));
  if(open >= 0 && close > open)
    return title.mid(open + 1, close - open - 1);
  return QString();
}

void applyFixedTicks(QValueAxis * axis, double lo, double hi, int divisions)
{
  // 恒定信号（例如纯直流电路）：上下限相等或只差浮点误差时，把范围围绕该值撑开。
  // 否则会算出 5e-16 这种步长，轴变成一条线、曲线贴着底边，看起来像「图不对」
  const double magnitudeRef = std::max({std::abs(lo), std::abs(hi), 1.0});
  if(!(hi > lo) || (hi - lo) < magnitudeRef * 1e-6) {
    const double value = lo;
    const double half = std::max(std::abs(value) * 0.25, 0.5);
    lo = value - half;
    hi = value + half;
  }

  double span = hi - lo;
  if(!(span > 0.0))
    span = 1.0;
  const double rawStep = span / std::max(1, divisions);
  const double magnitude = std::pow(10.0, std::floor(std::log10(rawStep)));
  const double normalized = rawStep / magnitude;
  double step = 10.0;
  if(normalized <= 1.0)
    step = 1.0;
  else if(normalized <= 2.0)
    step = 2.0;
  else if(normalized <= 2.5)
    step = 2.5;
  else if(normalized <= 5.0)
    step = 5.0;
  step *= magnitude;

  // 上下限分别向外取整到刻度线上。以前上限写成「下限 + step × divisions」，
  // 除以 6 得到的漂亮步长并不保证能装下数据：例如 -891.84…586.74 mV
  // 会得到 -1000…500 mV，波峰超过 500 的部分就被图表裁平了。
  const double min = std::floor(lo / step) * step;
  const double max = std::ceil(hi / step) * step;
  axis->setRange(min, max);
  // divisions 只用于挑漂亮步长，实际格数随向外取整的边界增减。
  const int tickCount = std::max(2, int(std::lround((max - min) / step)) + 1);
  axis->setTickCount(tickCount);
}


QString kindName(AnalysisKind kind)
{
  switch(kind) {
    case AnalysisKind::OperatingPoint:
      return CSM_TR("Operating point");
    case AnalysisKind::Transient:
      return CSM_TR("Transient analysis");
    case AnalysisKind::AC:
      return CSM_TR("AC Sweep");
    case AnalysisKind::Fourier:
      return CSM_TR("Fourier analysis");
  }
  return QString();
}

} // namespace

WaveformWindow::WaveformWindow(QWidget * parent)
  : QWidget(parent)
{
  setWindowTitle(CSM_TR("Waveform Monitor — Circuit Master"));
  setMinimumSize(720, 320);

  auto * root = new QHBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  auto * splitter = new QSplitter(Qt::Horizontal, this);
  root->addWidget(splitter);

  auto * side = new QWidget(splitter);
  auto * sideLayout = new QVBoxLayout(side);
  sideLayout->setContentsMargins(10, 10, 10, 10);
  sideLayout->setSpacing(8);

  auto * title = new QLabel(CSM_TR("Signals"), side);
  Theme::styleWidget(title, [] { return QStringLiteral("font-weight:600; color:%1;").arg(Theme::textPrimary().name()); });
  sideLayout->addWidget(title);

  m_list = new QListWidget(side);
  m_list->setAlternatingRowColors(true);
  m_list->setSelectionMode(QAbstractItemView::NoSelection);
  m_list->setFocusPolicy(Qt::NoFocus);
  sideLayout->addWidget(m_list, 1);

  auto * buttons = new QHBoxLayout();
  m_allButton = new QPushButton(CSM_TR("Select All"), side);
  m_noneButton = new QPushButton(CSM_TR("Clear"), side);
  buttons->addWidget(m_allButton);
  buttons->addWidget(m_noneButton);
  sideLayout->addLayout(buttons);

  m_info = new QLabel(side);
  m_info->setWordWrap(true);
  Theme::styleWidget(m_info, [] { return QStringLiteral("color:%1; font-size:11px;").arg(Theme::textMuted().name()); });
  sideLayout->addWidget(m_info);

  auto * chartSide = new QWidget(splitter);
  auto * chartLayout = new QVBoxLayout(chartSide);
  chartLayout->setContentsMargins(0, 0, 0, 0);
  chartLayout->setSpacing(0);

  auto * toolbar = new QHBoxLayout();
  toolbar->setContentsMargins(10, 8, 10, 8);
  // 静态页只留导出；「自动缩放」归到动态示波器那一栏
  //（静态图有框选放大 + 右键复位，本来也不需要它）
  m_csvButton = new QPushButton(CSM_TR("Export CSV"), chartSide);
  m_pngButton = new QPushButton(CSM_TR("Export Image"), chartSide);
  toolbar->addSpacing(12);
  m_tipLabel = new QLabel(CSM_TR("Drag on the plot to zoom, right-click to reset"), chartSide);
  Theme::styleWidget(m_tipLabel, [] { return QStringLiteral("color:%1; font-size:11px;").arg(Theme::textMuted().name()); });
  toolbar->addWidget(m_tipLabel);
  toolbar->addStretch(1);
  m_liveControls = new QWidget(chartSide);
  Q_UNUSED(m_liveControls);
  auto * liveLayout = new QHBoxLayout(m_liveControls);
  liveLayout->setContentsMargins(0, 0, 0, 0);
  liveLayout->setSpacing(6);
  m_liveButton = new QPushButton(CSM_TR("Pause"), m_liveControls);
  m_liveAutoButton = new QPushButton(CSM_TR("Auto Scale"), m_liveControls);
  m_liveAutoButton->setToolTip(
    CSM_TR("Re-pick the scale from the current waveform (use after setting Volt/div manually)"));
  liveLayout->addWidget(m_liveAutoButton);
  m_liveWindowBox = new QComboBox(m_liveControls);
  const QVector<QPair<QString, double>> divisions = {
    {QStringLiteral("5 ns/div"), 5e-9},    {QStringLiteral("10 ns/div"), 1e-8},
    {QStringLiteral("20 ns/div"), 2e-8},   {QStringLiteral("50 ns/div"), 5e-8},
    {QStringLiteral("100 ns/div"), 1e-7},  {QStringLiteral("200 ns/div"), 2e-7},
    {QStringLiteral("500 ns/div"), 5e-7},  {QStringLiteral("1 µs/div"), 1e-6},
    {QStringLiteral("2 µs/div"), 2e-6},    {QStringLiteral("5 µs/div"), 5e-6},
    {QStringLiteral("10 µs/div"), 1e-5},   {QStringLiteral("20 µs/div"), 2e-5},
    {QStringLiteral("50 µs/div"), 5e-5},   {QStringLiteral("100 µs/div"), 1e-4},
    {QStringLiteral("200 µs/div"), 2e-4},  {QStringLiteral("500 µs/div"), 5e-4},
    {QStringLiteral("1 ms/div"), 1e-3},    {QStringLiteral("2 ms/div"), 2e-3},
    {QStringLiteral("5 ms/div"), 5e-3},    {QStringLiteral("10 ms/div"), 1e-2},
    {QStringLiteral("20 ms/div"), 2e-2},   {QStringLiteral("50 ms/div"), 5e-2},
    {QStringLiteral("100 ms/div"), 1e-1},  {QStringLiteral("200 ms/div"), 2e-1},
    {QStringLiteral("500 ms/div"), 5e-1},  {QStringLiteral("1 s/div"), 1.0},
    {QStringLiteral("2 s/div"), 2.0},      {QStringLiteral("5 s/div"), 5.0},
    {QStringLiteral("10 s/div"), 10.0},    {QStringLiteral("20 s/div"), 20.0},
    {QStringLiteral("50 s/div"), 50.0},    {QStringLiteral("100 s/div"), 100.0},
  };
  m_liveWindowBox->setMaxVisibleItems(20);
  m_liveWindowBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  m_liveWindowBox->setMinimumWidth(130);
  for(const auto & entry : divisions)
    m_liveWindowBox->addItem(entry.first, entry.second);
  m_liveWindowBox->setCurrentIndex(15); // 500 µs/div
  m_liveVoltDivBox = new QComboBox(m_liveControls);
  const QVector<QPair<QString, double>> voltDivs = {
    {QStringLiteral("1 mV"), 1e-3},   {QStringLiteral("2 mV"), 2e-3},
    {QStringLiteral("5 mV"), 5e-3},   {QStringLiteral("10 mV"), 1e-2},
    {QStringLiteral("20 mV"), 2e-2},  {QStringLiteral("50 mV"), 5e-2},
    {QStringLiteral("100 mV"), 1e-1}, {QStringLiteral("200 mV"), 2e-1},
    {QStringLiteral("500 mV"), 5e-1}, {QStringLiteral("1 V"), 1.0},
    {QStringLiteral("2 V"), 2.0},     {QStringLiteral("5 V"), 5.0},
    {QStringLiteral("10 V"), 10.0},   {QStringLiteral("20 V"), 20.0},
    {QStringLiteral("50 V"), 50.0},   {QStringLiteral("100 V"), 100.0},
    // 高压电路（市电整流后的母线、反激的漏源尖峰）会用到这几档
    {QStringLiteral("200 V"), 200.0}, {QStringLiteral("500 V"), 500.0},
    {QStringLiteral("1000 V"), 1000.0},
  };
  for(const auto & entry : voltDivs)
    m_liveVoltDivBox->addItem(entry.first, entry.second);
  m_liveVoltDivBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  m_liveVoltDivBox->setMinimumWidth(110);
  m_liveVoltDivBox->setCurrentIndex(11); // 5 V

  m_liveAmpDivBox = new QComboBox(m_liveControls);
  const QVector<QPair<QString, double>> ampDivs = {
    {QStringLiteral("1 µA"), 1e-6},   {QStringLiteral("2 µA"), 2e-6},
    {QStringLiteral("5 µA"), 5e-6},   {QStringLiteral("10 µA"), 1e-5},
    {QStringLiteral("20 µA"), 2e-5},  {QStringLiteral("50 µA"), 5e-5},
    {QStringLiteral("100 µA"), 1e-4}, {QStringLiteral("200 µA"), 2e-4},
    {QStringLiteral("500 µA"), 5e-4}, {QStringLiteral("1 mA"), 1e-3},
    {QStringLiteral("2 mA"), 2e-3},   {QStringLiteral("5 mA"), 5e-3},
    {QStringLiteral("10 mA"), 1e-2},  {QStringLiteral("20 mA"), 2e-2},
    {QStringLiteral("50 mA"), 5e-2},  {QStringLiteral("100 mA"), 1e-1},
    {QStringLiteral("1 A"), 1.0},
    // 功率电路：反激初级的峰值电流能到 1~2 A，电机类负载还会更大
    {QStringLiteral("2 A"), 2.0},     {QStringLiteral("5 A"), 5.0},
    {QStringLiteral("10 A"), 10.0},
  };
  for(const auto & entry : ampDivs)
    m_liveAmpDivBox->addItem(entry.first, entry.second);
  m_liveAmpDivBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  m_liveAmpDivBox->setMinimumWidth(110);
  m_liveAmpDivBox->setCurrentIndex(9); // 1 mA

  auto makePair = [this](const QString & text, QComboBox * box) {
    auto * widget = new QWidget(m_liveControls);
    auto * layout = new QHBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(new QLabel(text, widget));
    layout->addWidget(box);
    return widget;
  };

  m_liveVoltWidget = makePair(CSM_TR("Volt/div"), m_liveVoltDivBox);
  m_liveAmpWidget = makePair(CSM_TR("Amp/div"), m_liveAmpDivBox);

  auto * stopLiveButton = new QPushButton(CSM_TR("Stop"), m_liveControls);
  liveLayout->addWidget(m_liveButton);
  liveLayout->addWidget(makePair(CSM_TR("Time/div"), m_liveWindowBox));
  liveLayout->addWidget(m_liveVoltWidget);
  liveLayout->addWidget(m_liveAmpWidget);
  liveLayout->addWidget(stopLiveButton);
  m_liveControls->setVisible(false);

  toolbar->addWidget(m_liveControls);
  toolbar->addWidget(m_csvButton);
  toolbar->addWidget(m_pngButton);
  chartLayout->addLayout(toolbar);

  m_liveTimer = new QTimer(this);
  m_liveTimer->setInterval(kLiveStepIntervalMs);
  connect(m_liveTimer, &QTimer::timeout, this, &WaveformWindow::liveTick);
  connect(m_liveButton, &QPushButton::clicked, this,
          [this] { setLivePlaying(!m_livePlaying); });
  connect(stopLiveButton, &QPushButton::clicked, this, &WaveformWindow::stopLive);
  // ── 分析参数（静态波形页）────────────────────────────────
  m_analysisBar = new QWidget(chartSide);
  auto * analysisLayout = new QHBoxLayout(m_analysisBar);
  analysisLayout->setContentsMargins(10, 0, 10, 6);
  analysisLayout->setSpacing(6);

  m_kindBox = new QComboBox(m_analysisBar);
  m_kindBox->addItem(CSM_TR("Transient"), int(AnalysisKind::Transient));
  m_kindBox->addItem(CSM_TR("AC Sweep"), int(AnalysisKind::AC));
  m_kindBox->addItem(CSM_TR("Fourier"), int(AnalysisKind::Fourier));
  m_kindBox->addItem(CSM_TR("Operating point"), int(AnalysisKind::OperatingPoint));

  const auto makeField = [this](const QString & placeholder, int width) {
    auto * edit = new QLineEdit(m_analysisBar);
    edit->setPlaceholderText(placeholder);
    edit->setFixedWidth(width);
    return edit;
  };
  m_tStopEdit = makeField(QStringLiteral("5m"), 78);
  m_tStepEdit = makeField(CSM_TR("Auto"), 78);
  m_fStartEdit = makeField(QStringLiteral("10"), 74);
  m_fStopEdit = makeField(QStringLiteral("1M"), 74);
  m_pointsEdit = makeField(QStringLiteral("100"), 60);
  m_fftWindowBox = new QComboBox(m_analysisBar);
  m_fftWindowBox->setObjectName(QStringLiteral("fftWindowBox"));
  for(FftWindow window : {
    FftWindow::Rectangular, FftWindow::Hann, FftWindow::Hamming, FftWindow::Blackman
  }) {
    m_fftWindowBox->addItem(fftWindowName(window), int(window));
  }
  m_fftSegmentsEdit = makeField(QStringLiteral("1"), 52);
  m_fftSegmentsEdit->setObjectName(QStringLiteral("fftSegmentsEdit"));

  auto * runButton = new QPushButton(CSM_TR("Run Again"), m_analysisBar);

  analysisLayout->addWidget(new QLabel(CSM_TR("Analysis"), m_analysisBar));
  analysisLayout->addWidget(m_kindBox);
  analysisLayout->addWidget(new QLabel(CSM_TR("Stop Time"), m_analysisBar));
  analysisLayout->addWidget(m_tStopEdit);
  analysisLayout->addWidget(new QLabel(CSM_TR("Max Step"), m_analysisBar));
  analysisLayout->addWidget(m_tStepEdit);
  analysisLayout->addWidget(new QLabel(CSM_TR("Window"), m_analysisBar));
  analysisLayout->addWidget(m_fftWindowBox);
  analysisLayout->addWidget(new QLabel(CSM_TR("Segments"), m_analysisBar));
  analysisLayout->addWidget(m_fftSegmentsEdit);
  analysisLayout->addWidget(new QLabel(CSM_TR("Start"), m_analysisBar));
  analysisLayout->addWidget(m_fStartEdit);
  analysisLayout->addWidget(new QLabel(CSM_TR("Stop"), m_analysisBar));
  analysisLayout->addWidget(m_fStopEdit);
  analysisLayout->addWidget(new QLabel(CSM_TR("Points"), m_analysisBar));
  analysisLayout->addWidget(m_pointsEdit);
  analysisLayout->addWidget(runButton);
  analysisLayout->addStretch(1);

  chartLayout->addWidget(m_analysisBar);

  connect(m_kindBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this] { updateAnalysisRows(); });
  for(QLineEdit * edit : {
    m_tStopEdit, m_tStepEdit, m_fStartEdit, m_fStopEdit, m_pointsEdit, m_fftSegmentsEdit
  })
    connect(edit, &QLineEdit::editingFinished, this, &WaveformWindow::applyAnalysisFields);
  connect(runButton, &QPushButton::clicked, this, [this] {
    applyAnalysisFields();
    emit analysisRequested(m_options);
  });

  connect(m_liveWindowBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this] {
    updateLiveVisibility();
    m_liveDiv = m_liveWindowBox->currentData().toDouble();
    m_liveWindow = m_liveDiv * 10.0;
    if(!m_liveAutoPicking)
    {
      m_liveTimeLocked = true;   // 手动选的时基要留住
      // 也别让「首次自动量程」在稍后把时基又改回去
      m_liveAutoScaled = true;
    }
    if(m_live)
      restartLiveEngine();
    emit liveScalesChanged(m_liveDiv, m_liveVoltDiv, m_liveAmpDiv);
  });
  // 手动选过的档位要「记住」：自动换挡只在用户没动过之前生效
  connect(m_liveVoltDivBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this] {
    m_liveVoltDiv = m_liveVoltDivBox->currentData().toDouble();
    m_liveScaleLocked = true;
    applyLiveScales();
    emit liveScalesChanged(m_liveDiv, m_liveVoltDiv, m_liveAmpDiv);
  });
  connect(m_liveAmpDivBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [this] {
    m_liveAmpDiv = m_liveAmpDivBox->currentData().toDouble();
    m_liveScaleLocked = true;
    applyLiveScales();
    emit liveScalesChanged(m_liveDiv, m_liveVoltDiv, m_liveAmpDiv);
  });

  m_chart = new QChart();
  m_chart->legend()->hide();
  m_chart->setAnimationOptions(QChart::NoAnimation);
  m_chart->setPlotAreaBackgroundVisible(true);
  m_chart->setMargins(QMargins(10, 10, 10, 10));

  m_view = new QChartView(m_chart, chartSide);
  m_view->setRenderHint(QPainter::Antialiasing, true);
  m_view->setRubberBand(QChartView::RectangleRubberBand);
  m_hoverMarker = new QGraphicsEllipseItem(-5.0, -5.0, 10.0, 10.0, m_chart);
  m_hoverMarker->setZValue(1000.0);
  m_hoverMarker->setVisible(false);
  m_hoverLabel = new QLabel(m_view->viewport());
  m_hoverLabel->setObjectName(QStringLiteral("waveHoverLabel"));
  m_hoverLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  m_hoverLabel->setTextFormat(Qt::PlainText);
  m_hoverLabel->setStyleSheet(QStringLiteral(
                                "QLabel { background: %1; color: %2; border: 1px solid %3; padding: 4px 6px; }")
                              .arg(Theme::surfaceRaised().name(), Theme::textPrimary().name(), Theme::border().name()));
  m_hoverLabel->hide();

  // 工作点分析没有时间序列：同一个位置改显示报告，切到「波形监控」就能看
  m_report = new QPlainTextEdit(chartSide);
  m_report->setReadOnly(true);
  m_report->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  m_report->setLineWrapMode(QPlainTextEdit::NoWrap);

  m_stack = new QStackedWidget(chartSide);
  m_stack->addWidget(m_view);
  m_stack->addWidget(m_report);
  chartLayout->addWidget(m_stack, 1);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes({240, 800});

  connect(m_allButton, &QPushButton::clicked, this, [this] { selectAll(true); });
  connect(m_noneButton, &QPushButton::clicked, this, [this] { selectAll(false); });
  connect(m_liveAutoButton, &QPushButton::clicked, this, &WaveformWindow::autoScale);
  connect(m_csvButton, &QPushButton::clicked, this, &WaveformWindow::exportCsv);
  connect(m_pngButton, &QPushButton::clicked, this, &WaveformWindow::exportImage);
  m_view->setMouseTracking(true);
  m_view->viewport()->setMouseTracking(true);
  m_view->viewport()->installEventFilter(this);

  connect(m_list, &QListWidget::itemChanged, this, [this](QListWidgetItem *) {
    if(m_building)
      return;
    // 实时页的曲线与坐标轴由 startLive 自己管，走 rebuild() 会把它们删掉
    // （m_liveSeries / m_liveAxisX 变成野指针，下一次刷新就闪退）
    if(isLive())
      updateLiveVisibility();
    else
      rebuild();
  });
  updateAnalysisRows();
  updateExportButtons();
}

void WaveformWindow::applyTheme()
{
  if(m_chart) {
    m_chart->setBackgroundBrush(Theme::surface());
    m_chart->setPlotAreaBackgroundBrush(Theme::surfaceAlt());
    m_chart->setTitleBrush(Theme::textMuted());
  }
  if(m_view)
    m_view->setBackgroundBrush(Theme::surface());
  update();
}

void WaveformWindow::closeEvent(QCloseEvent * event)
{
  stopLive();
  QWidget::closeEvent(event);
}

void WaveformWindow::hideHoverOverlay() const
{
  if(m_hoverMarker)
    m_hoverMarker->setVisible(false);
  if(m_hoverLabel)
    m_hoverLabel->hide();
}

void WaveformWindow::showHoverLabel(const QString & text, const QPoint & viewPos)
{
  if(!m_hoverLabel || !m_view)
    return;
  m_hoverLabel->setText(text);
  m_hoverLabel->adjustSize();
  const QSize size = m_hoverLabel->sizeHint();
  const QSize area = m_view->viewport()->size();
  int x = viewPos.x() + 12;
  int y = viewPos.y() + 12;
  if(x + size.width() > area.width())
    x = viewPos.x() - size.width() - 12;
  if(y + size.height() > area.height())
    y = viewPos.y() - size.height() - 12;
  x = std::max(0, std::min(x, std::max(0, area.width() - size.width())));
  y = std::max(0, std::min(y, std::max(0, area.height() - size.height())));
  m_hoverLabel->move(x, y);
  m_hoverLabel->show();
  m_hoverLabel->raise();
}

bool WaveformWindow::eventFilter(QObject * watched, QEvent * event)
{
  if(m_view && watched == m_view->viewport()) {
    if(event->type() == QEvent::MouseMove) {
      auto * mouseEvent = static_cast<QMouseEvent *>(event);
      if(mouseEvent->buttons() == Qt::NoButton) {
        const QString text = hoverTextAt(mouseEvent->pos());
        if(text.isEmpty())
          hideHoverOverlay();
        else
          showHoverLabel(text, mouseEvent->pos());
      }
      else {
        hideHoverOverlay();
      }
      return false;
    }
    if(event->type() == QEvent::Leave || event->type() == QEvent::MouseButtonPress
       || event->type() == QEvent::Wheel) {
      hideHoverOverlay();
      return false;
    }
    if(event->type() == QEvent::MouseButtonRelease) {
      auto * mouseEvent = static_cast<QMouseEvent *>(event);
      if(mouseEvent->button() == Qt::RightButton) {
        if(m_chart)
          m_chart->zoomReset();
        hideHoverOverlay();
        return true;
      }
    }
  }
  return QWidget::eventFilter(watched, event);
}

void WaveformWindow::setOptions(const SimulationOptions & options)
{
  m_options = options;
  if(m_kindBox) {
    const int index = m_kindBox->findData(int(options.kind));
    if(index >= 0) {
      QSignalBlocker blocker(m_kindBox);
      m_kindBox->setCurrentIndex(index);
    }
  }
  if(m_fftWindowBox) {
    const int index = m_fftWindowBox->findData(int(options.fftWindow));
    if(index >= 0) {
      QSignalBlocker blocker(m_fftWindowBox);
      m_fftWindowBox->setCurrentIndex(index);
    }
  }
  const auto setText = [](QLineEdit * edit, const QString & text) {
    if(edit)
      edit->setText(text);
  };
  setText(m_tStopEdit, formatEng(m_options.tStop, QStringLiteral("s"), 4));
  setText(m_tStepEdit, formatEng(m_options.tStep, QStringLiteral("s"), 4));
  setText(m_fStartEdit, formatEng(m_options.fStart, QStringLiteral("Hz"), 4));
  setText(m_fStopEdit, formatEng(m_options.fStop, QStringLiteral("Hz"), 4));
  setText(m_pointsEdit, QString::number(m_options.acPoints));
  setText(m_fftSegmentsEdit, QString::number(std::max(1, m_options.fftSegments)));
  updateAnalysisRows();
}

void WaveformWindow::updateAnalysisRows()
{
  if(!m_kindBox)
    return;
  const auto kind = AnalysisKind(m_kindBox->currentData().toInt());
  // 傅里叶分析内部跑的是瞬态，采样参数（停止时间 / 最大步长）与瞬态共用
  const bool transient = kind == AnalysisKind::Transient || kind == AnalysisKind::Fourier;
  const bool ac = kind == AnalysisKind::AC;
  const bool fourier = kind == AnalysisKind::Fourier;

  m_tStopEdit->setVisible(transient);
  m_tStepEdit->setVisible(transient);
  m_fStartEdit->setVisible(ac);
  m_fStopEdit->setVisible(ac);
  m_pointsEdit->setVisible(ac);
  m_fftWindowBox->setVisible(fourier);
  m_fftSegmentsEdit->setVisible(fourier);

  // 标签跟着字段一起显隐：遍历分析条里的 QLabel，按顺序配对
  const QList<QLabel *> labels = m_analysisBar->findChildren<QLabel *>();
  for(QLabel * label : labels) {
    const QString text = label->text();
    if(text == CSM_TR("Stop Time") || text == CSM_TR("Max Step"))
      label->setVisible(transient);
    else if(text == CSM_TR("Window") || text == CSM_TR("Segments"))
      label->setVisible(fourier);
    else if(text == CSM_TR("Start") || text == CSM_TR("Stop")
            || text == CSM_TR("Points"))
      label->setVisible(ac);
  }
}

void WaveformWindow::applyAnalysisFields()
{
  if(!m_kindBox)
    return;

  m_options.kind = AnalysisKind(m_kindBox->currentData().toInt());

  const auto parse = [](QLineEdit * edit, UnitKind unit, double * out) {
    if(!edit || edit->text().trimmed().isEmpty())
      return true; // 空着就沿用默认值
    bool ok = false;
    QString reason;
    const double value = parseQuantity(edit->text(), unit, &ok, &reason);
    if(!ok) {
      edit->setStyleSheet(QStringLiteral("border:1px solid ") + Theme::danger().name() + QStringLiteral(";"));
      return false;
    }
    edit->setStyleSheet(QString());
    *out = value;
    return true;
  };

  bool ok = true;
  if(m_options.kind == AnalysisKind::Transient || m_options.kind == AnalysisKind::Fourier) {
    ok = parse(m_tStopEdit, UnitKind::Second, &m_options.tStop) && ok;
    ok = parse(m_tStepEdit, UnitKind::Second, &m_options.tStep) && ok;
  }
  else if(m_options.kind == AnalysisKind::AC) {
    ok = parse(m_fStartEdit, UnitKind::Hertz, &m_options.fStart) && ok;
    ok = parse(m_fStopEdit, UnitKind::Hertz, &m_options.fStop) && ok;
    if(m_pointsEdit && !m_pointsEdit->text().trimmed().isEmpty()) {
      bool pointsOk = false;
      const int points = m_pointsEdit->text().toInt(&pointsOk);
      if(pointsOk && points >= 2)
        m_options.acPoints = points;
    }
  }
  if(m_options.kind == AnalysisKind::Fourier && m_fftWindowBox)
    m_options.fftWindow = FftWindow(m_fftWindowBox->currentData().toInt());
  if(m_options.kind == AnalysisKind::Fourier && m_fftSegmentsEdit
     && !m_fftSegmentsEdit->text().trimmed().isEmpty()) {
    bool segmentsOk = false;
    const int segments = m_fftSegmentsEdit->text().trimmed().toInt(&segmentsOk);
    if(segmentsOk && segments >= 1) {
      m_fftSegmentsEdit->setStyleSheet(QString());
      m_options.fftSegments = segments;
    }
    else {
      m_fftSegmentsEdit->setStyleSheet(QStringLiteral("border:1px solid ")
                                       + Theme::danger().name() + QStringLiteral(";"));
    }
  }
  Q_UNUSED(ok);
}

bool WaveformWindow::updateLiveCircuit(const Circuit & circuit,
                                       const QVector<QPair<QString, QString>> & probes)
{
  if(!m_live || !m_livePlaying)
    return false;

  // 测试点变了（例如节点编号变了）就要重建，否则原地更新即可
  if(probes != m_probes)
    return false;

  QString error;
  if(!m_live->updateCircuit(circuit, &error)) {
    m_info->setText(CSM_TR("Circuit update failed: %1").arg(error));
    return false;
  }

  m_liveCircuit = circuit;
  m_liveValuesCache.clear();
  m_liveValuesCacheTime = -1.0;
  m_info->setText(CSM_TR("Circuit updated, simulation continues"));
  emit liveUpdated(); // 立刻按新电流刷新 LED 等指示
  return true;
}

void WaveformWindow::setLiveScalePreferences(double timeDiv, double voltDiv, double ampDiv)
{
  const auto pick = [](QComboBox * box, double value) {
    if(!box || box->count() == 0 || value <= 0.0)
      return;
    int best = 0;
    double bestDiff = std::abs(box->itemData(0).toDouble() - value);
    for(int i = 1; i < box->count(); ++i) {
      const double diff = std::abs(box->itemData(i).toDouble() - value);
      if(diff < bestDiff) {
        bestDiff = diff;
        best = i;
      }
    }
    QSignalBlocker blocker(box);
    box->setCurrentIndex(best);
  };
  pick(m_liveWindowBox, timeDiv);
  pick(m_liveVoltDivBox, voltDiv);
  pick(m_liveAmpDivBox, ampDiv);
}

void WaveformWindow::setResult(const SimulationResult & result)
{
  stopLive();
  m_result = result;

  // 工作点分析：静态页直接显示报告文本（没有时间序列可画）
  const bool dcReport = result.kind == AnalysisKind::OperatingPoint
                        && !result.report.isEmpty();
  if(m_report && m_stack) {
    m_report->setPlainText(dcReport ? result.report : QString());
    m_stack->setCurrentIndex(dcReport ? 1 : 0);
  }

  populateList();
  rebuild();
  setWindowTitle(CSM_TR("Waveform Viewer — %1 — Circuit Master").arg(kindName(result.kind)));
  updateExportButtons();
}

void WaveformWindow::populateList()
{
  m_building = true;
  m_list->clear();

  const bool hasProbes = !m_result.probeWaves.isEmpty();
  for(int i = 0; i < m_result.waves.size(); ++i) {
    const Signal & s = m_result.waves.at(i);
    auto * item = new QListWidgetItem(swatch(colorFor(i)), s.name);
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    const bool isVoltage = s.name.startsWith(QLatin1String("V("));
    if(hasProbes)
      item->setCheckState(m_result.probeWaves.contains(i) ? Qt::Checked : Qt::Unchecked);
    else
      item->setCheckState(isVoltage ? Qt::Checked : Qt::Unchecked);
    QString tip = s.name;
    if(s.name.startsWith(QLatin1String("V("))) {
      bool ok = false;
      const int node = s.name.mid(2, s.name.size() - 3).toInt(&ok);
      if(ok && node >= 1 && node <= m_result.nodeLabels.size())
        tip = QStringLiteral("%1\n%2").arg(s.name, m_result.nodeLabels.at(node - 1));
    }
    item->setToolTip(tip);
    m_list->addItem(item);
  }

  bool anyChecked = false;
  for(int i = 0; i < m_list->count(); ++i) {
    if(m_list->item(i)->checkState() == Qt::Checked)
      anyChecked = true;
  }
  if(!anyChecked && !hasProbes) {
    for(int i = 0; i < std::min(3, m_list->count()); ++i)
      m_list->item(i)->setCheckState(Qt::Checked);
  }
  m_building = false;
  m_list->clearSelection();
  m_list->setCurrentRow(-1);
}

void WaveformWindow::rebuild()
{
  hideHoverOverlay();
  if(!m_chart)
    return;

  // 实时页的曲线与坐标轴由 startLive / liveTick 自己管，这里再 removeAllSeries
  // 会把 m_liveSeries 与 m_liveAxisX/Y 变成野指针 —— 点「全选」就闪退
  if(isLive())
    return;

  m_chart->removeAllSeries();
  const QList<QAbstractAxis *> oldAxes = m_chart->axes();
  for(QAbstractAxis * axis : oldAxes) {
    m_chart->removeAxis(axis);
    delete axis;
  }

  m_chart->setTitle(QString());

  QVector<int> selected;
  for(int i = 0; i < m_list->count(); ++i) {
    if(m_list->item(i)->checkState() == Qt::Checked)
      selected.append(i);
  }

  const int pointCount = m_result.waves.isEmpty() ? 0 : m_result.waves.first().y.size();
  if(selected.isEmpty() || m_result.waves.isEmpty()) {
    // 工作点分析没有时间序列，和「没有测试点」不是一回事，别让用户误会
    if(m_result.kind == AnalysisKind::OperatingPoint && !m_result.report.isEmpty()) {
      m_chart->setTitle(
        CSM_TR("A DC operating point has no time series\nSee the report on this page; switch to Live Scope for waveforms"));
      m_info->setText(CSM_TR("Operating point analysis: steady-state values."));
    }
    else {
      m_chart->setTitle(CSM_TR("Nothing to plot\nPlace a voltage (TP) or current (IP) test point and run again"));
      m_info->setText(CSM_TR("No test points, the waveform is empty."));
    }
    return;
  }

  struct Range {
    double min = std::numeric_limits<double>::max();
    double max = -std::numeric_limits<double>::max();
    bool valid() const
    {
      return max >= min;
    }
  };

  double xmin = std::numeric_limits<double>::max();
  double xmax = -std::numeric_limits<double>::max();
  Range volts;
  Range amps;
  Range others;

  for(int index : selected) {
    const Signal & s = m_result.waves.at(index);
    Range & range = s.unit == QLatin1String("V") ? volts
                    : s.unit == QLatin1String("A")          ? amps
                    : others;
    for(double v : s.x) {
      xmin = std::min(xmin, v);
      xmax = std::max(xmax, v);
    }
    for(double v : s.y) {
      range.min = std::min(range.min, v);
      range.max = std::max(range.max, v);
    }
  }
  if(!(xmax > xmin))
    xmax = xmin + 1.0;

  const bool ac = m_result.kind == AnalysisKind::AC;
  const bool fourier = m_result.kind == AnalysisKind::Fourier;
  const bool frequencyDomain = ac || fourier;

  // 时间轴 / 频率轴自动选择单位，避免出现 0.00125 这样的刻度
  double xFactor = 1.0;
  QString xUnit = QStringLiteral("s");
  if(fourier) {
    const double magnitude = std::max(std::abs(xmin), std::abs(xmax));
    if(magnitude >= 1e6) {
      xFactor = 1e-6;
      xUnit = QStringLiteral("MHz");
    }
    else if(magnitude >= 1e3) {
      xFactor = 1e-3;
      xUnit = QStringLiteral("kHz");
    }
    else {
      xUnit = QStringLiteral("Hz");
    }
  }
  else if(!ac) {
    const double magnitude = std::max(std::abs(xmin), std::abs(xmax));
    if(magnitude < 1e-6) {
      xFactor = 1e9;
      xUnit = QStringLiteral("ns");
    }
    else if(magnitude < 1e-3) {
      xFactor = 1e6;
      xUnit = QStringLiteral("µs");
    }
    else if(magnitude < 1.0) {
      xFactor = 1e3;
      xUnit = QStringLiteral("ms");
    }
  }

  QAbstractAxis * axisX = nullptr;
  bool logX = false;
  if(ac) {
    // 用 log10(f) 作为横轴，配合类别轴实现等间距的十倍频刻度
    auto * categoryAxis = new QCategoryAxis();
    const double lo = std::log10(std::max(xmin, 1e-12));
    const double hi = std::log10(std::max(xmax, 1e-11));
    categoryAxis->setRange(lo, hi);
    categoryAxis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    for(int decade = int(std::ceil(lo)); decade <= int(std::floor(hi)); ++decade) {
      QString label = formatEng(std::pow(10.0, decade), QString(), 2);
      label.remove(QLatin1Char(' '));
      categoryAxis->append(label, double(decade));
    }
    categoryAxis->setTitleText(CSM_TR("Frequency (Hz)"));
    axisX = categoryAxis;
    logX = true;
  }
  else if(fourier) {
    // 傅里叶谱的频点是等间隔的，用线性频率轴
    auto * valueAxis = new QValueAxis();
    valueAxis->setRange(xmin * xFactor, xmax * xFactor);
    valueAxis->setTickCount(11);
    valueAxis->setLabelFormat(QStringLiteral("%.4g"));
    valueAxis->setTitleText(CSM_TR("Frequency (%1)").arg(xUnit));
    axisX = valueAxis;
  }
  else {
    auto * valueAxis = new QValueAxis();
    // 时间轴严格止于仿真结束时间，按 10 格等分
    valueAxis->setRange(xmin * xFactor, xmax * xFactor);
    valueAxis->setTickCount(11);
    valueAxis->setLabelFormat(QStringLiteral("%.4g"));
    valueAxis->setTitleText(CSM_TR("Time (%1)").arg(xUnit));
    axisX = valueAxis;
  }

  // 电压与电流同时存在时使用左右双 Y 轴，避免 mA 级电流被 V 级电压压平
  const bool dualAxis = !frequencyDomain && volts.valid() && amps.valid();

  auto scaleFor = [](const Range & range, QString * prefix) {
    const double magnitude = std::max(std::abs(range.min), std::abs(range.max));
    if(magnitude > 0.0 && magnitude < 1e-4) {
      *prefix = QStringLiteral("µ");
      return 1e6;
    }
    if(magnitude > 0.0 && magnitude < 1.0) {
      *prefix = QStringLiteral("m");
      return 1e3;
    }
    *prefix = QString();
    return 1.0;
  };

  QString voltagePrefix;
  QString currentPrefix;
  const double voltageScale = volts.valid() ? scaleFor(volts, &voltagePrefix) : 1.0;
  const double currentScale = amps.valid() ? scaleFor(amps, &currentPrefix) : 1.0;

  // 电压 / 电流探针的列表标签要和各自坐标轴实际使用的单位一致。
  // 两个轴分开算量程，所以这里按 unit 分别套用 V / A 的当前前缀。
  QString voltageUnitLabel = CSM_TR("Voltage (%1V)").arg(voltagePrefix);
  voltageUnitLabel.replace(QStringLiteral(" ("), QStringLiteral("("));
  QString currentUnitLabel = CSM_TR("Current (%1A)").arg(currentPrefix);
  currentUnitLabel.replace(QStringLiteral(" ("), QStringLiteral("("));
  if(m_list) {
    QSignalBlocker blocker(m_list);
    for(int i = 0; i < m_result.waves.size(); ++i) {
      Signal & wave = m_result.waves[i];
      if(wave.unit == QLatin1String("V"))
        wave.yScale = voltageScale;
      else if(wave.unit == QLatin1String("A"))
        wave.yScale = currentScale;
      else
        wave.yScale = 1.0;
      const QString unitLabel = wave.unit == QLatin1String("V") ? voltageUnitLabel
                                : wave.unit == QLatin1String("A") ? currentUnitLabel
                                : QString();
      if(unitLabel.isEmpty())
        continue;
      const int bracket = wave.name.indexOf(QStringLiteral(" ["));
      if(bracket < 0)
        continue;
      const QString name = wave.name.left(bracket) + QStringLiteral(" [")
                           + unitLabel + QStringLiteral("]");
      if(wave.name == name)
        continue;
      wave.name = name;
      if(i < m_list->count())
        m_list->item(i)->setText(name);
    }
  }

  auto * axisY = new QValueAxis();
  QString yTitle;
  if(frequencyDomain) {
    applyFixedTicks(axisY, others.min, others.max, 6);
    yTitle = CSM_TR("Magnitude (dB)");
  }
  else if(dualAxis) {
    applyFixedTicks(axisY, volts.min * voltageScale, volts.max * voltageScale, 6);
    yTitle = CSM_TR("Voltage (%1V)").arg(voltagePrefix);
  }
  else if(volts.valid()) {
    applyFixedTicks(axisY, volts.min * voltageScale, volts.max * voltageScale, 6);
    yTitle = CSM_TR("Voltage (%1V)").arg(voltagePrefix);
  }
  else if(amps.valid()) {
    applyFixedTicks(axisY, amps.min * currentScale, amps.max * currentScale, 6);
    yTitle = CSM_TR("Current (%1A)").arg(currentPrefix);
  }
  else {
    applyFixedTicks(axisY, others.min, others.max, 6);
    yTitle = CSM_TR("Value");
  }
  axisY->setLabelFormat(QStringLiteral("%.4g"));
  axisY->setTitleText(yTitle);

  QValueAxis * axisY2 = nullptr;
  if(dualAxis) {
    axisY2 = new QValueAxis();
    applyFixedTicks(axisY2, amps.min * currentScale, amps.max * currentScale, 6);
    axisY2->setLabelFormat(QStringLiteral("%.4g"));
    axisY2->setTitleText(CSM_TR("Current (%1A)").arg(currentPrefix));
    axisY2->setGridLineVisible(false);
  }

  const QVector<QPair<QAbstractAxis *, Qt::Alignment>> axisList = {
    {axisX, Qt::AlignBottom}, {axisY, Qt::AlignLeft}, {axisY2, Qt::AlignRight}
  };
  for(const auto & entry : axisList) {
    if(!entry.first)
      continue;
    QAbstractAxis * axis = entry.first;
    axis->setGridLineColor(Theme::border());
    axis->setLinePenColor(Theme::textMuted());
    axis->setLabelsColor(Theme::textSecondary());
    axis->setTitleBrush(QColor(0x47, 0x55, 0x69));
    m_chart->addAxis(axis, entry.second);
  }

  for(int index : selected) {
    const Signal & s = m_result.waves.at(index);
    auto * series = new QLineSeries();
    series->setName(s.name);
    series->setPen(QPen(colorFor(index), 1.8));
    const int count = std::min(s.x.size(), s.y.size());
    const double yScale = s.unit == QLatin1String("V") ? voltageScale
                          : s.unit == QLatin1String("A")                  ? currentScale
                          : 1.0;
    for(int i = 0; i < count; ++i) {
      // 万用表的交流档在一个周期攒满之前是 NaN，跳过这些点，
      // 直接交给 QLineSeries 会让整条曲线消失
      if(!std::isfinite(s.y.at(i)))
        continue;
      const double xValue = logX ? std::log10(std::max(s.x.at(i), 1e-12))
                            : s.x.at(i) * xFactor;
      series->append(xValue, s.y.at(i) * yScale);
    }
    m_chart->addSeries(series);
    series->attachAxis(axisX);
    if(axisY2 && s.unit == QLatin1String("A"))
      series->attachAxis(axisY2);
    else
      series->attachAxis(axisY);
  }

  m_info->setText(CSM_TR("%1 signals, %2 selected\n%3 data points")
                  .arg(m_result.waves.size())
                  .arg(selected.size())
                  .arg(pointCount));
}

void WaveformWindow::applyLiveScales()
{
  if(!m_liveAxisY)
    return;
  hideHoverOverlay();

  QString currentPrefix;
  if(m_liveAmpDiv < 1e-3) {
    currentPrefix = QStringLiteral("µ");
    m_liveCurrentScale = 1e6;
  }
  else if(m_liveAmpDiv < 1.0) {
    currentPrefix = QStringLiteral("m");
    m_liveCurrentScale = 1e3;
  }
  else {
    m_liveCurrentScale = 1.0;
  }
  const QString currentTitle = CSM_TR("Current (%1A)").arg(currentPrefix);
  QString currentUnitLabel = currentTitle;
  currentUnitLabel.replace(QStringLiteral(" ("), QStringLiteral("("));

  QString voltagePrefix;
  if(m_liveVoltDiv < 1e-3) {
    voltagePrefix = QStringLiteral("µ");
    m_liveVoltageScale = 1e6;
  }
  else if(m_liveVoltDiv < 1.0) {
    voltagePrefix = QStringLiteral("m");
    m_liveVoltageScale = 1e3;
  }
  else {
    m_liveVoltageScale = 1.0;
  }
  const QString voltageTitle = CSM_TR("Voltage (%1V)").arg(voltagePrefix);
  QString voltageUnitLabel = voltageTitle;
  voltageUnitLabel.replace(QStringLiteral(" ("), QStringLiteral("("));

  // 电压 / 电流标签跟着各自的每格档位走：
  // 500 mV/格 → mV，200 µA/格 → µA，1 mA/格 → mA。
  if(m_list) {
    QSignalBlocker blocker(m_list);
    for(int i = 0; i < m_liveBuffers.size(); ++i) {
      Signal & wave = m_liveBuffers[i];
      const QString unitLabel = wave.unit == QLatin1String("V") ? voltageUnitLabel
                                : wave.unit == QLatin1String("A") ? currentUnitLabel
                                : QString();
      if(wave.unit == QLatin1String("V"))
        wave.yScale = m_liveVoltageScale;
      else if(wave.unit == QLatin1String("A"))
        wave.yScale = m_liveCurrentScale;
      else
        wave.yScale = 1.0;
      if(unitLabel.isEmpty())
        continue;
      const int bracket = wave.name.indexOf(QStringLiteral(" ["));
      if(bracket >= 0) {
        const QString name = wave.name.left(bracket) + QStringLiteral(" [")
                             + unitLabel + QStringLiteral("]");
        wave.name = name;
        if(i < m_list->count())
          m_list->item(i)->setText(name);
        if(i < m_liveSeries.size())
          m_liveSeries[i]->setName(name);
      }
    }
  }

  const bool leftIsCurrent = !m_liveHasVoltage && m_liveHasCurrent;
  if(leftIsCurrent)
    m_liveAxisY->setTitleText(currentTitle);
  else
    m_liveAxisY->setTitleText(voltageTitle);

  m_liveAxisY->setTickCount(7);
  const double leftDiv = leftIsCurrent ? m_liveAmpDiv : m_liveVoltDiv;
  const double leftScale = leftIsCurrent ? m_liveCurrentScale : m_liveVoltageScale;
  m_liveAxisY->setRange(-3.0 * leftDiv * leftScale, 3.0 * leftDiv * leftScale);

  if(m_liveAxisY2) {
    m_liveAxisY2->setTickCount(7);
    m_liveAxisY2->setTitleText(currentTitle);
    m_liveAxisY2->setRange(-3.0 * m_liveAmpDiv * m_liveCurrentScale,
                           3.0 * m_liveAmpDiv * m_liveCurrentScale);
  }
  updateLiveSeries();
}

/// 启动后按峰值选一次量程；之后只有在波形超出量程时才自动放大，
/// 不会随信号变化来回跳动（缩小需用户手动调整）。
void WaveformWindow::autoPickLiveScales()
{
  double voltPeak = 0.0;
  double ampPeak = 0.0;
  int samples = 0;
  for(const Signal & wave : m_liveBuffers) {
    samples = std::max(samples, int(wave.y.size()));
    for(double value : wave.y) {
      if(wave.unit == QLatin1String("V"))
        voltPeak = std::max(voltPeak, std::abs(value));
      else
        ampPeak = std::max(ampPeak, std::abs(value));
    }
  }

  // 数据太少时不判断，避免把启动瞬间的 0 V 当成峰值
  if(samples < 50)
    return;

  // 用户手动选过档位：不再自动换挡，哪怕信号超出了量程。
  // 想恢复自动，点「自动缩放」即可。
  if(m_liveScaleLocked)
    return;

  const bool needInitial = !m_liveAutoScaled;

  // 初次自动量程要等波形展开：刚启动（或刚换了时基重启）时缓冲区里只有
  // 一小段贴着 0 的波形，按它算峰值会选到最灵敏的档（50 mV/格），
  // 等于把后面真正的大信号全裁掉。
  if(needInitial) {
    double span = 0.0;
    for(const Signal & wave : m_liveBuffers) {
      if(wave.x.size() >= 2)
        span = std::max(span, wave.x.last() - wave.x.first());
    }
    // 知道周期就至少看满一个周期：只看半截波形会把峰值估小，
    // 选到偏小的档，后面真正的大信号反而被裁掉。
    // 上限压到窗口本身：缓冲区最多留 2×窗口 的数据，要求超过它就永远等不到
    const double period = estimateLivePeriod();
    const double need = std::min(
                          m_liveWindow,
                          period > 0.0 ? std::max(period, m_liveWindow * 0.25) : m_liveWindow * 0.5);
    if(span < need)
      return;
  }
  const bool voltageClipped = m_liveHasVoltage && voltPeak > m_liveVoltDiv * 2.9;
  const bool currentClipped = m_liveHasCurrent && ampPeak > m_liveAmpDiv * 2.9;
  if(!needInitial && !voltageClipped && !currentClipped)
    return;

  auto pick = [](QComboBox * box, double peak) {
    if(!box || peak <= 0.0)
      return;
    // 程序换挡不能走「用户手动换挡」那条信号，否则下一次就被锁死了
    QSignalBlocker blocker(box);
    // 峰值占据约 2.5 格：选“不小于 peak/2.5 的最小档”，保证不超出 ±3 格
    const double target = peak / 2.5;
    int best = box->count() - 1;
    for(int i = 0; i < box->count(); ++i) {
      if(box->itemData(i).toDouble() >= target) {
        best = i;
        break;
      }
    }
    box->setCurrentIndex(best);
  };

  if(m_liveHasVoltage && (needInitial || voltageClipped))
    pick(m_liveVoltDivBox, voltPeak);
  if(m_liveHasCurrent && (needInitial || currentClipped))
    pick(m_liveAmpDivBox, ampPeak);

  m_liveVoltDiv = m_liveVoltDivBox->currentData().toDouble();
  m_liveAmpDiv = m_liveAmpDivBox->currentData().toDouble();
  m_liveAutoScaled = true;
  applyLiveScales();
}

void WaveformWindow::autoPickLiveTimeBase()
{
  // 时基默认 500 µs/格 = 5 ms 窗口。碰上 1 MHz 的电路就是 5000 个周期挤在
  // 一屏里 —— 画出来是一整块墨，看着像「波形不对」。这里按电路里最快的
  // 信号自动挑一个能看清的档位：屏幕上大约 10 个周期。
  if(!m_liveWindowBox || m_liveWindowBox->count() == 0)
    return;

  double fmax = 0.0;
  for(const Component & comp : m_liveCircuit.components) {
    if(!isSource(comp.type))
      continue;
    if(comp.function == SourceFunction::Sine && comp.frequency > 0.0)
      fmax = std::max(fmax, comp.frequency);
    else if(comp.function == SourceFunction::Pulse && comp.pulsePeriod > 0.0)
      fmax = std::max(fmax, 1.0 / comp.pulsePeriod);
  }
  if(fmax <= 0.0)
    return;

  const double wantDiv = 1.0 / fmax;            // 窗口 = 10 格 ≈ 10 个周期
  const double currentDiv = m_liveWindowBox->currentData().toDouble();
  if(currentDiv <= wantDiv * 4.0)
    return;                                    // 已经够细，不动用户的选择

  int best = 0;
  double bestErr = 1e30;
  for(int i = 0; i < m_liveWindowBox->count(); ++i) {
    const double div = m_liveWindowBox->itemData(i).toDouble();
    if(div <= 0.0)
      continue;
    const double err = std::abs(std::log(div / wantDiv));
    if(err < bestErr) {
      bestErr = err;
      best = i;
    }
  }
  QSignalBlocker blocker(m_liveWindowBox);
  m_liveWindowBox->setCurrentIndex(best);
}

void WaveformWindow::restartLiveEngine()
{
  m_live = std::make_unique<LiveTransient>();

  // 步长 = min(时基步长, 电路要求, 静态 Max Step)，再用「每窗口步数预算」兜底。
  // 时基只决定窗口宽度，不能把积分步长放粗到跨过开关周期 —— 那样看到的是
  // 混叠出来的假象（1 s/格时 20 ms 步长会让反激输出从 ±300 V 塌成 0）；
  // 但预算不设又不行：10 s 窗口按 769 ns 算要 1300 万步。
  const double divStep = std::max(m_liveWindow / kLiveSamples, 1e-12);
  const double suggested = m_liveCircuit.suggestedMaxStep();
  double wanted = suggested;
  if(m_livePreferredStep > 0.0)
    wanted = wanted > 0.0 ? std::min(wanted, m_livePreferredStep) : m_livePreferredStep;
  double step = wanted > 0.0 ? std::min(divStep, wanted) : divStep;
  step = std::max(step, m_liveWindow / kLiveStepBudget);
  QString error;
  if(!m_live->start(m_liveCircuit, step, &error)) {
    m_live.reset();
    m_info->setText(CSM_TR("Cannot start the live simulation: %1").arg(error));
    return;
  }

  for(Signal & buffer : m_liveBuffers) {
    buffer.x.clear();
    buffer.y.clear();
  }
  m_liveValuesCache.clear();
  m_liveValuesCacheTime = -1.0;
  // 不重置 m_liveAutoScaled：换时基不该把电压/电流量程也重选一遍。
  updateLiveDecimation();
  for(QLineSeries * series : m_liveSeries)
    series->clear();
}

void WaveformWindow::updateLiveVisibility()
{
  if(!m_live)
    return;
  for(int i = 0; i < m_liveSeries.size() && i < m_list->count(); ++i) {
    const bool on = m_list->item(i)->checkState() == Qt::Checked;
    if(m_liveSeries.at(i))
      m_liveSeries.at(i)->setVisible(on);
  }
}

void WaveformWindow::updateLiveDecimation()
{
  const double h = m_live ? m_live->step() : 1e-5;
  const double pointsPerWindow = m_liveWindow / std::max(h, 1e-12);
  m_liveDecimation = std::max(1, int(std::ceil(pointsPerWindow / 4000.0)));
  m_liveSampleCounter = 0;
}

double WaveformWindow::liveTime() const
{
  return m_live ? m_live->time() : 0.0;
}

double WaveformWindow::liveStep() const
{
  return m_live ? m_live->step() : 0.0;
}

void WaveformWindow::startLive(const Circuit & circuit,
                               const QVector<QPair<QString, QString>> & probes)
{
  hideHoverOverlay();
  m_liveThrottled = false;
  if(m_liveTimer)
    m_liveTimer->setInterval(kLiveStepIntervalMs);
  m_restartingLive = true;
  stopLive();
  m_restartingLive = false;
  m_probes = probes;
  m_liveCircuit = circuit;
  autoPickLiveTimeBase();

  if(!m_liveTimer)
    return;

  m_liveBuffers.clear();
  for(const QPair<QString, QString> & probe : probes) {
    Signal wave;
    wave.name = probe.first;
    wave.unit = probe.second.startsWith(QLatin1String("V(")) ? QStringLiteral("V")
                : QStringLiteral("A");
    m_liveBuffers.append(wave);
  }

  m_building = true;
  m_list->clear();
  for(int i = 0; i < probes.size(); ++i) {
    auto * item = new QListWidgetItem(swatch(colorFor(i)), probes.at(i).first);
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    item->setCheckState(Qt::Checked);
    m_list->addItem(item);
  }
  m_building = false;

  m_chart->removeAllSeries();
  const QList<QAbstractAxis *> oldAxes = m_chart->axes();
  for(QAbstractAxis * axis : oldAxes) {
    m_chart->removeAxis(axis);
    delete axis;
  }

  bool hasVoltage = false;
  bool hasCurrent = false;
  for(const Signal & wave : m_liveBuffers) {
    if(wave.unit == QLatin1String("V"))
      hasVoltage = true;
    else
      hasCurrent = true;
  }
  m_liveHasVoltage = hasVoltage;
  m_liveHasCurrent = hasCurrent;
  m_liveAutoScaled = false;
  m_liveScaleLocked = false; // 新的一次运行，重新按峰值自动选量程
  m_liveVoltDiv = m_liveVoltDivBox->currentData().toDouble();
  m_liveAmpDiv = m_liveAmpDivBox->currentData().toDouble();
  if(m_liveVoltWidget)
    m_liveVoltWidget->setVisible(hasVoltage);
  if(m_liveAmpWidget)
    m_liveAmpWidget->setVisible(hasCurrent);

  m_liveAxisX = new QValueAxis();
  m_liveAxisX->setLabelFormat(QStringLiteral("%.4g"));
  m_liveAxisX->setTickCount(11);
  m_chart->addAxis(m_liveAxisX, Qt::AlignBottom);

  m_liveAxisY = new QValueAxis();
  m_liveAxisY->setLabelFormat(QStringLiteral("%.4g"));
  m_liveAxisY->setTickCount(7);
  m_liveAxisY->setTitleText(hasVoltage ? CSM_TR("Voltage (V)")
                            : CSM_TR("Current (A)"));
  m_chart->addAxis(m_liveAxisY, Qt::AlignLeft);

  m_liveAxisY2 = nullptr;
  if(hasVoltage && hasCurrent) {
    m_liveAxisY2 = new QValueAxis();
    m_liveAxisY2->setLabelFormat(QStringLiteral("%.4g"));
    m_liveAxisY2->setTickCount(7);
    m_liveAxisY2->setTitleText(CSM_TR("Current (A)"));
    m_liveAxisY2->setGridLineVisible(false);
    m_chart->addAxis(m_liveAxisY2, Qt::AlignRight);
  }

  m_liveSeries.clear();
  for(int i = 0; i < probes.size(); ++i) {
    auto * series = new QLineSeries();
    series->setName(probes.at(i).first);
    series->setPen(QPen(colorFor(i), 1.8));
    m_chart->addSeries(series);
    series->attachAxis(m_liveAxisX);
    const bool current = m_liveBuffers.at(i).unit == QLatin1String("A") && m_liveAxisY2;
    series->attachAxis(current ? m_liveAxisY2 : m_liveAxisY);
    m_liveSeries.append(series);
  }

  updateLiveVisibility();
  m_liveDiv = m_liveWindowBox->currentData().toDouble();
  m_liveWindow = m_liveDiv * 10.0;
  m_liveAxisX->setRange(0.0, m_liveWindow);
  applyLiveScales();

  m_chart->setTitle(QString());
  m_liveControls->setVisible(true);
  if(m_tipLabel)
    m_tipLabel->setVisible(false);
  // 实时模式没有「分析参数」的概念，整条收起
  if(m_analysisBar)
    m_analysisBar->setVisible(false);
  setWindowTitle(CSM_TR("Live Scope — Circuit Master"));
  m_info->setText(m_liveBuffers.isEmpty()
                  ? CSM_TR("No test points in the circuit, the waveform is empty.\n"
                           "Add a voltage (TP) or current (IP) test point and run again.")
                  : CSM_TR("Live simulation starting…"));

  restartLiveEngine();
  m_liveClock.start();
  setLivePlaying(true);
  liveTick();
  emit liveStateChanged(true);
}

void WaveformWindow::stopLiveScope()
{
  stopLive();
}

void WaveformWindow::setLiveThrottled(bool throttled)
{
  if(m_liveThrottled == throttled)
    return;
  m_liveThrottled = throttled;
  if(m_liveTimer)
    m_liveTimer->setInterval(throttled ? kLiveBackgroundIntervalMs : kLiveStepIntervalMs);
  if(!throttled)
    m_liveDisplayPending = true;
}

void WaveformWindow::stopLive()
{
  hideHoverOverlay();
  const bool wasLive = m_live != nullptr;
  if(m_liveTimer)
    m_liveTimer->stop();
  m_livePlaying = false;
  m_live.reset();
  m_liveBuffers.clear();
  m_liveValuesCache.clear();
  m_liveValuesCacheTime = -1.0;
  m_liveSeries.clear();
  m_liveAxisX = nullptr;
  m_liveAxisY = nullptr;
  m_liveAxisY2 = nullptr;
  if(m_liveControls)
    m_liveControls->setVisible(false);
  if(m_tipLabel)
    m_tipLabel->setVisible(true);
  if(m_analysisBar)
    m_analysisBar->setVisible(true);
  if(wasLive && !m_restartingLive)
    emit liveStateChanged(false);
  updateExportButtons();
}

void WaveformWindow::setLivePlaying(bool playing)
{
  hideHoverOverlay();
  m_livePlaying = playing;
  if(m_liveButton)
    m_liveButton->setText(playing ? CSM_TR("Pause") : CSM_TR("Resume"));
  if(!m_liveTimer)
    return;
  if(playing) {
    m_liveClock.restart();
    m_liveDisplayPending = true;
    m_liveTimer->start();
  }
  else {
    m_liveTimer->stop();
    // 暂停后马上把最新一拍画出来：测试和用户都不该看到停在上一帧的波形
    updateLiveDisplay();
  }
  updateExportButtons();
}

void WaveformWindow::updateExportButtons()
{
  const bool live = isLive();
  const bool liveReady = live && !m_livePlaying && !m_liveBuffers.isEmpty();
  if(m_csvButton)
    m_csvButton->setEnabled(live ? liveReady : !m_result.waves.isEmpty());
  if(m_pngButton)
    m_pngButton->setEnabled(live ? liveReady : true);
}

QHash<int, double> WaveformWindow::liveBlownCapacitors() const
{
  return m_live ? m_live->reverseCapacitors() : QHash<int, double>();
}

QHash<int, double> WaveformWindow::liveOvervoltedCapacitors() const
{
  return m_live ? m_live->overvoltedCapacitors() : QHash<int, double>();
}

double WaveformWindow::liveValue(const QString & name) const
{
  if(!m_live)
    return 0.0;
  const int index = m_live->signalNames().indexOf(name);
  if(index < 0)
    return 0.0;
  // 同一拍里可能被 LED / 探针 / 万用表连续问很多次，按时刻缓存一份
  const double time = m_live->time();
  if(m_liveValuesCacheTime != time || m_liveValuesCache.isEmpty()) {
    m_liveValuesCache = m_live->values();
    m_liveValuesCacheTime = time;
  }
  return index < m_liveValuesCache.size() ? m_liveValuesCache.at(index) : 0.0;
}

void WaveformWindow::updateLiveSeries()
{
  if(m_liveSeries.size() != m_liveBuffers.size() || !m_liveAxisX)
    return;
  const double time = m_live ? m_live->time() : 0.0;
  double timeScale = 1.0;
  if(m_liveWindow < 1e-6)
    timeScale = 1e9;
  else if(m_liveWindow < 1e-3)
    timeScale = 1e6;
  else if(m_liveWindow < 1.0)
    timeScale = 1e3;
  const double timeOffset = std::max(0.0, time - m_liveWindow);
  for(int i = 0; i < m_liveSeries.size(); ++i) {
    QVector<QPointF> points;
    const Signal & wave = m_liveBuffers.at(i);
    points.reserve(wave.x.size());
    for(int k = 0; k < wave.x.size(); ++k) {
      if(wave.x.at(k) < timeOffset)
        continue;
      if(!std::isfinite(wave.y.at(k)))
        continue;
      points.append(QPointF((wave.x.at(k) - timeOffset) * timeScale,
                            wave.y.at(k) * wave.yScale));
    }
    m_liveSeries[i]->replace(points);
  }
}

void WaveformWindow::liveTick()
{
  if(!m_live || !m_livePlaying)
    return;

  QString error;
  const QStringList names = m_live->signalNames();
  QVector<int> indices;
  for(const QPair<QString, QString> & probe : m_probes)
    indices.append(names.indexOf(probe.second));

  // 只推进一个小时间片，然后回到事件循环。以前一次最多跑 4000 步，
  // 开关电路要占住 UI 线程 40–50 ms，放大 / 拖动图纸自然发卡。
  QElapsedTimer slice;
  slice.start();
  const double sliceMs = m_liveThrottled ? kLiveBackgroundSliceMs : kLiveStepSliceMs;
  const qint64 budgetNs = qint64(sliceMs * m_liveSpeed * 1e6);
  constexpr int kMaxStepsPerSlice = 4000;
  int steps = 0;
  while(steps < kMaxStepsPerSlice
        && (steps == 0 || slice.nsecsElapsed() < budgetNs)) {
    if(!m_live->advance(1, &error)) {
      setLivePlaying(false);
      m_info->setText(CSM_TR("Live simulation stopped: %1").arg(error));
      return;
    }
    ++steps;
    const bool keep = (m_liveSampleCounter % m_liveDecimation == 0);
    ++m_liveSampleCounter;
    if(!keep)
      continue;

    const double sampleTime = m_live->time();
    const QVector<double> values = m_live->values();
    for(int i = 0; i < m_liveBuffers.size(); ++i) {
      const int index = indices.at(i);
      if(index < 0 || index >= values.size())
        continue;
      m_liveBuffers[i].x.append(sampleTime);
      m_liveBuffers[i].y.append(values.at(index));
    }
  }

  // 每个时间片都刷新一次当前值缓存，LED / 测量探针 / 万用表随时读到最新值
  const QVector<double> currentValues = m_live->values();
  if(!currentValues.isEmpty()) {
    m_liveValuesCache = currentValues;
    m_liveValuesCacheTime = m_live->time();
  }

  // 图表和 LED 的刷新降到约 30 Hz；求解本身不必每片都重画。
  // 启动 / 恢复 / 从后台切回时强制画一次，首帧和最后一帧不能等。
  if(!m_liveDisplayPending && m_liveClock.elapsed() < kLiveDisplayIntervalMs)
    return;
  m_liveDisplayPending = false;
  m_liveClock.restart();

  updateLiveDisplay();
}

void WaveformWindow::updateLiveDisplay()
{
  if(!m_live)
    return;

  const double h = m_live->step();
  emit liveUpdated();

  const double time = m_live->time();
  const double cutoff = time - 2.0 * m_liveWindow;
  for(int i = 0; i < m_liveBuffers.size(); ++i) {
    int drop = 0;
    while(drop < m_liveBuffers.at(i).x.size()
          && m_liveBuffers.at(i).x.at(drop) < cutoff)
      ++drop;
    if(drop > 0) {
      m_liveBuffers[i].x.remove(0, drop);
      m_liveBuffers[i].y.remove(0, drop);
    }
  }

  double timeScale = 1.0;
  QString timeUnit = QStringLiteral("s");
  if(m_liveWindow < 1e-6) {
    timeScale = 1e9;
    timeUnit = QStringLiteral("ns");
  }
  else if(m_liveWindow < 1e-3) {
    timeScale = 1e6;
    timeUnit = QStringLiteral("µs");
  }
  else if(m_liveWindow < 1.0) {
    timeScale = 1e3;
    timeUnit = QStringLiteral("ms");
  }
  const QString timeTitle = CSM_TR("Time (%1)").arg(timeUnit);
  if(m_liveAxisX->titleText() != timeTitle)
    m_liveAxisX->setTitleText(timeTitle);

  // 时间轴固定为 0..窗口，数据在其中向左滚动
  m_liveAxisX->setRange(0.0, m_liveWindow * timeScale);

  updateLiveSeries();

  autoPickLiveScales();

  // 手动锁定量程后如果波形超出 ±3 格，明确提示一句 ——
  // 否则只会看到一条贴边的平顶曲线，不知道是「被裁了」还是「电路就是这样」
  bool clipped = false;
  if(m_liveScaleLocked) {
    for(const Signal & wave : m_liveBuffers) {
      const double div = wave.unit == QLatin1String("V") ? m_liveVoltDiv : m_liveAmpDiv;
      for(double value : wave.y) {
        if(std::abs(value) > div * 3.0) {
          clipped = true;
          break;
        }
      }
      if(clipped)
        break;
    }
  }

  QString info = CSM_TR("t = %1  ·  %2/div  ·  step %3")
                 .arg(formatEng(time, QStringLiteral("s"), 3),
                      formatEng(m_liveDiv, QStringLiteral("s"), 2),
                      formatEng(h, QStringLiteral("s"), 2));
  if(clipped)
    info += CSM_TR("\nWaveform exceeds the range (scale locked), click Auto Scale to restore");
  m_info->setText(info);
}

void WaveformWindow::autoScale()
{
  if(!m_chart)
    return;

  // 实时示波器：时基、电压/电流量程一起重新自适应
  if(m_live) {
    m_liveScaleLocked = false;
    m_liveTimeLocked = false;   // 点「自动缩放」就是明确要求重新自适应
    m_liveAutoScaled = false;
    pickLiveTimeBase(); // 先定时基：它决定步长，可能重启引擎
    autoPickLiveScales();
    return;
  }

  m_chart->zoomReset();
  rebuild();
}

double WaveformWindow::estimateLivePeriod() const
{
  // 先看电路里的信号源：这条最可靠，也不受当前时基影响。
  // 只看缓冲区的话，时基太小时（比如 5 ms/格看 1 Hz 信号）根本装不下
  // 一个完整周期，永远估不出来，也就没法「自动缩放时间」。
  double fromSource = 0.0;
  for(const Component & comp : m_liveCircuit.components) {
    if(!isSource(comp.type))
      continue;
    double period = 0.0;
    if(comp.function == SourceFunction::Pulse && comp.pulsePeriod > 0.0)
      period = comp.pulsePeriod;
    else if(comp.function == SourceFunction::Sine && comp.frequency > 0.0)
      period = 1.0 / comp.frequency;
    if(period > 0.0)
      fromSource = std::max(fromSource, period); // 取最慢的那路，看整体形状
  }
  if(fromSource > 0.0)
    return fromSource;

  // 退路：从缓冲区里找穿越中值的上升沿
  // 挑起伏最大的那路电压信号来估周期
  const Signal * best = nullptr;
  double bestSpan = 0.0;
  for(const Signal & wave : m_liveBuffers) {
    if(wave.unit != QLatin1String("V") || wave.y.size() < 40)
      continue;
    double lo = std::numeric_limits<double>::max();
    double hi = -std::numeric_limits<double>::max();
    for(double value : wave.y) {
      if(!std::isfinite(value))
        continue;
      lo = std::min(lo, value);
      hi = std::max(hi, value);
    }
    if(hi > lo && hi - lo > bestSpan) {
      bestSpan = hi - lo;
      best = &wave;
    }
  }
  if(!best || !(bestSpan > 0.0))
    return 0.0;

  // 用「穿过中值」的上升沿数周期，带 10% 回差，避免在噪声上反复触发
  double sum = 0.0;
  int count = 0;
  for(double value : best->y) {
    if(std::isfinite(value)) {
      sum += value;
      ++count;
    }
  }
  if(count == 0)
    return 0.0;
  const double mid = sum / count;
  const double band = bestSpan * 0.1;

  QVector<double> crossings;
  bool above = false;
  for(int i = 0; i < best->y.size() && i < best->x.size(); ++i) {
    const double value = best->y.at(i);
    if(!std::isfinite(value))
      continue;
    if(!above && value > mid + band) {
      above = true;
      crossings.append(best->x.at(i));
    }
    else if(above && value < mid - band) {
      above = false;
    }
  }
  if(crossings.size() < 2)
    return 0.0; // 直流或还没跑完一个周期

  const double span = crossings.last() - crossings.first();
  if(!(span > 0.0))
    return 0.0;
  return span / double(crossings.size() - 1);
}

void WaveformWindow::pickLiveTimeBase()
{
  if(!m_liveWindowBox)
    return;
  if(m_liveTimeLocked)
    return; // 用户手动选过时基，别抢
  const double period = estimateLivePeriod();
  if(!(period > 0.0))
    return; // 估不出周期就不动时基，免得把用户看到的东西抖掉

  // 让大约 4 个周期铺满 10 格（档位是 1/2/5 序列，实际落在 2.5~5 个周期之间）
  const double target = period * 4.0 / 10.0;

  int best = -1;
  double bestDiff = 0.0;
  for(int i = 0; i < m_liveWindowBox->count(); ++i) {
    const double value = m_liveWindowBox->itemData(i).toDouble();
    if(!(value > 0.0))
      continue;
    // 档位是 1/2/5 序列，按对数距离找最接近的
    const double diff = std::abs(std::log(value / target));
    if(best < 0 || diff < bestDiff) {
      best = i;
      bestDiff = diff;
    }
  }
  if(best < 0 || best == m_liveWindowBox->currentIndex())
    return;

  // 不屏蔽信号：下拉框的槽会重算窗口、步长并重启引擎。
  // 但要用标志把「自动改」和「用户改」分开，否则会被记成用户选择而上锁。
  if(m_liveTimeLocked)
    return;                            // 用户选过就不动
  m_liveAutoPicking = true;
  m_liveWindowBox->setCurrentIndex(best);
  m_liveAutoPicking = false;
}

void WaveformWindow::selectAll(bool on)
{
  m_building = true;
  for(int i = 0; i < m_list->count(); ++i)
    m_list->item(i)->setCheckState(on ? Qt::Checked : Qt::Unchecked);
  m_building = false;
  if(isLive())
    updateLiveVisibility();
  else
    rebuild();
}

QString waveformCsv(const SimulationResult & result, const QVector<int> & selected)
{
  if(result.waves.isEmpty() || selected.isEmpty())
    return QString();

  const bool ac = result.kind == AnalysisKind::AC;
  const bool fourier = result.kind == AnalysisKind::Fourier;
  const Signal & first = result.waves.first();
  double xmin = 0.0;
  double xmax = 0.0;
  if(!first.x.isEmpty()) {
    xmin = first.x.first();
    xmax = first.x.last();
    for(const Signal & s : result.waves) {
      if(s.x.isEmpty())
        continue;
      xmin = std::min(xmin, s.x.first());
      xmax = std::max(xmax, s.x.last());
    }
  }

  double xFactor = 1.0;
  QString xUnit = QStringLiteral("s");
  if(fourier) {
    const double magnitude = std::max(std::abs(xmin), std::abs(xmax));
    if(magnitude >= 1e6) {
      xFactor = 1e-6;
      xUnit = QStringLiteral("MHz");
    }
    else if(magnitude >= 1e3) {
      xFactor = 1e-3;
      xUnit = QStringLiteral("kHz");
    }
    else {
      xUnit = QStringLiteral("Hz");
    }
  }
  else if(ac) {
    xUnit = QStringLiteral("Hz");
  }
  else {
    const double magnitude = std::max(std::abs(xmin), std::abs(xmax));
    if(magnitude < 1e-6) {
      xFactor = 1e9;
      xUnit = QStringLiteral("ns");
    }
    else if(magnitude < 1e-3) {
      xFactor = 1e6;
      xUnit = QStringLiteral("µs");
    }
    else if(magnitude < 1.0) {
      xFactor = 1e3;
      xUnit = QStringLiteral("ms");
    }
  }

  QString header = (ac || fourier) ? CSM_TR("Frequency (%1)").arg(xUnit)
                   : CSM_TR("Time (%1)").arg(xUnit);
  header.replace(QStringLiteral(" ("), QStringLiteral("("));

  QString csv;
  QTextStream out(&csv);
  out << header;
  for(int index : selected) {
    if(index >= 0 && index < result.waves.size())
      out << "," << result.waves.at(index).name;
  }
  out << "\n";

  const int count = first.x.size();
  for(int row = 0; row < count; ++row) {
    out << QString::number(first.x.at(row) * xFactor, 'g', 10);
    for(int index : selected) {
      if(index < 0 || index >= result.waves.size())
        continue;
      const Signal & s = result.waves.at(index);
      out << "," << (row < s.y.size()
                     ? QString::number(s.y.at(row) * s.yScale, 'g', 10)
                     : QString());
    }
    out << "\n";
  }
  out.flush();
  return csv;
}

QString WaveformWindow::csvText() const
{
  QVector<int> selected;
  if(m_list) {
    for(int i = 0; i < m_list->count(); ++i) {
      if(m_list->item(i)->checkState() == Qt::Checked)
        selected.append(i);
    }
  }
  if(selected.isEmpty())
    return QString();

  if(isLive()) {
    if(m_livePlaying || m_liveBuffers.isEmpty())
      return QString();
    SimulationResult liveResult;
    liveResult.kind = AnalysisKind::Transient;
    // 导出暂停时屏幕上这一段：与实时图一样从窗口起点重新计 0，
    // 不把滚动窗口之前已经移出屏幕的数据也导出去。
    const double windowEnd = m_live ? m_live->time() : 0.0;
    const double windowStart = std::max(0.0, windowEnd - m_liveWindow);
    for(const Signal & buffer : m_liveBuffers) {
      Signal copy;
      copy.name = buffer.name;
      copy.unit = buffer.unit;
      copy.yScale = buffer.yScale;
      int start = 0;
      while(start < buffer.x.size() && buffer.x.at(start) < windowStart)
        ++start;
      for(int i = start; i < buffer.x.size(); ++i) {
        copy.x.append(buffer.x.at(i) - windowStart);
        if(i < buffer.y.size())
          copy.y.append(buffer.y.at(i));
      }
      liveResult.waves.append(copy);
    }
    return waveformCsv(liveResult, selected);
  }
  return waveformCsv(m_result, selected);
}

QString WaveformWindow::hoverTextAt(const QPoint & viewPos) const
{
  if(!m_chart || !m_view) {
    hideHoverOverlay();
    return QString();
  }
  // 动态波形运行时数据一直在变，悬停坐标只在暂停后显示
  if(isLive() && m_livePlaying) {
    hideHoverOverlay();
    return QString();
  }

  const QPointF scenePos = m_view->mapToScene(viewPos);
  const QPointF chartPos = m_chart->mapFromScene(scenePos);
  const QRectF plot = m_chart->plotArea();
  // 曲线端点可能正好落在绘图区边缘，浮点/高 DPI 下会差半个像素
  if(plot.width() <= 0.0 || !plot.adjusted(-2.0, -2.0, 2.0, 2.0).contains(chartPos)) {
    hideHoverOverlay();
    return QString();
  }

  const QList<QAbstractAxis *> xAxes = m_chart->axes(Qt::Horizontal);
  if(xAxes.isEmpty()) {
    hideHoverOverlay();
    return QString();
  }
  auto * xAxis = qobject_cast<QValueAxis *>(xAxes.first());
  if(!xAxis) {
    hideHoverOverlay();
    return QString();
  }

  const double fraction = std::clamp((chartPos.x() - plot.left()) / plot.width(), 0.0, 1.0);
  const double xValue = xAxis->min() + fraction * (xAxis->max() - xAxis->min());
  const bool logX = qobject_cast<QCategoryAxis *>(xAxes.first()) != nullptr;

  struct Hit {
    double distance = std::numeric_limits<double>::max();
    QLineSeries * series = nullptr;
    QPointF a;
    QPointF b;
    double t = 0.0;
    bool single = false;
  };
  Hit hit;
  const QPointF cursor(viewPos);
  for(QAbstractSeries * abstractSeries : m_chart->series()) {
    auto * series = qobject_cast<QLineSeries *>(abstractSeries);
    if(!series || !series->isVisible() || series->count() == 0)
      continue;
    const QList<QPointF> points = series->points();
    if(points.size() == 1) {
      const QPointF chartPoint = m_chart->mapToPosition(points.first(), series);
      const QPointF viewPoint = m_view->mapFromScene(m_chart->mapToScene(chartPoint));
      const double distance = QLineF(cursor, viewPoint).length();
      if(distance < hit.distance) {
        hit.distance = distance;
        hit.series = series;
        hit.a = points.first();
        hit.b = points.first();
        hit.t = 0.0;
        hit.single = true;
      }
      continue;
    }

    auto it = std::lower_bound(points.cbegin(), points.cend(), xValue,
                               [](const QPointF & p, double x) { return p.x() < x; });
    const int index = int(it - points.cbegin());
    const int firstSegment = std::max(0, index - 2);
    const int lastSegment = std::min(int(points.size()) - 2, index + 1);
    for(int segment = firstSegment; segment <= lastSegment; ++segment) {
      const QPointF & a = points.at(segment);
      const QPointF & b = points.at(segment + 1);
      const QPointF chartA = m_chart->mapToPosition(a, series);
      const QPointF chartB = m_chart->mapToPosition(b, series);
      const QPointF viewA = m_view->mapFromScene(m_chart->mapToScene(chartA));
      const QPointF viewB = m_view->mapFromScene(m_chart->mapToScene(chartB));
      const QPointF ab = viewB - viewA;
      const double length2 = ab.x() * ab.x() + ab.y() * ab.y();
      double t = 0.0;
      if(length2 > 1e-9) {
        t = std::clamp(((cursor.x() - viewA.x()) * ab.x()
                        + (cursor.y() - viewA.y()) * ab.y()) / length2,
                       0.0, 1.0);
      }
      const QPointF closest = viewA + ab * t;
      const double distance = QLineF(cursor, closest).length();
      if(distance < hit.distance) {
        hit.distance = distance;
        hit.series = series;
        hit.a = a;
        hit.b = b;
        hit.t = t;
        hit.single = false;
      }
    }
  }

  // 只有鼠标真的贴近曲线时才显示，不在整个绘图区里随便取最近点。
  if(!hit.series || hit.distance > 10.0) {
    hideHoverOverlay();
    return QString();
  }

  const double xData = hit.single ? hit.a.x() : hit.a.x() + hit.t * (hit.b.x() - hit.a.x());
  const double yData = hit.single ? hit.a.y() : hit.a.y() + hit.t * (hit.b.y() - hit.a.y());
  const double xDisplay = logX ? std::pow(10.0, xData) : xData;
  const QString xUnit = axisUnitLabel(xAxes.first());
  QString yUnit;
  const QList<QAbstractAxis *> yAxes = m_chart->axes(Qt::Vertical, hit.series);
  if(!yAxes.isEmpty())
    yUnit = axisUnitLabel(yAxes.first());
  const QString xText = xUnit.isEmpty()
                        ? QString::number(xDisplay, 'g', 6)
                        : QStringLiteral("%1 %2").arg(QString::number(xDisplay, 'g', 6), xUnit);
  const QString yText = yUnit.isEmpty()
                        ? QString::number(yData, 'g', 6)
                        : QStringLiteral("%1 %2").arg(QString::number(yData, 'g', 6), yUnit);
  if(m_hoverMarker) {
    m_hoverMarker->setPos(m_chart->mapToPosition(QPointF(xData, yData), hit.series));
    m_hoverMarker->setBrush(hit.series->pen().color());
    m_hoverMarker->setPen(QPen(Theme::surface(), 2.0));
    m_hoverMarker->setVisible(true);
  }
  return QStringLiteral("%1\n(%2, %3)").arg(hit.series->name(), xText, yText);
}

void WaveformWindow::exportCsv()
{
  const QString csv = csvText();
  if(csv.isEmpty())
    return;

  const QString path = QFileDialog::getSaveFileName(this, CSM_TR("Export waveform data"),
                                                    QStringLiteral("waveform.csv"),
                                                    CSM_TR("CSV files (*.csv)"));
  if(path.isEmpty())
    return;

  // 先攒进字符串再原子落盘：直接写文件的话，写到一半失败就把原来那份也毁了
  QString error;
  if(!SafeWrite::text(path, csv, &error))
    Dialogs::warn(this, CSM_TR("Export failed"),
                  error.isEmpty() ? CSM_TR("Cannot write the file.") : error);
}

void WaveformWindow::exportImage()
{
  if(isLive() && (m_livePlaying || m_liveBuffers.isEmpty()))
    return;
  if(!m_view)
    return;
  const QString path = QFileDialog::getSaveFileName(this, CSM_TR("Export Image"),
                                                    QStringLiteral("waveform.png"),
                                                    CSM_TR("PNG images (*.png)"));
  if(path.isEmpty())
    return;
  const QPixmap shot = m_view->grab();
  QString error;
  if(!SafeWrite::image(shot.toImage(), path, &error))
    Dialogs::warn(this, CSM_TR("Export failed"),
                  error.isEmpty() ? CSM_TR("Cannot write the image file.") : error);
}

} // namespace csm
