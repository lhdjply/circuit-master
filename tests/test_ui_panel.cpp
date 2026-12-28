#include "core/Circuit.h"
#include "core/Netlist.h"
#include "csm_platform.h"
#include "csm_version.h"
#include "ui/ComponentItem.h"
#include "core/Component.h"
#include "core/Language.h"
#include "ui/I18n.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDialog.h"
#include "ui/Theme.h"
#include "ui/MultimeterWindow.h"
#include "ui/ColorDialog.h"
#include "ui/EditContextMenu.h"
#include "ui/AnnotationItem.h"
#include "ui/PropertyPanel.h"
#include "ui/SchematicScene.h"
#include "ui/SchematicView.h"
#include "ui/Symbols.h"
#include "ui/UpdateDialog.h"
#include "ui/WaveformWindow.h"
#include "ui/WireItem.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDataStream>
#include <QImage>
#include <QComboBox>
#include <QScrollArea>
#include <QScrollBar>
#include "ui/Dialogs.h"
#include <QMenuBar>
#include <QKeyEvent>
#include <QToolButton>
#include <QToolBar>
#include <QTableWidget>
#include <QKeySequenceEdit>
#include <QDir>
#include "core/Autosave.h"
#include <QJsonObject>
#include <QJsonArray>
#include "core/Shortcuts.h"
#include <QSettings>
#include <QFile>
#include <QIcon>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QPixmap>
#include <QEvent>
#include <QPlainTextEdit>
#include <QMetaObject>
#include <QStyleHints>
#include <QPushButton>
#include <QSet>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTest>
#include <QTimer>

#include <memory>
#include <QWidget>
#include <cmath>
#include <cstdio>

using namespace csm;

class UiPanelTest : public QObject
{
    Q_OBJECT

  private slots:
    void initTestCase();
    void propertyPanelPlaceholderIsCentred();
    void valueWithUnits();
    void rotationMovesPins();
    void colorDialogOffersSwatchesAndHex();
    void annotationColorButtonsShowSwatch();
    void potentiometerPanelHasValueAndWiper();
    void editBoxContextMenuUsesOurIcons();
    void transformerPanel();
    void currentTransformerLibraryAndPanel();
    void groundCanBeRotated();
    void libraryComponents();
    void capacitorRatedVoltageField();
    void libraryIconsAreCentred();
    void optocouplerSymbolAndPanel();
    void transistorSymbolsRender();
    void editPropertiesAndRotate();
    void libraryFiltersByCategory();
    void multiThrowSwitchesHavePositionControl();
    void switchResistanceFields();
    void groundAndNetLabelComeFromToolbar();
    void librarySelectionHasNoFocusOutline();
    void logicGateRowsInPanel();
    void themeSwitchesLightAndDark();
    void themeFollowsSystemSchemeChanges();
    void themeHandlerSurvivesWindowDestruction();
    void logicGateIconsDiffer();
    void libraryDragPixmapHasNoSelectionBackground();
    void signalGeneratorRowsFollowWaveform();
    void relayLibraryAndPanel();
    void spwmExampleInMenu();
    void netLabelPanelHasNoDesignator();
    void mosfetShowsOnResistance();
    void settingsDialogEditsShortcuts();
    void shortcutSettingsIncludeAllTools();
    void savedShortcutsApplyAtStartup();
    void keyHintsFollowShortcuts();
    void holdingAKeyRecordsOneShortcut();
    void conflictingShortcutWarnsAndRestores();
    void autosaveWritesRecoveryForDirtyDocuments();
    void autosaveSavesNamedDocumentsBackToDisk();
    void infoDialogsCannotBeResized();
    void framelessWindowHasCustomTitleBar();
    void settingsDialogHasCustomHeaderAndFixedSize();
    void waveMonitorUsesCustomHeader();
    void multimeterIsFramelessAndFixedSize();
    void discardingTabThenRunningExampleStillStartsLive();
    void draggingTheTopRowMovesTheWindow();
    void menuBarDragAndPopupMenus();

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
};

void UiPanelTest::initTestCase()
{
  csm::saveLanguage(csm::Language::SimplifiedChinese);   // 断言按中文写的
  // 和 main.cpp 一样装上 Qt 自带的中文翻译（输入框右键菜单等）
  // 崩溃时缓冲区里的输出会丢：Windows 上 stdout 重定向到管道是全缓冲的，
  // CI 上只会看到「Failed」却不知道停在哪一步。改成不缓冲，一行一行往外写。
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::setvbuf(stderr, nullptr, _IONBF, 0);
  csm::installQtTranslations(qApp);
}

void UiPanelTest::propertyPanelPlaceholderIsCentred()
{
  // 刚启动时属性面板只有一句提示。以前这句提示被塞进 QStackedWidget 里，
  // 而 stack 的 sizeHint 取所有页里最大的 —— 空态被表单页一起撑到上千像素高，
  // 提示文字被顶到很下面，右边还多出一条滚动条。
  MainWindow window;
  window.resize(1400, 900);
  window.show();
  waitShown(window);

  auto * props = window.findChild<PropertyPanel *>();
  QVERIFY(props);

  QLabel * placeholder = nullptr;
  for(QLabel * label : props->findChildren<QLabel * >()) {
    if(label->text().contains(QStringLiteral("在原理图中选择")))
      placeholder = label;
  }
  QVERIFY2(placeholder, "找不到空态提示");
  QVERIFY2(placeholder->isVisible(), "刚启动时应当显示空态提示");

  // 提示区域应当占满面板，且文字在中线上
  const int centre = placeholder->y() + placeholder->height() / 2;
  const int panelCentre = props->height() / 2;
  QVERIFY2(std::abs(centre - panelCentre) <= 2,
           qPrintable(QStringLiteral("提示中心 y=%1，面板中心 y=%2")
                      .arg(centre)
                      .arg(panelCentre)));

  // 面板不该因为空态被撑高（表单页那一堆字段不该参与空态的 sizeHint）
  QVERIFY2(props->height() <= 900,
           qPrintable(QStringLiteral("空态面板高 %1，被撑高了").arg(props->height())));

  // 选中元件后提示隐藏、表单出现
  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * item = scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  item->setSelected(true);
  settle();
  QVERIFY2(!placeholder->isVisible(), "选中元件后提示应当隐藏");
  QVERIFY2(props->findChild<QStackedWidget *>()->isVisible(), "选中元件后表单应当显示");
}

void UiPanelTest::valueWithUnits()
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
    if(item->component().refdes == QLatin1String("R1"))
      resistor = item;
  }
  QVERIFY(resistor);
  resistor->setSelected(true);
  settle();

  QLineEdit * valueEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->placeholderText().contains(QStringLiteral("10kΩ")))
      valueEdit = edit;
  }
  QVERIFY(valueEdit);

  valueEdit->setText(QStringLiteral("2.2kΩ"));
  emit valueEdit->editingFinished();
  settle();
  QCOMPARE(resistor->component().value, 2200.0);

  // 单位不匹配：拒绝并标红
  valueEdit->setText(QStringLiteral("5V"));
  emit valueEdit->editingFinished();
  settle();
  QCOMPARE(resistor->component().value, 2200.0);
  QVERIFY(valueEdit->styleSheet().contains(QStringLiteral("dc2626")));

  // 不带单位按默认单位（Ω）
  valueEdit->setText(QStringLiteral("2.2k"));
  emit valueEdit->editingFinished();
  settle();
  QCOMPARE(resistor->component().value, 2200.0);
  QVERIFY(valueEdit->styleSheet().isEmpty());

  // 电容带单位
  ComponentItem * capacitor = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().refdes == QLatin1String("C1"))
      capacitor = item;
  }
  QVERIFY(capacitor);
  scene->clearSelection();
  capacitor->setSelected(true);
  settle();
  QVERIFY(valueEdit->text().contains(QStringLiteral("µF")));

  valueEdit->setText(QStringLiteral("0.0001F"));
  emit valueEdit->editingFinished();
  settle();
  QVERIFY(std::abs(capacitor->component().value - 100e-6) < 1e-15);

  // 重新选中后数值以工程记数法显示
  capacitor->setSelected(false);
  capacitor->setSelected(true);
  settle();
  QVERIFY(valueEdit->text().contains(QStringLiteral("100")));
}

void UiPanelTest::rotationMovesPins()
{
  // 属性面板里不再有「旋转角度」输入框（旋转统一走空格键 / 旋转菜单），
  // 但旋转本身仍然要正确带动引脚位置 —— 导线靠引脚坐标接上去。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  ComponentItem * item = scene->placeComponent(ComponentType::Resistor, QPointF(300, 300));
  QVERIFY(item);

  // 面板里不该再有那个输入框
  for(QLineEdit * edit : window.findChildren<QLineEdit * >())
    QVERIFY2(!edit->toolTip().contains(QStringLiteral("角度")),
             "属性面板不该再有「旋转角度」输入框");

  const auto setAngle = [&](int degrees) {
    item->setRotationAngle(degrees);
    settle();
  };

  setAngle(90);
  QCOMPARE(item->component().rotation, 90);
  QCOMPARE(item->pinScenePositions().at(0), QPointF(300, 270));

  setAngle(180);
  QCOMPARE(item->component().rotation, 180);
  QCOMPARE(item->pinScenePositions().at(0), QPointF(330, 300));

  // 非 90° 的角度：引脚按精确值转，不再取整到网格。
  // 取整会把「整体旋转」拆散 —— 图形按精确值转、引脚被吸到最近的网格点，
  // 连线和元件错开几个像素，看上去就是断开了
  setAngle(45);
  QCOMPARE(item->component().rotation, 45);
  const QPointF diagonal = item->pinScenePositions().at(0);
  QVERIFY2(qAbs(diagonal.x() - 300.0 + 30.0 * std::cos(M_PI / 4)) < 0.01,
           qPrintable(QStringLiteral("45° 引脚 x=%1").arg(diagonal.x())));
  QVERIFY2(qAbs(diagonal.y() - 300.0 + 30.0 * std::sin(M_PI / 4)) < 0.01,
           qPrintable(QStringLiteral("45° 引脚 y=%1").arg(diagonal.y())));

  setAngle(0);
  QCOMPARE(item->component().rotation, 0);
}

