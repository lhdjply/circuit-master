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
      m_plan = DragPlan();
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
  // 接在别的导线上（T 形 / 拐角）也算锚住：拖动时应延长 / 缩短而不是把连接点带走；
  // 例外是按下切开的 T 形段：接头上有支路接头会跟着调整，端点允许离开。
  if(self->noAutoMerge()) {
    for(WireItem * other : scene->wireItems()) {
      if(other == self)
        continue;
      for(const QPointF & joint : other->branchJoints()) {
        if(QLineF(joint, scenePoint).length() <= 0.5)
          return false;
      }
    }
  }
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

void WireItem::notifyDragGeometryChanged()
{
  // 拖动过程中只要导线几何变了，交点圆点就要立刻重算
  if(auto * sc = qobject_cast<SchematicScene *>(scene()))
    sc->refreshWireDrag();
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
  const int handle = m_plan.mode == DragPlan::Mode::Endpoint ? m_plan.endpoint : m_hoverIndex;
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

/// 搭接点沿垂直导线滑动后，把导线原来那一端收掉：那一端正好是原来的搭接点、
/// 又没有别的连接时，收到它和搭接点之间最近的连接点（引脚 / 其它导线 / 搭接点），
/// 避免拖过去以后多出一截线头。
static void trimPerpendicularWireEnd(SchematicScene * sc, const WireItem * self,
                                     const QPointF & pinned, const QPointF & step,
                                     bool horizontalSegment)
{
  if(!sc || sc->isPinPoint(pinned, 0.5))
    return;
  for(WireItem * other : sc->wireItems()) {
    if(!other || other == self)
      continue;
    QVector<QPointF> pts = other->scenePoints();
    if(pts.size() != 2)
      continue;
    const bool vertical = std::abs(pts.at(0).x() - pts.at(1).x()) < 0.5
                          && std::abs(pts.at(0).y() - pts.at(1).y()) > 0.5;
    const bool horizontal = std::abs(pts.at(0).y() - pts.at(1).y()) < 0.5
                            && std::abs(pts.at(0).x() - pts.at(1).x()) > 0.5;
    if(horizontalSegment ? !vertical : !horizontal)
      continue;
    int end = -1;
    if(QLineF(pts.at(0), pinned).length() <= 0.5)
      end = 0;
    else if(QLineF(pts.at(1), pinned).length() <= 0.5)
      end = 1;
    if(end < 0)
      continue; // 搭接点在导线中间，没有多余的端头
    const QPointF keep = pts.at(1 - end);
    // 搭接点得落在这根导线上（沿它滑动），否则不收
    if(horizontalSegment ? std::abs(keep.x() - step.x()) > 0.5
       : std::abs(keep.y() - step.y()) > 0.5)
      continue;
    // 这一端还接着别的导线（不只是被拖的这根）就不能动，否则会把它们甩开
    bool connected = false;
    for(WireItem * third : sc->wireItems()) {
      if(!third || third == self || third == other)
        continue;
      if(pointOnPolyline(third->scenePoints(), pinned)) {
        connected = true;
        break;
      }
    }
    if(connected)
      continue;
    // 从这一端往搭接点找最近的连接点（引脚 / 其它导线 / 搭接点本身）
    const auto onSpan = [](const QPointF & a, const QPointF & b, const QPointF & p) {
      return p.x() >= std::min(a.x(), b.x()) - 0.5 && p.x() <= std::max(a.x(), b.x()) + 0.5
             && p.y() >= std::min(a.y(), b.y()) - 0.5 && p.y() <= std::max(a.y(), b.y()) + 0.5;
    };
    QPointF target = step;
    double best = QLineF(pinned, step).length();
    const auto consider = [&](const QPointF & p) {
      if(!onSpan(pinned, step, p))
        return;
      const double d = QLineF(pinned, p).length();
      if(d > 0.5 && d < best) {
        best = d;
        target = p;
      }
    };
    for(ComponentItem * item : sc->componentItems()) {
      for(const QPointF & pin : item->pinScenePositions())
        consider(pin);
    }
    for(WireItem * third : sc->wireItems()) {
      if(!third || third == self || third == other)
        continue;
      for(const QPointF & p : third->scenePoints())
        consider(p);
    }
    if(QLineF(target, keep).length() <= 0.5) {
      // 收成一个点：这段导线已经多余。拖动中先收成零长度（下次移动还能从原始
      // 形状恢复），松手后由场景的 removeCollapsedWires() 删掉。
      pts[end] = target;
      other->setScenePoints(pts);
      continue;
    }
    pts[end] = target;
    other->setScenePoints(pts);
  }
}

/// 固定端搭在另一根垂直导线上、且新位置仍落在那根导线范围内时返回 true
/// （这时可以让端点沿那根导线滑动，而不是保留旧端点再折一段重叠的台阶）
/// 这个点是不是别的导线记下的 T 形接头（branch joint）；是的话把接头处那根
/// 导线是竖直还是水平写到 vertical 里
static bool branchDirectionAt(SchematicScene * sc, const WireItem * self, const QPointF & point,
                              bool * vertical)
{
  if(!sc)
    return false;
  for(WireItem * other : sc->wireItems()) {
    if(!other || other == self || other->branchJoints().isEmpty())
      continue;
    const QVector<QPointF> pts = other->scenePoints();
    if(pts.size() < 2)
      continue;
    for(const QPointF & joint : other->branchJoints()) {
      if(QLineF(joint, point).length() > 0.5)
        continue;
      int index = -1;
      if(QLineF(pts.first(), joint).length() <= 0.5)
        index = 0;
      else if(QLineF(pts.last(), joint).length() <= 0.5)
        index = int(pts.size()) - 1;
      if(index < 0)
        continue;
      const QPointF neighbor = pts.at(index == 0 ? 1 : int(pts.size()) - 2);
      *vertical = std::abs(joint.x() - neighbor.x()) <= 0.5;
      return true;
    }
  }
  return false;
}

/// 固定端搭着的那根垂直导线（台阶拖动时它会跟着收短 / 延长）
static WireItem * perpendicularRailAt(SchematicScene * sc, const WireItem * self,
                                      const QPointF & pinned, bool horizontalSegment)
{
  if(!sc)
    return nullptr;
  for(WireItem * other : sc->wireItems()) {
    if(!other || other == self)
      continue;
    const QVector<QPointF> pts = other->scenePoints();
    for(int k = 1; k < pts.size(); ++k) {
      const QPointF a = pts.at(k - 1), b = pts.at(k);
      const bool vertical = std::abs(a.x() - b.x()) < 0.5 && std::abs(a.y() - b.y()) > 0.5;
      const bool horizontal = std::abs(a.y() - b.y()) < 0.5 && std::abs(a.x() - b.x()) > 0.5;
      if(horizontalSegment ? !vertical : !horizontal)
        continue;
      if(pointOnPolyline({a, b}, pinned))
        return other;
    }
  }
  return nullptr;
}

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
  if(event->button() != Qt::LeftButton) {
    QGraphicsObject::mousePressEvent(event);
    return;
  }
  // 自己处理按下事件，就不会走基类的「先选中」流程，这里补上，
  // 否则导线点了不选中，也就删不掉
  m_pressLocal = event->pos();
  m_hasPress = true;
  m_ctrlClick = false;
  m_plan = DragPlan();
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

  // 抓住端点：这一下不整体移动，改为拖这个顶点（可以主动拖开与引脚的连接）
  const int index = endpointAt(event->pos());
  if(index >= 0) {
    if(auto * sc = qobject_cast<SchematicScene *>(scene())) {
      bool vertical = false;
      if(branchDirectionAt(sc, this, mapToScene(m_points.at(index)), &vertical)) {
        m_plan.freeRail = true;
        m_plan.freeRailVertical = vertical;
      }
    }
    m_plan.mode = DragPlan::Mode::Endpoint;
    m_plan.endpoint = index;
    m_plan.startScene = event->scenePos();
    m_plan.origin = m_points;
    event->accept();
    return;
  }

  // 多选时交给基类，让整组一起移动
  auto * sc = qobject_cast<SchematicScene *>(scene());
  const bool groupDrag = !sc || sc->selectedItems().size() > 1;
  if(groupDrag) {
    QGraphicsObject::mousePressEvent(event);
    return;
  }

  // 单根线拖动：按下时一次算好拖动计划（模式 + 锚点 / 滑轨），后面只按计划执行
  m_plan.origin = m_points;
  m_plan.startScene = event->scenePos();
  if(!planDrag(sc, scenePoints())) {
    m_plan = DragPlan();
    QGraphicsObject::mousePressEvent(event);
    return;
  }
  collectFollowers();
  event->accept();
}

