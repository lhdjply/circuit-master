#include "ui/SchematicView.h"

#include "core/Grid.h"
#include "core/Language.h"

#include "ui/ComponentItem.h"
#include "ui/SchematicScene.h"
#include "ui/AnnotationItem.h"
#include "ui/Theme.h"
#include "ui/WireItem.h"
#include "ui/Symbols.h"

#include <QGraphicsPathItem>
#include <QGraphicsTextItem>
#include <QContextMenuEvent>
#include <QCursor>
#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFocusEvent>
#include <QLineEdit>
#include <QMimeData>
#include <QKeyEvent>
#include <QMenu>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QResizeEvent>
#include <QScrollBar>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <functional>

namespace csm
{

namespace
{

/// 两点是否已经在同一条水平 / 竖直线上（网格坐标，容差取半格）
bool axisAligned(const QPointF & a, const QPointF & b)
{
  return std::abs(a.x() - b.x()) < 0.5 || std::abs(a.y() - b.y()) < 0.5;
}

QPointF wireElbow(const QPointF & a, const QPointF & b, bool horizontalFirst)
{
  return horizontalFirst ? QPointF(b.x(), a.y()) : QPointF(a.x(), b.y());
}

/// 右键菜单与画布悬浮控件共用的资源图标：恢复原有彩色 SVG，深色主题下提亮
QIcon themedIcon(const QString & name)
{
  QIcon icon = svgIcon(QStringLiteral(":/icons/%1.svg").arg(name));
  if(!icon.isNull() && Theme::isDark())
    icon = iconForDarkSurface(icon);
  return icon;
}

/// 缩放比例输入框：点进去时自动全选，直接敲数字就能替换当前百分比
class ZoomPercentEdit : public QLineEdit
{
  public:
    using QLineEdit::QLineEdit;

  protected:
    void focusInEvent(QFocusEvent * event) override
    {
      QLineEdit::focusInEvent(event);
      selectAll();
    }
};

/// 这一段该先横还是先竖。规则是「**保持上一次的选择**」，只在光标和落点
/// 对齐（某条腿长度归零）时才重新认方向：
///
///   光标在落点正下方 / 正上方 → 只剩竖线 → 先竖（拐角在左下 / 左上）
///   光标在落点正右方 / 正左方 → 只剩横线 → 先横（拐角在右上 / 右下）
///   两条腿都在            → 保持上一次的选择，第一次才按主方向定
///
/// 这样「往下滑过去再往右拐」拐角留在左下；「往右滑过去再往下拐」留在右上；
/// 中途往左退到只剩一条竖线再往右，又会从竖线重新开始 —— 都不会跟着最后一段乱翻。
int wireElbowChoice(const QPointF & from, const QPointF & to, int current)
{
  const double dx = std::abs(to.x() - from.x());
  const double dy = std::abs(to.y() - from.y());
  if(dx < 0.5)
    return 2;   // 只剩竖线
  if(dy < 0.5)
    return 1;   // 只剩横线
  if(current != 0)
    return current;
  return dx >= dy ? 1 : 2;
}

} // namespace

SchematicView::SchematicView(SchematicScene * scene, QWidget * parent)
  : QGraphicsView(scene, parent)
  , m_scene(scene)
{
  setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing
                 | QPainter::SmoothPixmapTransform);
  setDragMode(QGraphicsView::RubberBandDrag);
  setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
  setResizeAnchor(QGraphicsView::AnchorViewCenter);
  setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
  setFrameShape(QFrame::NoFrame);
  setFocusPolicy(Qt::StrongFocus);
  setMouseTracking(true);
  setAcceptDrops(true);
  viewport()->setAcceptDrops(true);
  viewport()->installEventFilter(this);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  setBackgroundBrush(Qt::NoBrush);
  centerOn(300.0, 300.0);

  // 悬浮缩放 HUD：不占用画布布局，贴在视口右下角。
  m_hudZoom = new QWidget(viewport());
  m_hudZoom->setObjectName(QStringLiteral("canvasZoomHud"));
  m_hudZoom->setAttribute(Qt::WA_StyledBackground, true);
  auto * zoomRow = new QHBoxLayout(m_hudZoom);
  zoomRow->setContentsMargins(5, 3, 5, 3);
  zoomRow->setSpacing(1);
  const auto makeZoomButton = [this, zoomRow](const QString & iconName, const QString & tip,
                                              QToolButton ** buttonOut,
                                              const std::function<void()> & action) {
    auto * button = new QToolButton(m_hudZoom);
    button->setObjectName(QStringLiteral("hudButton"));
    button->setIcon(themedIcon(iconName));
    button->setIconSize(QSize(16, 16));
    button->setToolTip(tip);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    button->setFixedSize(24, 24);
    zoomRow->addWidget(button);
    connect(button, &QToolButton::clicked, this, [action] { action(); });
    if(buttonOut)
      *buttonOut = button;
  };
  makeZoomButton(QStringLiteral("zoom_out"), CSM_TR("Zoom Out"), &m_hudZoomOut,
                 [this] { zoomBy(1.0 / 1.2); });
  m_hudZoomEdit = new ZoomPercentEdit(QStringLiteral("100%"), m_hudZoom);
  m_hudZoomEdit->setObjectName(QStringLiteral("hudZoomEdit"));
  m_hudZoomEdit->setAlignment(Qt::AlignCenter);
  m_hudZoomEdit->setFixedWidth(48);
  m_hudZoomEdit->setFrame(false);
  m_hudZoomEdit->setToolTip(CSM_TR("Zoom level (click to type a percentage)"));
  zoomRow->addWidget(m_hudZoomEdit);
  connect(m_hudZoomEdit, &QLineEdit::editingFinished, this, [this] { applyHudZoom(); });
  makeZoomButton(QStringLiteral("zoom_in"), CSM_TR("Zoom In"), &m_hudZoomIn,
                 [this] { zoomBy(1.2); });
  Theme::styleWidget(m_hudZoom, [] {
    return QStringLiteral(
             "QWidget#canvasZoomHud { background:%1; border:1px solid %2; border-radius:12px; }"
             "QToolButton#hudButton { background:transparent; border:none;"
             " border-radius:7px; padding:0px; }"
             "QToolButton#hudButton:hover { background:%4; }"
             "QLineEdit#hudZoomEdit { color:%3; font-size:11px; font-weight:600;"
             " background:transparent; border:none; padding:0px; }"
             "QLineEdit#hudZoomEdit:focus { background:%4; border-radius:6px; }")
           .arg(Theme::surface().name(), Theme::border().name(),
                Theme::textSecondary().name(), Theme::surfaceAlt().name());
  });
  connect(this, &SchematicView::scaleChanged, this, [this](double) { updateZoomHud(); });
  updateZoomHud();
  layoutHud();
}

