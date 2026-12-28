#pragma once

#include "core/Circuit.h"
#include "core/PageSetup.h"
#include "ui/SchematicClipboard.h"

#include <QGraphicsScene>
#include <QPointer>

#include <memory>

namespace csm
{

class ComponentItem;
class WireItem;
class TextItem;
class ShapeItem;

/// 原理图画布：负责图元管理、网格、连接点（junction）标记与电路模型导出。
class SchematicScene : public QGraphicsScene
{
    Q_OBJECT
  public:
    explicit SchematicScene(QObject * parent = nullptr);

    void clearAll();
    void load(const Circuit & circuit);
    Circuit toCircuit() const;
    /// 图纸上什么都没画（元件、导线、文字、图形都没有）
    bool isEmptyDocument() const;

    ComponentItem * addComponent(const Component & component);
    /// 重新计算每个测量探针贴在哪个导线上、读哪个元件的电流。
    /// 放元件、拖元件、改导线之后都要调（场景自己会在这些时机调用）。
    void updateProbeAttachments();
    /// 鼠标一次移动会同步推动多个选中元件：用批次把它们的导线跟随合并成一次位移，
    /// 避免共享的导线锚点被每个选中元件各加一遍 delta。
    void beginDragWireBatch();
    void endDragWireBatch();
    /// 桥接支路水平拖动：把某一水平层级上参与合并的纯水平导线合并成一条覆盖 [lo,hi] 的
    /// 水平干线（必要时新建），返回合并后的那一条。被拖的竖支路（vertical）不参与合并。
    WireItem * setBridgeTrunk(double y, double lo, double hi,
                              const QVector<WireItem *> & candidates, WireItem * vertical);
    /// 拖动过程中即时调整 T 形支路长度、重算交点圆点并刷新画面（「拖动中刷新」入口）。
    /// 不触发 circuitChanged：拖动中不发信号，松手才记一次编辑。
    void refreshWireDrag();
    /// 松手收尾：把这次拖动后的合并 / 重叠裁剪立刻做掉（「松手合并」入口）。
    /// 桥接拖动（collinearOnly）只做共线去重，不把竖段与水平干线拼成混合折线。
    void finishWireDrag(WireItem * wire, bool collinearOnly);
    /// 某根导线延长 / 移动后，把它周围与它共线重叠的其它导线裁剪掉（「重叠裁剪」入口）
    void trimWiresOverlapping(WireItem * wire);
    /// 拖动元件前锁定「哪些导线顶点跟着走」：只在真正接着引脚的那些顶点上生效，
    /// 拖动过程中经过的其它导线不会被顺手牵走。
    QVector<QPointF> m_dragAnchors;   // 本次拖动要带着走的导线顶点
    bool m_dragActive = false;        // 是否处在一次用户拖动中
    bool m_dragPrepared = false;      // 本次拖动是否已经把导线支路切成顶点
    int m_dragWireBatchDepth = 0;     // 鼠标多选移动批次嵌套深度（>0 时暂存导线位移）
    bool m_dragBatchDirty = false;    // 当前批次是否有待应用的导线位移
    QPointF m_dragBatchDelta;         // 当前批次的鼠标位移（整组元件共用一份）
    QVector<QPointer<WireItem>> m_dragMovedWires; // 拖动中改过几何的导线，松手后合并重叠

    /// 拖动开始时「两个引脚正好贴在一起」的连接。原本没有导线，元件被拖走之后
    /// 需要补一根线，否则连接就悄悄断了。
    struct PinLink {
      ComponentItem * item = nullptr;
      int pinIndex = 0;
      QPointF other;            // 连接对端的位置（引脚或导线分支点，拖动期间不动）
      WireItem * wire = nullptr; // 拖动过程中补出来的线（还没补就是空）
    };
    QVector<PinLink> m_dragPinLinks;
    /// 拖动过程中实时维护补出来的线：拉开就出现并跟着走，挪回去就收掉
    void updatePinLinks();
    /// 拖动结束：留住补出来的线并记一次撤销
    void finishPinLinks();
    /// 两个点之间是否已经有导线连着
    bool hasWireBetween(const QPointF & a, const QPointF & b) const;
    /// 删掉「缩成一个点」的导线：元件被拖回原位时，补出来的线会缩掉，
    /// 留下一个零长度的残骸会画成一个孤立的小圆点（看着像多出来的交点）
    void removeCollapsedWires();
    void moveAttachedWireVertices(QVector<QPointF> & anchors, const QPointF & delta);
    void beginComponentDrag();
    void endComponentDrag();
    ComponentItem * placeComponent(ComponentType type, const QPointF & pos);
    /// 在 pos 处放一个文字标注（左上角对齐到网格），返回新图元
    TextItem * addText(const QPointF & pos, const QString & text = QString());
    /// 按一份完整的文字数据建图元（载入 / 粘贴用，带字体与颜色）
    TextItem * addText(const TextNote & note);
    QVector<TextItem *> textItems() const;
    /// 画一个图形标注（矩形框 / 直线），两端都对齐到网格
    ShapeItem * addShape(ShapeNote::Kind kind, const QPointF & start, const QPointF & end);
    /// 按一份完整的标注数据建图元（载入 / 粘贴用，带外观）
    ShapeItem * addShape(const ShapeNote & note);
    QVector<ShapeItem *> shapeItems() const;
    WireItem * addWire(const QVector<QPointF> & points);

