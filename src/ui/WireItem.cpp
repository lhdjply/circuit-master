#include "ui/WireItem.h"

#include "core/Grid.h"

#include "ui/Symbols.h"

#include <QGraphicsSceneMouseEvent>
#include <QLineF>
#include <QPainter>
#include <QPainterPathStroker>

#include "ui/ComponentItem.h"
#include "ui/SchematicScene.h"

#include <cmath>
#include <algorithm>
#include <QStyleOptionGraphicsItem>

namespace csm
{

WireItem::WireItem(const QVector<QPointF> & points, QGraphicsItem * parent)
  : QGraphicsObject(parent)
  , m_points(points)
{
  setFlags(ItemIsSelectable | ItemIsMovable | ItemSendsGeometryChanges);
  setAcceptHoverEvents(true);
  // 导线压在元件上面：画在元件符号（z=1）之上，才看得见、点得中。
  // 典型情况是导线从元件的一个引脚连到另一个引脚（短路 / 绕回），
  // 以前导线在下层，被元件本体整个盖住，怎么点都只会选中元件。
  // 仍低于画线时的临时图元（z=5）和文本框预览（z=10）。
  setZValue(2.0);
  rebuild();
}

int WireItem::activeSegment() const
{
  return m_hasPress ? segmentAt(m_pressLocal) : -1;
}

QVector<QVector<QPointF>> WireItem::runsForSegments(const QSet<int> & segments) const
{
  QVector<QVector<QPointF>> runs;
  const QVector<QPointF> points = scenePoints();
  if(points.size() < 2 || segments.isEmpty())
    return runs;

  QVector<QPointF> current;
  for(int i = 0; i + 1 < points.size(); ++i) {
    if(segments.contains(i)) {
      if(current.isEmpty())
        current.append(points.at(i));
      current.append(points.at(i + 1));
    }
    else {
      if(current.size() >= 2)
        runs.append(current);
      current.clear();
    }
  }
  if(current.size() >= 2)
    runs.append(current);
  return runs;
}

QVector<QVector<QPointF>> WireItem::selectedRuns() const
{
  if(m_selectedSegments.isEmpty())
    return {scenePoints()};
  return runsForSegments(m_selectedSegments);
}

QVector<QVector<QPointF>> WireItem::remainingRuns() const
{
  if(m_selectedSegments.isEmpty())
    return {scenePoints()};
  QSet<int> remaining;
  for(int i = 0; i + 1 < m_points.size(); ++i) {
    if(!m_selectedSegments.contains(i))
      remaining.insert(i);
  }
  return runsForSegments(remaining);
}

namespace
{

/// 线段是否与矩形相交（含端点落在矩形内）
bool segmentIntersectsRect(const QPointF & a, const QPointF & b, const QRectF & rect)
{
  if(rect.contains(a) || rect.contains(b))
    return true;
  const QLineF segment(a, b);
  const QLineF edges[4] = {
    QLineF(rect.topLeft(), rect.topRight()),
    QLineF(rect.topRight(), rect.bottomRight()),
    QLineF(rect.bottomRight(), rect.bottomLeft()),
    QLineF(rect.bottomLeft(), rect.topLeft())
  };
  for(const QLineF & edge : edges) {
    QPointF intersection;
    if(segment.intersects(edge, &intersection) == QLineF::BoundedIntersection)
      return true;
  }
  return false;
}

} // namespace

void WireItem::selectSegmentsInRect(const QRectF & rect)
{
  const QVector<QPointF> points = scenePoints();
  QSet<int> selected;
  for(int i = 0; i + 1 < points.size(); ++i) {
    if(segmentIntersectsRect(points.at(i), points.at(i + 1), rect))
      selected.insert(i);
  }
  // 框选没碰到这根线的任何一段时不动它（可能是之前用 Ctrl 选中的）
  if(selected.isEmpty())
    return;
  m_selectedSegments = selected;
  update();
}

int WireItem::segmentAt(const QPointF & itemPos) const
{
  int best = -1;
  double bestDist = 8.0; // 抓取半径
  for(int i = 1; i < m_points.size(); ++i) {
    const QPointF a = m_points.at(i - 1);
    const QPointF b = m_points.at(i);
    const QPointF ab = b - a;
    const double length2 = ab.x() * ab.x() + ab.y() * ab.y();
    if(length2 < 1e-9)
      continue;
    const QPointF ap = itemPos - a;
    double t = (ap.x() * ab.x() + ap.y() * ab.y()) / length2;
    t = std::max(0.0, std::min(1.0, t));
    const QLineF dist(a + ab * t, itemPos);
    if(dist.length() < bestDist) {
      bestDist = dist.length();
      best = i - 1;
    }
  }
  return best;
}

int WireItem::endpointAt(const QPointF & itemPos) const
{
  // 只有首尾两个端点可单独拖动；中间拐点跟着整条线走
  constexpr double kGrabRadius = 9.0;
  if(m_points.size() < 2)
    return -1;
  if(QLineF(itemPos, m_points.first()).length() <= kGrabRadius)
    return 0;
  if(QLineF(itemPos, m_points.last()).length() <= kGrabRadius)
    return m_points.size() - 1;
  return -1;
}

void WireItem::rebuild()
{
  prepareGeometryChange();

  QPainterPath path;
  if(!m_points.isEmpty()) {
    path.moveTo(m_points.first());
    for(int i = 1; i < m_points.size(); ++i)
      path.lineTo(m_points.at(i));
  }
  m_path = path;

  QPainterPathStroker stroker;
  stroker.setWidth(10.0);
  const QPainterPath hit = stroker.createStroke(m_path);
  m_bounds = hit.boundingRect().adjusted(-3.0, -3.0, 3.0, 3.0);
}

QVector<QPointF> WireItem::scenePoints() const
{
  QVector<QPointF> points;
  points.reserve(m_points.size());
  for(const QPointF & point : m_points)
    points.append(mapToScene(point));
  return points;
}

QVariant WireItem::itemChange(GraphicsItemChange change, const QVariant & value)
{
  if(change == ItemPositionChange && scene()) {
    if(Grid::snappingSuppressed())
      return value;
    const QPointF p = value.toPointF();
    return QPointF(std::round(p.x() / 10.0) * 10.0, std::round(p.y() / 10.0) * 10.0);
  }
  if(change == ItemSelectedHasChanged) {
    if(!value.toBool()) {
      m_hasPress = false;
      m_pressLocal = QPointF();
      m_selectedSegments.clear();
      m_stepDrag = false;
      m_bridgeSegment = -1;
      m_bridgeTop = BridgeEnd();
      m_bridgeBottom = BridgeEnd();
      m_followers.clear();
      m_followersApplied = false;
    }
    update();
  }
  if(change == ItemPositionHasChanged)
    emit wireChanged();
  return QGraphicsObject::itemChange(change, value);
}

QRectF WireItem::boundingRect() const
{
  return m_bounds;
}

QPainterPath WireItem::shape() const
{
  QPainterPathStroker stroker;
  stroker.setWidth(10.0);
  return stroker.createStroke(m_path);
}

void WireItem::setPoints(const QVector<QPointF> & points)
{
  m_points = points;
  rebuild();
  update();
}

void WireItem::setScenePoints(const QVector<QPointF> & points)
{
  QVector<QPointF> local;
  local.reserve(points.size());
  for(const QPointF & p : points)
    local.append(mapFromScene(p));
  setPoints(local);
}

/// 把折线整理成「只有横竖段」：遇到斜段就补一个直角拐点。
/// 拐点方向尽量延续上一段，避免走成楼梯。
static QVector<QPointF> withRightAngles(QVector<QPointF> points)
{
  if(points.size() < 2)
    return points;

  QVector<QPointF> out;
  out.append(points.first());
  for(int i = 1; i < points.size(); ++i) {
    const QPointF prev = out.last();
    const QPointF cur = points.at(i);
    const bool diagonal = std::abs(prev.x() - cur.x()) > 0.5
                          && std::abs(prev.y() - cur.y()) > 0.5;
    if(diagonal) {
      const bool previousHorizontal = out.size() < 2
                                      || std::abs(out.at(out.size() - 2).y() - prev.y()) < 0.5;
      out.append(previousHorizontal ? QPointF(cur.x(), prev.y())
                 : QPointF(prev.x(), cur.y()));
    }
    out.append(cur);
  }
  return out;
}

/// 两端固定、中间可以「整体挪一段」的直角走线：
/// 横着画的线变成 A ─┐ ┌─ B 这种 Z 形，竖着画的线同理。
static QVector<QPointF> routedSpan(const QPointF & a, const QPointF & b, const QPointF & mid)
{
  const bool horizontal = std::abs(a.y() - b.y()) < 0.5;
  const bool vertical = std::abs(a.x() - b.x()) < 0.5;
  if(horizontal) {
    const double y = mid.y();
    return {a, QPointF(a.x(), y), QPointF(b.x(), y), b};
  }
  if(vertical) {
    const double x = mid.x();
    return {a, QPointF(x, a.y()), QPointF(x, b.y()), b};
  }
  return withRightAngles({a, mid, b});
}

/// 某个场景点是否已连接到别的东西（元件引脚或其它导线）——整体拖动时不能跟着走
static bool isAnchored(SchematicScene * scene, WireItem * self, const QPointF & scenePoint)
{
  if(!scene)
    return false;
  for(ComponentItem * item : scene->componentItems()) {
    for(const QPointF & pin : item->pinScenePositions()) {
      if(QLineF(pin, scenePoint).length() <= 0.5)
        return true;
    }
  }
  // 接在别的导线上（T 形 / 拐角）也算锚住：拖这根线的身体应当延长 / 缩短，
  // 而不是把连接点一起拖走
  // T 形接头按下切开的段是例外：拖动时允许连接点离开，支路跟着走，
  // 不再把连接点钉在原处留下旧交点 / 悬空支路。
  if(self->noAutoMerge())
    return false;
  return scene->isWirePoint(scenePoint, 0.5, self);
}

/// 点是否落在折线上（端点、顶点或某段中间）
static bool pointOnPolyline(const QVector<QPointF> & pts, const QPointF & point)
{
  for(const QPointF & p : pts)
    if(QLineF(p, point).length() <= 0.5)
      return true;
  for(int i = 1; i < pts.size(); ++i) {
    const QPointF ab = pts.at(i) - pts.at(i - 1);
    const double length2 = ab.x() * ab.x() + ab.y() * ab.y();
    if(length2 < 1e-9)
      continue;
    const QPointF ap = point - pts.at(i - 1);
    double t = (ap.x() * ab.x() + ap.y() * ab.y()) / length2;
    t = std::clamp(t, 0.0, 1.0);
    if(QLineF(pts.at(i - 1) + ab * t, point).length() <= 0.5)
      return true;
  }
  return false;
}

void WireItem::collectFollowers()
{
  m_followers.clear();
  m_followersApplied = false;
  if(noAutoMerge())
    return;
  auto * sc = qobject_cast<SchematicScene *>(scene());
  if(!sc)
    return;

  const QVector<QPointF> own = scenePoints();
  for(WireItem * other : sc->wireItems()) {
    if(other == this)
      continue;
    if(other->noAutoMerge())
      continue; // T 形主线的另一侧不能被这条线拖走；支路没有这个标记
    const QVector<QPointF> pts = other->scenePoints();
    QVector<QPair<int, QPointF>> followed;
    for(int i = 0; i < pts.size(); ++i) {
      if(!pointOnPolyline(own, pts.at(i)))
        continue;
      if(sc->isPinPoint(pts.at(i)))
        continue; // 接在引脚上的点不能跟着线走
      followed.append({i, pts.at(i)});
    }
    if(!followed.isEmpty())
      m_followers.append({other, pts, followed});
  }
}

void WireItem::applyFollowers(const QPointF & delta)
{
  for(const FollowWire & follower : m_followers) {
    if(!follower.wire || !follower.wire->scene())
      continue;
    QVector<QPointF> pts = follower.originalPoints;
    for(const auto & item : follower.followed) {
      if(item.first >= 0 && item.first < pts.size())
        pts[item.first] = item.second + delta;
    }
    follower.wire->setScenePoints(withRightAngles(pts));
  }
  m_followersApplied = true;
}

void WireItem::addBranchJoint(const QPointF & scenePoint)
{
  for(const QPointF & p : m_branchJoints) {
    if(QLineF(p, scenePoint).length() <= 0.5)
      return;
  }
  m_branchJoints.append(scenePoint);
}

void WireItem::replaceBranchJoint(const QPointF & oldPoint, const QPointF & newPoint)
{
  for(QPointF & p : m_branchJoints) {
    if(QLineF(p, oldPoint).length() <= 0.5) {
      p = newPoint;
      return;
    }
  }
}

void WireItem::releaseFollowers()
{
  if(!m_followersApplied) {
    m_followers.clear();
    return;
  }
  for(const FollowWire & follower : m_followers) {
    if(!follower.wire || !follower.wire->scene())
      continue;
    follower.wire->orthogonalize();
    emit follower.wire->wireChanged();
  }
  m_followers.clear();
  m_followersApplied = false;
}

void WireItem::updateTjunctionBranchesLive()
{
  // 拖动过程中只要导线几何变了，交点圆点就要立刻重算（不只带 noAutoMerge 的支路线）：
  // 否则普通导线拖动时旧圆点停在原地、新接头要等松手才出现。
  if(auto * sc = qobject_cast<SchematicScene *>(scene()))
    sc->updateTjunctionBranchesLive();
}

void WireItem::paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget)
{
  Q_UNUSED(option);
  Q_UNUSED(widget);

  painter->setRenderHint(QPainter::Antialiasing, true);
  const bool selected = isSelected();
  // 点选某一段（或多段）时只把这些段画成高亮色：整条线太长，全红会让人
  // 以为选错了；空集合表示整条线都被选中（框选 / 整条选中）
  const bool segmentSelection = selected && !m_selectedSegments.isEmpty();
  QColor color = segmentSelection ? Theme::wire()
                 : (selected ? Theme::selected() : Theme::wire());
  QPen pen(color, selected && !segmentSelection ? 3.0 : (m_hover ? 3.0 : 2.2));
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);
  painter->setPen(pen);
  painter->setBrush(Qt::NoBrush);
  painter->drawPath(m_path);

  if(segmentSelection) {
    QPen hot(Theme::selected(), 3.2);
    hot.setCapStyle(Qt::RoundCap);
    painter->setPen(hot);
    for(int segment : m_selectedSegments) {
      if(segment >= 0 && segment + 1 < m_points.size())
        painter->drawLine(m_points.at(segment), m_points.at(segment + 1));
    }
    painter->setPen(pen);
  }

  // 悬停/拖动端点时画个抓手，提示这里可以单独拖
  const int handle = m_dragIndex >= 0 ? m_dragIndex : m_hoverIndex;
  if(handle >= 0 && handle < m_points.size()) {
    const QPointF p = m_points.at(handle);
    painter->setPen(QPen(color, 1.6));
    painter->setBrush(Qt::white);
    painter->drawRect(QRectF(p.x() - 4.0, p.y() - 4.0, 8.0, 8.0));
  }
}