void SchematicView::setTool(Tool tool)
{
  if(m_tool == tool)
    return;
  if(m_tool == Tool::Wire && tool != Tool::Wire)
    cancelWire();
  const bool drawing = m_tool == Tool::Rect || m_tool == Tool::Line || m_tool == Tool::Circle;
  if(m_tool == Tool::Text && tool != Tool::Text)
    cancelTextPlacement();
  const bool willDraw = tool == Tool::Rect || tool == Tool::Line || tool == Tool::Circle;
  if(drawing && !willDraw)
    cancelShape();

  m_tool = tool;
  setDragMode(tool == Tool::Select ? QGraphicsView::RubberBandDrag : QGraphicsView::NoDrag);
  updateCursorAndHint();
  // 导线也带自己的悬停光标：换工具时统一成工具的十字（选择模式恢复默认），
  // 否则刚画完/刚切工具时可能还停在旧的箭头或手形上
  for(QGraphicsItem * item : m_scene->items()) {
    if(tool == Tool::Select)
      item->unsetCursor();
    else
      item->setCursor(toolCursor());
  }
  emit toolChanged();
  viewport()->update();
}

void SchematicView::setKeyHints(const QString & rotate, const QString & run)
{
  // 没设置过时退回默认键名，避免提示里出现空白
  m_rotateKey = rotate.isEmpty() ? CSM_TR("Space") : rotate;
  m_runKey = run.isEmpty() ? QStringLiteral("F5") : run;
  updateCursorAndHint();
}

void SchematicView::setFlipShortcuts(const QKeySequence & horizontal, const QKeySequence & vertical)
{
  m_flipHSeq = horizontal;
  m_flipVSeq = vertical;
}

void SchematicView::setZoomKeyHints(const QString & zoomIn, const QString & zoomOut)
{
  if(m_hudZoomIn)
    m_hudZoomIn->setToolTip(CSM_TR("Zoom In (%1)").arg(zoomIn));
  if(m_hudZoomOut)
    m_hudZoomOut->setToolTip(CSM_TR("Zoom Out (%1)").arg(zoomOut));
}

bool SchematicView::eventFilter(QObject * watched, QEvent * event)
{
  const bool result = QGraphicsView::eventFilter(watched, event);
  if(watched == viewport() && event->type() == QEvent::CursorChange && !m_enforcingCursor) {
    enforceHoverCursor();
    // 再补一次 0 ms 延迟复查：同一事件批次里延后的 hover 进入/离开可能连续
    // 调用 unsetCursor 把光标冲掉，等它们全走完后我们最后落定一次。
    if(!m_cursorCheckScheduled) {
      m_cursorCheckScheduled = true;
      QTimer::singleShot(0, this, [this] {
        m_cursorCheckScheduled = false;
        enforceHoverCursor();
      });
    }
  }
  return result;
}

void SchematicView::enforceHoverCursor()
{
  // QGraphicsScene 的 hover 事件会延后派发，元件自己的 hoverLeave 会触发
  // viewport()->unsetCursor()，把我们在 mouseMoveEvent 里设的引脚十字冲掉。
  // 这里按工具/位置规则把光标收回来；循环上界处理 setCursor 内部同步重入。
  if(m_enforcingCursor || m_panning || !m_hasCursorViewPos)
    return;
  if(QGuiApplication::mouseButtons() != Qt::NoButton)
    return;

  m_enforcingCursor = true;
  for(int pass = 0; pass < 4; ++pass) {
    QCursor desired;
    bool force = false;
    if(m_tool != Tool::Select) {
      desired = toolCursor();
      force = true;
    }
    else if(pinNear(mapToScene(m_lastCursorViewPos))) {
      desired = QCursor(Qt::CrossCursor);
      force = true;
    }
    else if(!componentAt(m_lastCursorViewPos)) {
      desired = QCursor(Qt::ArrowCursor);
      force = true;
    }

    if(!force || viewport()->cursor().shape() == desired.shape())
      break;
    viewport()->setCursor(desired);
  }
  m_enforcingCursor = false;
}

QCursor SchematicView::toolCursor() const
{
  switch(m_tool) {
    case Tool::Select:
    case Tool::PlaceGround:
    case Tool::PlaceNetLabel:
      return QCursor(Qt::ArrowCursor);
    case Tool::Text:
      return QCursor(Qt::IBeamCursor);
    default:
      return QCursor(Qt::CrossCursor);
  }
}

void SchematicView::updateCursorAndHint()
{
  viewport()->setCursor(toolCursor());
  switch(m_tool) {
    case Tool::Select:
      emit hintChanged(CSM_TR("Select mode: drag to move, double-click to edit, "
                              "click a pin to draw a wire, %1 to rotate")
                       .arg(m_rotateKey));
      break;
    case Tool::Wire:
      emit hintChanged(CSM_TR("Wire mode: click to add a corner, double-click or right-click to finish, Esc to cancel"));
      break;
    case Tool::Rect:
      emit hintChanged(CSM_TR("Rectangle: click to set the first corner, click again to finish, "
                              "hold Shift for a square, right-click to cancel"));
      break;
    case Tool::Line:
      emit hintChanged(CSM_TR("Line: click to set the start, click again to finish, "
                              "hold Shift for horizontal or vertical, right-click to cancel"));
      break;
    case Tool::Text:
      emit hintChanged(CSM_TR("Text box: move the mouse to position it, left-click to place, "
                              "right-click to cancel"));
      break;
    case Tool::Circle:
      emit hintChanged(CSM_TR("Circle: click to set the first corner, click again to finish, "
                              "hold Shift for a perfect circle, right-click to cancel"));
      break;
    case Tool::PlaceGround:
      emit hintChanged(CSM_TR("Ground: left-click to place, right-click to cancel"));
      break;
    case Tool::PlaceNetLabel:
      emit hintChanged(CSM_TR("Net label: left-click to place, right-click to cancel"));
      break;
  }
}

void SchematicView::updateZoomHud()
{
  if(!m_hudZoomEdit)
    return;
  m_hudZoomEdit->setText(QStringLiteral("%1%").arg(qRound(transform().m11() * 100.0)));
  layoutHud();
}

void SchematicView::applyHudZoom()
{
  m_userInteracted = true;
  if(!m_hudZoomEdit)
    return;
  QString text = m_hudZoomEdit->text().trimmed();
  if(text.endsWith(QLatin1Char('%')))
    text.chop(1);
  bool ok = false;
  const double percent = text.trimmed().toDouble(&ok);
  if(ok && percent > 0.0) {
    const double target = std::clamp(percent / 100.0, 0.15, 4.0);
    const double current = transform().m11();
    if(current > 0.0 && std::abs(target - current) > 1e-6) {
      const double factor = target / current;
      scale(factor, factor);
      emit scaleChanged(transform().m11());
    }
  }
  m_hudZoomEdit->clearFocus();
  updateZoomHud();
}

