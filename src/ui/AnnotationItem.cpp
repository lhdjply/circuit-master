#include "ui/AnnotationItem.h"
#include "ui/SchematicScene.h"

#include "core/Grid.h"
#include "ui/Theme.h"

#include <QFocusEvent>
#include <QFont>
#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QTextCursor>
#include <QAbstractTextDocumentLayout>
#include <QTextDocument>

#include <algorithm>
#include <cmath>

namespace csm {

TextItem::TextItem(const QString& text, QGraphicsItem* parent)
    : QGraphicsTextItem(text, parent)
{
    QFont font;
    font.setPointSizeF(9.0);
    setFont(font);
    setDefaultTextColor(Theme::symbol());
    setFlags(ItemIsSelectable | ItemIsMovable | ItemIsFocusable);
    setTextInteractionFlags(Qt::NoTextInteraction);
    setAcceptHoverEvents(true);
    // 文字块贴着落点画：默认的 QGraphicsTextItem 左上角就在原点，正好
    // 文字变长变短都会改外框，旋转中心要跟着走，否则转完会漂
    connect(document(), &QTextDocument::contentsChanged, this,
            [this] { updateRotationOrigin(); });
    updateRotationOrigin();
}

void TextItem::updateRotationOrigin()
{
    setTransformOriginPoint(boundingRect().center());
}

void TextItem::setRotationAngle(int degrees)
{
    m_rotation = ((degrees % 360) + 360) % 360;
    updateRotationOrigin();
    setRotation(m_rotation);
}

void TextItem::rotateCcw()
{
    // 单个文字：绕自身中心转，位置不动
    setRotationAngle(m_rotation - 90);
    update();
    emit moved();
}

void TextItem::rotateAbout(const QPointF& centre)
{
    // 多个对象一起转：除了自身的角度，中心点也要绕着整体中心走
    const QPointF before = sceneBoundingRect().center();
    setRotationAngle(m_rotation - 90);
    updateRotationOrigin();
    const QPointF after = sceneBoundingRect().center();
    const QPointF d = before - centre;
    const QPointF target(centre.x() + d.y(), centre.y() - d.x());
    setPos(pos() + (target - after));
    update();
    emit moved();
}

void TextItem::applyStyle(const QString& family, double pointSize, const QString& color)
{
    QFont f = font();
    if (!family.isEmpty())
        f.setFamily(family);
    if (pointSize > 0.0)
        f.setPointSizeF(pointSize);
    setFont(f);
    setDefaultTextColor(color.isEmpty() ? Theme::symbol() : QColor(color));
    updateRotationOrigin();
    update();
}

void TextItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(widget);
    const bool selected = (option->state & QStyle::State_Selected) != 0;
    if (!selected) {
        QGraphicsTextItem::paint(painter, option, widget);
        return;
    }

    // 选中时整块文字画成选中色，和矩形 / 直线 / 圆一致 —— 否则同一批选中里
    // 只有文本框还是原来的颜色，还多一圈 Qt 画的虚线框。
    //
    // 自己按 PaintContext 画，不用基类：基类的选区底色取自默认调色板（蓝的），
    // 边框也画成深色。这里改成选中色，编辑时的选区就是一条橙色底 + 白字。
    const QRectF box = boundingRect();
    if (box.isEmpty())
        return;

    const QTextCursor cursor = textCursor();
    const bool hasSelection = cursor.hasSelection();

    // 缓冲按「视图缩放 × 屏幕像素比」开，否则画布一放大，贴回去的那张图就是
    // 按 1:1 栅格化的，字会发虚
    const qreal zoom = std::abs(painter->worldTransform().m11()) > 0.01
        ? std::abs(painter->worldTransform().m11())
        : 1.0;
    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
    const qreal scale = std::clamp(zoom * dpr, 0.25, 8.0);

    QImage buffer((box.size() * scale).toSize(), QImage::Format_ARGB32_Premultiplied);
    buffer.setDevicePixelRatio(scale);
    buffer.fill(Qt::transparent);