void WireItem::hoverEnterEvent(QGraphicsSceneHoverEvent * event)
{
  m_hover = true;
  m_hoverIndex = endpointAt(event->pos());
  updateHoverCursor();
  update();
  QGraphicsObject::hoverEnterEvent(event);
}

void WireItem::hoverMoveEvent(QGraphicsSceneHoverEvent * event)
{
  updateHoverCursor();
  QGraphicsObject::hoverMoveEvent(event);
}

void WireItem::updateHoverCursor()
{
  auto * schematic = scene() ? qobject_cast<SchematicScene *>(scene()) : nullptr;
  if(schematic && schematic->drawingToolActive())
    setCursor(schematic->drawingToolCursor());
  else
    unsetCursor();
}

void WireItem::hoverLeaveEvent(QGraphicsSceneHoverEvent * event)
{
  m_hover = false;
  m_hoverIndex = -1;
  unsetCursor();
  update();
  QGraphicsObject::hoverLeaveEvent(event);
}


// ---------------------------------------------------------------- 桥接支路拖动
// 竖直小段两端都搭在别的导线上时，平移这一段：上下两条水平干线各自伸缩合并成一条，
// 竖段保持独立的一条线（这样再拖一次时结构不变）。合并只针对同一高度上真正相交的
// 纯水平导线，不按整张图的同高度引脚乱扩区间。