bool WireItem::planDrag(SchematicScene * sc, const QVector<QPointF> & scenePts)
{
  const int count = scenePts.size();
  const bool singleSegment = m_selectedSegments.size() == 1;

  // 桥接支路：竖段两端都接在导线（或引脚）上 → 平移竖段，上下水平干线伸缩合并
  if(sc && singleSegment) {
    const int seg = *m_selectedSegments.constBegin();
    const bool simpleShape = seg == 0
                             && (count == 2
                                 || (count == 3
                                     && std::abs(scenePts.at(2).y() - scenePts.at(1).y()) < 0.5));
    const bool vertical = seg >= 0 && seg + 1 < count
                          && std::abs(scenePts.at(seg).x() - scenePts.at(seg + 1).x()) < 0.5
                          && std::abs(scenePts.at(seg).y() - scenePts.at(seg + 1).y()) > 0.5;
    const bool pinA = sc->isPinPoint(scenePts.value(seg), 0.5);
    const bool pinB = sc->isPinPoint(scenePts.value(seg + 1), 0.5);
    const bool connA = pinA || sc->isWirePoint(scenePts.value(seg), 0.5, this);
    const bool connB = pinB || sc->isWirePoint(scenePts.value(seg + 1), 0.5, this);
    if(vertical && simpleShape && connA && connB && !(pinA && pinB)) {
      const bool hasOwnBottom = count == 3;
      const BridgeLevelInfo top = collectBridgeLevel(sc, this, scenePts.at(seg), QPointF(), false);
      const BridgeLevelInfo bottom = collectBridgeLevel(sc, this, scenePts.at(seg + 1),
                                                        scenePts.value(2), hasOwnBottom);
      if(top.valid && bottom.valid) {
        m_plan.mode = DragPlan::Mode::Bridge;
        m_plan.segment = seg;
        m_plan.top.y = top.y;
        m_plan.top.anchors = top.anchors;
        m_plan.top.group = top.group;
        m_plan.bottom.y = bottom.y;
        m_plan.bottom.anchors = bottom.anchors;
        m_plan.bottom.group = bottom.group;
        m_selectedSegments.clear();
        return true;
      }
    }
  }

  // 台阶拖动：只选了一段、且只有一端固定（接引脚或搭在别的导线上）
  if(singleSegment) {
    const int seg = *m_selectedSegments.constBegin();
    if(seg >= 0 && seg + 1 < count) {
      const bool anchorA = isAnchored(sc, this, scenePts.at(seg));
      const bool anchorB = isAnchored(sc, this, scenePts.at(seg + 1));
      if(anchorA != anchorB) {
        m_plan.mode = DragPlan::Mode::Step;
        m_plan.segment = seg;
        m_plan.pinned = anchorA ? seg : seg + 1;
        // 固定端搭在别的导线上：记下那根导线和它现在的形状，拖动中由它跟着收短 / 延长
        if(sc && !sc->isPinPoint(scenePts.at(m_plan.pinned), 0.5)) {
          const bool horizontal = std::abs(scenePts.at(seg).y() - scenePts.at(seg + 1).y()) < 0.5;
          m_plan.rail = perpendicularRailAt(sc, this, scenePts.at(m_plan.pinned), horizontal);
          if(m_plan.rail)
            m_plan.railOrigin = m_plan.rail->scenePoints();
        }
        // 自由端搭在别的导线的 T 形接头上：只能沿那根导线滑动（按下时记下，
        // 拖动中接头会跟着端点移动，事后再找就找不到了）
        const int freeEnd = (m_plan.pinned == seg) ? seg + 1 : seg;
        if(sc) {
          bool vertical = false;
          if(branchDirectionAt(sc, this, scenePts.at(freeEnd), &vertical)) {
            m_plan.freeRail = true;
            m_plan.freeRailVertical = vertical;
          }
        }
        return true;
      }
    }
  }

  // 整体拖动：只动没接引脚的顶点（接在导线上的顶点算固定）
  QVector<int> wanted;
  if(m_selectedSegments.isEmpty()) {
    for(int i = 0; i < count; ++i)
      wanted.append(i);
  }
  else {
    for(int seg : m_selectedSegments) {
      if(seg >= 0 && seg + 1 < count) {
        if(!wanted.contains(seg))
          wanted.append(seg);
        if(!wanted.contains(seg + 1))
          wanted.append(seg + 1);
      }
    }
  }
  for(int i : wanted) {
    if(i >= 0 && i < count && !isAnchored(sc, this, scenePts.at(i))
       && !m_plan.freeIndices.contains(i))
      m_plan.freeIndices.append(i);
  }
  std::sort(m_plan.freeIndices.begin(), m_plan.freeIndices.end());
  for(int i : m_plan.freeIndices) {
    bool vertical = false;
    if(branchDirectionAt(sc, this, scenePts.at(i), &vertical))
      m_plan.freeRails.append({i, vertical});
  }
  if(m_plan.freeIndices.isEmpty()) {
    // 选中的段两端都固定：两点线按直角在中间撑开一段（Z 形）；多段折线没有可动的顶点
    if(m_points.size() == 2) {
      m_plan.mode = DragPlan::Mode::Span;
      return true;
    }
    m_plan.mode = DragPlan::Mode::None;
    return false;
  }
  m_plan.mode = DragPlan::Mode::Free;
  return true;
}

