#pragma once

#include <QGraphicsObject>
#include <QPainterPath>
#include <QPointer>
#include <QSet>

namespace csm
{

class SchematicScene;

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
      return m_plan.mode == DragPlan::Mode::Endpoint ? m_plan.endpoint : -1;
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
    /// 拖动中几何变了：让场景重算交点圆点并刷新画面
    void notifyDragGeometryChanged();
    /// 按下时一次算好这次拖动的模式与锚点 / 滑轨（返回 false = 没有可拖的东西，交给基类）
    bool planDrag(SchematicScene * sc, const QVector<QPointF> & scenePts);
    /// 按计划执行一次移动（delta 已吸附网格并做了方向约束）
    void applyDrag(const QPointF & delta);
    /// 把事件位置换算成吸附网格后的位移（多段线按段方向约束）
    QPointF dragDelta(const QPointF & scenePos) const;
    void applyEndpointDrag(const QPointF & scenePos);
    void applyBridgeDrag(const QPointF & delta);
    void applyStepDrag(const QPointF & delta);
    void applySpanDrag(const QPointF & delta);
    void applyFreeDrag(const QPointF & delta);
    /// 这次拖动有没有改过顶点
    bool dragMoved() const;
    /// 把当前顶点规整成横平竖直并去掉重复点
    void normalizePoints();
    /// 把 segments 里连续的线段拼成折线（空集合返回整条线）
    QVector<QVector<QPointF>> runsForSegments(const QSet<int> & segments) const;

    QVector<QPointF> m_points;
    QPainterPath m_path;
    QRectF m_bounds;
    bool m_hover = false;
    int m_hoverIndex = -1;   // 鼠标悬停的端点，用于画抓手
    QPointF m_pressLocal;      // 最近一次按下的位置（图元坐标），按需换算成线段下标
    bool m_hasPress = false;
    QSet<int> m_selectedSegments;   // 选中的线段；空 = 整条线
    bool m_noAutoMerge = false;     // 按下切开后保留独立，不再自动合并
    QVector<QPointF> m_branchJoints; // 支路与主线相接的 T 形接头点
    bool m_ctrlClick = false;       // 这次按下是 Ctrl+点线段（只选不拖）

    /// 桥接支路拖动的一个水平层级：必须保留连接的 x 锚点 + 参与合并的水平导线
    struct BridgeEnd {
      double y = 0.0;
      QVector<double> anchors;     // 该水平层级上必须保留连接的 x（引脚 / 外部导线顶点 / 远端）
      QVector<WireItem *> group;   // 该层级参与合并的纯水平导线（移动后只剩一条）
    };
    /// 一次拖动的「计划」：按下时算好模式 + 锚点 / 滑轨，移动与松开只按计划执行。
    struct DragPlan {
      enum class Mode {
        None,
        Endpoint, // 拖一个端点（可以主动拖开与引脚的连接）
        Free,     // 整体拖动：只动没接引脚的顶点；整根平移时带动接在它上面的导线
        Step,     // 单段、只有一端固定：在固定端折直角台阶（固定端搭在导线上时沿导线滑）
        Span,     // 整根两点线两端都固定：按直角在中间撑开一段
        Bridge,   // 两端都接在导线上的竖段：平移该段，上下水平干线伸缩合并
      };
      Mode mode = Mode::None;
      int endpoint = -1;         // Endpoint：被拖的端点下标
      int segment = -1;          // Step / Bridge：被拖的段下标
      int pinned = -1;           // Step：固定端下标
      QVector<int> freeIndices;  // Free：可以移动的顶点下标
      /// Free：搭在别的导线 T 形接头上的顶点（下标, 那根导线是否竖直）。
      /// 这种顶点只能沿那根导线滑动，不能横向拖开，否则接头会断开。
      QVector<QPair<int, bool>> freeRails;
      /// Step 的自由端 / Endpoint 的端点搭在别的导线的 T 形接头上时（只能沿那根
      /// 导线滑动）。按下时记下，拖动中接头跟着端点移动也不会丢。
      bool freeRail = false;
      bool freeRailVertical = false;
      QPointF startScene;        // 按下时的场景坐标（位移基准）
      QVector<QPointF> origin;   // 按下时的顶点快照（图元坐标）
      /// Step：固定端搭着的垂直导线，以及它按下时的形状。每次移动都从这份
      /// 原始形状重算，免得同一次拖动里先收短再移回去时固定端已经不在导线上了。
      QPointer<WireItem> rail;
      QVector<QPointF> railOrigin;
      BridgeEnd top, bottom;     // Bridge：上下两个水平层级
    };
    DragPlan m_plan;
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