void UiPanelTest::colorDialogOffersSwatchesAndHex()
{
  // 取色对话框是自绘的：没有系统标题栏，按钮和程序其它窗口一致；
  // 色板 + 十六进制输入都能改颜色
  ColorDialog dialog(QColor(QStringLiteral("#dc2626")), QStringLiteral("描边颜色"));
  dialog.show();
  settle();

  // 数一下预设色块（按 objectName 认，不依赖尺寸）
  int swatches = 0;
  for(QPushButton * button : dialog.findChildren<QPushButton * >())
    if(button->objectName() == QStringLiteral("swatch"))
      ++swatches;
  QVERIFY2(swatches >= 20, qPrintable(QStringLiteral("色块只有 %1 个").arg(swatches)));

  // 点第一个色块（黑）→ 颜色变了
  for(QPushButton * button : dialog.findChildren<QPushButton * >()) {
    if(button->objectName() != QStringLiteral("swatch"))
      continue;
    if(button->toolTip() == QStringLiteral("#000000")) {
      button->click();
      break;
    }
  }
  settle();
  QCOMPARE(dialog.color().name(), QStringLiteral("#000000"));

  // 十六进制输入同样能改
  QLineEdit * hex = nullptr;
  for(QLineEdit * edit : dialog.findChildren<QLineEdit * >())
    if(edit->maxLength() == 7)
      hex = edit;
  QVERIFY2(hex, "应当有十六进制输入框");
  hex->setText(QStringLiteral("#2563eb"));
  emit hex->textEdited(QStringLiteral("#2563eb"));
  settle();
  QCOMPARE(dialog.color().name(), QStringLiteral("#2563eb"));

  // 取色板：点方块中间 → 颜色跟着变，且色相不变
  ColorBoard * board = nullptr;
  for(ColorBoard * candidate : dialog.findChildren<ColorBoard * >())
    board = candidate;
  QVERIFY2(board, "取色板应当存在");
  const int hueBefore = dialog.color().hsvHue();
  QMouseEvent press(QEvent::MouseButtonPress, QPoint(90, 70), QPoint(90, 70),
                    Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(board, &press);
  settle();
  QVERIFY2(dialog.color().name() != QStringLiteral("#2563eb"), "点方块之后颜色应当变了");
  QCOMPARE(dialog.color().hsvHue(), hueBefore);

  // 点色相条下半部分 → 色相变大
  const int barX = board->width() - 12;
  QMouseEvent barPress(QEvent::MouseButtonPress, QPoint(barX, board->height() - 12),
                       QPoint(barX, board->height() - 12), Qt::LeftButton,
                       Qt::LeftButton, Qt::NoModifier);
  QCoreApplication::sendEvent(board, &barPress);
  settle();
  QVERIFY2(dialog.color().hsvHue() != hueBefore, "点色相条之后色相应当变了");
}

void UiPanelTest::annotationColorButtonsShowSwatch()
{
  // 颜色按钮前面要有一小块色块，光有 #RRGGBB 文字看不出来是什么颜色
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * rect = scene->addShape(ShapeNote::Kind::Rect, QPointF(100, 100), QPointF(260, 200));
  QVERIFY(rect);
  const ShapeNote note = rect->note();
  rect->applyStyle(note.penWidth, QStringLiteral("#1e3a5f"), true, QStringLiteral("#dbeafe"));
  settle();

  auto * panel = window.findChild<PropertyPanel *>();
  QVERIFY(panel);
  panel->setAnnotation(rect);
  settle();

  // 两个按钮上都要有色块图标，而且文字仍以 # 开头
  int checked = 0;
  for(QPushButton * button : panel->findChildren<QPushButton * >()) {
    const QString text = button->text();
    if(!text.startsWith(QLatin1Char('#')))
      continue;
    ++checked;
    QVERIFY2(!button->icon().isNull(),
             qPrintable(QStringLiteral("%1 前面没有色块").arg(text)));
    const QPixmap pix = button->icon().pixmap(QSize(14, 14));
    QVERIFY(!pix.isNull());
    // 图标中心就是那个颜色（#1e3a5f 或 #dbeafe，都不是白的）
    const QImage image = pix.toImage();
    const QColor at = image.pixelColor(image.width() / 2, image.height() / 2);
    QVERIFY2(at != QColor(Qt::white),
             qPrintable(QStringLiteral("%1 的色块是白的").arg(text)));
  }
  QCOMPARE(checked, 2);   // 描边色 + 填充色
}

void UiPanelTest::potentiometerPanelHasValueAndWiper()
{
  // 电位器要能改「总阻值」和「滑臂位置」—— 少了阻值就没法用
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * pot = scene->placeComponent(ComponentType::Potentiometer, QPointF(200, 200));
  QVERIFY(pot);
  settle();

  auto * panel = window.findChild<PropertyPanel *>();
  QVERIFY(panel);
  panel->setComponent(pot);
  settle();

  // 两个可编辑框：阻值（带 Ω 提示）与滑臂
  QLineEdit * valueEdit = nullptr;
  QLineEdit * wiperEdit = nullptr;
  for(QLineEdit * edit : panel->findChildren<QLineEdit * >()) {
    if(!edit->isVisible())
      continue;
    if(edit->placeholderText().contains(QStringLiteral("Ω")))
      valueEdit = edit;
    else if(edit->placeholderText().contains(QLatin1Char('%')))
      wiperEdit = edit;
  }
  QVERIFY2(valueEdit, "属性面板里没有阻值输入框");
  QVERIFY2(wiperEdit, "属性面板里没有滑臂输入框");
  QCOMPARE(valueEdit->text(), QStringLiteral("1 k"));

  // 改阻值要真的写回元件
  valueEdit->setText(QStringLiteral("4.7k"));
  emit valueEdit->editingFinished();
  settle();
  QVERIFY2(std::abs(pot->component().value - 4700.0) < 1.0,
           qPrintable(QStringLiteral("阻值变成了 %1").arg(pot->component().value)));

  // 滑臂同理
  wiperEdit->setText(QStringLiteral("80"));
  emit wiperEdit->editingFinished();
  settle();
  QVERIFY2(std::abs(pot->component().wiper - 0.8) < 1e-6,
           qPrintable(QStringLiteral("滑臂变成了 %1").arg(pot->component().wiper)));
}

void UiPanelTest::editBoxContextMenuUsesOurIcons()
{
  // 输入框的右键菜单换成自己的：项是那七项，且都带图标
  installEditContextMenu(*qApp);

  QWidget host;
  host.resize(320, 120);
  auto * edit = new QLineEdit(QStringLiteral("100 nF"), &host);
  edit->selectAll();
  host.show();
  settle();

  QStringList labels;
  QStringList withoutIcon;
  int itemCount = 0;

  // 菜单是模态的：用定时器进去看一眼再关掉
  QTimer::singleShot(120, [&] {
    auto * popup = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    if(!popup)
      return;
    for(QAction * action : popup->actions())
    {
      if(action->isSeparator())
        continue;
      ++itemCount;
      const QString text = QString(action->text()).remove(QLatin1Char('&'));
      labels << text;
      if(action->icon().isNull())
        withoutIcon << text;
    }
    popup->close();
  });

  QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(10, 10),
                          edit->mapToGlobal(QPoint(10, 10)));
  QCoreApplication::sendEvent(edit, &event);
  settle();

  QCOMPARE(itemCount, 7);
  QVERIFY2(labels.contains(QStringLiteral("剪切")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(labels.contains(QStringLiteral("全选")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(withoutIcon.isEmpty(),
           qPrintable(QStringLiteral("这些项没有图标：%1").arg(withoutIcon.join(QStringLiteral(" / ")))));

  // 只读区（日志区就是这种）：右键落在 viewport 上，要顺着找回宿主控件；
  // 菜单只剩复制与全选，且都带图标
  auto * log = new QPlainTextEdit(&host);
  log->setReadOnly(true);
  log->setPlainText(QStringLiteral("已打开：example.csm"));
  log->move(0, 60);
  log->show();
  settle();

  labels.clear();
  withoutIcon.clear();
  itemCount = 0;
  QTimer::singleShot(120, [&] {
    auto * popup = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    if(!popup)
      return;
    for(QAction * action : popup->actions())
    {
      if(action->isSeparator())
        continue;
      ++itemCount;
      const QString text = QString(action->text()).remove(QLatin1Char('&'));
      labels << text;
      if(action->icon().isNull())
        withoutIcon << text;
    }
    popup->close();
  });
  QContextMenuEvent logEvent(QContextMenuEvent::Mouse, QPoint(8, 8),
                             log->viewport()->mapToGlobal(QPoint(8, 8)));
  QCoreApplication::sendEvent(log->viewport(), &logEvent);
  settle();

  QCOMPARE(itemCount, 2);
  QVERIFY2(labels.contains(QStringLiteral("复制")), qPrintable(labels.join(QStringLiteral(" / "))));
  QVERIFY2(withoutIcon.isEmpty(),
           qPrintable(QStringLiteral("日志区这些项没有图标：%1")
                      .arg(withoutIcon.join(QStringLiteral(" / ")))));
}


void UiPanelTest::currentTransformerLibraryAndPanel()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  // 元件库「基础」分类里应当有电流互感器
  bool inLibrary = false;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    for(int i = 0; i < list->count(); ++i) {
      QListWidgetItem * item = list->item(i);
      if(item->text() == QStringLiteral("电流互感器")
         && item->data(Qt::UserRole).toInt() == int(ComponentType::CurrentTransformer))
        inLibrary = true;
    }
  }
  QVERIFY2(inLibrary, "元件库里应当有「电流互感器」");

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  ComponentItem * ct = scene->placeComponent(ComponentType::CurrentTransformer, QPointF(300, 300));
  QVERIFY(ct);
  QCOMPARE(ct->pinScenePositions().size(), 4);
  QCOMPARE(ct->component().refdes, QStringLiteral("CT1"));
  QCOMPARE(ct->component().value, 100.0);
  QCOMPARE(ct->component().lpri, 10.0);
  QCOMPARE(ct->component().displayValue(), QStringLiteral("100:1"));

  scene->clearSelection();
  ct->setSelected(true);
  settle();

  QLineEdit * ratioEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->isVisible() && edit->text() == QStringLiteral("100:1")) {
      ratioEdit = edit;
      break;
    }
  }
  QVERIFY(ratioEdit);

  // 互感器面板不暴露电感量参数：不出现励磁电感输入行
  for(QLabel * label : window.findChildren<QLabel * >())
    QVERIFY2(!(label->isVisible() && label->text().contains(QStringLiteral("励磁电感"))),
             "电流互感器属性面板不应显示励磁电感");

  // 填 100:5 就保留 100:5（K = 20），不归一化成 20:1；1000:5 同理
  ratioEdit->setText(QStringLiteral("100:5"));
  emit ratioEdit->editingFinished();
  settle();
  QCOMPARE(ct->component().value, 20.0);
  QCOMPARE(ct->component().displayValue(), QStringLiteral("100:5"));
  QCOMPARE(ratioEdit->text(), QStringLiteral("100:5"));

  ratioEdit->setText(QStringLiteral("1000:5"));
  emit ratioEdit->editingFinished();
  settle();
  QCOMPARE(ct->component().value, 200.0);
  QCOMPARE(ct->component().displayValue(), QStringLiteral("1000:5"));
  QCOMPARE(ratioEdit->text(), QStringLiteral("1000:5"));

  // 重新选中刷新面板后仍保持用户填的比例写法
  scene->clearSelection();
  settle();
  ct->setSelected(true);
  settle();
  QCOMPARE(ratioEdit->text(), QStringLiteral("1000:5"));

  // 存盘读盘后同样保留 1000:5
  const Circuit loaded = Circuit::fromJson(scene->toCircuit().toJson());
  for(const Component & comp : loaded.components)
    if(comp.type == ComponentType::CurrentTransformer)
      QCOMPARE(comp.displayValue(), QStringLiteral("1000:5"));

  QCOMPARE(ct->component().lpri, 10.0); // 改变比不影响内部励磁电感

  // 非法变比 0 不应生效
  ratioEdit->setText(QStringLiteral("0"));
  emit ratioEdit->editingFinished();
  settle();
  QCOMPARE(ct->component().value, 200.0);

}

void UiPanelTest::transformerPanel()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  ComponentItem * t = scene->placeComponent(ComponentType::Transformer, QPointF(300, 300));
  QVERIFY(t);
  QCOMPARE(t->pinScenePositions().size(), 4);
  QCOMPARE(t->component().refdes.left(1), QStringLiteral("T"));
  // 默认 1:2、初级 1 H
  QCOMPARE(t->component().value, 2.0);
  QCOMPARE(t->component().lpri, 1.0);

  scene->clearSelection();
  t->setSelected(true);
  settle();

  // 属性面板里应当有「初级电感 L1」
  bool found = false;
  for(QLabel * label : window.findChildren<QLabel * >())
    if(label->isVisible() && label->text().contains(QStringLiteral("初级电感")))
      found = true;
  QVERIFY2(found, "属性面板应当显示初级电感");

  // 用户填 2:1，界面上就该是 2:1，不能归一化成 1:0.5
  QLineEdit * ratioEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >())
    if(edit->isVisible() && edit->text().contains(QLatin1Char(':')))
      ratioEdit = edit;
  QVERIFY2(ratioEdit, "应当有「匝数比 N1:N2」输入框");
  QCOMPARE(ratioEdit->text(), QStringLiteral("1:2"));

  ratioEdit->setText(QStringLiteral("2:1"));
  emit ratioEdit->editingFinished();
  settle();

  // 内部比值仍是 0.5（次级 / 初级），但显示要保持用户填的 2:1
  QCOMPARE(t->component().value, 0.5);
  QCOMPARE(t->component().turnsPrimary, 2.0);
  QCOMPARE(ratioEdit->text(), QStringLiteral("2:1"));
  QCOMPARE(t->component().displayValue(), QStringLiteral("2:1"));

  // 存盘再读回来也还是 2:1
  Circuit saved = scene->toCircuit();
  const Circuit back = Circuit::fromJson(saved.toJson());
  bool foundBack = false;
  for(const Component & c : back.components) {
    if(c.type != ComponentType::Transformer)
      continue;
    foundBack = true;
    QCOMPARE(c.turnsPrimary, 2.0);
    QCOMPARE(c.displayValue(), QStringLiteral("2:1"));
  }
  QVERIFY2(foundBack, "存盘后应当还有变压器");

  // 属性面板里把绕组形式换成「初级 + 辅助绕组 + 次级」→ 引脚变成 6 个
  QCOMPARE(t->component().transformerKind, TransformerKind::Single);
  QComboBox * windings = nullptr;
  for(QComboBox * combo : window.findChildren<QComboBox * >())
    if(combo->count() == 2
       && combo->itemText(1).contains(QStringLiteral("辅助")))
      windings = combo;
  QVERIFY2(windings, "属性面板应当有「绕组形式」下拉框");

  windings->setCurrentIndex(1);
  settle();

  QCOMPARE(t->component().transformerKind, TransformerKind::PrimaryAuxSecondary);
  QCOMPARE(t->pinScenePositions().size(), 6);

  // 匝数比一行写完 N1:N2:N3
  ratioEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >())
    if(edit->isVisible() && edit->text().contains(QLatin1Char(':')))
      ratioEdit = edit;
  QVERIFY2(ratioEdit, "应当有「匝数比 N1:N2:N3」输入框");
  // 刚才的 2:1 会延续到三绕组：初级 2、辅助 2、次级 1
  QCOMPARE(ratioEdit->text(), QStringLiteral("2:2:1"));

  ratioEdit->setText(QStringLiteral("1:1:3"));
  emit ratioEdit->editingFinished();
  settle();
  QCOMPARE(t->component().value, 3.0);
  QCOMPARE(t->component().auxRatio, 1.0);

  ratioEdit->setText(QStringLiteral("2:1:4"));
  emit ratioEdit->editingFinished();
  settle();
  QCOMPARE(t->component().value, 2.0);    // 4/2
  QCOMPARE(t->component().auxRatio, 0.5); // 1/2

  // 变压器的「绕组形式 / 同名端」下拉框最容易把面板顶宽：条目里带上
  // 「（1 初级 + 1 次级）」这种补充说明时，右边会被裁掉、底下多出横向滚动条
  auto * panel = window.findChild<PropertyPanel *>();
  QVERIFY(panel);
  QVERIFY2(panel->minimumSizeHint().width() <= 290,
           qPrintable(QStringLiteral("属性面板要 %1 px 宽，属性栏只有 290")
                      .arg(panel->minimumSizeHint().width())));

  // 底下不该出现横向滚动条
  for(QScrollArea * area : window.findChildren<QScrollArea * >()) {
    if(!area->widget() || area->widget() != panel)
      continue;
    QVERIFY2(!area->horizontalScrollBar()->isVisible(),
             "属性栏出现了横向滚动条，说明有一行比面板还宽");
  }
}