void SchematicView::refreshHudIcons()
{
  if(m_hudZoomOut)
    m_hudZoomOut->setIcon(themedIcon(QStringLiteral("zoom_out")));
  if(m_hudZoomIn)
    m_hudZoomIn->setIcon(themedIcon(QStringLiteral("zoom_in")));
}

void SchematicView::layoutHud()
{
  if(!m_hudZoom)
    return;
  m_hudZoom->adjustSize();
  m_hudZoom->move(viewport()->width() - m_hudZoom->width() - 16,
                  viewport()->height() - m_hudZoom->height() - 16);
  m_hudZoom->raise();
}

void SchematicView::resizeEvent(QResizeEvent * event)
{
  QGraphicsView::resizeEvent(event);
  layoutHud();
}

void SchematicView::drawForeground(QPainter * painter, const QRectF & rect)
{
  QGraphicsView::drawForeground(painter, rect);
  if(m_tool != Tool::PlaceGround && m_tool != Tool::PlaceNetLabel)
    return;

  // 放置前在光标处画一个半透明符号，跟着鼠标走；真正落点由左键点击创建。
  // 这里只画，不往场景里加图元 —— 否则 toCircuit / 自动保存会把预览当成元件。
  Component comp;
  comp.type = m_tool == Tool::PlaceGround ? ComponentType::Ground
              : ComponentType::NetLabel;
  if(comp.type == ComponentType::NetLabel)
    comp.netLabel = QStringLiteral("NET");
  painter->save();
  painter->setOpacity(0.55);
  painter->translate(m_scene->snap(m_lastCursorScenePos));
  paintSymbol(painter, comp, false, true);
  painter->restore();
}

bool SchematicView::isShapeTool() const
{
  return m_tool == Tool::Rect || m_tool == Tool::Line || m_tool == Tool::Circle;
}

ComponentItem * SchematicView::componentAt(const QPoint & pos) const
{
  for(QGraphicsItem * item : items(pos)) {
    if(item->type() == ComponentItem::Type)
      return static_cast<ComponentItem * >(item);
  }
  return nullptr;
}

bool SchematicView::pinNear(const QPointF & scenePos, QPointF * out) const
{
  // 和点引脚起笔布线用同一个抓取半径：光标变十字的地方就是点下去能连线的
  // 地方，不能出现「看着是十字、点下去却没反应」。
  // 取 9 —— 和导线端点的抓手半径一致：引脚上接了线时，导线端点周围一圈
  // 也能起笔；引脚本身很小，只认 5~6 个单位在默认缩放下很难点中
  constexpr double kPinGrab = 9.0;
  const QPointF pin = m_scene->snapToPin(scenePos, kPinGrab);
  if(!m_scene->isPinPoint(pin))
    return false;
  if(out)
    *out = pin;
  return true;
}