/// 把搭接的那根垂直导线延长到覆盖新位置（拖出原两端之外时），并剪掉其它导线因此重叠的部分
static void extendPerpendicularWire(SchematicScene * sc, const WireItem * self,
                                    const QPointF & pinned, const QPointF & step,
                                    bool horizontalSegment)
{
  if(!sc)
    return;
  for(WireItem * other : sc->wireItems()) {
    if(!other || other == self)
      continue;
    const QVector<QPointF> pts = other->scenePoints();
    if(pts.size() != 2)
      continue;
    bool extended = false;
    if(horizontalSegment) {
      if(std::abs(pts.at(0).x() - pts.at(1).x()) > 0.5)
        continue; // 只处理纯竖线
      if(std::abs(pts.at(0).x() - pinned.x()) > 0.5)
        continue;
      const double lo = std::min({pts.at(0).y(), pts.at(1).y(), step.y()});
      const double hi = std::max({pts.at(0).y(), pts.at(1).y(), step.y()});
      if(lo < std::min(pts.at(0).y(), pts.at(1).y()) - 0.5
         || hi > std::max(pts.at(0).y(), pts.at(1).y()) + 0.5)
        extended = true;
      other->setScenePoints({QPointF(pts.at(0).x(), lo), QPointF(pts.at(0).x(), hi)});
    }
    else {
      if(std::abs(pts.at(0).y() - pts.at(1).y()) > 0.5)
        continue; // 只处理纯横线
      if(std::abs(pts.at(0).y() - pinned.y()) > 0.5)
        continue;
      const double lo = std::min({pts.at(0).x(), pts.at(1).x(), step.x()});
      const double hi = std::max({pts.at(0).x(), pts.at(1).x(), step.x()});
      if(lo < std::min(pts.at(0).x(), pts.at(1).x()) - 0.5
         || hi > std::max(pts.at(0).x(), pts.at(1).x()) + 0.5)
        extended = true;
      other->setScenePoints({QPointF(lo, pts.at(0).y()), QPointF(hi, pts.at(0).y())});
    }
    if(extended)
      sc->trimWiresOverlapping(other); // 被延长导线盖住的其它导线要剪掉重叠部分
  }
}