QPointF WireItem::dragDelta(const QPointF & scenePos) const
{
  const QPointF raw = scenePos - m_plan.startScene;
  // 位移吸附到网格，保证顶点落在格点上
  QPointF delta(std::round(raw.x() / 10.0) * 10.0, std::round(raw.y() / 10.0) * 10.0);
  // 只选中某几段时按段的方向约束：横段只能上下拖，竖段只能左右拖。
  // 这样拖回形导线的底边不会把左右两条竖边带歪。单段导线没有相邻段可歪，可自由平移
  if(m_plan.mode != DragPlan::Mode::Bridge && !m_selectedSegments.isEmpty()
     && m_plan.origin.size() > 2) {
    bool allHorizontal = true;
    bool allVertical = true;
    for(int seg : m_selectedSegments) {
      if(seg < 0 || seg + 1 >= m_plan.origin.size()) {
        allHorizontal = false;
        allVertical = false;
        break;
      }
      const QPointF a = m_plan.origin.at(seg), b = m_plan.origin.at(seg + 1);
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
  return delta;
}

void WireItem::mouseMoveEvent(QGraphicsSceneMouseEvent * event)
{
  if(m_plan.mode == DragPlan::Mode::Endpoint) {
    applyEndpointDrag(event->scenePos());
    event->accept();
    return;
  }
  if(m_plan.mode != DragPlan::Mode::None) {
    applyDrag(dragDelta(event->scenePos()));
    event->accept();
    return;
  }
  // 没在拖：顺带更新悬停抓手
  const int hovered = endpointAt(event->pos());
  if(hovered != m_hoverIndex) {
    m_hoverIndex = hovered;
    update();
  }
  QGraphicsObject::mouseMoveEvent(event);
}

void WireItem::applyEndpointDrag(const QPointF & scenePos)
{
  // 拖端点：吸附到网格，靠近引脚/其它导线顶点时贴上去；以按下时的原始折线为基准
  QPointF target = scenePos;
  auto * sc = qobject_cast<SchematicScene *>(scene());
  if(sc)
    target = sc->snapToPin(target);
  QVector<QPointF> points = m_plan.origin;
  // 端点搭在别的导线的 T 形接头上时只能沿那根导线滑动，横向拖开会把接头拉断
  const bool railVertical = m_plan.freeRailVertical;
  const QPointF original = mapToScene(m_plan.origin.at(m_plan.endpoint));
  if(m_plan.freeRail) {
    if(railVertical)
      target.setX(original.x());
    else
      target.setY(original.y());
  }
  points[m_plan.endpoint] = mapFromScene(target);
  // 终点被拖到与相邻点重合时先保留，松手后由 normalizeWire 去掉重复点
  setPoints(withRightAngles(points));
  notifyDragGeometryChanged();
}

void WireItem::applyDrag(const QPointF & delta)
{
  switch(m_plan.mode) {
    case DragPlan::Mode::Bridge:
      applyBridgeDrag(delta);
      break;
    case DragPlan::Mode::Step:
      applyStepDrag(delta);
      break;
    case DragPlan::Mode::Span:
      applySpanDrag(delta);
      break;
    case DragPlan::Mode::Free:
      applyFreeDrag(delta);
      break;
    default:
      break;
  }
  notifyDragGeometryChanged();
}

void WireItem::applyBridgeDrag(const QPointF & delta)
{
  auto * sc = qobject_cast<SchematicScene *>(scene());
  const QPointF aNewLocal = m_plan.origin.at(m_plan.segment) + QPointF(delta.x(), 0.0);
  const QPointF bNewLocal = m_plan.origin.at(m_plan.segment + 1) + QPointF(delta.x(), 0.0);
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
    applyLevel(m_plan.top, mapToScene(aNewLocal).x());
    applyLevel(m_plan.bottom, mapToScene(bNewLocal).x());
    sc->refresh();
  }
}

void WireItem::applyStepDrag(const QPointF & delta)
{
  // 只选了一段、且这段只有一端固定：在固定端折成直角台阶，固定的一侧留在原处
  QVector<QPointF> points = m_plan.origin;
  const int i = m_plan.segment;
  if(i >= 0 && i + 1 < points.size()) {
    const QPointF a = points.at(i), b = points.at(i + 1);
    const bool horizontal = std::abs(a.y() - b.y()) < 0.5;
    const int freeIdx = (m_plan.pinned == i) ? i + 1 : i;
    auto * sc = qobject_cast<SchematicScene *>(scene());
    // 自由端搭在别的导线的 T 形接头上时只能沿那根导线滑动：横向拖开会把接头拉断
    QPointF freeDelta = delta;
    if(m_plan.freeRail)
      freeDelta = m_plan.freeRailVertical ? QPointF(0.0, delta.y()) : QPointF(delta.x(), 0.0);
    points[freeIdx] += freeDelta;
    const QPointF freePoint = points.at(freeIdx);
    const QPointF pinnedPoint = points.at(m_plan.pinned);
    // 台阶的折点就在固定端这一端：横段用固定端的 x、竖段用固定端的 y
    const QPointF step = horizontal
                         ? QPointF(pinnedPoint.x(), freePoint.y())
                         : QPointF(freePoint.x(), pinnedPoint.y());
    // 先把搭接的垂直导线恢复成按下时的形状，再按当前落点重算收短 / 延长。
    // 不恢复的话，同一次拖动里先拖到 480（导线收到 480）再拖到 490 时，固定端
    // 470 已经不在导线上了，滑动逻辑失效、退回折台阶，就会留下线头。
    if(sc && m_plan.rail && m_plan.rail->scene() == sc)
      m_plan.rail->setScenePoints(m_plan.railOrigin);
    bool slid = false;
    if(sc && !sc->isPinPoint(pinnedPoint, 0.5)) {
      if(canSlideAlongPerpendicularWire(sc, this, pinnedPoint, step, horizontal)) {
        // 固定端搭在另一根垂直导线上、新位置仍在那根导线范围内：端点沿导线滑过去；
        // 如果那根导线的一端原来就在搭接点上，这一端也要跟着收回来（不能留下线头）
        points[m_plan.pinned] = step;
        trimPerpendicularWireEnd(sc, this, pinnedPoint, step, horizontal);
        slid = true;
      }
      else if(stepBeyondPerpendicularWire(sc, this, pinnedPoint, step, horizontal)) {
        // 拖出了那根垂直导线的两端：把它延长到新位置，端点同样滑过去
        points[m_plan.pinned] = step;
        extendPerpendicularWire(sc, this, pinnedPoint, step, horizontal);
        trimPerpendicularWireEnd(sc, this, pinnedPoint, step, horizontal);
        slid = true;
      }
    }
    if(!slid && !freeDelta.isNull())
      points.insert(i + 1, step);
  }
  setPoints(withRightAngles(points));
}

void WireItem::applySpanDrag(const QPointF & delta)
{
  // 整根两点线两端都固定：把中间那一段沿着 delta 平移出去，再按直角接回两端
  const QPointF a = m_plan.origin.at(0), b = m_plan.origin.at(1);
  setPoints(routedSpan(a, b, (a + b) / 2.0 + delta));
}

void WireItem::applyFreeDrag(const QPointF & delta)
{
  QVector<QPointF> points = m_plan.origin;
  for(int index : m_plan.freeIndices) {
    if(index < 0 || index >= points.size())
      continue;
    QPointF d = delta;
    for(const QPair<int, bool> & rail : m_plan.freeRails) {
      if(rail.first == index) {
        // 搭在 T 形接头上的顶点只能沿那根导线滑动，横向拖开会把接头拉断
        d = rail.second ? QPointF(0.0, delta.y()) : QPointF(delta.x(), 0.0);
        break;
      }
    }
    points[index] += d;
  }
  setPoints(withRightAngles(points));
  // 整根线整体平移时，接在它上面的其它导线连接点跟着走，保持 T 形连接
  if(m_plan.freeIndices.size() == m_plan.origin.size())
    applyFollowers(delta);
}

bool WireItem::dragMoved() const
{
  if(m_points.size() != m_plan.origin.size())
    return true;
  for(int i = 0; i < m_points.size(); ++i) {
    if(QLineF(m_points.at(i), m_plan.origin.at(i)).length() > 0.5)
      return true;
  }
  return false;
}

void WireItem::normalizePoints()
{
  QVector<QPointF> local;
  for(const QPointF & p : Circuit::normalizeWire(withRightAngles(scenePoints())))
    local.append(mapFromScene(p));
  setPoints(local);
}

void WireItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
  if(event->button() == Qt::LeftButton) {
    // 双击一根导线：整条折线都选中（不再只亮被点中的那一段）
    m_selectedSegments.clear();
    m_plan = DragPlan();
    m_followers.clear();
    m_followersApplied = false;
    m_hasPress = false;
    setSelected(true);
    update();
    event->accept();
    return;
  }
  QGraphicsObject::mouseDoubleClickEvent(event);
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
  if(m_plan.mode == DragPlan::Mode::None) {
    QGraphicsObject::mouseReleaseEvent(event);
    return;
  }
  const DragPlan::Mode mode = m_plan.mode;
  const bool moved = dragMoved();
  m_plan = DragPlan();
  if(!moved) {
    // 只是点了一下、没拖动：不要把「几何变了」传出去，
    // 否则会触发导线整理重建，刚选中的线就丢了点击位置
    m_followers.clear();
    m_followersApplied = false;
    event->accept();
    return;
  }
  // 端点被拖到与相邻点重合时会产生重复点，这里规整一次
  normalizePoints();
  releaseFollowers();
  if(mode == DragPlan::Mode::Endpoint) {
    m_hoverIndex = endpointAt(event->pos());
    emit wireChanged(); // 拖动过程中不发信号，松手才记一次历史
    update();
    event->accept();
    return;
  }

  emit wireChanged();
  if(auto * sc = qobject_cast<SchematicScene *>(scene()))
    sc->finishWireDrag(this, mode == DragPlan::Mode::Bridge);
  event->accept();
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