void UiPanelTest::groundCanBeRotated()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  auto * ground = scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  QVERIFY(ground);
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  settle();

  scene->clearSelection();
  ground->setSelected(true);
  settle();

  QAction * rotate = window.findChild<QAction *>(QStringLiteral("actRotate"));
  QVERIFY(rotate);
  QVERIFY2(rotate->isEnabled(), "接地符号应当可以旋转");

  rotate->trigger();
  settle();
  QCOMPARE(ground->component().rotation, 270); // 逆时针 90°

  rotate->trigger();
  settle();
  QCOMPARE(ground->component().rotation, 180);

  // 文字跟着转，包围盒要能放下任意方向的符号与文字
  const QRectF box = ground->boundingRect();
  for(const QPointF & corner : {
    QPointF(-42, -34), QPointF(42, -34), QPointF(-42, 42),
    QPointF(42, 42)
  })
    QVERIFY2(box.contains(corner), "包围盒应当覆盖旋转后的符号与文字");

  // 转完仍然连着：网表有效、地节点还在
  const Netlist net = scene->toCircuit().buildNetlist();
  QVERIFY2(net.valid, qPrintable(net.error));
  QCOMPARE(net.nodeOf(ground->component().id, 0), 0);
}

void UiPanelTest::libraryComponents()
{
  // 元件库：有极性 / 无极性电容分开两条；电压源 / 电流源按波形拆成三条。
  // 拖哪条就放成哪种，属性面板不再出现极性 / 波形勾选
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->item(0)->text().contains(QStringLiteral("电阻")))
      library = list;
  }
  QVERIFY(library);

  QListWidgetItem * plain = nullptr;
  QListWidgetItem * polarized = nullptr;
  for(int i = 0; i < library->count(); ++i) {
    QListWidgetItem * item = library->item(i);
    if(item->text() == QStringLiteral("无极性电容"))
      plain = item;
    else if(item->text() == QStringLiteral("有极性电容"))
      polarized = item;
  }
  QVERIFY2(plain, "元件库里应当有「无极性电容」");
  QVERIFY2(polarized, "元件库里应当有「有极性电容」");
  QCOMPARE(plain->data(Qt::UserRole).toInt(), int(ComponentType::Capacitor));
  QCOMPARE(polarized->data(Qt::UserRole).toInt(), int(ComponentType::Capacitor));
  QVERIFY(plain->data(Qt::UserRole + 3).toInt() == 0);
  QVERIFY(polarized->data(Qt::UserRole + 3).toInt() != 0);

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  // 模拟从元件库拖到画布：载荷和 ComponentLibrary 里拼的一样
  const auto drop = [&](QListWidgetItem * item, const QPointF & at) {
    QMimeData mime;
    mime.setData(QStringLiteral("application/x-csm-component"),
                 QStringLiteral("%1:%2:%3:%4:%5:%6")
                 .arg(item->data(Qt::UserRole).toInt())
                 .arg(item->data(Qt::UserRole + 1).toInt())
                 .arg(item->data(Qt::UserRole + 2).toInt())
                 .arg(item->data(Qt::UserRole + 3).toInt())
                 .arg(item->data(Qt::UserRole + 4).toInt())
                 .arg(item->data(Qt::UserRole + 5).toInt())
                 .toUtf8());
    const QPoint targetInView = view->mapFromScene(at);
    const QPointF target = view->viewport()->mapFrom(view, targetInView);
#if QT_VERSION >= QT_VERSION_CHECK(6, 16, 0)
    QDragEnterEvent enter(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QDropEvent dropEvent(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
#else
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    QDragEnterEvent enter(target.toPoint(), Qt::CopyAction, &mime, Qt::LeftButton,
                          Qt::NoModifier);
    QDropEvent dropEvent(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QT_WARNING_POP
#endif
    QApplication::sendEvent(view->viewport(), &enter);
    QApplication::sendEvent(view->viewport(), &dropEvent);
    settle();
  };

  drop(polarized, QPointF(200, 200));
  QCOMPARE(scene->componentItems().size(), 1);
  QVERIFY2(scene->componentItems().first()->component().polarized,
           "拖「有极性电容」应当放成有极性电容");

  drop(plain, QPointF(400, 200));
  QCOMPARE(scene->componentItems().size(), 2);
  int polarizedCount = 0;
  for(ComponentItem * item : scene->componentItems()) {
    QCOMPARE(item->component().type, ComponentType::Capacitor);
    if(item->component().polarized)
      ++polarizedCount;
  }
  QCOMPARE(polarizedCount, 1);   // 只有拖「有极性电容」那一条是电解电容

  // 属性面板不再有「有极性」勾选框
  ComponentItem * cap = scene->componentItems().first();
  scene->clearSelection();
  cap->setSelected(true);
  settle();
  for(QCheckBox * box : window.findChildren<QCheckBox * >()) {
    QVERIFY2(!box->isVisible() || !box->text().contains(QStringLiteral("有极性")),
             "极性改在元件库里选，属性面板不该再出现极性勾选框");
  }

  const auto findItem = [&](const QString & text) -> QListWidgetItem * {
    for(int i = 0; i < library->count(); ++i)
      if(library->item(i)->text() == text)
        return library->item(i);
    return nullptr;
  };

  struct Variant {
    QString text;
    ComponentType type;
    SourceFunction function;
  };
  const QVector<Variant> variants = {
    {QStringLiteral("直流电压源"), ComponentType::VoltageSource, SourceFunction::Constant},
    {QStringLiteral("交流电压源"), ComponentType::VoltageSource, SourceFunction::Sine},
    {QStringLiteral("脉冲电压源"), ComponentType::VoltageSource, SourceFunction::Pulse},
    {QStringLiteral("直流电流源"), ComponentType::CurrentSource, SourceFunction::Constant},
    {QStringLiteral("交流电流源"), ComponentType::CurrentSource, SourceFunction::Sine},
    {QStringLiteral("脉冲电流源"), ComponentType::CurrentSource, SourceFunction::Pulse},
  };

  // 电压源 / 电流源按波形拆成三条
  double y = 300.0;
  for(const Variant & v : variants) {
    QListWidgetItem * item = findItem(v.text);
    QVERIFY2(item, qPrintable(QStringLiteral("元件库里应当有 ") + v.text));
    QCOMPARE(item->data(Qt::UserRole).toInt(), int(v.type));
    QCOMPARE(item->data(Qt::UserRole + 4).toInt(), int(v.function));
    drop(item, QPointF(600, y));
    y += 100.0;
  }
  settle();

  QCOMPARE(scene->componentItems().size(), 2 + variants.size());
  for(const Variant & v : variants) {
    int n = 0;
    for(ComponentItem * item : scene->componentItems()) {
      if(item->component().type == v.type && item->component().function == v.function)
        ++n;
    }
    QVERIFY2(n == 1, qPrintable(QStringLiteral("拖「%1」应当放成对应波形的元件").arg(v.text)));
  }

  // 属性面板里不再有波形下拉框
  ComponentItem * source = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::VoltageSource) {
      source = item;
      break;
    }
  }
  QVERIFY(source);
  scene->clearSelection();
  source->setSelected(true);
  settle();

  auto * panel = window.findChild<PropertyPanel * >();
  QVERIFY(panel);
  for(QComboBox * box : panel->findChildren<QComboBox * >()) {
    if(!box->isVisible())
      continue;
    for(int i = 0; i < box->count(); ++i) {
      QVERIFY2(!box->itemText(i).contains(QStringLiteral("DC"))
               && !box->itemText(i).contains(QStringLiteral("SIN"))
               && !box->itemText(i).contains(QStringLiteral("PULSE")),
               "电压源的属性面板不该再出现波形选项");
    }
  }
}

void UiPanelTest::capacitorRatedVoltageField()
{
  // 电容的额定电压：属性面板里有一栏，填了就会在超过时击穿
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  ComponentItem * cap = scene->placeComponent(ComponentType::Capacitor, QPointF(200, 200));
  QVERIFY(cap);
  scene->clearSelection();
  cap->setSelected(true);
  settle();

  QLineEdit * rated = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->isVisible() && edit->toolTip().contains(QStringLiteral("额定电压")))
      rated = edit;
  }
  QVERIFY2(rated, "电容应当有额定电压输入框");
  // 新放的电容默认 16 V
  QCOMPARE(cap->component().ratedVoltage, 16.0);
  QCOMPARE(rated->text(), QStringLiteral("16 V"));

  rated->setText(QStringLiteral("25"));
  emit rated->editingFinished();
  settle();
  QCOMPARE(cap->component().ratedVoltage, 25.0);

  // 带单位也认
  rated->setText(QStringLiteral("220 mV"));
  emit rated->editingFinished();
  settle();
  QVERIFY2(std::abs(cap->component().ratedVoltage - 0.22) < 1e-9,
           qPrintable(QString::number(cap->component().ratedVoltage)));

  // 额定电压不能留空，也不能填 0：原值不变
  rated->setText(QString());
  emit rated->editingFinished();
  settle();
  QVERIFY2(std::abs(cap->component().ratedVoltage - 0.22) < 1e-9,
           "留空不应改掉额定电压");
  rated->setText(QStringLiteral("0"));
  emit rated->editingFinished();
  settle();
  QVERIFY2(std::abs(cap->component().ratedVoltage - 0.22) < 1e-9,
           "填 0 不应改掉额定电压");

  // 电阻不显示这一项
  ComponentItem * res = scene->placeComponent(ComponentType::Resistor, QPointF(400, 200));
  scene->clearSelection();
  res->setSelected(true);
  settle();
  QVERIFY2(!rated->isVisible(), "电阻不应显示额定电压输入框");
}

void UiPanelTest::libraryIconsAreCentred()
{
  // 元件库的图标要按实际画出来的墨迹左右、上下都居中：以前按固定外框
  // 居中，接地、测试点、网络标签这些不围绕原点对称的符号会偏
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->item(0)->text().contains(QStringLiteral("电阻")))
      library = list;
  }
  QVERIFY(library);
  QVERIFY2(library->count() >= 30, "元件库条目不该这么少");

  for(int i = 0; i < library->count(); ++i) {
    QListWidgetItem * entry = library->item(i);
    const QImage img = entry->icon().pixmap(QSize(46, 34)).toImage();
    QVERIFY2(!img.isNull(), qPrintable(entry->text()));
    int minX = img.width(), maxX = -1, minY = img.height(), maxY = -1;
    for(int y = 0; y < img.height(); ++y) {
      for(int x = 0; x < img.width(); ++x) {
        if(img.pixelColor(x, y).alpha() == 0)
          continue;
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
      }
    }
    QVERIFY2(maxX >= 0, qPrintable(entry->text()));
    const double cx = (minX + maxX) / 2.0;
    const double cy = (minY + maxY) / 2.0;
    QVERIFY2(std::abs(cx - (img.width() - 1) / 2.0) <= 1.5,
             qPrintable(QStringLiteral("%1 横向不居中（中心 %2 / %3）")
                        .arg(entry->text()).arg(cx).arg((img.width() - 1) / 2.0)));
    QVERIFY2(std::abs(cy - (img.height() - 1) / 2.0) <= 1.5,
             qPrintable(QStringLiteral("%1 纵向不居中（中心 %2 / %3）")
                        .arg(entry->text()).arg(cy).arg((img.height() - 1) / 2.0)));
  }
}

void UiPanelTest::optocouplerSymbolAndPanel()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  ComponentItem * opto = scene->placeComponent(ComponentType::Optocoupler, QPointF(250, 300));
  QVERIFY(opto);
  QCOMPARE(opto->pinScenePositions().size(), 4);
  QCOMPARE(opto->component().refdes.left(2), QStringLiteral("OC"));
  // 默认参数：红外 LED 的 Vf 与 CTR
  QCOMPARE(opto->component().vf, 1.2);
  // 默认按 LTV-817S-TA1-C：CTR 档位 C 取典型 300%
  QCOMPARE(opto->component().ctr, 3.0);

  scene->clearSelection();
  opto->setSelected(true);
  settle();

  // 属性面板要有 Vf 与 CTR 两栏
  QLineEdit * ctrEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->text() == QStringLiteral("3") && edit->isVisible())
      ctrEdit = edit;
  }
  QVERIFY2(ctrEdit, "应当显示 CTR 输入框");

  QVERIFY(saveShot(&window, QStringLiteral("optocoupler.png")));
}

void UiPanelTest::transistorSymbolsRender()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  // 五种三端器件摆一排，确认符号能画出来、引脚数正确
  const QVector<ComponentType> types = {
    ComponentType::Npn,  ComponentType::Pnp,  ComponentType::Nmos,
    ComponentType::Pmos, ComponentType::Igbt, ComponentType::Led,
    ComponentType::Diode
  };
  for(int i = 0; i < types.size(); ++i) {
    // 两行摆放，避免被右侧属性面板挡住
    const QPointF pos(150 + (i % 3) * 120, i < 3 ? 250 : 400);
    ComponentItem * item = scene->placeComponent(types.at(i), pos);
    QVERIFY(item);
    QCOMPARE(item->pinScenePositions().size(), pinCount(types.at(i)));
    QCOMPARE(item->component().refdes.left(1), typeSymbol(types.at(i)));
  }
  settle();

  QVERIFY(saveShot(&window, QStringLiteral("transistors.png")));
}