/// 固定端搭在另一根垂直导线上、但新位置超出那根导线两端时返回 true（需要把导线延长）
static bool stepBeyondPerpendicularWire(SchematicScene * sc, const WireItem * self,
                                        const QPointF & pinned, const QPointF & step,
                                        bool horizontalSegment)
{
  if(!sc)
    return false;
  for(WireItem * other : sc->wireItems()) {
    if(!other || other == self)
      continue;
    const QVector<QPointF> pts = other->scenePoints();
    for(int k = 1; k < pts.size(); ++k) {
      const QPointF a = pts.at(k - 1), b = pts.at(k);
      const bool segVertical = std::abs(a.x() - b.x()) < 0.5 && std::abs(a.y() - b.y()) > 0.5;
      const bool segHorizontal = std::abs(a.y() - b.y()) < 0.5 && std::abs(a.x() - b.x()) > 0.5;
      if(horizontalSegment ? !segVertical : !segHorizontal)
        continue;
      if(!pointOnPolyline({a, b}, pinned))
        continue;
      if(horizontalSegment) {
        if(std::abs(a.x() - step.x()) < 0.5
           && (step.y() < std::min(a.y(), b.y()) - 0.5
               || step.y() > std::max(a.y(), b.y()) + 0.5))
          return true;
      }
      else {
        if(std::abs(a.y() - step.y()) < 0.5
           && (step.x() < std::min(a.x(), b.x()) - 0.5
               || step.x() > std::max(a.x(), b.x()) + 0.5))
          return true;
      }
    }
  }
  return false;
}

/// 固定端搭在另一根垂直导线上、且新位置仍落在那根导线范围内时返回 true
/// （这时可以让端点沿那根导线滑动，而不是保留旧端点再折一段重叠的台阶）
static bool canSlideAlongPerpendicularWire(SchematicScene * sc, const WireItem * self,
                                           const QPointF & pinned, const QPointF & step,
                                           bool horizontalSegment)
{
  if(!sc)
    return false;
  for(WireItem * other : sc->wireItems()) {
    if(!other || other == self)
      continue;
    const QVector<QPointF> pts = other->scenePoints();
    for(int k = 1; k < pts.size(); ++k) {
      const QPointF a = pts.at(k - 1), b = pts.at(k);
      const bool segVertical = std::abs(a.x() - b.x()) < 0.5 && std::abs(a.y() - b.y()) > 0.5;
      const bool segHorizontal = std::abs(a.y() - b.y()) < 0.5 && std::abs(a.x() - b.x()) > 0.5;
      if(horizontalSegment ? !segVertical : !segHorizontal)
        continue;
      if(!pointOnPolyline({a, b}, pinned))
        continue;
      if(horizontalSegment) {
        if(std::abs(a.x() - step.x()) < 0.5
           && step.y() >= std::min(a.y(), b.y()) - 0.5
           && step.y() <= std::max(a.y(), b.y()) + 0.5)
          return true;
      }
      else {
        if(std::abs(a.y() - step.y()) < 0.5
           && step.x() >= std::min(a.x(), b.x()) - 0.5
           && step.x() <= std::max(a.x(), b.x()) + 0.5)
          return true;
      }
    }
  }
  return false;
}