    QString nextRefdes(ComponentType type) const;
    QVector<ComponentItem *> componentItems() const;
    /// 当前选中的元件（按图元顺序，不含导线）
    QVector<ComponentItem *> selectedComponents() const;
    QVector<WireItem *> wireItems() const;

    /// 对齐方式：多条选中元件按符号本体的外框对齐
    enum class AlignMode { Left, CenterH, Right, Top, CenterV, Bottom };
    /// 把选中的元件对齐（至少 2 个）。位移会被 10 px 网格吸附，
    /// 所以同尺寸的元件能完全对齐，尺寸不同时最多差半个网格
    /// 参与「对齐 / 分布」的对象个数：元件、图形标注、文本框都算
    int arrangeableSelectionCount() const;
    void alignSelection(AlignMode mode);
    /// 等距分布：首尾不动，中间的按中心线平均分开（至少 3 个）
    void distributeSelection(Qt::Orientation orientation);

    void deleteSelection();
    void commitEdit();
    /// 把所有导线顶点吸到 10 px 网格（修早期版本粘贴留下的歪线）
    void snapWiresToGrid();
    /// 在指定点把交叉的导线切成一个连接点（画交点用）；返回是否有改动
    bool connectWiresAt(const QPointF & pos);
    /// 该点是否是导线交叉（可以打交点）
    bool hasCrossingAt(const QPointF & pos) const;
    /// 当前画出的交点（测试与导出用）
    QVector<QPointF> junctions() const
    {
      return m_junctions;
    }
    /// 画线时用：新画的线如果和已有导线共线且首尾相接，就并成一条。
    /// 只作用于刚画出来的这根线 —— 已经存在工程里的独立导线不会被改变。
    void mergeWireWithNeighbors(WireItem * wire,
                                QVector<WireItem *> * followUpOut = nullptr);
    void copySelection();
    /// 剪切：先复制再删除选中项
    void cutSelection();
    void pasteClipboard();
    /// 主窗口把同一份剪贴板交给每个标签页，复制内容就能跨标签页粘贴
    void setClipboard(std::shared_ptr<SchematicClipboard> clipboard);
    /// 记录鼠标在画布上的场景坐标，粘贴时把内容放到这里
    void setCursorScenePos(const QPointF & pos)
    {
      m_cursorScenePos = pos;
      m_hasCursorPos = true;
    }
    QPointF cursorScenePos() const
    {
      return m_cursorScenePos;
    }
    bool hasClipboard() const;
    void refresh();

    void setShowGrid(bool show);
    bool showGrid() const
    {
      return m_showGrid;
    }

    /// 图纸（纸张大小与方向）：画布范围就是这张纸，纸外不画网格
    void setPageSetup(const PageSetup & page);
    /// 打印 / 导出时置真：纸画成纯白，而不是跟着主题走（深色主题下否则是深色纸）
    void setPrintMode(bool on)
    {
      m_printMode = on;
    }

    /// 当前是不是「画东西」的工具（矩形 / 直线 / 圆 / 文本框 / 导线）。
    /// 这类工具下光标要一直是十字，不能被元件 / 标注的悬停光标抢走。
    bool drawingToolActive() const;
    /// 画图工具下的光标（十字 / 文本 I 形）；没有视图或处于选择工具时返回空光标
    QCursor drawingToolCursor() const;
    /// 画布范围 = 纸张 ∪ 内容：默认纸是 A4，比纸大的图仍然能滚到、能编辑
    void updateCanvasRect();
    const PageSetup & pageSetup() const
    {
      return m_page;
    }