void UiPanelTest::editPropertiesAndRotate()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  QAction * rcExample = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("RC 充电")))
      rcExample = action;
  }
  QVERIFY(rcExample);
  rcExample->trigger();
  settle();

  ComponentItem * resistor = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().refdes == QLatin1String("R1"))
      resistor = item;
  }
  QVERIFY(resistor);
  resistor->setSelected(true);
  settle();

  QLineEdit * valueEdit = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->placeholderText().contains(QStringLiteral("10kΩ")))
      valueEdit = edit;
  }
  QVERIFY(valueEdit);
  valueEdit->setText(QStringLiteral("2k"));
  emit valueEdit->editingFinished();
  settle();
  QCOMPARE(resistor->component().value, 2000.0);

  QAction * rotateAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().contains(QStringLiteral("旋转")))
      rotateAction = action;
  }
  QVERIFY(rotateAction);
  // 示例中的 R1 初始为水平放置，逆时针旋转一次后应为 270°
  QCOMPARE(resistor->component().rotation, 0);
  rotateAction->trigger();
  QCOMPARE(resistor->component().rotation, 270);
}

void UiPanelTest::librarySelectionHasNoFocusOutline()
{
  // 选中元件时只在整行铺底色，不要在文字周围再画一圈焦点框
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->item(0)->text().contains(QStringLiteral("电阻")))
      library = list;
  }
  QVERIFY(library);
  QVERIFY2(library->styleSheet().contains(QStringLiteral("outline: none")),
           "元件库的样式里应当有 outline: none，否则选中时文字周围会有焦点框");
}

void UiPanelTest::libraryFiltersByCategory()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->item(0)->text().contains(QStringLiteral("电阻")))
      library = list;
  }
  QVERIFY(library);
  const int allCount = library->count();
  QVERIFY(allCount >= 16);

  QComboBox * category = nullptr;
  for(QComboBox * box : window.findChildren<QComboBox * >()) {
    if(box->count() > 0 && box->itemText(0) == QStringLiteral("全部"))
      category = box;
  }
  QVERIFY(category);
  QCOMPARE(category->count(), 8); // 「全部」+ 7 个分类

  // 每个分类都应当有内容，且加起来不超过全部
  QMap<QString, int> counts;
  for(int i = 1; i < category->count(); ++i) {
    category->setCurrentIndex(i);
    settle();
    counts.insert(category->currentText(), library->count());
    QVERIFY2(library->count() > 0,
             qPrintable(QStringLiteral("分类为空: ") + category->currentText()));
  }

  // 分类按「器件性质」划分，同类元件数量不该悬殊
  QCOMPARE(counts.value(QStringLiteral("基础")),
           7);        // R / 电位器 / 无极性C / 有极性C / L / 变压器 / 电流互感器
  QCOMPARE(counts.value(QStringLiteral("半导体")), 8);      // 二极管、稳压管、LED、三极管、MOS、IGBT
  QCOMPARE(counts.value(QStringLiteral("模拟 IC")), 4);     // 运放 / TL431 / 光耦 / OB2362
  QCOMPARE(counts.value(QStringLiteral("数字逻辑")), 5);     // 与 / 或 / 非 / 异或 / 同或
  // 电压源 / 电流源 / 信号发生器 / 四种受控源
  QCOMPARE(counts.value(QStringLiteral("电源")), 11);
  QCOMPARE(counts.value(QStringLiteral("开关")), 10);      // 开关/按钮/单刀双掷/双刀双掷 + 6 种继电器
  QCOMPARE(counts.value(QStringLiteral("测量")), 5);        // TP / 差分 TP / IP / 万用表 / 测量探针

  int sum = 0;
  for(int n : counts)
    sum += n;
  QCOMPARE(sum, allCount);

  // 切回「全部」应恢复完整列表
  category->setCurrentIndex(0);
  settle();
  QCOMPARE(library->count(), allCount);
}

void UiPanelTest::multiThrowSwitchesHavePositionControl()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  ComponentItem * spdt = scene->placeComponent(ComponentType::SpdtSwitch, QPointF(300, 300));
  QVERIFY(spdt);
  QCOMPARE(spdt->pinScenePositions().size(), 3);
  QVERIFY(spdt->component().closed);
  spdt->setSelected(true);
  settle();

  QCheckBox * position = nullptr;
  for(QCheckBox * box : window.findChildren<QCheckBox * >()) {
    if(box->isVisible() && box->text() == QStringLiteral("开关处于位置 1"))
      position = box;
  }
  QVERIFY2(position, "多掷开关的属性面板应当有「开关处于位置 1」勾选框");
  QVERIFY(position->isChecked());
  position->setChecked(false);
  settle();
  QVERIFY(!spdt->component().closed);
  QCOMPARE(spdt->component().displayValue(), QStringLiteral("2"));

  ComponentItem * dpdt = scene->placeComponent(ComponentType::DpdtSwitch, QPointF(500, 300));
  QVERIFY(dpdt);
  QCOMPARE(dpdt->pinScenePositions().size(), 6);
  scene->clearSelection();
  dpdt->setSelected(true);
  settle();
  QCheckBox * dpdtPosition = nullptr;
  for(QCheckBox * box : window.findChildren<QCheckBox * >()) {
    if(box->isVisible() && box->text() == QStringLiteral("开关处于位置 1"))
      dpdtPosition = box;
  }
  QVERIFY(dpdtPosition);
  dpdtPosition->setChecked(false);
  settle();
  QVERIFY(!dpdt->component().closed);
}

void UiPanelTest::switchResistanceFields()
{
  // 开关 / 按钮 / 多掷开关的导通与断开电阻都能在属性面板里改
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);

  ComponentItem * sw = scene->placeComponent(ComponentType::Switch, QPointF(300, 300));
  QVERIFY(sw);
  scene->clearSelection();
  sw->setSelected(true);
  settle();

  QLineEdit * on = window.findChild<QLineEdit *>(QStringLiteral("switchOnResistanceEdit"));
  QLineEdit * off = window.findChild<QLineEdit *>(QStringLiteral("switchOffResistanceEdit"));
  QVERIFY2(on, "开关应当有导通电阻输入框");
  QVERIFY2(off, "开关应当有断开电阻输入框");
  QVERIFY(on->isVisible());
  QVERIFY(off->isVisible());
  QCOMPARE(on->text(), QStringLiteral("1 mΩ"));
  QCOMPARE(off->text(), QStringLiteral("1 GΩ"));

  on->setText(QStringLiteral("100"));
  emit on->editingFinished();
  settle();
  QCOMPARE(sw->component().switchOnResistance, 100.0);

  off->setText(QStringLiteral("2meg"));
  emit off->editingFinished();
  settle();
  QCOMPARE(sw->component().switchOffResistance, 2e6);

  // 导通电阻不能大于等于断开电阻：原值不变
  on->setText(QStringLiteral("5meg"));
  emit on->editingFinished();
  settle();
  QCOMPARE(sw->component().switchOnResistance, 100.0);
  // 断开电阻也不能小于等于导通电阻
  off->setText(QStringLiteral("50"));
  emit off->editingFinished();
  settle();
  QCOMPARE(sw->component().switchOffResistance, 2e6);

  // 0 不是合法电阻
  on->setText(QStringLiteral("0"));
  emit on->editingFinished();
  settle();
  QCOMPARE(sw->component().switchOnResistance, 100.0);

  // 按钮开关也有这两栏
  ComponentItem * button = scene->placeComponent(ComponentType::PushButton,
                                                 QPointF(500, 300));
  QVERIFY(button);
  scene->clearSelection();
  button->setSelected(true);
  settle();
  QVERIFY(on->isVisible());
  QVERIFY(off->isVisible());
  QCOMPARE(on->text(), QStringLiteral("1 mΩ"));
  QVERIFY2(on->styleSheet().isEmpty(), "换选元件后不该保留上一次的红色校验框");
  QVERIFY2(off->styleSheet().isEmpty(), "换选元件后不该保留上一次的红色校验框");

  // 电阻没有这两栏
  ComponentItem * resistor = scene->placeComponent(ComponentType::Resistor,
                                                   QPointF(700, 300));
  QVERIFY(resistor);
  scene->clearSelection();
  resistor->setSelected(true);
  settle();
  QVERIFY(!on->isVisible());
  QVERIFY(!off->isVisible());
}

void UiPanelTest::logicGateRowsInPanel()
{
  // 逻辑门在属性面板里只有一行可调的参数：输出高电平。
  // 门类型不放面板 —— 元件库里与门 / 或门 / 非门…各占一条，换门就重放一个
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * item = scene->placeComponent(ComponentType::LogicGate, QPointF(300, 300));
  QVERIFY(item);
  QCOMPARE(item->component().gateKind, GateKind::And);

  item->setSelected(true);
  settle();

  QVERIFY2(window.findChild<QComboBox *>(QStringLiteral("gateKindCombo")) == nullptr,
           "面板里不该再有门类型下拉框（元件库已经按门分类了）");

  // 输出高电平：默认 3.3 V，改成 5
  QLineEdit * high = nullptr;
  for(QLineEdit * edit : window.findChildren<QLineEdit * >()) {
    if(edit->placeholderText().contains(QStringLiteral("3.3")))
      high = edit;
  }
  QVERIFY2(high, "属性面板里应当有高电平输入框");
  high->setText(QStringLiteral("5"));
  high->editingFinished();
  settle();
  QVERIFY2(std::abs(item->component().logicHigh - 5.0) < 1e-9,
           qPrintable(QString::number(item->component().logicHigh)));

  // 电阻不该显示这一行（先清掉门的选择，否则面板还在显示门）
  item->setSelected(false);
  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(600, 300));
  QVERIFY(resistor);
  resistor->setSelected(true);
  settle();
  QVERIFY2(!high->isVisible(), "非逻辑门不该显示高电平输入框");
}

void UiPanelTest::themeSwitchesLightAndDark()
{
  // 深浅色：模式存 QSettings，切换后调色板与「写死过样式」的控件都要跟着变
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  const QColor lightWindow = QColor(0xf5, 0xf7, 0xfa);

  Theme::save(Theme::Mode::Light);
  Theme::apply(*qApp);
  settle();
  QVERIFY(!Theme::isDark());
  QCOMPARE(qApp->palette().color(QPalette::Window), lightWindow);
  const QColor lightCanvas = Theme::canvas();

  Theme::save(Theme::Mode::Dark);
  Theme::apply(*qApp);
  settle();
  QVERIFY(Theme::isDark());
  QVERIFY2(qApp->palette().color(QPalette::Window) != lightWindow,
           "切到深色后窗口底色应当变化");
  QVERIFY2(Theme::canvas() != lightCanvas, "画布底色也应当变化");
  // 深色下画布是暗的（亮度低于 40%），浅色下是亮的
  QVERIFY2(Theme::canvas().lightness() < 100, qPrintable(Theme::canvas().name()));
  QVERIFY2(lightCanvas.lightness() > 200, qPrintable(lightCanvas.name()));

  // 写死过样式的控件（消息区）也要跟着重建 —— 它走的是 Theme::styleWidget
  QPlainTextEdit * log = nullptr;
  for(QPlainTextEdit * edit : window.findChildren<QPlainTextEdit * >()) {
    if(edit->isReadOnly() && edit->toPlainText().contains(QStringLiteral("求解器")))
      log = edit;
  }
  QVERIFY(log);
  const QString darkStyle = log->styleSheet();
  Theme::save(Theme::Mode::Light);
  Theme::apply(*qApp);
  settle();
  QVERIFY2(log->styleSheet() != darkStyle, "切换主题后消息区的样式应当重建");

  // 来回切多次也要对：第一版按 WA_SetPalette 过滤子控件，
  // 结果深色能切过去、切回浅色却回不来（setPalette 自己会打上这个属性）
  for(int round = 0; round < 2; ++round) {
    Theme::save(Theme::Mode::Dark);
    Theme::apply(*qApp);
    settle();
    QCOMPARE(qApp->palette().color(QPalette::Window).name(), QStringLiteral("#111827"));
    Theme::save(Theme::Mode::Light);
    Theme::apply(*qApp);
    settle();
    QCOMPARE(qApp->palette().color(QPalette::Window).name(), lightWindow.name());
  }

  // save() 立刻改内存里的模式（落盘依赖可写的配置目录，测试环境里不一定有，
  // 所以这里只验内存状态，不去读文件）
  Theme::save(Theme::Mode::Dark);
  QCOMPARE(Theme::mode(), Theme::Mode::Dark);
  QVERIFY(Theme::isDark());

  Theme::save(Theme::Mode::Light); // 别把深色留给后面的用例
  QVERIFY(!Theme::isDark());
}