void SchematicView::mousePressEvent(QMouseEvent * event)
{
  m_userInteracted = true;
  m_scene->setCursorScenePos(mapToScene(event->pos()));
  m_rubberActive = false;
  // 中键、右键都能拖着走图纸
  if(event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
    // 放置接地 / 网络标签时右键就是取消这一笔
    if(event->button() == Qt::RightButton
       && (m_tool == Tool::PlaceGround || m_tool == Tool::PlaceNetLabel)) {
      setTool(Tool::Select);
      m_suppressContextMenu = true;
      event->accept();
      return;
    }
    // 布线时右键不是平移，按「画到哪一步」分三种：
    //   已经落了至少两个点（有线段）→ 保留这条线并断开，留在布线状态，
    //                                  下一条线跟它不相连
    //   只落了起点（还没有线段）    → 把起点清掉，也留在布线状态
    //   一个点都没有                → 见 mouseReleaseEvent：回到选择工具
    // 画标注时右键：先放弃当前这一笔。落在元件上就留在工具里（多半是想
    // 重来一笔），落在空白处才回到选择工具。
    if(event->button() == Qt::RightButton && (isShapeTool() || m_tool == Tool::Text)) {
      cancelTextPlacement();
      m_suppressContextMenu = true;
    }
    if(event->button() == Qt::RightButton && m_tool == Tool::Text) {
      setTool(Tool::Select);
      event->accept();
      return;
    }
    if(event->button() == Qt::RightButton && isShapeTool()) {
      cancelShape();
      if(!componentAt(event->pos()))
        setTool(Tool::Select);
      // 松手后 X11 还会送一个 contextMenuEvent：别让它再弹菜单
      m_suppressContextMenu = true;
      event->accept();
      return;
    }
    if(event->button() == Qt::RightButton && m_tool == Tool::Wire
       && !m_wirePoints.isEmpty()) {
      m_suppressContextMenu = true;
      if(m_wirePoints.size() >= 2)
        finishWire();
      else
        cancelWire();
      event->accept();
      return;
    }
    m_panning = true;
    m_panButton = event->button();
    m_panStart = event->pos();
    if(event->button() == Qt::RightButton) {
      m_rightPressPos = event->pos();
      m_rightMoved = false;
      m_menuPending = false;
    }
    viewport()->setCursor(Qt::ClosedHandCursor);
    event->accept();
    return;
  }

  // 仿真运行中：左键直接点开关就是拨动它。这里先拦下来，不再进入拖动 ——
  // 仿真时去「拖」一个开关没有意义，反而会把画布弄乱。
  // 按钮开关是「按住才动作」，所以按下 / 松开分别处理。
  if(event->button() == Qt::LeftButton && m_tool == Tool::Select && m_liveRunning) {
    for(QGraphicsItem * g : items(event->pos())) {
      if(g->type() != ComponentItem::Type)
        continue;
      auto * item = static_cast<ComponentItem *>(g);
      const ComponentType type = item->component().type;
      if(type != ComponentType::PushButton && !isSwitch(type))
        continue;
      m_scene->clearSelection();
      item->setSelected(true);
      if(type == ComponentType::PushButton) {
        m_pressedButton = item;
        emit pushButtonPressed(item);
      }
      else {
        emit switchToggled(item);
      }
      event->accept();
      return;
    }
  }

  if(event->button() == Qt::LeftButton && m_tool == Tool::Text) {
    const QPointF pos = m_scene->snap(mapToScene(event->pos()));
    cancelTextPlacement();
    TextItem * item = m_scene->addText(pos);
    setTool(Tool::Select);
    if(item) {
      m_scene->clearSelection();
      item->setSelected(true);
      m_scene->commitEdit();
      item->beginEditing();   // 放下就能直接打字
    }
    event->accept();
    return;
  }

  if(event->button() == Qt::LeftButton
     && (m_tool == Tool::Rect || m_tool == Tool::Line || m_tool == Tool::Circle)) {
    // 和布线一样是「点一下定起点、再点一下确认」，不用按住拖。这样落点
    // 可以慢慢对准网格 / 引脚，手抖也不会把框拉歪。
    const QPointF pos = m_scene->snap(mapToScene(event->pos()));
    if(!m_shapePreview) {
      m_shapeStart = pos;
      const ShapeNote::Kind kind = m_tool == Tool::Rect   ? ShapeNote::Kind::Rect
                                   : m_tool == Tool::Circle ? ShapeNote::Kind::Circle
                                   : ShapeNote::Kind::Line;
      m_shapePreview = new ShapeItem(kind, m_shapeStart, m_shapeStart);
      m_scene->addItem(m_shapePreview);
    }
    else {
      const ShapeNote::Kind kind = m_shapePreview->kind();
      const QPointF start = m_shapeStart;
      const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;
      const QPointF end = constrainShapeEnd(start, pos, kind, shift);
      cancelShape();
      if(start != end) {
        // 画好就选中它：接着可以按空格转、拖角改大小，或到属性面板调样式。
        // 工具仍然停在原处，想接着画下一个直接点即可（Esc 回到选择）
        if(ShapeItem * created = m_scene->addShape(kind, start, end)) {
          m_scene->clearSelection();
          created->setSelected(true);
        }
        m_scene->commitEdit();
      }
      // 留在工具里，接着画下一个（连续画）
    }
    event->accept();
    return;
  }

  // 选择模式下点元件的引脚：直接进入布线（连续画）。
  // 平时要按 W 才能布线，而点引脚是最自然的入口 —— 起笔点落在引脚上，
  // 接着点拐点 / 另一只引脚就画完一条线；工具留在布线状态，可以继续画下一条。
  if(event->button() == Qt::LeftButton && m_tool == Tool::Select
     && !(event->modifiers() & Qt::ControlModifier)) {
    QPointF pin;
    if(pinNear(mapToScene(event->pos()), &pin)) {
      setTool(Tool::Wire);
      startWire(pin);
      updatePreview(pin);
      event->accept();
      return;
    }
  }

  if(event->button() == Qt::LeftButton && m_tool == Tool::Wire) {
    const QPointF pos = m_scene->snapToPin(mapToScene(event->pos()));
    if(m_wirePoints.isEmpty()) {
      startWire(pos);
    }
    else {
      addWirePoint(pos);
      // 点到了元件的引脚或已有导线：这一笔就接完了 —— 收笔，但还留在布线工具里；
      // 接着再点就另起一条线，不会顺着这个引脚 / 导线继续拖
      if(m_scene->isPinPoint(pos) || m_scene->isWirePoint(pos)) {
        finishWire();
        event->accept();
        return;
      }
    }
    updatePreview(pos);
    event->accept();
    return;
  }

  if(event->button() == Qt::LeftButton
     && (m_tool == Tool::PlaceGround || m_tool == Tool::PlaceNetLabel)) {
    const ComponentType type = m_tool == Tool::PlaceGround
                               ? ComponentType::Ground : ComponentType::NetLabel;
    const QPointF pos = m_scene->snap(mapToScene(event->pos()));
    if(ComponentItem * item = m_scene->placeComponent(type, pos)) {
      m_scene->clearSelection();
      item->setSelected(true);
      setFocus();
      emit componentPlaced(item);
    }
    setTool(Tool::Select);
    event->accept();
    return;
  }

  // 左键按在空白处会开始框选：记下起点，松开时按框住的线段细分选中
  if(event->button() == Qt::LeftButton && m_tool == Tool::Select
     && !itemAt(event->pos())) {
    m_rubberStart = mapToScene(event->pos());
    m_rubberActive = true;
  }
  QGraphicsView::mousePressEvent(event);
}

void SchematicView::mouseMoveEvent(QMouseEvent * event)
{
  if(m_panning) {
    const QPoint delta = event->pos() - m_panStart;
    m_panStart = event->pos();
    // 超过 4 px 才算拖动，否则右键仍然是「点一下弹菜单」
    if(m_panButton == Qt::RightButton
       && (event->pos() - m_rightPressPos).manhattanLength() > 4)
      m_rightMoved = true;
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
    event->accept();
    return;
  }

  // 鼠标已经在画布内移动（用户正在指向某个位置）：标记已交互，
  // 取消尚未执行的启动延迟自动缩放，避免引脚在鼠标下移位。
  m_userInteracted = true;
  const QPointF scenePos = mapToScene(event->pos());
  m_scene->setCursorScenePos(scenePos);
  emit scenePositionChanged(scenePos);

  m_lastCursorScenePos = scenePos;
  m_lastCursorViewPos = event->pos();
  m_hasCursorViewPos = true;
  if(m_tool == Tool::PlaceGround || m_tool == Tool::PlaceNetLabel)
    viewport()->update();
  if(m_textPreview) {
    m_textPreview->setPos(m_scene->snap(scenePos));
    QGraphicsView::mouseMoveEvent(event);
    return;
  }

  if(m_shapePreview) {
    const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;
    m_shapePreview->setEndPoint(constrainShapeEnd(m_shapeStart, m_scene->snap(scenePos),
                                                  m_shapePreview->kind(), shift));
    QGraphicsView::mouseMoveEvent(event);
    return;
  }

  if(m_tool == Tool::Wire && !m_wirePoints.isEmpty()) {
    updatePreview(scenePos);
  }

  m_scene->beginDragWireBatch();
  QGraphicsView::mouseMoveEvent(event);
  m_scene->endDragWireBatch();

  // 框选过程中 QGraphicsView 会先把整根导线选中；这里马上按当前选框把它
  // 收窄到框住的线段，免得拖动时整根线先亮、松手后才变成只亮一段
  if(m_rubberActive) {
    const QRectF rect = QRectF(m_rubberStart, scenePos).normalized();
    for(WireItem * wire : m_scene->wireItems()) {
      if(wire->isSelected())
        wire->selectSegmentsInRect(rect);
    }
  }

  // 画图工具下光标始终是工具光标。QGraphicsView 离开元件时会恢复进入前的
  // 旧光标，这里在基类处理之后覆盖回来 —— 不然按 W 后从元件移到空白处
  // 会变回箭头。
  if(m_tool != Tool::Select) {
    viewport()->setCursor(toolCursor());
  }
  else if(event->buttons() == Qt::NoButton) {
    // 选择模式下把鼠标停在引脚上：换成十字光标，提示「点这里可以直接连线」。
    // 放在基类处理之后：QGraphicsView 离开元件时会恢复进入前的旧光标，
    // 不随后覆盖的话，引脚上的十字会留在空白处。元件本体上的手形光标由
    // ComponentItem 自己设，这里只在引脚 / 空白处兜底。拖动中不改，免得拖元件时闪成十字
    if(pinNear(scenePos))
      viewport()->setCursor(Qt::CrossCursor);
    else if(!componentAt(event->pos()))
      viewport()->setCursor(Qt::ArrowCursor);
  }
}