struct BridgeLevelInfo {
  double y = 0.0;
  QVector<double> anchors;
  QVector<WireItem *> group;
  bool valid = false;
};

static BridgeLevelInfo collectBridgeLevel(SchematicScene * sc, WireItem * self, const QPointF & end,
                                          const QPointF & ownFar, bool hasOwnPiece)
{
  BridgeLevelInfo out;
  out.y = end.y();
  double lo = 0.0, hi = 0.0;
  bool any = false;
  const auto includeRange = [&](double x0, double x1) {
    const double a = std::min(x0, x1), b = std::max(x0, x1);
    if(!any) {
      lo = a;
      hi = b;
      any = true;
    }
    else {
      lo = std::min(lo, a);
      hi = std::max(hi, b);
    }
  };
  for(WireItem * w : sc->wireItems()) {
    if(!w || w == self || w->scene() != sc)
      continue;
    const QVector<QPointF> pts = w->scenePoints();
    if(pts.size() != 2)
      continue;
    if(std::abs(pts.at(0).y() - out.y) > 0.5 || std::abs(pts.at(1).y() - out.y) > 0.5)
      continue;
    const double wlo = std::min(pts.at(0).x(), pts.at(1).x());
    const double whi = std::max(pts.at(0).x(), pts.at(1).x());
    if(end.x() < wlo - 0.5 || end.x() > whi + 0.5)
      continue;
    out.group.append(w);
    includeRange(wlo, whi);
  }
  if(hasOwnPiece)
    includeRange(end.x(), ownFar.x());
  if(!any) {
    // 这一端没有水平导线（例如直接接在引脚上、或搭在竖直导线上）：把端点自身作为锚点，
    // 拖动后由一条水平短线把它接回原处（新位置离原处太近时这条短线会退化消失）。
    out.anchors.append(end.x());
    out.valid = true;
    return out;
  }

  for(ComponentItem * item : sc->componentItems()) {
    for(const QPointF & pin : item->pinScenePositions()) {
      if(std::abs(pin.y() - out.y) < 0.5 && pin.x() >= lo - 0.5 && pin.x() <= hi + 0.5)
        out.anchors.append(pin.x());
    }
  }
  for(WireItem * w : sc->wireItems()) {
    if(!w || w == self || w->scene() != sc)
      continue;
    const bool inGroup = out.group.contains(w);
    for(const QPointF & v : w->scenePoints()) {
      if(std::abs(v.y() - out.y) > 0.5)
        continue;
      if(v.x() < lo - 0.5 || v.x() > hi + 0.5)
        continue;
      if(inGroup && std::abs(v.x() - end.x()) < 0.5)
        continue; // 旧搭接点：拖动后由新的干线端点取代
      out.anchors.append(v.x());
    }
  }
  if(hasOwnPiece && std::abs(ownFar.x() - end.x()) > 0.5)
    out.anchors.append(ownFar.x());
  out.valid = true;
  return out;
}