void UiPanelTest::themeFollowsSystemSchemeChanges()
{
  // 跟随系统时，系统深浅色一变就要整体重刷；固定浅色 / 深色时不响应。
  // offscreen 平台不会自己发这个信号，这里直接把信号打出去验证链路。
  int notified = 0;
  Theme::setChangeHandler([&notified] { ++notified; });

  Theme::save(Theme::Mode::System);
  Theme::apply(*qApp);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  // Qt 6.4（Debian 12）既没有 Qt::ColorScheme，也没有 colorSchemeChanged 信号，
  // 这一段只能整段跳过 —— 下面的 ThemeChange 那条与版本无关，仍然会跑。
  QMetaObject::invokeMethod(QGuiApplication::styleHints(), "colorSchemeChanged",
                            Q_ARG(Qt::ColorScheme, Qt::ColorScheme::Dark));
  QCOMPARE(notified, 1);

  Theme::save(Theme::Mode::Light);
  QMetaObject::invokeMethod(QGuiApplication::styleHints(), "colorSchemeChanged",
                            Q_ARG(Qt::ColorScheme, Qt::ColorScheme::Dark));
  QCOMPARE(notified, 1); // 固定模式不响应
#endif

  // 平台发 QEvent::ThemeChange 也要能触发（这条与 Qt 版本无关，
  // Debian 12 的 Qt 6.4 上没有 colorSchemeChanged 信号，靠的就是它）
  Theme::save(Theme::Mode::System);
  Theme::apply(*qApp);
  MainWindow window;
  window.show();
  waitShown(window);
  int themeHits = 0;
  Theme::setChangeHandler([&themeHits] { ++themeHits; });
  QEvent themeEvent(QEvent::ThemeChange);
  QCoreApplication::sendEvent(&window, &themeEvent);
  settle();
  QCOMPARE(themeHits, 1);

  Theme::setChangeHandler(nullptr); // 别把捕获局部变量的 lambda 留着
}

void UiPanelTest::themeHandlerSurvivesWindowDestruction()
{
  const Theme::Mode original = Theme::mode();
  {
    MainWindow window;
    window.show();
    waitShown(window);
  }

  // 窗口已经销毁；主题变化时全局回调不能再去访问它。
  Theme::save(Theme::Mode::System);
  QEvent themeEvent(QEvent::ThemeChange);
  QCoreApplication::sendEvent(qApp, &themeEvent);
  settle();

  Theme::save(original);
  Theme::apply(*qApp);
  Theme::setChangeHandler(nullptr);
}

void UiPanelTest::logicGateIconsDiffer()
{
  // 元件库里五种门各占一条，图标必须按「具体是哪个门」画。
  // 之前只把 ComponentType 传给 componentIcon，五条全画成同一个与门
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QComboBox * category = nullptr;
  for(QComboBox * box : window.findChildren<QComboBox * >()) {
    if(box->count() > 0 && box->itemText(0) == QStringLiteral("全部"))
      category = box;
  }
  QVERIFY(category);
  const int logicIndex = category->findText(QStringLiteral("数字逻辑"));
  QVERIFY(logicIndex > 0);
  category->setCurrentIndex(logicIndex);
  settle();

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->count() <= 8)
      library = list;
  }
  QVERIFY(library);
  QCOMPARE(library->count(), 5);

  QSet<QByteArray> seen;
  for(int i = 0; i < library->count(); ++i) {
    const QImage image = library->item(i)->icon().pixmap(QSize(60, 42)).toImage();
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream << image;
    seen.insert(bytes);
  }
  QCOMPARE(seen.size(), 5); // 五个门的图标互不相同
}

void UiPanelTest::libraryDragPixmapHasNoSelectionBackground()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->item(0)->text().contains(QStringLiteral("电阻")))
      library = list;
  }
  QVERIFY(library);
  library->setCurrentRow(0);
  library->item(0)->setSelected(true);

  // 拖影应当只包含图标：取该行的图标按 72x48 渲染，背景透明
  const QIcon icon = library->item(0)->icon();
  QPixmap pixmap(72, 48);
  pixmap.fill(Qt::transparent);
  QPainter painter(&pixmap);
  icon.paint(&painter, QRect(QPoint(0, 0), QSize(72, 48)), Qt::AlignCenter);
  painter.end();

  const QImage image = pixmap.toImage();
  int opaque = 0;
  int bluish = 0;
  for(int y = 0; y < image.height(); ++y) {
    for(int x = 0; x < image.width(); ++x) {
      const QColor c = image.pixelColor(x, y);
      if(c.alpha() > 0) {
        ++opaque;
        // 选中背景是接近 #2563eb 的实心蓝
        if(c.blue() > 180 && c.red() < 90 && c.green() < 130)
          ++bluish;
      }
    }
  }
  QVERIFY2(opaque > 0, "拖影为空");
  QVERIFY2(bluish < opaque / 2, "拖影仍带有蓝色选中背景");
}

void UiPanelTest::signalGeneratorRowsFollowWaveform()
{
  // 占空比只对方波有意义，载波频率 / 调制指数只对 SPWM 有意义。
  // 切换波形时这些行要立刻显示 / 隐藏，不能等重新选中元件才发现。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * item = scene->placeComponent(ComponentType::SignalGenerator, QPointF(300, 300));
  QVERIFY(item);
  item->setSelected(true);
  settle();

  auto * waveform = window.findChild<QComboBox *>(QStringLiteral("waveformCombo"));
  auto * duty = window.findChild<QLineEdit *>(QStringLiteral("dutyEdit"));
  auto * carrier = window.findChild<QLineEdit *>(QStringLiteral("carrierFrequencyEdit"));
  auto * modulation = window.findChild<QLineEdit *>(QStringLiteral("modulationIndexEdit"));
  QVERIFY(waveform);
  QVERIFY(duty);
  QVERIFY(carrier);
  QVERIFY(modulation);

  // 默认正弦：占空比和 SPWM 参数都不显示
  QCOMPARE(item->component().waveform, Waveform::Sine);
  QVERIFY2(!duty->isVisible(), "正弦时不该显示占空比");
  QVERIFY2(!carrier->isVisible(), "正弦时不该显示载波频率");
  QVERIFY2(!modulation->isVisible(), "正弦时不该显示调制指数");

  // 切到方波：占空比立刻出现
  waveform->setCurrentIndex(waveform->findData(int(Waveform::Square)));
  settle();
  QCOMPARE(item->component().waveform, Waveform::Square);
  QVERIFY2(duty->isVisible(), "切到方波后应当立刻显示占空比");
  QVERIFY2(!carrier->isVisible(), "方波时不该显示载波频率");
  QVERIFY2(!modulation->isVisible(), "方波时不该显示调制指数");

  // 再切回三角波：又收起来
  waveform->setCurrentIndex(waveform->findData(int(Waveform::Triangle)));
  settle();
  QCOMPARE(item->component().waveform, Waveform::Triangle);
  QVERIFY2(!duty->isVisible(), "三角波时不该显示占空比");

  // 切到 SPWM：占空比收起，载波频率 / 调制指数出现
  waveform->setCurrentIndex(waveform->findData(int(Waveform::Spwm)));
  settle();
  QCOMPARE(item->component().waveform, Waveform::Spwm);
  QVERIFY2(!duty->isVisible(), "SPWM 时不该显示占空比");
  QVERIFY2(carrier->isVisible(), "SPWM 时应当显示载波频率");
  QVERIFY2(modulation->isVisible(), "SPWM 时应当显示调制指数");

  carrier->setText(QStringLiteral("20k"));
  emit carrier->editingFinished();
  settle();
  modulation->setText(QStringLiteral("0.6"));
  emit modulation->editingFinished();
  settle();
  QCOMPARE(item->component().carrierFrequency, 20000.0);
  QCOMPARE(item->component().modulationIndex, 0.6);

  // 切到噪声：只留峰值、频率（采样更新率，默认 1 MHz）、偏置、相位；占空比和 SPWM 参数收起
  waveform->setCurrentIndex(waveform->findData(int(Waveform::Noise)));
  settle();
  QCOMPARE(item->component().waveform, Waveform::Noise);
  QCOMPARE(item->component().frequency, 1e6);
  QVERIFY2(!duty->isVisible(), "噪声时不该显示占空比");
  QVERIFY2(!carrier->isVisible(), "噪声时不该显示载波频率");
  QVERIFY2(!modulation->isVisible(), "噪声时不该显示调制指数");
}


void UiPanelTest::relayLibraryAndPanel()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QListWidget * library = nullptr;
  for(QListWidget * list : window.findChildren<QListWidget * >()) {
    if(list->count() > 0 && list->item(0)->text().contains(QStringLiteral("电阻")))
      library = list;
  }
  QVERIFY(library);

  QVector<QListWidgetItem *> relayItems;
  QSet<int> seenKinds;
  for(int i = 0; i < library->count(); ++i) {
    QListWidgetItem * item = library->item(i);
    if(item->data(Qt::UserRole).toInt() == int(ComponentType::Relay)) {
      relayItems.append(item);
      seenKinds.insert(item->data(Qt::UserRole + 5).toInt());
    }
  }
  QCOMPARE(relayItems.size(), 6);
  QCOMPARE(seenKinds.size(), 6); // 六种触点形式各占一条库条目

  auto * scene = window.findChild<SchematicScene *>();
  auto * view = window.findChild<SchematicView *>();
  QVERIFY(scene && view);

  // 模拟按库条目拖拽放置：六种形式各自落成对应的继电器，引脚数正确，位号 K1..K6
  const QPointF drops[6] = {
    QPointF(300, 200), QPointF(600, 200), QPointF(900, 200),
    QPointF(300, 450), QPointF(600, 450), QPointF(900, 450)
  };
  for(int i = 0; i < relayItems.size(); ++i) {
    QListWidgetItem * entry = relayItems.at(i);
    QMimeData mime;
    mime.setData(QStringLiteral("application/x-csm-component"),
                 QStringLiteral("%1:%2:%3:%4:%5:%6")
                 .arg(entry->data(Qt::UserRole).toInt())
                 .arg(entry->data(Qt::UserRole + 1).toInt())
                 .arg(entry->data(Qt::UserRole + 2).toInt())
                 .arg(entry->data(Qt::UserRole + 3).toInt())
                 .arg(entry->data(Qt::UserRole + 4).toInt())
                 .arg(entry->data(Qt::UserRole + 5).toInt())
                 .toUtf8());
    const QPointF scenePos = drops[i];
    const QPoint targetInView = view->mapFromScene(scenePos);
    const QPointF target = view->viewport()->mapFrom(view, targetInView);
#if QT_VERSION >= QT_VERSION_CHECK(6, 16, 0)
    QDragEnterEvent enter(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QDropEvent dropEvent(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
#else
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    QDragEnterEvent enter(target.toPoint(), Qt::CopyAction, &mime, Qt::LeftButton,
                          Qt::NoModifier);
    QDropEvent dropEvent(target, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QT_WARNING_POP
#endif
    QApplication::sendEvent(view->viewport(), &enter);
    QApplication::sendEvent(view->viewport(), &dropEvent);
  }

  QCOMPARE(scene->componentItems().size(), 6);
  QSet<int> placedKinds;
  ComponentItem * sample = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    const Component & c = item->component();
    QCOMPARE(c.type, ComponentType::Relay);
    QVERIFY(c.refdes.startsWith(QStringLiteral("K")));
    QCOMPARE(pinCount(c), relayPinOffsets(c.relayKind).size());
    QVERIFY(item->shape().contains(c.pinPosition(0) - c.pos) || pinCount(c) >= 4);
    placedKinds.insert(int(c.relayKind));
    if(c.relayKind == RelayKind::OneSpdt)
      sample = item;
  }
  QCOMPARE(placedKinds.size(), 6);
  QVERIFY(sample);

  // 属性面板不再出现「触点形式」下拉框（形式由元件库条目决定），只显示线圈与触点电阻参数
  scene->clearSelection();
  sample->setSelected(true);
  settle();
  QVERIFY(!window.findChild<QComboBox *>(QStringLiteral("relayKindCombo")));
  auto * coilV = window.findChild<QLineEdit *>(QStringLiteral("coilVoltageEdit"));
  auto * coilR = window.findChild<QLineEdit *>(QStringLiteral("coilResistanceEdit"));
  auto * coilL = window.findChild<QLineEdit *>(QStringLiteral("coilInductanceEdit"));
  QVERIFY(coilV && coilR && coilL);
  QVERIFY2(coilV->isVisible() && coilR->isVisible() && coilL->isVisible(),
           "继电器面板应显示线圈电压 / 电阻 / 电感参数");

  const RelayKind kindBefore = sample->component().relayKind;
  coilV->setText(QStringLiteral("24V"));
  emit coilV->editingFinished();
  coilR->setText(QStringLiteral("500"));
  emit coilR->editingFinished();
  coilL->setText(QStringLiteral("0.8"));
  emit coilL->editingFinished();
  settle();
  QCOMPARE(sample->component().coilVoltage, 24.0);
  QCOMPARE(sample->component().coilResistance, 500.0);
  QCOMPARE(sample->component().coilInductance, 0.8);
  QCOMPARE(sample->component().relayKind, kindBefore); // 改线圈参数不改变触点形式

  // 触刀吸合行程动画：24 V 额定 / 500 Ω → 额定电流 48 mA；低于 60%（28.8 mA）不动，超过后逐帧升到 1
  sample->resetRelayVisual();
  sample->tickRelayCoil(0.01);
  QCOMPARE(sample->relayPull(), 0.0);
  sample->tickRelayCoil(0.04); // 40 mA >= 28.8 mA → 开始吸合
  QVERIFY(sample->relayPull() > 0.0 && sample->relayPull() < 1.0);
  for(int i = 0; i < 6; ++i)
    sample->tickRelayCoil(0.04);
  QCOMPARE(sample->relayPull(), 1.0);
  // 释放回差：电流降到 0 后逐步回到 0
  sample->tickRelayCoil(0.0);
  QVERIFY(sample->relayPull() < 1.0 && sample->relayPull() > 0.0);
  for(int i = 0; i < 6; ++i)
    sample->tickRelayCoil(0.0);
  QCOMPARE(sample->relayPull(), 0.0);
}

void UiPanelTest::spwmExampleInMenu()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QMenu * examples = nullptr;
  for(QMenu * menu : window.menuBar()->findChildren<QMenu * >()) {
    if(menu->title().contains(QStringLiteral("示例")))
      examples = menu;
  }
  QVERIFY(examples);
  QAction * spwm = nullptr;
  for(QAction * action : examples->actions()) {
    if(action->text().contains(QStringLiteral("SPWM")))
      spwm = action;
  }
  QVERIFY2(spwm, "示例菜单里应当有 SPWM 全桥逆变器");
  spwm->trigger();
  settle();

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  bool hasDiffProbe = false;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::DiffProbe)
      hasDiffProbe = true;
  }
  QVERIFY2(hasDiffProbe, "SPWM 示例里应当有差分测试点");
}