void SchematicView::mouseReleaseEvent(QMouseEvent * event)
{
  // 按钮开关是瞬时的：不管松手时鼠标跑到哪儿，都把按住的这个还原
  if(m_pressedButton) {
    ComponentItem * released = m_pressedButton;
    m_pressedButton = nullptr;
    emit pushButtonReleased(released);
    event->accept();
    return;
  }
  if(m_panning
     && (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton)) {
    const bool wasRight = m_panButton == Qt::RightButton;
    const bool dragged = m_rightMoved;
    const QPoint menuPos = m_menuPending ? m_pendingMenuPos : event->pos();
    m_panning = false;
    m_panButton = Qt::NoButton;
    m_rightMoved = false;
    m_menuPending = false;
    updateCursorAndHint();
    // 右键没拖动（或者干脆没收到 contextMenuEvent）：当成一次普通右键
    if(wasRight && !dragged) {
      // 连线 / 画标注这些「工具」状态下，右键点一下就是「不画了」——
      // 回到选择工具，不弹菜单。拖动过的不算，那种情况是在平移图纸。
      if(isShapeTool()) {
        cancelShape();
        if(!componentAt(menuPos))
          setTool(Tool::Select);
        m_suppressContextMenu = true;
      }
      else if(m_tool == Tool::Wire) {
        cancelWire();
        setTool(Tool::Select);
        m_suppressContextMenu = true;
      }
      else {
        showContextMenuAt(menuPos);
      }
    }
    event->accept();
    return;
  }

  QGraphicsView::mouseReleaseEvent(event);

  if(m_rubberActive && event->button() == Qt::LeftButton) {
    m_rubberActive = false;
    const QRectF rect = QRectF(m_rubberStart, mapToScene(event->pos())).normalized();
    for(WireItem * wire : m_scene->wireItems()) {
      if(wire->isSelected())
        wire->selectSegmentsInRect(rect);
    }
  }

  // 拖动或框选结束后记录一次历史（内容无变化时会被忽略）
  if(event->button() == Qt::LeftButton && m_tool == Tool::Select)
    m_scene->commitEdit();
}

void SchematicView::mouseDoubleClickEvent(QMouseEvent * event)
{
  if(event->button() == Qt::LeftButton && m_tool == Tool::Wire) {
    finishWire();
    event->accept();
    return;
  }
  // 仿真运行中双击开关：第一下按下已经拨动过，这里不再弹属性编辑
  if(event->button() == Qt::LeftButton && m_tool == Tool::Select && m_liveRunning) {
    for(QGraphicsItem * g : items(event->pos())) {
      if(g->type() == ComponentItem::Type
         && (isSwitch(static_cast<ComponentItem * >(g)->component().type)
             || static_cast<ComponentItem * >(g)->component().type
             == ComponentType::PushButton)) {
        event->accept();
        return;
      }
    }
  }
  QGraphicsView::mouseDoubleClickEvent(event);
}

void SchematicView::wheelEvent(QWheelEvent * event)
{
  m_userInteracted = true;
  const double factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
  zoomBy(factor);
  event->accept();
}

void SchematicView::dragEnterEvent(QDragEnterEvent * event)
{
  if(event->mimeData()->hasFormat(QStringLiteral("application/x-csm-component"))) {
    event->acceptProposedAction();
    viewport()->setCursor(Qt::DragCopyCursor);
  }
  else {
    event->ignore();
  }
}

void SchematicView::dragMoveEvent(QDragMoveEvent * event)
{
  if(event->mimeData()->hasFormat(QStringLiteral("application/x-csm-component")))
    event->acceptProposedAction();
  else
    event->ignore();
}

void SchematicView::dropEvent(QDropEvent * event)
{
  if(!event->mimeData()->hasFormat(QStringLiteral("application/x-csm-component"))) {
    event->ignore();
    return;
  }

  bool ok = false;
  const QString payload =
    QString::fromUtf8(event->mimeData()->data(QStringLiteral("application/x-csm-component")));
  const QStringList parts = payload.split(QLatin1Char(':'));
  const int typeValue = parts.value(0).toInt(&ok);
  const int groundKind = parts.size() > 1 ? parts.at(1).toInt() : 0;
  const int gateKind = parts.size() > 2 ? parts.at(2).toInt() : 0;
  const int polarized = parts.size() > 3 ? parts.at(3).toInt() : 0;
  const int function = parts.size() > 4 ? parts.at(4).toInt() : 0;
  const int relayKind = parts.size() > 5 ? parts.at(5).toInt() : 0;
  if(!ok) {
    event->ignore();
    return;
  }

  cancelWire();
  const QPointF scenePos = m_scene->snap(mapToScene(event->position().toPoint()));
  ComponentItem * item = m_scene->placeComponent(ComponentType(typeValue), scenePos);
  if(item) {
    if(item->component().type == ComponentType::Ground
       && groundKind != int(GroundKind::Gnd)) {
      Component comp = item->component();
      comp.groundKind = static_cast<GroundKind>(groundKind);
      item->setComponent(comp);
    }
    if(item->component().type == ComponentType::LogicGate) {
      Component comp = item->component();
      comp.gateKind = static_cast<GateKind>(gateKind);
      item->setComponent(comp);
    }
    if(item->component().type == ComponentType::Capacitor && polarized != 0) {
      Component comp = item->component();
      comp.polarized = true;
      item->setComponent(comp);
    }
    if((item->component().type == ComponentType::VoltageSource
        || item->component().type == ComponentType::CurrentSource)
       && function != int(SourceFunction::Constant)) {
      Component comp = item->component();
      comp.function = static_cast<SourceFunction>(function);
      item->setComponent(comp);
    }
    if(item->component().type == ComponentType::Relay) {
      Component comp = item->component();
      comp.relayKind = static_cast<RelayKind>(std::clamp(relayKind, 0, int(RelayKind::TwoSpdt)));
      item->setComponent(comp);
    }
    m_scene->clearSelection();
    item->setSelected(true);
    setFocus();
    emit componentPlaced(item);
  }
  updateCursorAndHint();
  event->acceptProposedAction();
}

