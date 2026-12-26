#include "ui/MainWindow.h"

#include "core/Language.h"
#include "ui/ActionIcons.h"
#include "ui/SchematicScene.h"
#include "ui/SchematicView.h"
#include "ui/WaveformWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QGraphicsItem>
#include <QIcon>
#include <QKeySequence>
#include <QPair>
#include <QStyle>
#include <QVector>

namespace csm
{

void MainWindow::createActions()
{
  m_actNew = new QAction(
    actionIcon(QStringLiteral("new"), QStringLiteral("document-new"), QStyle::SP_FileIcon),
    CSM_TR("&New"), this);
  m_actNew->setShortcut(QKeySequence::New);

  m_actOpen = new QAction(
    actionIcon(QStringLiteral("open"), QStringLiteral("document-open"),
               QStyle::SP_DialogOpenButton),
    CSM_TR("&Open…"), this);
  m_actOpen->setShortcut(QKeySequence::Open);

  m_actSave = new QAction(
    actionIcon(QStringLiteral("save"), QStringLiteral("document-save"),
               QStyle::SP_DialogSaveButton),
    CSM_TR("&Save"), this);
  m_actSave->setShortcut(QKeySequence::Save);

  m_actSaveAs = new QAction(
    actionIcon(QStringLiteral("save_as"), QStringLiteral("document-save-as"), QStyle::SP_DialogSaveButton),
    CSM_TR("Save &As…"), this);
  m_actSaveAs->setShortcut(QKeySequence::SaveAs);


  m_actPageSetup = new QAction(
    actionIcon(QStringLiteral("page_setup"), QStringLiteral("document-properties"),
               QStyle::SP_FileDialogContentsView),
    CSM_TR("Page Set&up…"), this);
  m_actPageSetup->setStatusTip(CSM_TR("Paper size and orientation for this sheet"));
  m_actPageSetup->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+P")));

  m_actPrint = new QAction(
    actionIcon(QStringLiteral("print"), QStringLiteral("document-print"),
               QStyle::SP_DialogApplyButton),
    CSM_TR("&Print…"), this);
  m_actPrint->setShortcut(QKeySequence::Print);
  m_actPrint->setStatusTip(CSM_TR("Print this sheet"));

  m_actCloseTab = new QAction(
    actionIcon(QStringLiteral("close_tab"), QStringLiteral("window-close"), QStyle::SP_DialogCloseButton),
    CSM_TR("Close &Tab"), this);
  m_actCloseTab->setShortcut(QKeySequence::Close); // Ctrl+W
  m_actCloseTab->setStatusTip(CSM_TR("Close the current tab; unsaved changes are confirmed first"));

  m_actNextTab = new QAction(
    actionIcon(QStringLiteral("next_tab"), QStringLiteral("go-next"), QStyle::SP_ArrowForward),
    CSM_TR("Next Tab"), this);
  m_actNextTab->setShortcut(QKeySequence(QStringLiteral("Ctrl+Tab")));
  m_actNextTab->setShortcutContext(Qt::WindowShortcut);

  m_actPrevTab = new QAction(
    actionIcon(QStringLiteral("prev_tab"), QStringLiteral("go-previous"), QStyle::SP_ArrowBack),
    CSM_TR("Previous Tab"), this);
  m_actPrevTab->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+Tab")));
  m_actPrevTab->setShortcutContext(Qt::WindowShortcut);

  m_actQuit = new QAction(
    actionIcon(QStringLiteral("quit"), QStringLiteral("application-exit"), QStyle::SP_DialogCloseButton),
    CSM_TR("&Quit"), this);
  // 有些 Linux 桌面主题不提供「退出」的标准键，这里给个兜底
  QKeySequence quitKey(QKeySequence::Quit);
  if(quitKey.isEmpty())
    quitKey = QKeySequence(QStringLiteral("Ctrl+Q"));
  m_actQuit->setShortcut(quitKey);

  m_actUndo = new QAction(
    actionIcon(QStringLiteral("undo"), QStringLiteral("edit-undo"), QStyle::SP_ArrowBack),
    CSM_TR("Undo"), this);
  m_actUndo->setShortcut(QKeySequence::Undo);
  m_actUndo->setEnabled(false);

  m_actRedo = new QAction(
    actionIcon(QStringLiteral("redo"), QStringLiteral("edit-redo"), QStyle::SP_ArrowForward),
    CSM_TR("Redo"), this);
  // 默认统一用 Ctrl+Y（各平台一致，中文用户也最熟悉；可在设置 → 快捷键里改）
  m_actRedo->setShortcut(QKeySequence(QStringLiteral("Ctrl+Y")));
  m_actRedo->setEnabled(false);

  m_actCut = new QAction(
    actionIcon(QStringLiteral("cut"), QStringLiteral("edit-cut"), QStyle::SP_CustomBase), CSM_TR("Cut"), this);
  m_actCut->setShortcut(QKeySequence::Cut);
  m_actCut->setEnabled(false);
  m_actCopy = new QAction(
    actionIcon(QStringLiteral("copy"), QStringLiteral("edit-copy"), QStyle::SP_CustomBase), CSM_TR("Copy"), this);
  m_actCopy->setShortcut(QKeySequence::Copy);
  m_actCopy->setEnabled(false);
  m_actPaste = new QAction(
    actionIcon(QStringLiteral("paste"), QStringLiteral("edit-paste"), QStyle::SP_CustomBase), CSM_TR("Paste"), this);
  m_actPaste->setShortcut(QKeySequence::Paste);
  m_actPaste->setEnabled(false);

  m_actDelete = new QAction(
    actionIcon(QStringLiteral("delete"), QStringLiteral("edit-delete"), QStyle::SP_TrashIcon),
    CSM_TR("Delete"), this);
  m_actDelete->setShortcut(QKeySequence::Delete);

  m_actRotate = new QAction(
    actionIcon(QStringLiteral("rotate"), QStringLiteral("object-rotate-right"), QStyle::SP_CustomBase),
    CSM_TR("Rotate 90°"), this);
  m_actRotate->setObjectName(QStringLiteral("actRotate"));
  // 空格旋转：和 KiCad 的习惯一致，选中元件后连按空格就能连续转
  m_actRotate->setShortcut(QKeySequence(Qt::Key_Space));
  m_actRotate->setShortcutContext(Qt::WindowShortcut);

  m_actFlipH = new QAction(
    actionIcon(QStringLiteral("flip_h"), QStringLiteral("object-flip-horizontal"), QStyle::SP_CustomBase),
    CSM_TR("Flip horizontally"), this);
  m_actFlipH->setObjectName(QStringLiteral("actFlipH"));
  // X / Y 翻转与 KiCad 习惯一致；默认上下文和画布动作一样限定在画布焦点内，
  // 属性面板里输入 x / y 不会误触发（由 attachCanvasActions 统一设置）。
  m_actFlipH->setShortcut(QKeySequence(Qt::Key_X));
  m_actFlipH->setShortcutContext(Qt::WidgetWithChildrenShortcut);

  m_actFlipV = new QAction(
    actionIcon(QStringLiteral("flip_v"), QStringLiteral("object-flip-vertical"), QStyle::SP_CustomBase),
    CSM_TR("Flip vertically"), this);
  m_actFlipV->setObjectName(QStringLiteral("actFlipV"));
  m_actFlipV->setShortcut(QKeySequence(Qt::Key_Y));
  m_actFlipV->setShortcutContext(Qt::WidgetWithChildrenShortcut);

  // 对齐与分布：按符号本体的外框算，位移仍会被网格吸附
  struct AlignEntry {
    QString label;
    SchematicScene::AlignMode mode;
    const char * objectName;
    const char * defaultKey;
  };
  const QVector<AlignEntry> alignItems = {
    {CSM_TR("Align left"), SchematicScene::AlignMode::Left, "actAlignLeft", "Ctrl+Shift+L"},
    {CSM_TR("Right align"), SchematicScene::AlignMode::Right, "actAlignRight", "Ctrl+Shift+R"},
    {CSM_TR("Align top"), SchematicScene::AlignMode::Top, "actAlignTop", "Ctrl+Shift+O"},
    {CSM_TR("Align bottom"), SchematicScene::AlignMode::Bottom, "actAlignBottom", "Ctrl+Shift+B"},
    {CSM_TR("Center horizontally"), SchematicScene::AlignMode::CenterH, "actAlignCenterH", "Alt+Shift+E"},
    {CSM_TR("Center vertically"), SchematicScene::AlignMode::CenterV, "actAlignCenterV", "Alt+Shift+H"},
  };
  // 每种对齐有自己的图标，一眼能分出来
  const auto alignIcon = [](SchematicScene::AlignMode mode) {
    switch(mode) {
      case SchematicScene::AlignMode::Left:
        return actionIcon(QStringLiteral("align_left"), QStringLiteral("format-align-left"),
                          QStyle::SP_CustomBase);
      case SchematicScene::AlignMode::CenterH:
        return actionIcon(QStringLiteral("align_center_h"),
                          QStringLiteral("format-align-horizontal-center"),
                          QStyle::SP_CustomBase);
      case SchematicScene::AlignMode::Right:
        return actionIcon(QStringLiteral("align_right"), QStringLiteral("format-align-right"),
                          QStyle::SP_CustomBase);
      case SchematicScene::AlignMode::Top:
        return actionIcon(QStringLiteral("align_top"), QStringLiteral("format-align-top"),
                          QStyle::SP_CustomBase);
      case SchematicScene::AlignMode::CenterV:
        return actionIcon(QStringLiteral("align_center_v"),
                          QStringLiteral("format-align-vertical-center"),
                          QStyle::SP_CustomBase);
      case SchematicScene::AlignMode::Bottom:
        return actionIcon(QStringLiteral("align_bottom"),
                          QStringLiteral("format-align-bottom"), QStyle::SP_CustomBase);
    }
    return QIcon();
  };
  for(const auto & entry : alignItems) {
    auto* action = new QAction(alignIcon(entry.mode), entry.label, this);
    action->setObjectName(QString::fromLatin1(entry.objectName));
    // 都带修饰键（Ctrl/Alt），不会与输入框打字冲突；WindowShortcut 全窗口可用
    action->setShortcut(QKeySequence(QString::fromLatin1(entry.defaultKey)));
    action->setShortcutContext(Qt::WindowShortcut);
    action->setEnabled(false);
    const SchematicScene::AlignMode mode = entry.mode;
    connect(action, &QAction::triggered, this, [this, mode] {
      if(m_scene)
        m_scene->alignSelection(mode);
    });
    m_alignActions.append(action);
  }

  struct DistributeEntry {
    QString label;
    Qt::Orientation orientation;
    const char * objectName;
    const char * defaultKey;
  };
  const QVector<DistributeEntry> distributeItems = {
    {CSM_TR("Distribute horizontally"), Qt::Horizontal, "actDistributeH", "Ctrl+Shift+H"},
    {CSM_TR("Distribute vertically"), Qt::Vertical, "actDistributeV", "Ctrl+Shift+E"},
  };
  for(const auto & entry : distributeItems) {
    const Qt::Orientation orientation = entry.orientation;
    auto* action = new QAction(
      orientation == Qt::Horizontal
      ? actionIcon(QStringLiteral("distribute_h"), QStringLiteral("format-justify-fill"),
                   QStyle::SP_CustomBase)
      : actionIcon(QStringLiteral("distribute_v"), QStringLiteral("format-justify-fill"),
                   QStyle::SP_CustomBase),
      entry.label, this);
    action->setObjectName(QString::fromLatin1(entry.objectName));
    action->setShortcut(QKeySequence(QString::fromLatin1(entry.defaultKey)));
    action->setShortcutContext(Qt::WindowShortcut);
    action->setEnabled(false);
    connect(action, &QAction::triggered, this, [this, orientation] {
      if(m_scene)
        m_scene->distributeSelection(orientation);
    });
    m_distributeActions.append(action);
  }

  m_actSelectAll = new QAction(
    actionIcon(QStringLiteral("select_all"), QStringLiteral("edit-select-all"), QStyle::SP_FileDialogDetailedView),
    CSM_TR("Select All"), this);
  m_actSelectAll->setShortcut(QKeySequence::SelectAll);

  m_actZoomIn = new QAction(
    actionIcon(QStringLiteral("zoom_in"), QStringLiteral("zoom-in"), QStyle::SP_ArrowUp),
    CSM_TR("Zoom In"), this);
  m_actZoomIn->setShortcut(QKeySequence::ZoomIn);

  m_actZoomOut = new QAction(
    actionIcon(QStringLiteral("zoom_out"), QStringLiteral("zoom-out"), QStyle::SP_ArrowDown),
    CSM_TR("Zoom Out"), this);
  m_actZoomOut->setShortcut(QKeySequence::ZoomOut);

  m_actZoomFit = new QAction(
    actionIcon(QStringLiteral("zoom_fit"), QStringLiteral("zoom-fit-best"),
               QStyle::SP_FileDialogContentsView),
    CSM_TR("Fit to Window"), this);
  m_actZoomFit->setShortcut(QKeySequence(QStringLiteral("Ctrl+0")));

  m_actZoomFitPage = new QAction(
    actionIcon(QStringLiteral("zoom_fit_page"), QStringLiteral("document-page-setup"),
               QStyle::SP_FileDialogInfoView),
    CSM_TR("Fit to Sheet"), this);
  m_actZoomFitPage->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+0")));

  m_actGrid = new QAction(
    actionIcon(QStringLiteral("grid"), QStringLiteral("view-grid"), QStyle::SP_FileDialogListView),
    CSM_TR("Show Grid"), this);
  m_actGrid->setCheckable(true);
  m_actGrid->setChecked(true);

  m_actRun = new QAction(
    actionIcon(QStringLiteral("run"), QStringLiteral("media-playback-start"), QStyle::SP_MediaPlay),
    CSM_TR("Run Simulation"), this);
  m_actRun->setShortcut(QKeySequence(Qt::Key_F5));
  m_actRun->setObjectName(QStringLiteral("actRun"));

  m_actMonitor = new QAction(
    actionIcon(QStringLiteral("monitor"), QStringLiteral("utilities-system-monitor"),
               QStyle::SP_ComputerIcon),
    CSM_TR("Waveform Monitor"), this);
  m_actMonitor->setObjectName(QStringLiteral("actMonitor"));
  // F6 打开 / 收起波形监控（F5 运行是它的前一步）
  m_actMonitor->setShortcut(QKeySequence(Qt::Key_F6));
  m_actMonitor->setCheckable(true);
  m_actMonitor->setEnabled(false); // 只有仿真运行时才允许打开
  m_actMonitor->setToolTip(
    CSM_TR("Waveform monitor (%1): Static Waveforms / Live Scope tabs (available while simulating)")
    .arg(keyLabel(m_actMonitor)));

  m_actSelectTool = new QAction(
    actionIcon(QStringLiteral("select"), QStringLiteral("edit-select"), QStyle::SP_ArrowUp),
    CSM_TR("Select"), this);
  m_actSelectTool->setCheckable(true);
  m_actSelectTool->setChecked(true);
  m_actSelectTool->setShortcut(QKeySequence(Qt::Key_V));

  m_actWireTool = new QAction(
    actionIcon(QStringLiteral("wire"), QStringLiteral("draw-line"), QStyle::SP_ArrowRight),
    CSM_TR("Wire"), this);
  m_actWireTool->setCheckable(true);
  m_actWireTool->setShortcut(QKeySequence(Qt::Key_W));

  m_actGroundTool = new QAction(
    actionIcon(QStringLiteral("ground"), QStringLiteral(""), QStyle::SP_CustomBase),
    CSM_TR("Ground"), this);
  m_actGroundTool->setCheckable(true);
  m_actGroundTool->setShortcut(QKeySequence(Qt::Key_G));

  m_actNetLabelTool = new QAction(
    actionIcon(QStringLiteral("net_label"), QStringLiteral(""), QStyle::SP_CustomBase),
    CSM_TR("Net label"), this);
  m_actNetLabelTool->setCheckable(true);
  m_actNetLabelTool->setShortcut(QKeySequence(Qt::Key_N));

  // 文本框：不是元件，是画在图纸上的字 —— 点一下就插一个，直接开始打字
  m_actTextBox = new QAction(
    actionIcon(QStringLiteral("text_box"), QStringLiteral("insert-text"),
               QStyle::SP_FileDialogDetailedView),
    CSM_TR("Text Box"), this);
  m_actTextBox->setShortcut(QKeySequence(Qt::Key_T));

  m_actRectTool = new QAction(
    actionIcon(QStringLiteral("rect"), QStringLiteral("draw-rectangle"),
               QStyle::SP_FileDialogListView),
    CSM_TR("Rectangle"), this);
  m_actRectTool->setCheckable(true);
  m_actRectTool->setShortcut(QKeySequence(Qt::Key_R));

  m_actLineTool = new QAction(
    actionIcon(QStringLiteral("line"), QStringLiteral("draw-line-2"),
               QStyle::SP_FileDialogListView),
    CSM_TR("Line"), this);
  m_actLineTool->setCheckable(true);
  m_actLineTool->setShortcut(QKeySequence(Qt::Key_L));

  m_actCircleTool = new QAction(
    actionIcon(QStringLiteral("circle"), QStringLiteral("draw-circle"),
               QStyle::SP_FileDialogListView),
    CSM_TR("Circle"), this);
  m_actCircleTool->setCheckable(true);
  m_actCircleTool->setShortcut(QKeySequence(Qt::Key_C));

  auto * toolGroup = new QActionGroup(this);
  toolGroup->addAction(m_actSelectTool);
  toolGroup->addAction(m_actWireTool);
  toolGroup->addAction(m_actRectTool);
  toolGroup->addAction(m_actLineTool);
  toolGroup->addAction(m_actCircleTool);
  toolGroup->addAction(m_actGroundTool);
  toolGroup->addAction(m_actNetLabelTool);

  m_actCheckUpdates = new QAction(
    actionIcon(QStringLiteral("update"), QStringLiteral("system-software-update"), QStyle::SP_BrowserReload),
    CSM_TR("Check for Updates…"), this);

  m_actGuide = new QAction(
    actionIcon(QStringLiteral("guide"), QStringLiteral("help-contents"), QStyle::SP_MessageBoxQuestion),
    CSM_TR("Quick Start"), this);

  m_actAbout = new QAction(
    actionIcon(QStringLiteral("about"), QStringLiteral("help-about"), QStyle::SP_MessageBoxInformation),
    CSM_TR("About Circuit Master"), this);

  connect(m_actNew, &QAction::triggered, this, &MainWindow::newCircuit);
  connect(m_actOpen, &QAction::triggered, this, &MainWindow::openCircuit);
  connect(m_actSave, &QAction::triggered, this, [this] { saveCircuit(); });
  connect(m_actSaveAs, &QAction::triggered, this, [this] { saveCircuitAs(); });
  connect(m_actPageSetup, &QAction::triggered, this, &MainWindow::openPageSetup);
  connect(m_actPrint, &QAction::triggered, this, &MainWindow::printSchematic);
  connect(m_actCloseTab, &QAction::triggered, this, &MainWindow::closeCurrentDocument);
  connect(m_actNextTab, &QAction::triggered, this, [this] {
    if(!m_tabs || m_tabs->count() < 2)
      return;
    m_tabs->setCurrentIndex((m_tabs->currentIndex() + 1) % m_tabs->count());
  });
  connect(m_actPrevTab, &QAction::triggered, this, [this] {
    if(!m_tabs || m_tabs->count() < 2)
      return;
    const int count = m_tabs->count();
    m_tabs->setCurrentIndex((m_tabs->currentIndex() - 1 + count) % count);
  });
  connect(m_actQuit, &QAction::triggered, this, &QWidget::close);

  connect(m_actUndo, &QAction::triggered, this, &MainWindow::undo);
  connect(m_actRedo, &QAction::triggered, this, &MainWindow::redo);
  connect(m_actDelete, &QAction::triggered, this, [this] {
    m_view->deleteSelection();
    refreshMeterWindows(); // 删掉万用表时顺手关掉它的读数窗口
  });
  connect(m_actRotate, &QAction::triggered, this, [this] { m_view->rotateSelection(); });
  connect(m_actFlipH, &QAction::triggered, this, [this] {
    if(m_view)
      m_view->flipHorizontalSelection();
  });
  connect(m_actFlipV, &QAction::triggered, this, [this] {
    if(m_view)
      m_view->flipVerticalSelection();
  });
  connect(m_actSelectAll, &QAction::triggered, this, [this] {
    for(QGraphicsItem * item : m_scene->items())
      item->setSelected(true);
  });

  connect(m_actZoomIn, &QAction::triggered, this, [this] { m_view->zoomBy(1.2); });
  connect(m_actZoomOut, &QAction::triggered, this, [this] { m_view->zoomBy(1.0 / 1.2); });
  connect(m_actZoomFit, &QAction::triggered, this, [this] { m_view->zoomFit(); });
  connect(m_actZoomFitPage, &QAction::triggered, this, [this] { m_view->zoomFitPage(); });
  connect(m_actGrid, &QAction::toggled, this, [this](bool on) {
    m_scene->setShowGrid(on);
  });

  connect(m_actRun, &QAction::triggered, this, [this] {
    // 动态示波器在跑时，这个按钮就是「停止」
    if(m_waveLive && m_waveLive->isLive())
    {
      m_waveLive->stopLiveScope();
      m_liveDoc = nullptr;
      return;
    }
    runSimulation();
  });
  connect(m_actMonitor, &QAction::toggled, this, [this](bool on) {
    if(!m_waveWindow)
      return;
    if(on)
      showMonitor(m_waveTabs ? m_waveTabs->currentIndex() : 0);
    else
      m_waveWindow->hide();
  });


  connect(m_actCut, &QAction::triggered, this, [this] {
    m_scene->cutSelection();
    m_actPaste->setEnabled(m_scene->hasClipboard());
    onSelectionChanged();
  });
  connect(m_actCopy, &QAction::triggered, this, [this] {
    m_scene->copySelection();
    m_actPaste->setEnabled(m_scene->hasClipboard());
  });
  connect(m_actPaste, &QAction::triggered, this, [this] {
    m_scene->pasteClipboard();
    onSelectionChanged();
  });

  connect(m_actSelectTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::Select); });
  connect(m_actWireTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::Wire); });
  connect(m_actGroundTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::PlaceGround); });
  connect(m_actNetLabelTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::PlaceNetLabel); });
  connect(m_actTextBox, &QAction::triggered, this, &MainWindow::insertTextBox);
  connect(m_actRectTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::Rect); });
  connect(m_actLineTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::Line); });
  connect(m_actCircleTool, &QAction::triggered, this,
          [this] { m_view->setTool(SchematicView::Tool::Circle); });

  connect(m_actCheckUpdates, &QAction::triggered, this, [this] { checkForUpdates(true); });
  connect(m_actGuide, &QAction::triggered, this, &MainWindow::showQuickGuide);
  connect(m_actAbout, &QAction::triggered, this, &MainWindow::showAbout);

  m_actSnapWires = new QAction(
    actionIcon(QStringLiteral("snap_wires"), QStringLiteral("snap-grid"), QStyle::SP_CustomBase),
    CSM_TR("Snap Wires to Grid"), this);
  m_actSnapWires->setToolTip(CSM_TR("Snap wire corners to the grid, fixing offsets left by older paste"));
  connect(m_actSnapWires, &QAction::triggered, this, [this] { m_scene->snapWiresToGrid(); });

  m_actSettings = new QAction(CSM_TR("Settings…"), this);
  m_actSettings->setIcon(actionIcon(QStringLiteral("settings"),
                                    QStringLiteral("preferences-system"),
                                    QStyle::SP_FileDialogListView));
  // 同理：Linux 上 QKeySequence::Preferences 可能是空的，补一个常用键
  QKeySequence preferencesKey(QKeySequence::Preferences);
  if(preferencesKey.isEmpty())
    preferencesKey = QKeySequence(QStringLiteral("Ctrl+,"));
  m_actSettings->setShortcut(preferencesKey);
  connect(m_actSettings, &QAction::triggered, this, &MainWindow::showSettings);

  // Esc：连线中取消连线并回到选择工具，否则取消选择。
  // 做成动作（而不是画布里写死按键）是为了让它在「设置 → 快捷键」里也能改。
  m_actCancel = new QAction(CSM_TR("Cancel / Clear Selection"), this);
  m_actCancel->setObjectName(QStringLiteral("actCancel"));
  m_actCancel->setShortcut(QKeySequence(Qt::Key_Escape));
  connect(m_actCancel, &QAction::triggered, this, [this] {
    if(!m_view)
      return;
    if(m_view->tool() == SchematicView::Tool::Wire)
    {
      // Esc = 退出布线，已经点出来的那条线要留下（和右键一致）；
      // 一个点都没画时才什么都不留
      m_view->finishWireKeepingPoints();
      m_view->setTool(SchematicView::Tool::Select);
      return;
    }
    if(m_view->tool() == SchematicView::Tool::Rect
       || m_view->tool() == SchematicView::Tool::Line
       || m_view->tool() == SchematicView::Tool::Circle)
    {
      m_view->cancelShape();
      m_view->setTool(SchematicView::Tool::Select);
      return;
    }
    if(m_view->tool() == SchematicView::Tool::PlaceGround
       || m_view->tool() == SchematicView::Tool::PlaceNetLabel)
    {
      m_view->setTool(SchematicView::Tool::Select);
      return;
    }
    m_scene->clearSelection();
  });

  m_actDelete->setEnabled(false);
  m_actRotate->setEnabled(false);
  m_actFlipH->setEnabled(false);
  m_actFlipV->setEnabled(false);

  // 这些快捷键只在画布获得焦点时生效，避免与属性面板输入冲突
  attachCanvasActions(m_view);

  registerShortcutBindings();   // 把用户在设置里改过的快捷键套上去
}

} // namespace csm