    QPainter off(&buffer);
    off.setRenderHints(painter->renderHints());
    // QPainter 自己会按图像的 devicePixelRatio 缩放，这里只把原点挪到左上角
    off.translate(-box.topLeft());

    QAbstractTextDocumentLayout::PaintContext ctx;
    ctx.palette = option->palette;
    ctx.palette.setColor(QPalette::Text, defaultTextColor());
    ctx.cursorPosition = hasSelection ? -1 : cursor.position();
    if (hasSelection) {
        // 就地编辑：整段是选中的，画成橙底白字，和选中矩形一个观感
        QAbstractTextDocumentLayout::Selection selection;
        QTextCharFormat format;
        format.setBackground(Theme::selected());
        format.setForeground(Qt::white);
        selection.cursor = cursor;
        selection.format = format;
        ctx.selections.append(selection);
    }
    document()->documentLayout()->draw(&off, ctx);

    if (!hasSelection) {
        // 只给「画上了字」的像素换色，抗锯齿的边缘也跟着走
        off.setCompositionMode(QPainter::CompositionMode_SourceIn);
        off.fillRect(QRectF(QPointF(0.0, 0.0), box.size()), Theme::selected());
    }
    off.end();

    painter->save();
    painter->drawImage(box.topLeft(), buffer);
    // 选中就给个虚线框（编辑时也有），颜色跟选中色走 —— 基类那条是深色的
    painter->setPen(QPen(Theme::selected(), 0.0, Qt::DashLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(box);
    painter->restore();
}

void TextItem::beginEditing()
{
    if (m_editing)
        return;
    m_editing = true;
    setTextInteractionFlags(Qt::TextEditorInteraction);
    setFlag(ItemIsMovable, false);
    setFocus(Qt::MouseFocusReason);
    // 全选，双击进来就能直接改写
    QTextCursor cursor = textCursor();
    cursor.select(QTextCursor::Document);
    setTextCursor(cursor);
}

void TextItem::endEditing()
{
    if (!m_editing)
        return;
    m_editing = false;
    setTextInteractionFlags(Qt::NoTextInteraction);
    setFlag(ItemIsMovable, true);
    emit editingFinished();
    QTextCursor cursor = textCursor();
    cursor.clearSelection();
    setTextCursor(cursor);
}

QVariant TextItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    // 拖动时按网格取整，和元件摆放一致
    if (change == ItemPositionChange && scene() && !m_editing) {
        const double grid = std::max(1.0, Grid::size());
        QPointF pos = value.toPointF();
        pos.setX(std::round(pos.x() / grid) * grid);
        pos.setY(std::round(pos.y() / grid) * grid);
        return pos;
    }
    if (change == ItemPositionHasChanged)
        emit moved();
    return QGraphicsTextItem::itemChange(change, value);
}

void TextItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event)
{
    beginEditing();
    QGraphicsTextItem::mouseDoubleClickEvent(event);
}

void TextItem::focusOutEvent(QFocusEvent* event)
{
    endEditing();
    QGraphicsTextItem::focusOutEvent(event);
}

void TextItem::keyPressEvent(QKeyEvent* event)
{
    if (!m_editing) {
        QGraphicsTextItem::keyPressEvent(event);
        return;
    }

    const int key = event->key();
    const bool returnKey = key == Qt::Key_Return || key == Qt::Key_Enter;
    const bool alt = (event->modifiers() & Qt::AltModifier) != 0;

    // Esc：收工，别把整个文字块删掉
    if (key == Qt::Key_Escape) {
        endEditing();
        clearFocus();
        event->accept();
        return;
    }

    // Enter 确认（结束编辑）；Alt+Enter 换行 —— 和大多数画图软件一致
    if (returnKey && !alt) {
        endEditing();
        clearFocus();
        event->accept();
        return;
    }
    if (returnKey && alt) {
        QTextCursor cursor = textCursor();
        cursor.insertBlock();
        setTextCursor(cursor);
        event->accept();
        return;
    }

    QGraphicsTextItem::keyPressEvent(event);
}