namespace
{

/// 往菜单里挂「对齐与分布」子菜单。动作直接连到场景，不靠 exec 的返回值分发，
/// 所以放在右键菜单里也不用改后面的 if 链
void addArrangeMenu(QMenu * menu, SchematicScene * scene)
{
  if(!scene)
    return;
  const int count = scene->arrangeableSelectionCount();
  QMenu * arrange = menu->addMenu(themedIcon(QStringLiteral("arrange")),
                                  CSM_TR("Align and Distribute"));
  arrange->setEnabled(count >= 2);

  // 图标名与主窗口「编辑 → 对齐与分布」用的是同一套
  const QVector<QPair<QString, SchematicScene::AlignMode>> aligns = {
    {QStringLiteral("align_left"), SchematicScene::AlignMode::Left},
    {QStringLiteral("align_right"), SchematicScene::AlignMode::Right},
    {QStringLiteral("align_top"), SchematicScene::AlignMode::Top},
    {QStringLiteral("align_bottom"), SchematicScene::AlignMode::Bottom},
    {QStringLiteral("align_center_h"), SchematicScene::AlignMode::CenterH},
    {QStringLiteral("align_center_v"), SchematicScene::AlignMode::CenterV},
  };
  const QStringList alignLabels = {
    CSM_TR("Align left"), CSM_TR("Right align"), CSM_TR("Align top"),
    CSM_TR("Align bottom"), CSM_TR("Center horizontally"), CSM_TR("Center vertically"),
  };
  for(int i = 0; i < aligns.size(); ++i) {
    QAction * action = arrange->addAction(themedIcon(aligns.at(i).first), alignLabels.at(i));
    action->setEnabled(count >= 2);
    const SchematicScene::AlignMode mode = aligns.at(i).second;
    QObject::connect(action, &QAction::triggered, scene,
                     [scene, mode] { scene->alignSelection(mode); });
  }
  arrange->addSeparator();
  const QStringList distributeLabels = {CSM_TR("Distribute horizontally"),
                                        CSM_TR("Distribute vertically")
                                       };
  const QVector<Qt::Orientation> distributes = {Qt::Horizontal, Qt::Vertical};
  const QStringList distributeIcons = {QStringLiteral("distribute_h"),
                                       QStringLiteral("distribute_v")
                                      };
  for(int i = 0; i < distributes.size(); ++i) {
    QAction * action = arrange->addAction(themedIcon(distributeIcons.at(i)),
                                          distributeLabels.at(i));
    action->setEnabled(count >= 3);
    const Qt::Orientation orientation = distributes.at(i);
    QObject::connect(action, &QAction::triggered, scene, [scene, orientation] {
      scene->distributeSelection(orientation);
    });
  }
}

} // namespace

void SchematicView::contextMenuEvent(QContextMenuEvent * event)
{
  // 右键按下就进入了平移：这里先记下位置，松手时若不是拖动再弹菜单。
  // 不同平台派发 contextMenuEvent 的时机不一样（按下 / 松开），统一在这里收口
  if(m_panning && m_panButton == Qt::RightButton) {
    m_pendingMenuPos = event->pos();
    m_menuPending = true;
    event->accept();
    return;
  }
  // 这一次右键已经被工具消费掉了（取消画标注 / 结束连线）：别再弹菜单。
  // 用标志而不是只看当前工具 —— 右键落在空白处时工具已经切回「选择」了，
  // 只看工具的话这个事件照样会弹出菜单。
  if(m_suppressContextMenu) {
    m_suppressContextMenu = false;
    event->ignore();
    return;
  }
  // 布线 / 画标注时右键不弹菜单：那是「结束 / 取消」的意思
  if(m_tool == Tool::Wire || isShapeTool()) {
    event->ignore();
    return;
  }
  showContextMenuAt(event->pos());
}

QMenu * SchematicView::buildContextMenu(const QPoint & pos)
{
  // 右键点到的东西：元件 / 导线 / 文字 / 图形，或者空白
  ComponentItem * component = nullptr;
  QGraphicsItem * hitOther = nullptr;
  bool wireHit = false;
  for(QGraphicsItem * item : items(pos)) {
    if(item->type() == ComponentItem::Type) {
      component = static_cast<ComponentItem *>(item);
      break;
    }
    if(item->type() == WireItem::Type)
      wireHit = true;
    if(!hitOther
       && (item->type() == WireItem::Type || item->type() == TextItem::Type
           || item->type() == ShapeItem::Type))
      hitOther = item;
  }

  // 点到没选中的东西时先把它选上（和多数编辑器一致）
  QGraphicsItem * toSelect = component ? static_cast<QGraphicsItem *>(component) : hitOther;
  if(toSelect && !toSelect->isSelected()) {
    m_scene->clearSelection();
    toSelect->setSelected(true);
  }

  auto * menu = new QMenu(this);

  if(component) {
    menu->addAction(themedIcon(QStringLiteral("rotate")), CSM_TR("Rotate 90°"), this, [component] {
      component->setRotationAngle(component->rotationAngle() - 90); // 逆时针
    });
    QAction * flipH = menu->addAction(themedIcon(QStringLiteral("flip_h")),
                                      CSM_TR("Flip horizontally"), this, [component] {
      component->setMirrored(!component->mirroredX(), component->mirroredY());
    });
    flipH->setShortcut(m_flipHSeq);
    QAction * flipV = menu->addAction(themedIcon(QStringLiteral("flip_v")),
                                      CSM_TR("Flip vertically"), this, [component] {
      component->setMirrored(component->mirroredX(), !component->mirroredY());
    });
    flipV->setShortcut(m_flipVSeq);
    menu->addAction(themedIcon(QStringLiteral("reset_labels")),
                    CSM_TR("Reset label positions"), this,
                    [component] { component->resetLabelOffsets(); });
    addArrangeMenu(menu, m_scene);
    menu->addSeparator();
  }

  // 剪切 / 复制 / 粘贴 / 删除：只要有选中内容就给出来 —— 导线和文本框也一样，
  // 以前只有右键点在元件上才有这几项，点在导线或空白处就没有「复制」
  const bool hasSelection = !m_scene->selectedItems().isEmpty();
  if(hasSelection) {
    menu->addAction(themedIcon(QStringLiteral("cut")), CSM_TR("Cut"), this,
                    [this] { m_scene->cutSelection(); });
    menu->addAction(themedIcon(QStringLiteral("copy")), CSM_TR("Copy"), this,
                    [this] { m_scene->copySelection(); });
  }
  QAction * paste = menu->addAction(themedIcon(QStringLiteral("paste")), CSM_TR("Paste"), this,
                                    [this] { m_scene->pasteClipboard(); });
  paste->setEnabled(m_scene->hasClipboard());
  // 删除紧跟在粘贴后面，和剪切 / 复制 / 粘贴组成一组编辑命令
  if(component || hasSelection)
    menu->addAction(themedIcon(QStringLiteral("delete")), CSM_TR("Delete"), this,
                    [this] { m_scene->deleteSelection(); });

  if(component) {
    menu->addSeparator();
    menu->addAction(themedIcon(QStringLiteral("edit_params")), CSM_TR("Edit parameters…"), this,
                    [this, component] { emit componentEditRequested(component); });
  }
  else if(hasSelection) {
    // 图形标注 / 文本框也要能对齐与分布（以前只有元件有）
    menu->addSeparator();
    addArrangeMenu(menu, m_scene);
  }

  // 右键落在导线上：不是交叉点时也显示「在此处打交点」，但置灰；
  // 交叉点才可用。空白处不显示这一项，只保留页面设置。
  const bool blank = !component && !hitOther;
  const QPointF scenePos = m_scene->snap(mapToScene(pos));
  const bool crossing = !component && m_scene->hasCrossingAt(scenePos);
  if(!component && (wireHit || crossing)) {
    menu->addSeparator();
    QAction * junction = menu->addAction(themedIcon(QStringLiteral("junction")),
                                         CSM_TR("Add junction here"), this,
                                         [this, scenePos] { m_scene->connectWiresAt(scenePos); });
    junction->setEnabled(crossing);
  }
  else if(blank) {
    menu->addSeparator();
    menu->addAction(themedIcon(QStringLiteral("page_setup")), CSM_TR("Page Setup…"), this,
                    [this] { emit pageSetupRequested(); });
  }
  return menu;
}