void WireItem::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
  if(event->button() == Qt::LeftButton) {
    // 自己处理按下事件，就不会走基类的「先选中」流程，这里补上，
    // 否则导线点了不选中，也就删不掉
    m_pressLocal = event->pos();
    m_hasPress = true;
    m_ctrlClick = false;
    m_stepDrag = false;
    m_followers.clear();
    m_followersApplied = false;
    const bool ctrl = (event->modifiers() & Qt::ControlModifier) != 0;
    const int segment = segmentAt(event->pos());

    if(ctrl) {
      m_ctrlClick = true;
      // Ctrl+点：按线段切换选中（同一根折线的几段可以分别选 / 取消）
      if(!isSelected()) {
        setSelected(true);
        m_selectedSegments.clear();
        if(segment >= 0)
          m_selectedSegments.insert(segment);
      }
      else {
        // 整条线都被选中（框选）时先展开成所有线段，再取消点中的这一段
        if(m_selectedSegments.isEmpty()) {
          for(int i = 0; i + 1 < m_points.size(); ++i)
            m_selectedSegments.insert(i);
        }
        if(segment >= 0) {
          if(m_selectedSegments.contains(segment))
            m_selectedSegments.remove(segment);
          else
            m_selectedSegments.insert(segment);
        }
        if(m_selectedSegments.isEmpty()) {
          setSelected(false);
          event->accept();
          return;
        }
      }
      update();
      event->accept();
      return;
    }

    if(!isSelected()) {
      for(QGraphicsItem * other : scene()->selectedItems())
        other->setSelected(false);
      setSelected(true);
      m_selectedSegments.clear();
      if(segment >= 0)
        m_selectedSegments.insert(segment);
    }
    else {
      // 普通点击已选中的导线：点中的这段已经在多选集合里就保持整组选择
      // （框选几段后可以继续整体拖动）；否则只高亮点中的这一段
      if(segment < 0 || !m_selectedSegments.contains(segment)) {
        m_selectedSegments.clear();
        if(segment >= 0)
          m_selectedSegments.insert(segment);
      }
    }
    // setSelected(true) 触发的重绘发生在 m_selectedSegments 赋值之前，
    // 这里补一次，换选另一根导线时高亮能立刻跟上（不用等鼠标移走）
    update();
    const int index = endpointAt(event->pos());
    if(index >= 0) {
      // 抓住端点：这一下不整体移动，改为拖这个顶点（可以主动拖开与引脚的连接）
      m_dragIndex = index;
      m_dragStartPos = event->scenePos();
      m_dragOrigin = m_points;
      event->accept();
      return;
    }

    // 多选时交给基类，让整组一起移动
    auto * sc = qobject_cast<SchematicScene *>(scene());
    const bool groupDrag = !sc || sc->selectedItems().size() > 1;
    if(!groupDrag) {
      // 整体拖动：连着引脚的那一端不能动，只让中间/自由顶点跟着走，
      // 于是导线被拉长或拉高，连接关系保持不变
      m_bodyDrag = true;
      m_bodyOrigin = m_points;
      m_bodyStart = event->scenePos();
      m_freeIndices.clear();
      m_bridgeSegment = -1;
      m_bridgeTop = BridgeEnd();
      m_bridgeBottom = BridgeEnd();
      const QVector<QPointF> scenePts = scenePoints();

      // 桥接支路：竖直线段两端都搭在别的导线（或引脚）上、且形状是「竖段 + 最多一段
      // 接引脚的水平尾」。平移这一竖段，上下水平干线由 setBridgeTrunk 伸缩合并成一条。
      if(sc && m_selectedSegments.size() == 1) {
        const int seg = *m_selectedSegments.constBegin();
        const bool simpleShape = seg == 0
                                 && (scenePts.size() == 2
                                     || (scenePts.size() == 3
                                         && std::abs(scenePts.at(2).y() - scenePts.at(1).y()) < 0.5));
        const bool vertical = seg >= 0 && seg + 1 < scenePts.size()
                              && std::abs(scenePts.at(seg).x() - scenePts.at(seg + 1).x()) < 0.5
                              && std::abs(scenePts.at(seg).y() - scenePts.at(seg + 1).y()) > 0.5;
        const bool pinA = sc->isPinPoint(scenePts.value(seg), 0.5);
        const bool pinB = sc->isPinPoint(scenePts.value(seg + 1), 0.5);
        const bool connA = pinA || sc->isWirePoint(scenePts.value(seg), 0.5, this);
        const bool connB = pinB || sc->isWirePoint(scenePts.value(seg + 1), 0.5, this);
        if(vertical && simpleShape && connA && connB && !(pinA && pinB)) {
          const bool hasOwnBottom = scenePts.size() == 3;
          const BridgeLevelInfo top = collectBridgeLevel(sc, this, scenePts.at(seg), QPointF(), false);
          const BridgeLevelInfo bottom = collectBridgeLevel(sc, this, scenePts.at(seg + 1),
                                                            scenePts.value(2), hasOwnBottom);
          if(top.valid && bottom.valid) {
            m_bridgeSegment = seg;
            m_bridgeTop.y = top.y;
            m_bridgeTop.anchors = top.anchors;
            m_bridgeTop.group = top.group;
            m_bridgeBottom.y = bottom.y;
            m_bridgeBottom.anchors = bottom.anchors;
            m_bridgeBottom.group = bottom.group;
            m_bodyDrag = true;
            m_selectedSegments.clear();
            event->accept();
            return;
          }
        }
      }
      // 只选了一段、且这段只有一端接着引脚：拖动时在抓取点折成直角台阶，
      // 让「接引脚的那一侧」留在原处，另一侧跟着抬高 / 压低
      m_stepDrag = false;
      m_stepSegment = -1;
      m_stepPinned = -1;
      if(m_selectedSegments.size() == 1) {
        const int seg = *m_selectedSegments.constBegin();
        if(seg >= 0 && seg + 1 < scenePts.size()) {
          const bool anchorA = isAnchored(sc, this, scenePts.at(seg));
          const bool anchorB = isAnchored(sc, this, scenePts.at(seg + 1));
          if(anchorA != anchorB) {
            m_stepDrag = true;
            m_stepSegment = seg;
            m_stepPinned = anchorA ? seg : seg + 1;
          }
        }
      }
      QSet<int> wanted;
      if(m_selectedSegments.isEmpty()) {
        // 整条线：所有没接引脚的顶点都能动
        for(int i = 0; i < scenePts.size(); ++i)
          wanted.insert(i);
      }
      else {
        // 只选了某几段：只动这些段的端点，相邻段被拉长 / 缩短
        for(int segment : m_selectedSegments) {
          if(segment >= 0 && segment + 1 < scenePts.size()) {
            wanted.insert(segment);
            wanted.insert(segment + 1);
          }
        }
      }
      for(int i : wanted) {
        if(i >= 0 && i < scenePts.size() && !isAnchored(sc, this, scenePts.at(i)))
          m_freeIndices.append(i);
      }
      std::sort(m_freeIndices.begin(), m_freeIndices.end());
      if(m_freeIndices.isEmpty()) {
        // 选中的段两端都接在引脚上：拖动时按直角走线在中间撑开一段
        m_spanRoute = m_points.size() == 2;
        if(!m_spanRoute)
          m_bodyDrag = false; // 多边形且全连着：没有可动的顶点
      }
      if(m_bodyDrag) {
        collectFollowers();
        event->accept();
        return;
      }
    }
  }
  QGraphicsObject::mousePressEvent(event);
}

void WireItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
  if(event->button() == Qt::LeftButton) {
    // 双击一根导线：整条折线都选中（不再只亮被点中的那一段）
    m_selectedSegments.clear();
    m_stepDrag = false;
    m_followers.clear();
    m_followersApplied = false;
    m_hasPress = false;
    m_bodyDrag = false;
    m_dragIndex = -1;
    m_freeIndices.clear();
    m_spanRoute = false;
    setSelected(true);
    update();
    event->accept();
    return;
  }
  QGraphicsObject::mouseDoubleClickEvent(event);
}

