#include "ui/MainWindow.h"

#include "core/Language.h"
#include "ui/ActionIcons.h"
#include "ui/DockWidgets.h"
#include "ui/PropertyPanel.h"
#include "ui/Theme.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QButtonGroup>
#include <QColor>
#include <QComboBox>
#include <QDockWidget>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace csm
{

void MainWindow::createDocks()
{
  // 统一的停靠面板标题条：只显示中文标题 + 可选计数 / 操作（不再挂英文副标签）。
  // 自绘标题条取代系统那条高而松的默认标题，让三块面板和顶栏共用一套节奏。
  const auto makeDockHeader = [this](QDockWidget * dock, const QString & title,
                                     QLabel ** badgeOut = nullptr,
                                     QToolButton ** toggleOut = nullptr) {
    auto * header = createDockHeader(dock);
    header->setObjectName(QStringLiteral("dockHeader"));
    header->setAttribute(Qt::WA_StyledBackground, true);
    header->setFixedHeight(48);

    // 内容放在固定 30px 高的容器里，再由外层布局把容器放进 48px 标题条正中。
    // 不依赖每个子项各自的垂直对齐，标题、计数、按钮在任何 DPI 下都在同一条中线上。
    auto * outer = new QVBoxLayout(header);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    auto * content = new QWidget(header);
    content->setObjectName(QStringLiteral("dockHeaderContent"));
    content->setFixedHeight(30);
    outer->addWidget(content, 0, Qt::AlignVCenter);

    auto * row = new QHBoxLayout(content);
    row->setContentsMargins(14, 0, 8, 0);
    row->setSpacing(7);

    auto * titleLabel = createDockTitleLabel(title, content);
    titleLabel->setObjectName(QStringLiteral("dockTitle"));
    titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleLabel->setFixedHeight(30);
    row->addWidget(titleLabel, 0, Qt::AlignVCenter);

    if(badgeOut) {
      auto * badge = new QLabel(QStringLiteral("0"), content);
      badge->setObjectName(QStringLiteral("dockBadge"));
      badge->setAlignment(Qt::AlignCenter);
      badge->setAttribute(Qt::WA_TransparentForMouseEvents);
      row->addWidget(badge, 0, Qt::AlignVCenter);
      *badgeOut = badge;
    }

    row->addStretch(1);

    if(toggleOut) {
      auto * toggle = new QToolButton(content);
      toggle->setObjectName(QStringLiteral("dockToggle"));
      toggle->setCheckable(true);
      toggle->setCursor(Qt::PointingHandCursor);
      toggle->setFixedHeight(26);
      row->addWidget(toggle, 0, Qt::AlignVCenter);
      *toggleOut = toggle;
    }

    auto * close = new QToolButton(content);
    close->setObjectName(QStringLiteral("dockClose"));
    close->setText(QStringLiteral("×"));
    close->setToolTip(CSM_TR("Hide panel"));
    close->setCursor(Qt::PointingHandCursor);
    close->setFixedSize(26, 26);
    close->setFocusPolicy(Qt::NoFocus);
    row->addWidget(close, 0, Qt::AlignVCenter);
    connect(close, &QToolButton::clicked, dock, &QDockWidget::hide);

    Theme::styleWidget(header, [] {
      return QStringLiteral(
               "QWidget#dockHeader { background:%1; border-bottom:1px solid %2; }"
               "QWidget#dockHeaderContent { background:transparent; }"
               "QLabel#dockTitle { color:%3; font-size:14px; font-weight:600; }"
               "QLabel#dockBadge { color:%5; background:%6; border-radius:9px;"
               " padding:2px 7px; font-size:10px; font-weight:600; }"
               "QToolButton#dockClose { background:transparent; border:none;"
               " border-radius:6px; color:%4; font-size:17px; padding:0px; }"
               "QToolButton#dockClose:hover { background:%6; color:%3; }"
               "QToolButton#dockToggle { background:transparent; border:1px solid transparent;"
               " border-radius:7px; color:%4; font-size:11px; padding:3px 8px; }"
               "QToolButton#dockToggle:hover { background:%6; color:%3; }")
             .arg(Theme::surface().name(), Theme::border().name(), Theme::textPrimary().name(),
                  Theme::textMuted().name(), Theme::accentStrong().name(),
                  Theme::surfaceAlt().name());
    });
    // 样式表里的字号 / 字重生效后，再按真实字体度量兜底一次：
    // 宽度按整段标题算，防止任何字体下横向被裁。
    titleLabel->ensurePolished();
    titleLabel->setMinimumWidth(titleLabel->fontMetrics().horizontalAdvance(title) + 12);
    return header;
  };

  auto* libraryDock = new QDockWidget(CSM_TR("Library"), this);
  libraryDock->setObjectName(QStringLiteral("libraryDock"));
  libraryDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
  libraryDock->setTitleBarWidget(makeDockHeader(libraryDock, CSM_TR("Library"),
                                                &m_libraryCount));

  auto* libraryContainer = new QWidget(libraryDock);
  libraryContainer->setObjectName(QStringLiteral("libraryPanel"));
  libraryContainer->setAttribute(Qt::WA_StyledBackground, true);
  Theme::styleWidget(libraryContainer, [] {
    return QStringLiteral("QWidget#libraryPanel { background:%1; }").arg(Theme::surface().name());
  });
  auto* libraryLayout = new QVBoxLayout(libraryContainer);
  libraryLayout->setContentsMargins(12, 10, 12, 12);
  libraryLayout->setSpacing(8);

  // 分类下拉框保留为「数据模型」：界面用更直观的分类胶囊，
  // 切换胶囊时驱动这个下拉框；测试和旧代码也仍然可以按索引操作它。
  m_libraryCategory = new QComboBox(libraryContainer);
  m_libraryCategory->addItem(CSM_TR("All"));
  // 按「器件性质」分，别把 11 个东西都堆在「半导体」里
  for(const QString& name : {
    CSM_TR("Basic"), CSM_TR("Semiconductors"),
    CSM_TR("Analog ICs"), CSM_TR("Digital logic"),
    CSM_TR("Sources"), CSM_TR("Switches"),
    CSM_TR("Measurement")
  }) {
    m_libraryCategory->addItem(name);
  }
  m_libraryCategory->setToolTip(CSM_TR("Filter parts by category"));
  m_libraryCategory->hide();

  m_librarySearch = new QLineEdit(libraryContainer);
  m_librarySearch->setObjectName(QStringLiteral("librarySearch"));
  m_librarySearch->setPlaceholderText(CSM_TR("Search parts…"));
  m_librarySearch->setClearButtonEnabled(true);
  m_librarySearch->setFixedHeight(34);
  Theme::styleWidget(m_librarySearch, [] {
    return QStringLiteral(
             "QLineEdit#librarySearch { background:%1; color:%2; border:1px solid transparent;"
             " border-radius:9px; padding:6px 10px; }"
             "QLineEdit#librarySearch:focus { background:%3; border-color:%4; }")
           .arg(Theme::surfaceAlt().name(), Theme::textPrimary().name(),
                Theme::surface().name(), Theme::accent().name());
  });
  libraryLayout->addWidget(m_librarySearch);

  auto * chips = new QWidget(libraryContainer);
  chips->setObjectName(QStringLiteral("categoryChips"));
  chips->setAttribute(Qt::WA_StyledBackground, true);
  auto * chipGrid = new QGridLayout(chips);
  chipGrid->setContentsMargins(0, 0, 0, 0);
  chipGrid->setHorizontalSpacing(6);
  chipGrid->setVerticalSpacing(6);
  auto * categoryGroup = new QButtonGroup(chips);
  categoryGroup->setExclusive(true);
  for(int i = 0; i < m_libraryCategory->count(); ++i) {
    auto * chip = new QPushButton(m_libraryCategory->itemText(i), chips);
    chip->setObjectName(QStringLiteral("categoryChip"));
    chip->setCheckable(true);
    chip->setCursor(Qt::PointingHandCursor);
    chip->setFixedHeight(28);
    chip->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    chip->setFocusPolicy(Qt::NoFocus);
    categoryGroup->addButton(chip, i);
    chipGrid->addWidget(chip, i / 2, i % 2);
    if(i == 0)
      chip->setChecked(true);
  }
  chipGrid->setColumnStretch(0, 1);
  chipGrid->setColumnStretch(1, 1);
  Theme::styleWidget(chips, [] {
    const QColor accent = Theme::accent();
    return QStringLiteral(
             "QPushButton#categoryChip { background:%1; color:%2; border:1px solid %3;"
             " border-radius:8px; padding:3px 4px; font-size:11px; font-weight:500; }"
             "QPushButton#categoryChip:hover { color:%4; border-color:%5; }"
             "QPushButton#categoryChip:checked { background:rgba(%6,%7,%8,0.14); color:%9;"
             " border-color:%10; font-weight:600; }")
           .arg(Theme::surface().name(), Theme::textSecondary().name(), Theme::border().name(),
                Theme::textPrimary().name(), Theme::textMuted().name())
           .arg(accent.red()).arg(accent.green()).arg(accent.blue())
           .arg(Theme::accentStrong().name(), Theme::accent().name());
  });
  libraryLayout->addWidget(chips);

  m_library = createComponentLibrary(libraryContainer);
  m_library->setViewMode(QListView::IconMode);
  m_library->setFlow(QListView::LeftToRight);
  m_library->setWrapping(true);
  m_library->setResizeMode(QListView::Adjust);
  m_library->setMovement(QListView::Static);
  // 注意：QListView::setMovement(Static) 会把拖拽模式重置成 DropOnly，
  // 同时关掉 dragEnabled —— 必须在它之后重新打开「只拖出」。
  m_library->setDragEnabled(true);
  m_library->setDragDropMode(QAbstractItemView::DragOnly);
  m_library->setDefaultDropAction(Qt::CopyAction);
  m_library->setGridSize(QSize(118, 94));
  m_library->setIconSize(QSize(50, 36));
  m_library->setWordWrap(true);
  m_library->setSelectionMode(QAbstractItemView::SingleSelection);
  m_library->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  m_library->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  styleLibrary(m_library);
  m_library->setSpacing(4);
  m_library->setUniformItemSizes(true);
  libraryLayout->addWidget(m_library, 1);
  auto * libraryButtons = new QWidget(libraryContainer);
  auto * libraryButtonsLayout = new QHBoxLayout(libraryButtons);
  libraryButtonsLayout->setContentsMargins(0, 0, 0, 0);
  libraryButtonsLayout->setSpacing(6);
  auto * importLibrary = new QPushButton(CSM_TR("Open"), libraryButtons);
  importLibrary->setObjectName(QStringLiteral("libraryImportButton"));
  importLibrary->setToolTip(QStringLiteral("Import CSM model files"));
  auto * exportLibrary = new QPushButton(CSM_TR("Save"), libraryButtons);
  exportLibrary->setObjectName(QStringLiteral("libraryExportButton"));
  exportLibrary->setToolTip(QStringLiteral("Export the imported custom component library"));
  libraryButtonsLayout->addWidget(importLibrary);
  libraryButtonsLayout->addWidget(exportLibrary);
  libraryLayout->addWidget(libraryButtons);
  connect(importLibrary, &QPushButton::clicked, this, &MainWindow::importComponentLibrary);
  connect(exportLibrary, &QPushButton::clicked, this, &MainWindow::exportComponentLibrary);
  libraryDock->setWidget(libraryContainer);
  libraryDock->setMinimumWidth(268);
  addDockWidget(Qt::LeftDockWidgetArea, libraryDock);
  buildLibrary();

  connect(categoryGroup, &QButtonGroup::idClicked, this, [this](int id) {
    if(m_libraryCategory && m_libraryCategory->currentIndex() != id)
      m_libraryCategory->setCurrentIndex(id);
  });
  connect(m_libraryCategory, &QComboBox::currentIndexChanged, this,
          [this, categoryGroup](int index) {
    if(QAbstractButton * button = categoryGroup->button(index))
      button->setChecked(true);
    if(m_library) {
      m_library->clear();
      buildLibrary();
    }
  });
  connect(m_librarySearch, &QLineEdit::textChanged, this, [this] {
    if(!m_library)
      return;
    m_library->clear();
    buildLibrary();
  });

  auto* propsDock = new QDockWidget(CSM_TR("Properties"), this);
  propsDock->setObjectName(QStringLiteral("propsDock"));
  propsDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
  propsDock->setTitleBarWidget(makeDockHeader(propsDock, CSM_TR("Properties")));
  m_props = new PropertyPanel(propsDock);
  auto* propsScroll = new QScrollArea(propsDock);
  propsScroll->setObjectName(QStringLiteral("inspectorScroll"));
  propsScroll->setWidgetResizable(true);
  propsScroll->setFrameShape(QFrame::NoFrame);
  propsScroll->viewport()->setAutoFillBackground(false);
  Theme::styleWidget(propsScroll, [] {
    return QStringLiteral(
             "QScrollArea#inspectorScroll { background:transparent; border:none; }"
             "QScrollArea#inspectorScroll > QWidget > QWidget { background:transparent; }");
  });
  propsScroll->setWidget(m_props);
  propsDock->setWidget(propsScroll);
  propsDock->setMinimumWidth(300);
  addDockWidget(Qt::RightDockWidgetArea, propsDock);
  connect(m_props, &PropertyPanel::changed, this, [this] {
    setDirty(true);
    pushHistory();
  });

  auto* logDock = new QDockWidget(CSM_TR("Console"), this);
  logDock->setObjectName(QStringLiteral("logDock"));
  m_logDock = logDock;
  logDock->setTitleBarWidget(makeDockHeader(logDock, CSM_TR("Console"),
                                            nullptr, &m_logToggle));
  m_log = new QPlainTextEdit(logDock);
  m_log->setReadOnly(true);
  m_log->setMaximumBlockCount(500);
  m_log->setFrameShape(QFrame::NoFrame);
  Theme::styleWidget(m_log, [] {
    return QStringLiteral(
             "QPlainTextEdit { background:%1; color:%2; border:none; border-radius:0px;"
             " padding:10px 14px; font-family:monospace; font-size:12px;"
             " selection-background-color:%3; selection-color:%4; }")
           .arg(Theme::surfaceAlt().name(), Theme::textSecondary().name(),
                Theme::accent().name(), Theme::onAccent().name());
  });
  logDock->setWidget(m_log);
  addDockWidget(Qt::BottomDockWidgetArea, logDock);
  connect(m_logToggle, &QToolButton::clicked, this, &MainWindow::setLogExpanded);
  setLogExpanded(false);

  // 初始分栏比例：元件库 280、属性 320，其余留给图纸。
  QTimer::singleShot(0, this, [this, libraryDock, propsDock] {
    resizeDocks({libraryDock, propsDock}, {280, 320}, Qt::Horizontal);
  });

  // 菜单建好之后才能往里挂（createMenus 在 createDocks 之前跑）
  if(QMenu * viewMenu = menuBar()->findChild<QMenu * >(QStringLiteral("menuView"))) {
    for(QDockWidget * dock : findChildren<QDockWidget * >()) {
      if(dock->objectName() == QStringLiteral("drawerDock"))
        continue;
      QAction* toggle = dock->toggleViewAction();
      // 三块面板各有各的图标（勾选时由菜单原生样式在图标外加高亮框）
      if(dock->objectName() == QStringLiteral("libraryDock"))
        toggle->setIcon(actionIcon(QStringLiteral("library"),
                                   QStringLiteral("view-list-details"),
                                   QStyle::SP_FileDialogListView));
      else if(dock->objectName() == QStringLiteral("propsDock"))
        toggle->setIcon(actionIcon(QStringLiteral("properties"),
                                   QStringLiteral("document-properties"),
                                   QStyle::SP_FileDialogInfoView));
      else if(dock->objectName() == QStringLiteral("logDock"))
        toggle->setIcon(actionIcon(QStringLiteral("messages"),
                                   QStringLiteral("dialog-information"),
                                   QStyle::SP_MessageBoxInformation));
      viewMenu->addAction(toggle);
    }
  }
}

} // namespace csm