void SchematicView::showContextMenuAt(const QPoint & pos)
{
  QMenu * menu = buildContextMenu(pos);
  menu->exec(viewport()->mapToGlobal(pos));
  menu->deleteLater();
  m_scene->refresh();
}


void SchematicView::keyPressEvent(QKeyEvent * event)
{
  m_userInteracted = true;
  if(event->matches(QKeySequence::Cut)) {
    m_scene->cutSelection();
    event->accept();
    return;
  }
  if(event->matches(QKeySequence::Copy)) {
    m_scene->copySelection();
    event->accept();
    return;
  }
  if(event->matches(QKeySequence::Paste)) {
    m_scene->pasteClipboard();
    event->accept();
    return;
  }

  // Esc 由 MainWindow 的「取消」动作处理（可在设置里改键），这里不再拦
  if(event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
    if(m_tool == Tool::Wire && !m_wirePoints.isEmpty()) {
      finishWire();
      event->accept();
      return;
    }
  }
  QGraphicsView::keyPressEvent(event);
}

void SchematicView::startWire(const QPointF & scenePos)
{
  m_wirePoints.clear();
  m_wirePoints.append(scenePos);

  // 两件东西：已经落下的段用实线，还没定的橡皮筋用虚线
  if(!m_wirePlaced) {
    m_wirePlaced = new QGraphicsPathItem();
    QPen pen(Theme::wire(), 2.0, Qt::SolidLine);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::MiterJoin);
    m_wirePlaced->setPen(pen);
    m_wirePlaced->setZValue(5.0);
    m_scene->addItem(m_wirePlaced);
  }
  if(!m_preview) {
    m_preview = new QGraphicsPathItem();
    QPen pen(Theme::wire(), 2.0, Qt::DashLine);
    pen.setCapStyle(Qt::RoundCap);
    m_preview->setPen(pen);
    m_preview->setZValue(5.0);
    m_scene->addItem(m_preview);
  }
}

void SchematicView::addWirePoint(const QPointF & scenePos)
{
  if(m_wirePoints.isEmpty()) {
    startWire(scenePos);
    return;
  }
  const QPointF last = m_wirePoints.last();
  if(QLineF(last, scenePos).length() < 1.0)
    return;

  // 走线只走直角：斜着拖出来的那一段拆成两段，中间插一个拐点。
  // 存进来的折线本身就已经是正交的，预览与落笔用的是同一份点，不会「看到的
  // 是斜线、画出来是直角」。
  const int choice = wireElbowChoice(last, scenePos, m_wireElbow);
  if(!axisAligned(last, scenePos))
    m_wirePoints.append(wireElbow(last, scenePos, choice == 1));
  m_wirePoints.append(scenePos);
  m_wireElbow = 0;   // 下一段重新认方向
}

void SchematicView::updatePreview(const QPointF & scenePos)
{
  if(!m_preview || m_wirePoints.isEmpty())
    return;

  // 已经落下的部分：实线
  QPainterPath placed;
  placed.moveTo(m_wirePoints.first());
  for(int i = 1; i < m_wirePoints.size(); ++i)
    placed.lineTo(m_wirePoints.at(i));
  if(m_wirePlaced)
    m_wirePlaced->setPath(placed);

  // 还没定的那一段：虚线（同样只走直角，和落笔时补的拐点保持一致）
  const QPointF target = m_scene->snapToPin(scenePos);
  const QPointF last = m_wirePoints.last();
  m_wireElbow = wireElbowChoice(last, target, m_wireElbow);

  QPainterPath rubber;
  rubber.moveTo(last);
  if(!axisAligned(last, target))
    rubber.lineTo(wireElbow(last, target, m_wireElbow == 1));
  rubber.lineTo(target);
  m_preview->setPath(rubber);
}

void SchematicView::finishWire()
{
  if(m_wirePoints.size() >= 2) {
    WireItem * drawn = m_scene->addWire(m_wirePoints);
    // 画出来的线和已有导线首尾相接且共线时并成一条（仅在绘制时发生）
    m_scene->mergeWireWithNeighbors(drawn);
    if(m_tool != Tool::Select) {
      for(WireItem * wire : m_scene->wireItems())
        wire->setCursor(toolCursor());
    }
    m_scene->commitEdit(); // 画完一段线记一次历史
  }

  m_wirePoints.clear();
  clearWirePreview();
}

void SchematicView::clearWirePreview()
{
  if(m_wirePlaced) {
    m_scene->removeItem(m_wirePlaced);
    delete m_wirePlaced;
    m_wirePlaced = nullptr;
  }
  if(m_preview) {
    m_scene->removeItem(m_preview);
    delete m_preview;
    m_preview = nullptr;
  }
}

void SchematicView::startTextPlacement()
{
  cancelTextPlacement();
  m_textPreview = new QGraphicsTextItem(CSM_TR("Text"));
  // 预览不参与交互：不选中、不接鼠标，只跟着光标走
  m_textPreview->setFlag(QGraphicsItem::ItemIsSelectable, false);
  m_textPreview->setFlag(QGraphicsItem::ItemIsMovable, false);
  m_textPreview->setAcceptedMouseButtons(Qt::NoButton);
  m_textPreview->setOpacity(0.5);
  m_textPreview->setZValue(10.0);
  m_textPreview->setPos(m_scene->snap(m_lastCursorScenePos));
  m_scene->addItem(m_textPreview);
}