void WireItem::mouseMoveEvent(QGraphicsSceneMouseEvent * event)
{
  if(m_bodyDrag) {
    const QPointF raw = event->scenePos() - m_bodyStart;
    // 位移吸附到网格，保证顶点落在格点上
    QPointF delta(std::round(raw.x() / 10.0) * 10.0, std::round(raw.y() / 10.0) * 10.0);

    if(m_bridgeSegment >= 0 && m_bridgeSegment + 1 < m_bodyOrigin.size()) {
      auto * sc = qobject_cast<SchematicScene *>(scene());
      const QPointF aNewLocal = m_bodyOrigin.at(m_bridgeSegment) + QPointF(delta.x(), 0.0);
      const QPointF bNewLocal = m_bodyOrigin.at(m_bridgeSegment + 1) + QPointF(delta.x(), 0.0);
      // 竖段独立成一条线；原来的水平尾段由水平干线合并线承担
      setPoints({aNewLocal, bNewLocal});
      if(sc) {
        const auto applyLevel = [&](BridgeEnd & end, double xNew) {
          double lo = xNew, hi = xNew;
          for(double x : end.anchors) {
            lo = std::min(lo, x);
            hi = std::max(hi, x);
          }
          WireItem * trunk = sc->setBridgeTrunk(end.y, lo, hi, end.group, this);
          // 合并后只剩这一条，后续步骤复用它；退化成一点（拖回原位）时没有干线
          end.group = trunk ? QVector<WireItem *> {trunk} : QVector<WireItem *> {};
        };
        applyLevel(m_bridgeTop, mapToScene(aNewLocal).x());
        applyLevel(m_bridgeBottom, mapToScene(bNewLocal).x());
        sc->refresh();
      }
      updateTjunctionBranchesLive();
      event->accept();
      return;
    }

    // 只选中某几段时按段的方向约束：横段只能上下拖，竖段只能左右拖。
    // 这样拖回形导线的底边不会把左右两条竖边带歪（否则中途会出现斜段 / 拐点，
    // 松手整理后才恢复）。
    // 单段导线（两个顶点）没有相邻段可歪，整条线可以自由平移；
    // 多段折线才需要按段的方向约束
    if(!m_selectedSegments.isEmpty() && m_bodyOrigin.size() > 2) {
      QVector<QPointF> originScene;
      originScene.reserve(m_bodyOrigin.size());
      for(const QPointF & p : m_bodyOrigin)
        originScene.append(mapToScene(p));
      bool allHorizontal = true;
      bool allVertical = true;
      for(int segment : m_selectedSegments) {
        if(segment < 0 || segment + 1 >= originScene.size()) {
          allHorizontal = false;
          allVertical = false;
          break;
        }
        const QPointF a = originScene.at(segment);
        const QPointF b = originScene.at(segment + 1);
        if(std::abs(a.y() - b.y()) > 0.5)
          allHorizontal = false;
        if(std::abs(a.x() - b.x()) > 0.5)
          allVertical = false;
      }
      if(allHorizontal)
        delta.setX(0.0);
      else if(allVertical)
        delta.setY(0.0);
    }

    if(m_stepDrag) {
      // 只选了一段、且这段只有一端接着引脚：在**引脚位置**折成直角台阶。
      // 接引脚的一侧留在原处，另一侧跟着抬高 / 压低（对应「拖右上角那条线」）
      QVector<QPointF> points = m_bodyOrigin;
      const int i = m_stepSegment;
      if(i >= 0 && i + 1 < points.size()) {
        const QPointF a = points.at(i);
        const QPointF b = points.at(i + 1);
        const bool horizontal = std::abs(a.y() - b.y()) < 0.5;
        const int freeIdx = (m_stepPinned == i) ? i + 1 : i;
        points[freeIdx] += delta;
        const QPointF freePoint = points.at(freeIdx);
        const QPointF pinnedPoint = points.at(m_stepPinned);
        // 台阶的折点就在引脚这一端：横段用引脚的 x、竖段用引脚的 y
        const QPointF step = horizontal
                             ? QPointF(pinnedPoint.x(), freePoint.y())
                             : QPointF(freePoint.x(), pinnedPoint.y());
        auto * sc = qobject_cast<SchematicScene *>(scene());
        bool slid = false;
        if(sc && !sc->isPinPoint(pinnedPoint, 0.5)) {
          if(canSlideAlongPerpendicularWire(sc, this, pinnedPoint, step, horizontal)) {
            // 固定端搭在另一根垂直导线上（不是引脚），新位置仍在那根导线范围内：
            // 让端点沿着那根导线滑到新位置，不再保留旧端点折一段重叠的台阶 ——
            // 那样拖动中会多留一个旧交点圆点，要等松手才消失。
            points[m_stepPinned] = step;
            slid = true;
          }
          else if(stepBeyondPerpendicularWire(sc, this, pinnedPoint, step, horizontal)) {
            // 拖出了那根垂直导线的两端：把它延长到新位置，端点同样滑过去
            points[m_stepPinned] = step;
            extendPerpendicularWire(sc, this, pinnedPoint, step, horizontal);
            slid = true;
          }
        }
        if(!slid)
          points.insert(i + 1, step);
      }
      setPoints(withRightAngles(points));
      updateTjunctionBranchesLive();
      event->accept();
      return;
    }

    if(m_spanRoute && m_bodyOrigin.size() == 2) {
      // 两端固定：把中间那一段沿着 delta 平移出去，再按直角接回两端
      const QPointF a = m_bodyOrigin.at(0);
      const QPointF b = m_bodyOrigin.at(1);
      setPoints(routedSpan(a, b, (a + b) / 2.0 + delta));
      updateTjunctionBranchesLive();
      event->accept();
      return;
    }

    QVector<QPointF> points = m_bodyOrigin;
    for(int index : m_freeIndices) {
      if(index >= 0 && index < points.size())
        points[index] += delta;
    }
    setPoints(withRightAngles(points));
    // 整根线整体平移时，接在它上面的其它导线连接点跟着走，保持 T 形连接
    if(m_freeIndices.size() == m_bodyOrigin.size())
      applyFollowers(delta);
    updateTjunctionBranchesLive();
    event->accept();
    return;
  }

  if(m_dragIndex < 0) {
    // 没在拖端点，顺带更新悬停抓手
    const int hovered = endpointAt(event->pos());
    if(hovered != m_hoverIndex) {
      m_hoverIndex = hovered;
      update();
    }
    QGraphicsObject::mouseMoveEvent(event);
    return;
  }

  // 拖端点：吸附到网格，靠近引脚/其它导线顶点时贴上去
  QPointF target = event->scenePos();
  if(auto * sc = qobject_cast<SchematicScene * >(scene()))
    target = sc->snapToPin(target);

  // 以按下时的原始折线为基准移动端点，再用 withRightAngles 补直角拐点：
  // 拖端点也不能拖出斜线
  QVector<QPointF> points = m_dragOrigin;
  points[m_dragIndex] = mapFromScene(target);
  // 终点被拖到与相邻点重合时先保留，松手后由 normalizeWire 去掉重复点
  setPoints(withRightAngles(points));
  event->accept();
}

