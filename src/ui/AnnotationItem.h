#pragma once

// ---------------------------------------------------------------------------
//  图纸上的标注：文本框与图形（矩形框 / 直线）
//
//  它们都不是元件：没有引脚、不进网表，只是画在图纸上的字和线。都能选中、
//  拖动（按网格对齐）、复制粘贴，并随文件保存。
// ---------------------------------------------------------------------------

#include "core/Circuit.h"

#include <QGraphicsItem>

#include <functional>
#include <QGraphicsTextItem>

namespace csm
{

// ------------------------------------------------------------------ 文本框

class TextItem : public QGraphicsTextItem
{
    Q_OBJECT

  public:
    enum { Type = UserType + 4 };

    explicit TextItem(const QString & text = QString(), QGraphicsItem * parent = nullptr);

    int type() const override
    {
      return Type;
    }

    /// 是否正在就地编辑（编辑时拖动要禁用，否则选不中文字）
    bool editing() const
    {
      return m_editing;
    }
    void beginEditing();
    void endEditing();

    /// 应用字体族 / 字号 / 颜色（空字符串与 0 表示跟随默认）
    void applyStyle(const QString & family, double pointSize, const QString & color);

    /// 逆时针旋转 90°（绕自身中心，位置不动）
    void rotateCcw();
    /// 绕指定场景坐标点逆时针旋转 90°（多选时作为一个整体转）
    void rotateAbout(const QPointF & centre);
    /// 当前旋转角度（度，0/90/180/270）
    int rotationAngle() const
    {
      return m_rotation;
    }
    void setRotationAngle(int degrees);

  signals:
    /// 编辑结束（双击进来改完、失焦或按 Esc）
    void editingFinished();
    /// 拖动结束
    void moved();

  protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant & value) override;
    void paint(QPainter * painter, const QStyleOptionGraphicsItem * option,
               QWidget * widget) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event) override;
    void focusOutEvent(QFocusEvent * event) override;
    void keyPressEvent(QKeyEvent * event) override;

  private:
    /// 绕自身中心旋转：中心跟着内容尺寸变，每次改文字都要重算
    void updateRotationOrigin();

    bool m_editing = false;
    int m_rotation = 0;
};

// ------------------------------------------------------- 图形（矩形 / 直线）

/// 按住 Shift 时的约束：矩形 / 圆变成正方形（圆就成正圆），直线只走横或竖。
/// 画的时候和拖动改大小时共用同一份规则。
QPointF constrainShapeEnd(const QPointF & start, const QPointF & end, ShapeNote::Kind kind,
                          bool shift);

class ShapeItem : public QGraphicsItem
{
  public:
    enum { Type = UserType + 5 };

    ShapeItem(ShapeNote::Kind kind, const QPointF & start, const QPointF & end,
              QGraphicsItem * parent = nullptr);

    int type() const override
    {
      return Type;
    }

    ShapeNote::Kind kind() const
    {
      return m_kind;
    }
    QPointF startPoint() const
    {
      return m_start;
    }
    QPointF endPoint() const
    {
      return m_end;
    }
    /// 改终点（拖动画线时用）
    void setEndPoint(const QPointF & end);
    ShapeNote note() const;

    /// 逆时针旋转 90°：两个端点绕自身中心转（单个图形时的行为）
    void rotateCcw();
    /// 绕指定场景坐标点逆时针旋转 90°（多选时几个图形作为整体转）
    void rotateAbout(const QPointF & centre);
    /// 应用一份样式（线宽 / 描边色 / 填充 / 填充色）
    void applyStyle(double penWidth, const QString & stroke, bool filled, const QString & fill);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter * painter, const QStyleOptionGraphicsItem * option,
               QWidget * widget) override;

    /// 尺寸变了（拖动过程中也会调，用来让场景标脏）
    void setChangedHandler(std::function<void()> handler)
    {
      m_changed = std::move(handler);
    }
    /// 一次拖动结束：记历史
    void setResizeFinishedHandler(std::function<void()> handler)
    {
      m_resizeFinished = std::move(handler);
    }

  protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant & value) override;
    void mousePressEvent(QGraphicsSceneMouseEvent * event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent * event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent * event) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent * event) override;

  private:
    enum class Grab { None, Start, End };
    void notifyChanged();

    ShapeNote::Kind m_kind;
    QPointF m_start;
    QPointF m_end;
    Grab m_grab = Grab::None;
    // 用回调而不是信号：ShapeItem 继承 QGraphicsItem 就够了，再继承 QObject 会让
    // moc 报「实现了 QGraphicsItem 却没写 Q_INTERFACES」的警告，而 QGraphicsItem
    // 不是 Q_INTERFACES 能用的接口
    std::function<void()> m_changed;
    std::function<void()> m_resizeFinished;
    double m_penWidth = 2.0;
    QString m_stroke;   // 空 = 跟随主题
    bool m_filled = false;
    QString m_fill = QStringLiteral("#dbeafe");
};

} // namespace csm