void SchematicView::cancelTextPlacement()
{
  if(m_textPreview) {
    m_scene->removeItem(m_textPreview);
    delete m_textPreview;
    m_textPreview = nullptr;
  }
}

void SchematicView::cancelShape()
{
  if(m_shapePreview) {
    m_scene->removeItem(m_shapePreview);
    delete m_shapePreview;
    m_shapePreview = nullptr;
  }
}

void SchematicView::finishWireKeepingPoints()
{
  if(m_wirePoints.size() >= 2)
    finishWire();
  else
    cancelWire();
}

void SchematicView::cancelWire()
{
  m_wirePoints.clear();
  clearWirePreview();
}

void SchematicView::zoomBy(double factor)
{
  m_userInteracted = true;
  const double current = transform().m11();
  const double target = current * factor;
  if(target < 0.15 || target > 4.0)
    return;
  scale(factor, factor);
  emit scaleChanged(transform().m11());
}

void SchematicView::zoomFit()
{
  const QRectF bounds = m_scene->itemsBoundingRect();
  if(bounds.isEmpty()) {
    resetTransform();
    centerOn(300.0, 300.0);
    emit scaleChanged(transform().m11());
    return;
  }
  fitInView(bounds.adjusted(-60.0, -60.0, 60.0, 60.0), Qt::KeepAspectRatio);
  emit scaleChanged(transform().m11());
}

void SchematicView::zoomFitPage()
{
  const QRectF page = m_scene->pageSetup().sceneRect();
  if(!page.isValid() || page.isEmpty()) {
    zoomFit();
    return;
  }
  // 留一点边：纸框贴着视图边缘时，边框线会被裁掉一半
  const QRectF target = page.adjusted(-24.0, -24.0, 24.0, 24.0);

  // fitInView 看的是当前视口大小，而视口大小会随滚动条显隐变化。
  // 上一次是「适应窗口」还是手动缩放，滚动条状态不同，同一个「适应图纸」
  // 就会算出不同结果。这里先固定关闭滚动条再算，保证每次点击结果一致；
  // 算完恢复原策略，若仍需滚动条再按最终视口补算一次（结果仍然确定）。
  const Qt::ScrollBarPolicy hPolicy = horizontalScrollBarPolicy();
  const Qt::ScrollBarPolicy vPolicy = verticalScrollBarPolicy();
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  fitInView(target, Qt::KeepAspectRatio);
  setHorizontalScrollBarPolicy(hPolicy);
  setVerticalScrollBarPolicy(vPolicy);
  if(horizontalScrollBar()->isVisible() || verticalScrollBar()->isVisible())
    fitInView(target, Qt::KeepAspectRatio);
  emit scaleChanged(transform().m11());
}

void SchematicView::flipHorizontalSelection()
{
  // 只翻转选中的元件；不弹菜单、不进输入框。每次独立记录一步撤销。
  const QVector<ComponentItem *> comps = m_scene->selectedComponents();
  if(comps.isEmpty())
    return;
  for(ComponentItem * item : comps)
    item->setMirrored(!item->mirroredX(), item->mirroredY());
  m_scene->refresh();
  m_scene->commitEdit();
}

void SchematicView::flipVerticalSelection()
{
  const QVector<ComponentItem *> comps = m_scene->selectedComponents();
  if(comps.isEmpty())
    return;
  for(ComponentItem * item : comps)
    item->setMirrored(item->mirroredX(), !item->mirroredY());
  m_scene->refresh();
  m_scene->commitEdit();
}

void SchematicView::rotateSelection()
{
  // 多选时整体转：先求出所有可转对象的外框中心，再让每个对象绕着它转 ——
  // 各自绕自身中心转的话，几个元件会原地打转、相对位置全变
  QList<QGraphicsItem *> selected = m_scene->selectedItems();
  QVector<QGraphicsItem *> rotatable;
  QRectF bounds;
  bool first = true;
  for(QGraphicsItem * item : selected) {
    QRectF box;
    switch(item->type()) {
      case ComponentItem::Type:
        box = static_cast<ComponentItem *>(item)->symbolRect();
        break;
      case ShapeItem::Type: {
          const ShapeNote note = static_cast<ShapeItem *>(item)->note();
          box = QRectF(note.start, note.end).normalized();
          break;
        }
      case WireItem::Type: {
          const QVector<QPointF> points = static_cast<WireItem *>(item)->scenePoints();
          if(points.isEmpty())
            continue;
          box = QRectF(points.first(), points.first());
          for(const QPointF & point : points)
            box = box.united(QRectF(point, point));
          break;
        }
      case TextItem::Type:
        box = item->sceneBoundingRect();
        break;
      default:
        continue;   // 其它东西（引脚、标签…）不参与
    }
    rotatable.append(item);
    bounds = first ? box : bounds.united(box);
    first = false;
  }
  if(rotatable.isEmpty())
    return;

  // 旋转中心必须是**精确**的外框中心，不能吸到网格：吸附会让中心每次挪几像素，
  // 转四次本该回到原样，实际却一路偏移（实测每转四次整体下移 20 px）。
  // 精确中心是外框自身的中心，转 90° 后仍是它 —— 连转多次也不漂。
  const QPointF centre = bounds.center();
  const auto orbit = [&centre](const QPointF & point) {
    // 屏幕坐标 y 向下，逆时针 90° 的映射是 (dx, dy) → (dy, -dx)
    const QPointF d = point - centre;
    return QPointF(centre.x() + d.y(), centre.y() - d.x());
  };

  // 操作期间关掉吸附：刚体变换必须精确，否则元件会被吸到网格、连线的端点
  // 却按精确值转过去，两者立刻错开几个单位（实测断开 5 px）
  const bool wasSuppressed = Grid::snappingSuppressed();
  Grid::setSnappingSuppressed(true);

  for(QGraphicsItem * item : rotatable) {
    switch(item->type()) {
      case ComponentItem::Type: {
          auto * comp = static_cast<ComponentItem *>(item);
          const QPointF before = comp->symbolRect().center();
          comp->setRotationAngle(comp->rotationAngle() - 90);   // 逆时针
          const QPointF after = comp->symbolRect().center();
          comp->setPos(comp->pos() + (orbit(before) - after));
          break;
        }
      case ShapeItem::Type:
        static_cast<ShapeItem *>(item)->rotateAbout(centre);
        break;
      case WireItem::Type:
        static_cast<WireItem *>(item)->rotateAbout(centre);
        break;
      case TextItem::Type:
        static_cast<TextItem *>(item)->rotateAbout(centre);
        break;
      default:
        break;
    }
  }

  Grid::setSnappingSuppressed(wasSuppressed);

  m_scene->refresh();
  m_scene->commitEdit();
}

void SchematicView::deleteSelection()
{
  m_scene->deleteSelection();
}

} // namespace csm