void UiPanelTest::netLabelPanelHasNoDesignator()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * item = scene->placeComponent(ComponentType::NetLabel, QPointF(300, 300));
  QVERIFY(item);
  Component comp = item->component();
  comp.refdes = QStringLiteral("L9");
  comp.netLabel = QStringLiteral("MCRTL1");
  item->setComponent(comp);
  item->setSelected(true);
  settle();

  auto * panel = window.findChild<PropertyPanel *>();
  QVERIFY(panel);
  bool foundTitle = false;
  for(QLabel * label : panel->findChildren<QLabel *>()) {
    if(!label->text().startsWith(QStringLiteral("网络标签")))
      continue;
    foundTitle = true;
    QVERIFY2(!label->text().contains(QStringLiteral("L9")),
             qPrintable(QStringLiteral("网络标签标题不应包含位号：%1").arg(label->text())));
    QVERIFY2(!label->text().contains(QStringLiteral("·")),
             qPrintable(QStringLiteral("网络标签标题不应有分隔符：%1").arg(label->text())));
  }
  QVERIFY2(foundTitle, "属性面板应当显示网络标签标题");
}

void UiPanelTest::mosfetShowsOnResistance()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SchematicScene * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * item = scene->placeComponent(ComponentType::Nmos, QPointF(300, 300));
  QVERIFY(item);
  item->setSelected(true);
  settle();

  auto * rds = window.findChild<QLineEdit *>(QStringLiteral("rdsOnEdit"));
  auto * k = window.findChild<QLineEdit *>(QStringLiteral("kEdit"));
  QVERIFY(rds && k);
  QVERIFY2(rds->isVisible(), "MOSFET 应当显示导通电阻");
  QVERIFY2(!k->isVisible(), "MOSFET 不该显示 K");

  rds->setText(QStringLiteral("0.25"));
  emit rds->editingFinished();
  settle();
  QCOMPARE(item->component().rdsOn, 0.25);

  // IGBT 仍然使用 K
  item->setSelected(false);
  auto * igbt = scene->placeComponent(ComponentType::Igbt, QPointF(400, 300));
  QVERIFY(igbt);
  igbt->setSelected(true);
  settle();
  QVERIFY2(!rds->isVisible(), "IGBT 不该显示 Rds(on)");
  QVERIFY2(k->isVisible(), "IGBT 应当显示 K");
}

void UiPanelTest::settingsDialogEditsShortcuts()
{
  // 设置里的快捷键页：表格里改完点确定，要把结果交给主窗口
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QVector<SettingsDialog::ShortcutRow> rows = {
    {
      QStringLiteral("file.new"), QStringLiteral("New"),
      QKeySequence(QStringLiteral("Ctrl+N")), QKeySequence(QStringLiteral("Ctrl+N"))
    },
    {
      QStringLiteral("edit.rotate"), QStringLiteral("Rotate"),
      QKeySequence(QStringLiteral("Space")), QKeySequence(QStringLiteral("Space"))
    },
  };
  SettingsDialog dialog(&window, [] {}, [] {}, rows);
  dialog.show();
  settle();

  QVERIFY(dialog.findChild<QTabWidget *>(QStringLiteral("settingsTabs")));
  auto * table = dialog.findChild<QTableWidget *>(QStringLiteral("shortcutTable"));
  QVERIFY(table);
  QCOMPARE(table->rowCount(), rows.size());

  auto * edit = dialog.findChild<QKeySequenceEdit *>(QStringLiteral("shortcut_edit.rotate"));
  QVERIFY(edit);
  QCOMPARE(edit->keySequence(), QKeySequence(QStringLiteral("Space")));

  // 改成 Ctrl+R 再点确定
  edit->setKeySequence(QKeySequence(QStringLiteral("Ctrl+R")));
  settle();
  for(QPushButton * button : dialog.findChildren<QPushButton * >()) {
    if(button->text() == QStringLiteral("确定")) {
      button->click();
      break;
    }
  }
  settle();

  const QHash<QString, QKeySequence> edited = dialog.shortcuts();
  QCOMPARE(edited.size(), rows.size());
  QCOMPARE(edited.value(QStringLiteral("edit.rotate")), QKeySequence(QStringLiteral("Ctrl+R")));
  QCOMPARE(edited.value(QStringLiteral("file.new")), QKeySequence(QStringLiteral("Ctrl+N")));

  // 行尾的「×」：清空这一行的快捷键（= 不绑定）
  auto * clear = dialog.findChild<QToolButton *>(QStringLiteral("clear_edit.rotate"));
  QVERIFY2(clear, "每行都该有一个清空按钮");
  clear->click();
  settle();
  QVERIFY(edit->keySequence().isEmpty());
  for(QPushButton * button : dialog.findChildren<QPushButton * >()) {
    if(button->text() == QStringLiteral("确定")) {
      button->click();
      break;
    }
  }
  settle();
  QVERIFY(dialog.shortcuts().value(QStringLiteral("edit.rotate")).isEmpty());

  // 「恢复默认」把改动撤回默认值
  SettingsDialog second(&window, [] {}, [] {}, rows);
  second.show();
  settle();
  auto * edit2 = second.findChild<QKeySequenceEdit *>(QStringLiteral("shortcut_edit.rotate"));
  QVERIFY(edit2);
  edit2->setKeySequence(QKeySequence(QStringLiteral("Ctrl+Shift+R")));
  settle();
  auto * reset = second.findChild<QPushButton *>(QStringLiteral("resetShortcuts"));
  QVERIFY(reset);
  reset->click();
  settle();
  QCOMPARE(edit2->keySequence(), QKeySequence(QStringLiteral("Space")));
}

void UiPanelTest::shortcutSettingsIncludeAllTools()
{
  // 设置 → 快捷键 里应当能改所有带快捷键的命令，而不只是文件 / 编辑那几个；
  // 地、网络标签、文本框、矩形、直线、圆形这些工具以前漏了
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QAction * settings = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text() == QStringLiteral("设置…"))
      settings = action;
  }
  QVERIFY2(settings, "找不到「设置…」菜单项");

  QStringList ids;
  QString settingsDefault;
  QString quitDefault;
  QString flipHDefault;
  QString flipVDefault;
  bool inspected = false;
  QTimer::singleShot(200, [&] {
    QWidget * dialog = QApplication::activeModalWidget();
    if(!dialog)
      return;
    auto * table = dialog->findChild<QTableWidget *>(QStringLiteral("shortcutTable"));
    if(table)
    {
      for(int row = 0; row < table->rowCount(); ++row) {
        QTableWidgetItem * item = table->item(row, 0);
        if(item) {
          ids.append(item->data(Qt::UserRole).toString());
          if(item->data(Qt::UserRole).toString() == QLatin1String("edit.settings")) {
            auto * edit = qobject_cast<QKeySequenceEdit *>(table->cellWidget(row, 1));
            if(edit)
              settingsDefault = edit->property("defaultKey").toString();
          }
          if(item->data(Qt::UserRole).toString() == QLatin1String("file.quit")) {
            auto * edit = qobject_cast<QKeySequenceEdit *>(table->cellWidget(row, 1));
            if(edit)
              quitDefault = edit->property("defaultKey").toString();
          }
          if(item->data(Qt::UserRole).toString() == QLatin1String("edit.flipH")) {
            auto * edit = qobject_cast<QKeySequenceEdit *>(table->cellWidget(row, 1));
            if(edit)
              flipHDefault = edit->property("defaultKey").toString();
          }
          if(item->data(Qt::UserRole).toString() == QLatin1String("edit.flipV")) {
            auto * edit = qobject_cast<QKeySequenceEdit *>(table->cellWidget(row, 1));
            if(edit)
              flipVDefault = edit->property("defaultKey").toString();
          }
        }
      }
      inspected = true;
    }
    dialog->close();
  });

  settings->trigger();
  settle();
  QVERIFY2(inspected, "设置对话框没有打开");
  QVERIFY2(!settingsDefault.isEmpty(), "「设置…」也应当有默认按键");
  QVERIFY2(!quitDefault.isEmpty(), "「退出」也应当有默认按键");
  for(const QString & id : {
    QStringLiteral("tool.ground"), QStringLiteral("tool.netLabel"),
    QStringLiteral("tool.text"), QStringLiteral("tool.rect"),
    QStringLiteral("tool.line"), QStringLiteral("tool.circle"),
    QStringLiteral("file.quit"), QStringLiteral("edit.settings"),
    QStringLiteral("edit.flipH"), QStringLiteral("edit.flipV")
  }) {
    QVERIFY2(ids.contains(id),
             qPrintable(QStringLiteral("快捷键设置里缺少 %1").arg(id)));
  }
  QCOMPARE(flipHDefault, QKeySequence(Qt::Key_X).toString(QKeySequence::NativeText));
  QCOMPARE(flipVDefault, QKeySequence(Qt::Key_Y).toString(QKeySequence::NativeText));
}

void UiPanelTest::savedShortcutsApplyAtStartup()
{
  // 存过覆盖之后，新建的窗口应当直接按新键绑定 —— 这是「改完能生效」的关键一环
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
  Shortcuts::clearAll();

  Shortcuts::save(QStringLiteral("file.new"), QStringLiteral("Ctrl+Shift+N"),
                  QStringLiteral("Ctrl+N"));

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
  QCOMPARE(newAction->shortcut(), QKeySequence(QStringLiteral("Ctrl+Shift+N")));

  // 清掉覆盖后回到默认
  Shortcuts::clearAll();
  MainWindow plain;
  plain.show();
  waitShown(plain);
  for(QAction * action : plain.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QCOMPARE(newAction->shortcut(), QKeySequence(QStringLiteral("Ctrl+N")));
  QFile::remove(QSettings().fileName());
}

void UiPanelTest::keyHintsFollowShortcuts()
{
  // 提示文字里的按键取自真实快捷键：改过设置后不能再写死「空格」「F5」
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
  Shortcuts::clearAll();
  Shortcuts::save(QStringLiteral("edit.rotate"), QStringLiteral("Ctrl+R"),
                  QStringLiteral("Space"));
  Shortcuts::save(QStringLiteral("tool.line"), QStringLiteral("Ctrl+L"),
                  QStringLiteral("L"));
  Shortcuts::save(QStringLiteral("view.zoomIn"), QStringLiteral("Ctrl+="),
                  QStringLiteral("Ctrl++"));
  Shortcuts::save(QStringLiteral("view.zoomOut"), QStringLiteral("Ctrl+-"),
                  QStringLiteral("Ctrl+-"));

  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  // 状态栏（选择模式）里的旋转提示应当是新的键。
  // 比较用的文本要用 NativeText 现算：macOS 上 Ctrl+R 显示成「⌘R」，
  // 写死 "Ctrl+R" 在那边必然失败
  const QString rebound = QKeySequence(QStringLiteral("Ctrl+R")).toString(QKeySequence::NativeText);
  const QString defaultKey = QKeySequence(Qt::Key_Space).toString(QKeySequence::NativeText);
  bool found = false;
  for(QLabel * label : window.findChildren<QLabel * >()) {
    if(!label->text().contains(QStringLiteral("旋转"))
       || !label->text().contains(QStringLiteral("选择模式"))) {
      continue;
    }
    found = true;
    QVERIFY2(label->text().contains(rebound), qPrintable(label->text()));
    QVERIFY2(!label->text().contains(defaultKey), qPrintable(label->text()));
  }
  QVERIFY2(found, "没找到状态栏的选择模式提示");

  // 工具按钮的 tooltip 也带快捷键：直线改成 Ctrl+L 后不能再显示旧的 (L)
  QAction * line = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text() == QStringLiteral("直线"))
      line = action;
  }
  QVERIFY2(line, "找不到直线工具动作");
  const QString lineKey =
    QKeySequence(QStringLiteral("Ctrl+L")).toString(QKeySequence::NativeText);
  QVERIFY2(line->toolTip().contains(lineKey), qPrintable(line->toolTip()));
  QVERIFY2(!line->toolTip().contains(QStringLiteral("（L）")),
           qPrintable(line->toolTip()));

  // 右下角缩放 HUD 的「放大 / 缩小」tooltip 也要带当前快捷键
  QToolButton * hudIn = nullptr;
  QToolButton * hudOut = nullptr;
  for(QToolButton * button : window.findChildren<QToolButton * >()) {
    if(button->objectName() != QLatin1String("hudButton"))
      continue;
    if(button->toolTip().contains(QStringLiteral("放大")))
      hudIn = button;
    else if(button->toolTip().contains(QStringLiteral("缩小")))
      hudOut = button;
  }
  QVERIFY2(hudIn && hudOut, "找不到缩放 HUD 的放大 / 缩小按钮");
  const QString zoomInKey =
    QKeySequence(QStringLiteral("Ctrl+=")).toString(QKeySequence::NativeText);
  const QString zoomOutKey =
    QKeySequence(QStringLiteral("Ctrl+-")).toString(QKeySequence::NativeText);
  QVERIFY2(hudIn->toolTip().contains(zoomInKey), qPrintable(hudIn->toolTip()));
  QVERIFY2(hudOut->toolTip().contains(zoomOutKey), qPrintable(hudOut->toolTip()));

  // 工具栏按钮不能把菜单助记键当成快捷键显示（「新建(N)」→「新建 (Ctrl+N)」）
  QAction * newAction = nullptr;
  for(QAction * action : window.findChildren<QAction * >()) {
    if(action->text().startsWith(QStringLiteral("新建")))
      newAction = action;
  }
  QVERIFY2(newAction, "找不到新建动作");
  // 用 NativeText 现算：macOS 上是「⌘N」，写死 Ctrl+N 在那边必然失败
  const QString newKey =
    QKeySequence(QStringLiteral("Ctrl+N")).toString(QKeySequence::NativeText);
  QVERIFY2(newAction->toolTip().contains(newKey),
           qPrintable(newAction->toolTip()));
  QVERIFY2(!newAction->toolTip().contains(QStringLiteral("(N)")),
           qPrintable(newAction->toolTip()));

  Shortcuts::clearAll();
  QFile::remove(QSettings().fileName());
}