void WireItem::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
  if(m_ctrlClick) {
    // Ctrl+点只做选择：不要走基类的释放流程，否则它会按「Ctrl+点已选中的项」
    // 把刚选中的导线整个取消掉
    m_ctrlClick = false;
    event->accept();
    return;
  }
  m_stepDrag = false;
  if(m_bodyDrag) {
    m_bodyDrag = false;
    m_spanRoute = false;
    m_freeIndices.clear();

    // 只是点了一下、没拖动：不要把「几何变了」传出去，
    // 否则会触发导线整理重建，刚选中的线就丢了点击位置
    bool moved = m_points.size() != m_bodyOrigin.size();
    for(int i = 0; i < m_points.size() && !moved; ++i)
      moved = QLineF(m_points.at(i), m_bodyOrigin.at(i)).length() > 0.5;
    if(!moved) {
      m_bridgeSegment = -1;
      m_bridgeTop = BridgeEnd();
      m_bridgeBottom = BridgeEnd();
      m_followers.clear();
      m_followersApplied = false;
      event->accept();
      return;
    }

    QVector<QPointF> local;
    for(const QPointF & p : Circuit::normalizeWire(withRightAngles(scenePoints())))
      local.append(mapFromScene(p));
    setPoints(local);
    releaseFollowers();
    if(m_bridgeSegment >= 0) {
      m_bridgeSegment = -1;
      m_bridgeTop = BridgeEnd();
      m_bridgeBottom = BridgeEnd();
      // 松手后只做共线去重，别把竖段与水平干线又拼成一根折线（否则下一次再拖会断）
      if(auto * sc = qobject_cast<SchematicScene *>(scene()))
        sc->requestCollinearOnlyMerge();
    }
    emit wireChanged();
    event->accept();
    return;
  }

  if(m_dragIndex >= 0) {
    m_dragIndex = -1;
    bool movedEnd = m_points.size() != m_dragOrigin.size();
    for(int i = 0; i < m_points.size() && !movedEnd; ++i)
      movedEnd = QLineF(m_points.at(i), m_dragOrigin.at(i)).length() > 0.5;
    if(!movedEnd) {
      event->accept();
      return;
    }
    // 端点被拖到与相邻点重合时会产生重复点，这里规整一次（注意用图元坐标）
    QVector<QPointF> local;
    local.reserve(m_points.size());
    for(const QPointF & p : Circuit::normalizeWire(withRightAngles(scenePoints())))
      local.append(mapFromScene(p));
    setPoints(local);
    m_hoverIndex = endpointAt(event->pos());
    emit wireChanged(); // 拖动过程中不发信号，松手才记一次历史
    update();
    event->accept();
    return;
  }
  QGraphicsObject::mouseReleaseEvent(event);
}

void WireItem::rotateCcw()
{
  const QVector<QPointF> points = scenePoints();
  if(points.isEmpty())
    return;
  QRectF box(points.first(), points.first());
  for(const QPointF & point : points)
    box = box.united(QRectF(point, point));
  rotateAbout(box.center());
}

void WireItem::rotateAbout(const QPointF & centre)
{
  const QVector<QPointF> points = scenePoints();
  if(points.isEmpty())
    return;
  // 屏幕坐标 y 向下，逆时针 90° 的映射是 (dx, dy) → (dy, -dx)
  QVector<QPointF> rotated;
  rotated.reserve(points.size());
  for(const QPointF & point : points) {
    const QPointF d = point - centre;
    rotated.append(QPointF(centre.x() + d.y(), centre.y() - d.x()));
  }
  setScenePoints(rotated);
}

void WireItem::orthogonalize()
{
  const QVector<QPointF> fixed = Circuit::normalizeWire(withRightAngles(m_points));
  if(fixed.size() == m_points.size()) {
    bool same = true;
    for(int i = 0; i < fixed.size() && same; ++i)
      same = QLineF(fixed.at(i), m_points.at(i)).length() < 0.5;
    if(same)
      return;
  }
  setPoints(fixed);
}

} // namespace csm