namespace {
constexpr double kPenWidth = 2.0;
}

ShapeItem::ShapeItem(ShapeNote::Kind kind, const QPointF& start, const QPointF& end,
                     QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_kind(kind)
    , m_start(start)
    , m_end(end)
{
    setFlags(ItemIsSelectable | ItemIsMovable);
    setAcceptHoverEvents(true);
    setZValue(-0.5);   // 压在导线下面：标注不该挡住电路
}

void ShapeItem::rotateCcw()
{
    rotateAbout((pos() + m_start + pos() + m_end) / 2.0);
}

void ShapeItem::rotateAbout(const QPointF& centre)
{
    // 直接转两个端点，而不是给图元加变换：坐标仍是真实的起止点，
    // 存盘 / 复制粘贴 / 命中测试都不必再考虑变换。
    // 屏幕坐标 y 向下，逆时针 90° 的映射是 (dx, dy) → (dy, -dx)。
    const QPointF a = pos() + m_start;
    const QPointF b = pos() + m_end;
    const auto rotate = [&centre](const QPointF& p) {
        const QPointF d = p - centre;
        return QPointF(centre.x() + d.y(), centre.y() - d.x());
    };
    prepareGeometryChange();
    setPos(QPointF(0, 0));
    m_start = rotate(a);
    m_end = rotate(b);
    update();
    notifyChanged();
}

void ShapeItem::notifyChanged()
{
    if (m_changed)
        m_changed();
}

void ShapeItem::setEndPoint(const QPointF& end)
{
    prepareGeometryChange();
    m_end = end;
    update();
    notifyChanged();
}

/// 按住 Shift 时的约束：矩形 / 圆变成正方形（圆就成正圆），直线只走横或竖。
/// 取两个方向里较大的那个，所以框是「跟着手长的」，不会突然缩小。
QPointF constrainShapeEnd(const QPointF& start, const QPointF& end, ShapeNote::Kind kind,
                          bool shift)
{
    if (!shift)
        return end;
    const double dx = end.x() - start.x();
    const double dy = end.y() - start.y();
    if (kind == ShapeNote::Kind::Line) {
        return std::abs(dx) >= std::abs(dy) ? QPointF(end.x(), start.y())
                                            : QPointF(start.x(), end.y());
    }
    const double side = std::max(std::abs(dx), std::abs(dy));
    const double sx = dx < 0.0 ? -side : side;
    const double sy = dy < 0.0 ? -side : side;
    return QPointF(start.x() + sx, start.y() + sy);
}

/// 在 a→b 之间补的那个拐点：先横后竖取 (b.x, a.y)，先竖后横取 (a.x, b.y)。
/// 两个坐标分别来自两个端点，所以拐点仍然落在网格上（或落在引脚上）。
QPointF wireElbow(const QPointF& a, const QPointF& b, bool horizontalFirst)
{
    return horizontalFirst ? QPointF(b.x(), a.y()) : QPointF(a.x(), b.y());
}

/// 这一段该先横还是先竖。规则是「**保持上一次的选择**」，只在光标和落点
/// 对齐（某条腿长度归零）时才重新认方向：
///
///   光标在落点正下方 / 正上方 → 只剩竖线 → 先竖（拐角在左下 / 左上）
///   光标在落点正右方 / 正左方 → 只剩横线 → 先横（拐角在右上 / 右下）
///   两条腿都在            → 保持上一次的选择，第一次才按主方向定
///
/// 这样「往下滑过去再往右拐」拐角留在左下；「往右滑过去再往下拐」留在右上；
/// 中途往左退到只剩一条竖线再往右，又会从竖线重新开始 —— 都不会跟着最后一段乱翻。
int wireElbowChoice(const QPointF& from, const QPointF& to, int current)
{
    const double dx = std::abs(to.x() - from.x());
    const double dy = std::abs(to.y() - from.y());
    if (dx < 0.5)
        return 2;   // 只剩竖线
    if (dy < 0.5)
        return 1;   // 只剩横线
    if (current != 0)
        return current;
    return dx >= dy ? 1 : 2;
}


namespace {
constexpr double kHandleSize = 5.0;   // 角上手柄的半边长
constexpr double kGrabRadius = 9.0;   // 点中手柄的判定半径

QPointF snappedScenePoint(QPointF scenePoint)
{
    const double grid = std::max(1.0, Grid::size());
    scenePoint.setX(std::round(scenePoint.x() / grid) * grid);
    scenePoint.setY(std::round(scenePoint.y() / grid) * grid);
    return scenePoint;
}
} // namespace

ShapeNote ShapeItem::note() const
{
    ShapeNote note;
    note.kind = m_kind;
    note.start = pos() + m_start;
    note.end = pos() + m_end;
    note.penWidth = m_penWidth;
    note.stroke = m_stroke;
    note.filled = m_filled;
    note.fill = m_fill;
    return note;
}

void ShapeItem::applyStyle(double penWidth, const QString& stroke, bool filled,
                           const QString& fill)
{
    m_penWidth = std::clamp(penWidth, 0.5, 20.0);
    m_stroke = stroke;
    m_filled = filled;
    m_fill = fill;
    update();
    notifyChanged();
}

QRectF ShapeItem::boundingRect() const
{
    QRectF box(m_start, m_end);
    box = box.normalized();
    // 线宽 + 选中时画在角上的手柄，都要留够余量
    const double pad = kHandleSize * 2.0 + std::max(kPenWidth, m_penWidth) * 2.0;
    return box.adjusted(-pad, -pad, pad, pad);
}

QPainterPath ShapeItem::shape() const
{
    QPainterPath path;
    if (m_kind == ShapeNote::Kind::Line) {
        // 直线要有一条「能点中」的宽带，否则只有精确落在线上才选得中
        QPainterPath line;
        line.moveTo(m_start);
        line.lineTo(m_end);
        QPainterPathStroker stroker;
        stroker.setWidth(8.0);
        return stroker.createStroke(line);
    }
    const QRectF box = QRectF(m_start, m_end).normalized();
    if (m_kind == ShapeNote::Kind::Circle)
        path.addEllipse(box);
    else
        path.addRect(box);
    QPainterPath stroked;
    QPainterPathStroker stroker;
    stroker.setWidth(8.0);
    stroked = stroker.createStroke(path);
    path.addPath(stroked);
    // 角上的手柄也要能点中
    for (const QPointF& handle : {m_start, m_end})
        path.addRect(QRectF(handle.x() - kGrabRadius, handle.y() - kGrabRadius,
                            kGrabRadius * 2.0, kGrabRadius * 2.0));
    // 默认的奇偶填充会把「矩形 + 角上的方形」重叠处算成外面 —— 角点正好是
    // 重叠区，于是拖角改大小在有些位置点不中。改成非零绕数，重叠仍算命中。
    path.setFillRule(Qt::WindingFill);
    return path;
}

void ShapeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget*)
{
    const bool selected = (option->state & QStyle::State_Selected) != 0;
    // 选中时描边用选中色（一眼看出选的是哪个），否则用用户设的颜色或主题色
    const QColor strokeColor = selected ? Theme::selected()
                                        : (m_stroke.isEmpty() ? Theme::symbol()
                                                              : QColor(m_stroke));
    const QColor color = strokeColor;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, m_penWidth, Qt::SolidLine);
    pen.setJoinStyle(Qt::MiterJoin);
    painter->setPen(pen);
    // 填充（直线没有填充）
    if (m_kind != ShapeNote::Kind::Line && m_filled) {
        const QColor c(m_fill.isEmpty() ? QStringLiteral("#dbeafe") : m_fill);
        painter->setBrush(c);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    if (m_kind == ShapeNote::Kind::Line) {
        painter->drawLine(m_start, m_end);
    } else if (m_kind == ShapeNote::Kind::Circle) {
        // 圆 / 椭圆：内接在拖出来的那个矩形里
        painter->drawEllipse(QRectF(m_start, m_end).normalized());
    } else {
        painter->drawRect(QRectF(m_start, m_end).normalized());
    }

    // 选中时在两个角上画手柄：拖它们就能改大小
    if (selected) {
        painter->setPen(QPen(color, 1.0));
        painter->setBrush(Theme::surface());
        for (const QPointF& handle : {m_start, m_end})
            painter->drawRect(QRectF(handle.x() - kHandleSize, handle.y() - kHandleSize,
                                     kHandleSize * 2.0, kHandleSize * 2.0));
        painter->setBrush(Qt::NoBrush);
    }
    painter->restore();
}