void UiPanelTest::holdingAKeyRecordsOneShortcut()
{
  // 按住一个键不放时，平台会不停送自动重复的 keyPress；
  // 默认的 QKeySequenceEdit 会把它记成 "Ctrl+R, Ctrl+R, …"，看起来像一直在录。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SettingsDialog dialog(&window, [] {}, [] {}, {
    {
      QStringLiteral("edit.rotate"), QStringLiteral("Rotate"),
      QKeySequence(QStringLiteral("Space")),
      QKeySequence(QStringLiteral("Space"))
    }
  });
  dialog.show();
  settle();
  auto * edit = dialog.findChild<QKeySequenceEdit *>(QStringLiteral("shortcut_edit.rotate"));
  QVERIFY(edit);
  edit->setFocus();
  settle();

  const auto send = [edit](bool autoRepeat) {
    auto * event = new QKeyEvent(QEvent::KeyPress, Qt::Key_R, Qt::ControlModifier,
                                 QStringLiteral("R"), autoRepeat);
    QCoreApplication::sendEvent(edit, event);
    delete event;
  };
  send(false);                    // 真正按下的一次
  for(int i = 0; i < 5; ++i)      // 之后的自动重复
    send(true);
  settle();

  QCOMPARE(edit->keySequence(), QKeySequence(QStringLiteral("Ctrl+R")));
  QCOMPARE(edit->keySequence().count(), 1);
}

void UiPanelTest::conflictingShortcutWarnsAndRestores()
{
  // 改到与别的命令相同的组合：当场提示是谁占了，并把这一行还原成原来的按键
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  SettingsDialog dialog(&window, [] {}, [] {}, {
    {
      QStringLiteral("edit.rotate"), QStringLiteral("Rotate"),
      QKeySequence(QStringLiteral("Space")),
      QKeySequence(QStringLiteral("Space"))
    },
    {
      QStringLiteral("sim.run"), QStringLiteral("Run"),
      QKeySequence(QStringLiteral("F5")),
      QKeySequence(QStringLiteral("F5"))
    }
  });
  dialog.show();
  settle();
  auto * tabs = dialog.findChild<QTabWidget *>(QStringLiteral("settingsTabs"));
  QVERIFY(tabs);
  // 切到快捷键页（按名字找，别按序号 —— 页签顺序会变）
  tabs->setCurrentWidget(dialog.findChild<QWidget *>(QStringLiteral("shortcutsTab")));
  settle();

  auto * rotate = dialog.findChild<QKeySequenceEdit *>(QStringLiteral("shortcut_edit.rotate"));
  auto * warning = dialog.findChild<QLabel *>(QStringLiteral("shortcutWarning"));
  QVERIFY(rotate);
  QVERIFY(warning);
  rotate->setFocus();
  settle();

  // 按 F5（已被「运行」占用）
  auto * conflict = new QKeyEvent(QEvent::KeyPress, Qt::Key_F5, Qt::NoModifier,
                                  QString(), false);
  QCoreApplication::sendEvent(rotate, conflict);
  delete conflict;
  settle();

  QCOMPARE(rotate->keySequence(), QKeySequence(QStringLiteral("Space")));   // 还原
  QVERIFY2(warning->isVisible(), "冲突时必须提示");
  QVERIFY2(warning->text().contains(QStringLiteral("Run")), qPrintable(warning->text()));

  // 换成不冲突的键：警告收起，改动留下
  auto * ok = new QKeyEvent(QEvent::KeyPress, Qt::Key_R, Qt::ControlModifier,
                            QStringLiteral("R"), false);
  QCoreApplication::sendEvent(rotate, ok);
  delete ok;
  settle();
  QCOMPARE(rotate->keySequence(), QKeySequence(QStringLiteral("Ctrl+R")));
  QVERIFY2(!warning->isVisible(), "冲突解除后提示应当收起");
}

void UiPanelTest::autosaveWritesRecoveryForDirtyDocuments()
{
  // 有改动 → 写一份恢复副本；关掉开关 → 不写；存回文件 → 副本消失
  const QString dataHome = QDir::tempPath() + QStringLiteral("/csm-autosave-ui");
  QDir(dataHome).removeRecursively();
  qputenv("XDG_DATA_HOME", dataHome.toUtf8());
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
  Autosave::clearAll();
  Autosave::setEnabled(true);

  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  scene->placeComponent(ComponentType::Resistor, QPointF(300.0, 300.0));
  settle();

  window.writeRecoveryCopies();
  QCOMPARE(Autosave::pending().size(), 1);
  QCOMPARE(Autosave::pending().first().circuit.value(QStringLiteral("components")).toArray().size(), 1);

  // 关掉「崩溃恢复」后不再写副本
  Autosave::setRecoveryEnabled(false);
  Autosave::clearAll();
  window.writeRecoveryCopies();
  QVERIFY(Autosave::pending().isEmpty());
  Autosave::setRecoveryEnabled(true);

  Autosave::setEnabled(true);
  Autosave::clearAll();
  QDir(dataHome).removeRecursively();
  QFile::remove(QSettings().fileName());
}

void UiPanelTest::autosaveSavesNamedDocumentsBackToDisk()
{
  // 已经存过盘的图纸，自动保存应当直接写回原文件（等价于 Ctrl+S），
  // 而不是只留一份副本；未命名的才走恢复副本
  const QString dataHome = QDir::tempPath() + QStringLiteral("/csm-autosave-named");
  QDir(dataHome).removeRecursively();
  qputenv("XDG_DATA_HOME", dataHome.toUtf8());
  QCoreApplication::setOrganizationName(QStringLiteral("CircuitMasterTest"));
  QCoreApplication::setApplicationName(QStringLiteral("CircuitMasterTest"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
  Autosave::clearAll();
  Autosave::setEnabled(true);

  const QString path = QDir::tempPath() + QStringLiteral("/csm-autosave-named.csm");
  QFile::remove(path);
  QVERIFY(QFile::copy(QStringLiteral(":/examples/01_rc_charge.csm"), path));
  // 资源文件是只读的，复制出来的文件沿用了只读权限 —— 给它补上写权限
  QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                        | QFileDevice::ReadUser | QFileDevice::WriteUser);

  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);
  QVERIFY(window.openPath(path));
  settle();

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  const int before = scene->componentItems().size();
  scene->placeComponent(ComponentType::Resistor, QPointF(700.0, 560.0));
  settle();
  QVERIFY2(window.windowTitle().contains(QStringLiteral("*")), "改过之后标题应当带星号");

  window.autosaveNow();
  settle();

  // 文件里应当多了那个电阻
  QFile file(path);
  QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
  const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
  file.close();
  QCOMPARE(root.value(QStringLiteral("components")).toArray().size(), before + 1);
  // 存回之后不再算「未保存」，也不留恢复副本
  QVERIFY2(!window.windowTitle().contains(QStringLiteral("*")), "自动保存后不该再带星号");
  QVERIFY(Autosave::pending().isEmpty());

  QFile::remove(path);
  QDir(dataHome).removeRecursively();
  QFile::remove(QSettings().fileName());
}

void UiPanelTest::infoDialogsCannotBeResized()
{
  // 「保存更改 / 快速上手 / 关于 / 更新日志」这几个提示框内容固定，
  // 不该让用户拖大小：最小尺寸与最大尺寸相等，拖动也改不掉。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  // 提示框是模态的（exec 阻塞），只能靠定时器在它弹出后测量。
  // 结果放进 shared_ptr：定时器的 lambda 活得比这个作用域长，
  // 捕获局部变量的引用会在函数返回后写野指针。
  struct Probe {
    bool seen = false;
    bool fixed = true;
    int windowType = 0;
    QSize before;
    QSize after;
  };
  const auto probe = std::make_shared<Probe>();
  const auto arm = [probe] {
    *probe = Probe{};
    QTimer::singleShot(200, [probe] {
      QWidget * dialog = QApplication::activeModalWidget();
      if(!dialog)
        return;
      probe->seen = true;
      probe->windowType = int(dialog->windowFlags() & Qt::WindowType_Mask);
      probe->before = dialog->size();
      probe->fixed = dialog->minimumSize() == dialog->maximumSize();
      dialog->resize(probe->before + QSize(300, 200));   // 试着拖大
      probe->after = dialog->size();
      dialog->close();
    });
  };
  const auto verify = [probe](const char * what) {
    QVERIFY2(probe->seen, what);
    QVERIFY2(probe->fixed, what);
    QCOMPARE(probe->after, probe->before);
    // Tool 类型：带父窗口时任务栏里不会再列一条
    QCOMPARE(probe->windowType, int(Qt::Tool));
  };

  arm();
  Dialogs::askSaveDiscardCancel(&window, QStringLiteral("保存更改"),
                                QStringLiteral("「未命名」有未保存的更改，是否保存？"));
  verify("保存更改");

  arm();
  Dialogs::guide(&window, QStringLiteral("快速上手"),
                 QStringLiteral("<b>三步完成一次仿真</b>"));
  verify("快速上手");

  arm();
  Dialogs::about(&window, QStringLiteral("v0.5.1"));
  verify("关于");

  arm();
  Dialogs::changelog(&window);
  verify("更新日志");
}

void UiPanelTest::framelessWindowHasCustomTitleBar()
{
  // 系统那条标题栏去掉了，换成菜单行右上角的「标题 + 三个按钮」
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  QVERIFY2(window.windowFlags().testFlag(Qt::FramelessWindowHint), "窗口应当无边框");
  QVERIFY2(window.menuBar() != nullptr, "菜单栏不能因为自绘标题栏而丢掉");

  auto * titleBar = window.findChild<QWidget *>(QStringLiteral("titleBar"));
  QVERIFY(titleBar);
  // 左上角的软件图标
  auto * mark = window.findChild<QLabel *>(QStringLiteral("titleBarIcon"));
  QVERIFY2(mark != nullptr, "左上角应当有软件图标");
  QVERIFY2(!mark->pixmap().isNull(), "图标没有加载出来");

  for(const char * name : {
    "windowMinimize", "windowMaximize", "windowClose"
  })
    QVERIFY2(window.findChild<QWidget *>(QString::fromLatin1(name)) != nullptr, name);

  // 顶栏不再重复显示窗口标题，只留按钮
  QVERIFY2(window.findChild<QLabel *>(QStringLiteral("titleBarTitle")) == nullptr,
           "顶栏不该再有标题文字");

  // 最大化时按钮换成「还原」：这里只验证状态切换不崩、按钮还在
  window.showMaximized();
  settle();
  QVERIFY(window.findChild<QWidget *>(QStringLiteral("windowMaximize")) != nullptr);
  window.showNormal();
  settle();
}

void UiPanelTest::settingsDialogHasCustomHeaderAndFixedSize()
{
  // 设置窗口也换了自绘顶栏；尺寸固定，不能拉大拉小
  MainWindow window;
  window.show();
  waitShown(window);

  SettingsDialog dialog(&window, [] {}, [] {}, {});
  dialog.show();
  settle();

  QVERIFY2(dialog.windowFlags().testFlag(Qt::FramelessWindowHint), "设置窗口应当无边框");
  auto * header = dialog.findChild<QWidget *>(QStringLiteral("dialogHeader"));
  QVERIFY(header);
  QVERIFY(dialog.findChild<QWidget *>(QStringLiteral("dialogHeaderClose")) != nullptr);

  // 固定：最小尺寸与最大尺寸相等，改大小不起作用
  QCOMPARE(dialog.minimumSize(), dialog.maximumSize());
  const QSize before = dialog.size();
  dialog.resize(before + QSize(80, 60));
  settle();
  QCOMPARE(dialog.size(), before);

  // 快捷键表塞得下（有滚动区，不能因为锁尺寸就看不全）
  QVERIFY2(dialog.width() >= 600, qPrintable(QStringLiteral("宽度只有 %1").arg(dialog.width())));
}

