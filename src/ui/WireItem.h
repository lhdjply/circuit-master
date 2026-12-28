#pragma once

#include <QGraphicsObject>
#include <QPainterPath>
#include <QSet>

namespace csm
{

/// 原理图导线（折线）。
class WireItem : public QGraphicsObject
{
    Q_OBJECT
  public:
    enum { Type = UserType + 101 };

    explicit WireItem(const QVector<QPointF> & points, QGraphicsItem * parent = nullptr);

    int type() const override
    {
      return Type;
    }

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget) override;

    const QVector<QPointF> & points() const
    {
      return m_points;
    }
    QVector<QPointF> scenePoints() const;
    void setPoints(const QVector<QPointF> & points);
    /// 用场景坐标设置顶点（内部换算到图元坐标）
    void setScenePoints(const QVector<QPointF> & points);
    /// 把斜段整理成直角拐点（拖元件带走端点后调用，保持横平竖直）
    void orthogonalize();
    /// 绕整条线的中心逆时针旋转 90°（直角会保持直角，但两端不再贴着原引脚）
    void rotateCcw();
    /// 绕指定场景坐标点逆时针旋转 90°（多选时几条线作为整体转）
    void rotateAbout(const QPointF & centre);

    /// 端点拖拽：抓取半径内的首个/末个顶点会被单独拖动，其余位置整体平移
    int draggedEndpoint() const
    {
      return m_dragIndex;
    }
    /// 点中时高亮的那一段（-1 表示整条高亮，例如框选）
    int activeSegment() const;
    /// 场景坐标下命中的线段 / 端点（供场景在 T 形接头处先切开再选中）
    int segmentAtScene(const QPointF & scenePos) const
    {
      return segmentAt(mapFromScene(scenePos));
    }
    int endpointAtScene(const QPointF & scenePos) const
    {
      return endpointAt(mapFromScene(scenePos));
    }
    /// T 形接头按下时切开的各段：不要被自动合并回一根线
    void setNoAutoMerge(bool on)
    {
      m_noAutoMerge = on;
    }
    bool noAutoMerge() const
    {
      return m_noAutoMerge;
    }
    /// T 形接头处的支路：记录支路端点与主线的连接点，拖动主线时据此调整支路长度
    void addBranchJoint(const QPointF & scenePoint);
    void replaceBranchJoint(const QPointF & oldPoint, const QPointF & newPoint);
    const QVector<QPointF> & branchJoints() const
    {
      return m_branchJoints;
    }
    /// 当前选中的线段下标集合；空集合表示整条线都算选中（框选 / 整条选中）
    QSet<int> selectedSegments() const
    {
      return m_selectedSegments;
    }
    /// 去掉选中的线段后剩下的折线（空集合表示整条线）
    QVector<QVector<QPointF>> remainingRuns() const;
    /// 选中的连续线段拼成的折线（空集合表示整条线）
    QVector<QVector<QPointF>> selectedRuns() const;
    /// 框选：把与 rect 相交的线段设为选中（用于只高亮框住的那几段）
    void selectSegmentsInRect(const QRectF & rect);

  signals:
    void wireChanged();

  protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant & value) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent * event) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent * event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent * event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent * event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent * event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent * event) override;

  private:
    /// 画图工具下导线也用工具的十字光标；选择模式下恢复默认
    void updateHoverCursor();
    void rebuild();
    /// 事件位置最靠近哪一段（返回该段起点下标，-1 表示不在线上）
    int segmentAt(const QPointF & itemPos) const;
    /// 事件位置落在哪个端点附近（0 = 首点，size-1 = 末点，-1 = 都不是）
    int endpointAt(const QPointF & itemPos) const;
    /// 收集接在这根线上、拖动时要跟着走的其它导线顶点（T 形接头）
    void collectFollowers();
    void applyFollowers(const QPointF & delta);
    void releaseFollowers();
    void updateTjunctionBranchesLive();

    QVector<QPointF> m_points;
    QPainterPath m_path;
    QRectF m_bounds;
    bool m_hover = false;
    int m_dragIndex = -1;    // 正在拖的端点下标，-1 表示整体移动
    int m_hoverIndex = -1;   // 鼠标悬停的端点，用于画抓手
    QPointF m_pressLocal;      // 最近一次按下的位置（图元坐标），按需换算成线段下标
    bool m_hasPress = false;
    QSet<int> m_selectedSegments;   // 选中的线段；空 = 整条线
    bool m_noAutoMerge = false;     // 按下切开后保留独立，不再自动合并
    QVector<QPointF> m_branchJoints; // 支路与主线相接的 T 形接头点
    bool m_ctrlClick = false;       // 这次按下是 Ctrl+点线段（只选不拖）
    bool m_stepDrag = false;        // 拖动带一个引脚端点的线段：在抓取点折出直角
    int m_stepSegment = -1;         // 正在做台阶的线段下标
    int m_stepPinned = -1;          // 该线段接在引脚上的端点下标
    /// 把 segments 里连续的线段拼成折线（空集合返回整条线）
    QVector<QVector<QPointF>> runsForSegments(const QSet<int> & segments) const;
    QPointF m_dragStartPos;  // 按下时的场景坐标，用来区分点击与拖拽
    bool m_bodyDrag = false;      // 正在整体拖动（只动没有连到引脚的顶点）
    QPointF m_bodyStart;          // 整体拖动起点（场景坐标）
    QVector<QPointF> m_bodyOrigin;  // 整体拖动开始时的顶点快照
    QVector<QPointF> m_dragOrigin;  // 端点拖动开始时的顶点快照
    QVector<int> m_freeIndices;    // 整体拖动时允许移动的顶点下标
    bool m_spanRoute = false;      // 两端都钉在引脚上：按直角走线在中间撑开一段
    /// 桥接支路拖动：竖直小段两端都搭在别的导线上，平移这一段并让上下水平干线伸缩合并。
    int m_bridgeSegment = -1;      // 正在桥接拖动的段下标；-1 = 未启用
    struct BridgeEnd {
      double y = 0.0;
      QVector<double> anchors;     // 该水平层级上必须保留连接的 x（引脚 / 外部导线顶点 / 远端）
      QVector<WireItem *> group;   // 该层级参与合并的纯水平导线（移动后只剩一条）
    };
    BridgeEnd m_bridgeTop, m_bridgeBottom;
    /// 接在这根线上的其它导线：整体平移时让它们的连接点跟着走
    struct FollowWire {
      WireItem * wire = nullptr;
      QVector<QPointF> originalPoints;
      QVector<QPair<int, QPointF>> followed;
    };
    QVector<FollowWire> m_followers;
    bool m_followersApplied = false;
};

} // namespace csm