void ShapeItem::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    // 按在手柄上 → 改大小；按在别处 → 整体拖动（默认行为）
    Grab grab = Grab::None;
    if (isSelected()) {
        for (const auto& entry : {std::make_pair(Grab::Start, m_start),
                                  std::make_pair(Grab::End, m_end)}) {
            if (QLineF(entry.second, event->pos()).length() <= kGrabRadius) {
                grab = entry.first;
                break;
            }
        }
    }
    if (grab == Grab::None) {
        QGraphicsItem::mousePressEvent(event);
        return;
    }
    m_grab = grab;
    setSelected(true);
    event->accept();
}

void ShapeItem::mouseMoveEvent(QGraphicsSceneMouseEvent* event)
{
    if (m_grab == Grab::None) {
        QGraphicsItem::mouseMoveEvent(event);
        return;
    }

    // 端点按网格对齐；按住 Shift 时矩形 / 圆仍是正方形、直线仍走横或竖
    QPointF target = snappedScenePoint(event->scenePos()) - pos();
    const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;
    if (shift) {
        const QPointF fixed = m_grab == Grab::Start ? m_end : m_start;
        target = constrainShapeEnd(fixed, target, m_kind, true);
    }

    prepareGeometryChange();
    if (m_grab == Grab::Start)
        m_start = target;
    else
        m_end = target;
    update();
    notifyChanged();
    event->accept();
}

void ShapeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    if (m_grab == Grab::None) {
        QGraphicsItem::mouseReleaseEvent(event);
        return;
    }
    m_grab = Grab::None;
    if (m_resizeFinished)
        m_resizeFinished();
    event->accept();
}

void ShapeItem::hoverMoveEvent(QGraphicsSceneHoverEvent* event)
{
    bool onHandle = false;
    if (isSelected()) {
        for (const QPointF& handle : {m_start, m_end})
            if (QLineF(handle, event->pos()).length() <= kGrabRadius)
                onHandle = true;
    }
    // 正在用矩形 / 直线 / 圆 / 文本框工具时，光标要一直是十字 ——
    // 否则鼠标划过已有的图形就变回箭头，看着像工具被取消了
    auto* schematic = scene() ? qobject_cast<SchematicScene*>(scene()) : nullptr;
    if (schematic && schematic->drawingToolActive())
        setCursor(schematic->drawingToolCursor());
    else
        setCursor(onHandle ? Qt::SizeFDiagCursor : Qt::ArrowCursor);
    QGraphicsItem::hoverMoveEvent(event);
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    // 拖动时按网格取整，和元件摆放一致
    if (change == ItemPositionChange && scene()) {
        const double grid = std::max(1.0, Grid::size());
        QPointF pos = value.toPointF();
        pos.setX(std::round(pos.x() / grid) * grid);
        pos.setY(std::round(pos.y() / grid) * grid);
        return pos;
    }
    return QGraphicsItem::itemChange(change, value);
}

} // namespace csm