void UiPanelTest::waveMonitorUsesCustomHeader()
{
  // 波形监控是独立窗口，顶部同样换成自绘的
  MainWindow window;
  window.resize(1100, 760);
  window.show();
  waitShown(window);

  window.openScope();
  settle();

  auto * monitor = window.findChild<QWidget *>(QStringLiteral("waveMonitorWindow"));
  QVERIFY(monitor);
  QVERIFY2(monitor->windowFlags().testFlag(Qt::FramelessWindowHint), "波形监控应当无边框");
  QVERIFY(monitor->findChild<QWidget *>(QStringLiteral("dialogHeader")) != nullptr);
  QVERIFY(monitor->findChild<QWidget *>(QStringLiteral("dialogHeaderClose")) != nullptr);
  // Tool：不在任务栏里单列，靠「波形监控 / F6」开关
  QCOMPARE(int(monitor->windowFlags() & Qt::WindowType_Mask), int(Qt::Tool));

  // 尺寸固定：拉不动
  QCOMPARE(monitor->minimumSize(), monitor->maximumSize());
  const QSize before = monitor->size();
  monitor->resize(before + QSize(120, 80));
  settle();
  QCOMPARE(monitor->size(), before);

  monitor->close();
  settle();
}

void UiPanelTest::multimeterIsFramelessAndFixedSize()
{
  // 万用表是浮在画布上的小窗：同样自绘顶栏，但尺寸固定 —— 拉不动，也不能最大化
  MultimeterWindow meter(QStringLiteral("R1"), MultimeterMode::Voltage);
  meter.show();
  settle();

  QVERIFY2(meter.windowFlags().testFlag(Qt::FramelessWindowHint), "万用表应当无边框");
  QVERIFY(meter.findChild<QWidget *>(QStringLiteral("dialogHeader")) != nullptr);
  QCOMPARE(meter.minimumSize(), meter.maximumSize());   // 固定尺寸 = 无法拉伸

  const QSize before = meter.size();
  meter.resize(before + QSize(120, 80));
  settle();
  QCOMPARE(meter.size(), before);

  // 没有最大化位：窗口管理器不会提供最大化动作
  QVERIFY2(!meter.windowFlags().testFlag(Qt::WindowMaximizeButtonHint),
           "万用表不该有最大化按钮");
  // Tool 类型：不在任务栏里单列一条
  QCOMPARE(int(meter.windowFlags() & Qt::WindowType_Mask), int(Qt::Tool));

  meter.close();
}

void UiPanelTest::discardingTabThenRunningExampleStillStartsLive()
{
  // 关闭标签页（选丢弃）会销毁该图纸的动态示波器。之后把示例载进同一个文档时
  // 必须重新绑一份，否则 startLiveScope() 会被跳过：按钮停在「运行仿真」，
  // 波形监控也一直是灰的。
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  scene->placeComponent(ComponentType::Resistor, QPointF(300.0, 300.0));
  settle();

  // 关闭标签页 → 在弹窗里选「丢弃」
  QTimer::singleShot(200, [] {
    QWidget * dialog = QApplication::activeModalWidget();
    if(!dialog)
      return;
    for(QPushButton * button : dialog->findChildren<QPushButton * >())
    {
      if(button->text().contains(QStringLiteral("丢弃"))) {
        button->click();
        return;
      }
    }
    dialog->close();
  });
  const auto findAction = [&window](const QString & text) -> QAction * {
    for(QAction * action : window.findChildren<QAction * >())
    {
      QString plain = action->text();
      plain.remove(QLatin1Char('&'));
      if(plain.startsWith(text))
        return action;
    }
    return nullptr;
  };
  QAction * closeTab = findAction(QStringLiteral("关闭标签页"));
  QVERIFY(closeTab);
  closeTab->trigger();
  settle();

  // 打开 TL431 示例
  QMenu * examples = nullptr;
  for(QMenu * menu : window.menuBar()->findChildren<QMenu * >()) {
    if(menu->title().contains(QStringLiteral("示例")))
      examples = menu;
  }
  QVERIFY(examples);
  QAction * tl431 = nullptr;
  for(QAction * action : examples->actions()) {
    if(action->text().contains(QStringLiteral("TL431")))
      tl431 = action;
  }
  QVERIFY(tl431);
  tl431->trigger();
  settle();

  QAction * run = findAction(QStringLiteral("运行仿真"));
  QVERIFY(run);
  run->trigger();
  settle();

  // 连续仿真真的起来了：按钮变「停止仿真」，波形监控可用
  QCOMPARE(run->text(), CSM_TR("Stop Simulation"));
  QAction * monitor = findAction(QStringLiteral("波形监控"));
  QVERIFY(monitor);
  QVERIFY2(monitor->isEnabled(), "仿真跑起来后波形监控应当可用");

  run->trigger();   // 收尾：停掉，免得定时器在别的用例里继续跑
  settle();
  QCOMPARE(run->text(), CSM_TR("Run Simulation"));
}

void UiPanelTest::menuBarDragAndPopupMenus()
{
  // 菜单栏的三件事：
  //  1) 打开着的菜单 / 下拉框是独立的弹出窗口，移动窗口时要跟着走
  //  2) 空白处只是点一下、或只抖了几像素，不该把窗口拖起来
  //  3) 菜单开着时按住空白处拖动，也和直接按在空白处一样能搬窗口
  MainWindow window;
  window.move(200, 200);
  window.resize(1100, 760);
  window.show();
  waitShown(window);
  settle();

  QMenuBar * bar = window.menuBar();
  QVERIFY(bar);
  const QPoint blank(bar->width() - 260, bar->height() / 2);
  QVERIFY2(!bar->actionAt(blank), "取样点应当落在空白处");

  // 1) 菜单与子菜单跟着窗口走
  QMenu * file = bar->actions().first()->menu();
  QVERIFY(file);
  file->popup(bar->mapToGlobal(blank));
  settle();
  QVERIFY2(file->isVisible(), "菜单应当已经弹出");
  const QPoint menuBefore = file->pos();

  const QPoint shift(70, 45);
  window.move(window.pos() + shift);
  settle();
  QCOMPARE(file->pos(), menuBefore + shift);

  QMenu * sub = nullptr;
  for(QMenu * candidate : file->findChildren<QMenu *>())
    if(!candidate->actions().isEmpty()) {
      sub = candidate;
      break;
    }
  if(sub) {
    sub->popup(file->mapToGlobal(QPoint(file->width() - 4, 10)));
    settle();
    QVERIFY2(sub->isVisible(), "子菜单应当已经弹出");
    const QPoint subBefore = sub->pos();
    window.move(window.pos() + shift);
    settle();
    QCOMPARE(sub->pos(), subBefore + shift);
    sub->close();
    settle();
  }

  file->close();
  settle();

  // 向菜单栏发送一次鼠标事件（坐标是菜单栏内的局部坐标）
  const auto send = [&](QEvent::Type type, const QPoint & at, Qt::MouseButtons buttons,
                        Qt::MouseButton button) {
    QMouseEvent event(type, QPointF(at), QPointF(bar->mapToGlobal(at)), button, buttons,
                      Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &event);
  };

  // 2) 按下后只抖了几像素（小于拖动阈值）：窗口不动
  QPoint start = window.pos();
  send(QEvent::MouseButtonPress, blank, Qt::LeftButton, Qt::LeftButton);
  send(QEvent::MouseMove, blank + QPoint(3, 2), Qt::LeftButton, Qt::NoButton);
  settle();
  QCOMPARE(window.pos(), start);
  send(QEvent::MouseButtonRelease, blank + QPoint(3, 2), Qt::NoButton, Qt::LeftButton);

  // 真的拖起来才搬窗口
  send(QEvent::MouseButtonPress, blank, Qt::LeftButton, Qt::LeftButton);
  send(QEvent::MouseMove, blank + QPoint(40, 30), Qt::LeftButton, Qt::NoButton);
  send(QEvent::MouseButtonRelease, blank + QPoint(40, 30), Qt::NoButton, Qt::LeftButton);
  settle();
  QCOMPARE(window.pos(), start + QPoint(40, 30));

  // 3) 菜单开着时按住空白处拖动：窗口跟着走
  start = window.pos();
  file->popup(bar->mapToGlobal(blank));
  settle();
  QVERIFY2(QApplication::activePopupWidget() == file, "菜单应当已经弹出并抓着鼠标");

  send(QEvent::MouseButtonPress, blank, Qt::LeftButton, Qt::LeftButton);
  QVERIFY2(!file->isVisible(), "按下空白处时菜单应当已经关掉");
  send(QEvent::MouseMove, blank + QPoint(40, 30), Qt::LeftButton, Qt::NoButton);
  settle();
  QCOMPARE(window.pos(), start + QPoint(40, 30));
}

void UiPanelTest::draggingTheTopRowMovesTheWindow()
{
  MainWindow window;
  window.resize(1100, 760);
  window.show();
  waitShown(window);
  settle();

  QMenuBar * bar = window.menuBar();
  QVERIFY(bar);
  // 菜单项右侧的空白区：那里既不是菜单、也不是窗口按钮
  const QPoint blank(bar->width() - 260, bar->height() / 2);
  QVERIFY2(!bar->actionAt(blank), "取样点应当落在空白处");

  const QPoint start = window.pos();
  const auto send = [&](QEvent::Type type, const QPoint & at, Qt::MouseButtons buttons,
                        Qt::MouseButton button) {
    const QPoint global = bar->mapToGlobal(at);
    QMouseEvent event(type, QPointF(at), QPointF(global), button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &event);
  };

  // 按住拖 40×30：窗口应当跟着走（offscreen 平台没有窗口管理器，
  // 走的是 startSystemMove() 失败后的手动搬运）
  send(QEvent::MouseButtonPress, blank, Qt::LeftButton, Qt::LeftButton);
  send(QEvent::MouseMove, blank + QPoint(40, 30), Qt::LeftButton, Qt::NoButton);
  send(QEvent::MouseButtonRelease, blank + QPoint(40, 30), Qt::NoButton, Qt::LeftButton);
  settle();
  QCOMPARE(window.pos(), start + QPoint(40, 30));

  // 双击同一片空白：最大化 / 还原
  window.showNormal();
  settle();
  send(QEvent::MouseButtonDblClick, blank, Qt::LeftButton, Qt::LeftButton);
  settle();
  QVERIFY2(window.isMaximized(), "双击顶部应当最大化");
  const QPoint maximizedPos = window.pos();
  Q_UNUSED(maximizedPos);

  send(QEvent::MouseButtonDblClick, blank, Qt::LeftButton, Qt::LeftButton);
  settle();
  QVERIFY2(!window.isMaximized(), "再双击应当还原");

  window.close();
}

void UiPanelTest::groundAndNetLabelComeFromToolbar()
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  waitShown(window);

  auto * scene = window.findChild<SchematicScene *>();
  QVERIFY(scene);
  auto * view = qobject_cast<SchematicView *>(scene->views().value(0));
  QVERIFY(view);

  const auto findAction = [&window](const QString & text) -> QAction * {
    for(QAction * action : window.findChildren<QAction *>())
    {
      if(QString(action->text()).remove(QLatin1Char('&')) == text)
        return action;
    }
    return nullptr;
  };
  QAction * ground = findAction(QStringLiteral("接地"));
  QAction * netLabel = findAction(QStringLiteral("网络标签"));
  QVERIFY2(ground, "主工具栏应当有「接地」按钮");
  QVERIFY2(netLabel, "主工具栏应当有「网络标签」按钮");

  QToolBar * bar = window.findChild<QToolBar *>(QStringLiteral("mainToolBar"));
  QVERIFY(bar);
  QVERIFY2(bar->actions().contains(ground), "接地按钮应当在主工具栏上");
  QVERIFY2(bar->actions().contains(netLabel), "网络标签按钮应当在主工具栏上");

  // 点按钮进入放置模式，在画布上点一下才落下来，然后回到选择工具
  const auto clickOnCanvas = [&] {
    const QPoint at = view->viewport()->rect().center();
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, at);
    settle();
  };

  ground->trigger();
  QCOMPARE(view->tool(), SchematicView::Tool::PlaceGround);
  QCOMPARE(view->viewport()->cursor().shape(), Qt::ArrowCursor);
  clickOnCanvas();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);

  netLabel->trigger();
  QCOMPARE(view->tool(), SchematicView::Tool::PlaceNetLabel);
  QCOMPARE(view->viewport()->cursor().shape(), Qt::ArrowCursor);
  clickOnCanvas();
  QCOMPARE(view->tool(), SchematicView::Tool::Select);

  int grounds = 0;
  int labels = 0;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().type == ComponentType::Ground)
      ++grounds;
    else if(item->component().type == ComponentType::NetLabel)
      ++labels;
  }
  QCOMPARE(grounds, 1);
  QCOMPARE(labels, 1);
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
                          .filePath(QStringLiteral("panel-qtest.log"));
  QFile::remove(logPath);
  args << QStringLiteral("-o") << logPath + QStringLiteral(",txt");

  UiPanelTest testCase;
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

#include "test_ui_panel.moc"