    QPointF snap(const QPointF & point) const;
    QPointF snapToPin(const QPointF & point, double tolerance = 12.0) const;
    /// 这个点是否正好落在某个元件的引脚上（画线点到引脚就算接完这一笔）
    bool isPinPoint(const QPointF & point, double tolerance = 0.5) const;
    /// 这个点是否落在已有导线上（顶点或某段中间）——画线点到它也算接完这一笔
    bool isWirePoint(const QPointF & point, double tolerance = 0.5,
                     const WireItem * exclude = nullptr) const;
    /// 元件移动后，把连在它引脚上的导线顶点一起带过去
    void followComponent(ComponentItem * item, const QPointF & delta);

  signals:
    void circuitChanged();
    void editCommitted();
    void editRequested(ComponentItem * item);

  protected:
    void drawBackground(QPainter * painter, const QRectF & rect) override;
    void drawForeground(QPainter * painter, const QRectF & rect) override;
    void mousePressEvent(QGraphicsSceneMouseEvent * event) override;

  private:
    /// 只建图元、不发信号、不清理：给导线规范化时批量重建用
    WireItem * addWireRaw(const QVector<QPointF> & points);
    /// 给导线接上信号：几何改动后顺带做一次合并（合并推迟到事件循环，避免删掉正在发信号的对象）
    void hookWire(WireItem * item);
    /// 只把共线重叠的纯水平 / 纯竖导线合并（不拼成折线）
    void mergePureCollinearDuplicates();
    /// 把 wireChanged 之后排队的「合并共线相接导线」立刻做完（记录撤销历史前调用，
    /// 这样一次拖动 + 随后的自动合并只记成一步历史）
    void flushPendingWireMerges();
    /// 删除导线后：重新判定哪些线头还需要保持切开，并把不再有分支的共线相接导线并回一条
    void mergeCollinearAfterDelete();
    /// 在 point 处把导线切成两段（point 落在段中间时先插入顶点）
    bool splitWireAt(WireItem * wire, const QPointF & point);
    /// 在多个连接点处把一根导线切成多段
    void splitWireAtJunctions(WireItem * wire, const QVector<QPointF> & joints,
                              const QPointF & delta, bool keepSeparate = false);
    /// 载入/粘贴后，把已经在 T 形接头处切开的各段标记为不自动合并
    void protectSplitJunctions();
    /// 主线拖动后，把支路端点调整到最高/最左（或最低/最右）的主线连接点
    void adjustTjunctionBranches(bool live = false);
    /// 拖动端点前，把导线内部还挂着的支路连接点切成顶点
    void prepareDragWires(const QPointF & delta);
    /// 同步合并一根导线及其后续需要继续合并的线段（拖动松手时用）
    void mergeWireWithNeighborsNow(WireItem * wire);
    /// 拖动过程中把本次改过几何的导线即时合并
    void mergeDragWires();
    /// 引脚正好落在某段中间时，给导线补一个顶点，并把该点加进 anchors
    void ensurePinVertices(const QVector<QPointF> & pins, QVector<QPointF> & anchors);
    /// 这根导线的每一段是否都已被别的导线共线覆盖（整根是重复线）
    bool isWireFullyCovered(const WireItem * wire) const;
    /// 别的导线与线段 a-b 共线重叠的参数区间（t 从 a 到 b，0..1）
    QVector<QPair<double, double>> collinearCoverage(const QPointF & a, const QPointF & b,
                                                     const WireItem * self) const;
    /// 把被别的导线共线覆盖的部分从这根线上剪掉；返回是否有改动
    bool trimWireOverlaps(WireItem * wire, QVector<WireItem *> * followUpOut = nullptr);
    void recomputeJunctions();
    QVector<QPointF> m_junctions;
    std::shared_ptr<SchematicClipboard> m_clipboard;
    QPointF m_cursorScenePos;   // 最近的鼠标位置，粘贴时作为落点
    bool m_hasCursorPos = false;
    bool m_geometryDirty = false;  // 导线几何被改过，commitEdit 时值得整理一次
    bool m_collinearOnlyMerge = false; // 下一次导线整理只做共线去重（桥接拖动松手）
    QVector<QPointer<WireItem>> m_pendingWireMerges; // 等事件循环做的导线合并
    bool m_showGrid = true;
    bool m_printMode = false;
    PageSetup m_page;
};

} // namespace csm
