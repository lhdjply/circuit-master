#include <QKeySequence>
#pragma once

#include "core/Component.h"

#include <QGraphicsView>

class QMenu;
#include <QPointF>
#include <QVector>

class QGraphicsPathItem;
class QGraphicsTextItem;
class QLineEdit;
class QResizeEvent;
class QToolButton;
class QWidget;

namespace csm
{

class SchematicScene;
class ComponentItem;
class ShapeItem;

/// 原理图视图：工具切换、连线交互、缩放与平移。
class SchematicView : public QGraphicsView
{
    Q_OBJECT
  public:
    enum class Tool { Select, Wire, Rect, Line, Circle, Text, PlaceGround, PlaceNetLabel };

    explicit SchematicView(SchematicScene * scene, QWidget * parent = nullptr);

    void setTool(Tool tool);
    /// 提示文字里的按键取自真实快捷键 —— 用户改过设置后要跟着变
    void setKeyHints(const QString & rotate, const QString & run);
    /// 右键菜单里显示的翻转快捷键文本（跟随设置里的改键更新；菜单项自身不响应按键）
    void setFlipShortcuts(const QKeySequence & horizontal, const QKeySequence & vertical);
    /// 右下角缩放 HUD 的 tooltip 里也要带当前快捷键
    void setZoomKeyHints(const QString & zoomIn, const QString & zoomOut);
    /// 由主窗口在实时仿真启停时同步：决定点击开关是「拨动」还是「选中」
    void setLiveRunning(bool running)
    {
      m_liveRunning = running;
    }
    bool liveRunning() const
    {
      return m_liveRunning;
    }
    /// 用户是否已经在画布上主动交互过（按鼠标 / 滚轮 / 按键）。
    /// 启动期延迟自动适应图纸的回调据此判断：用户已经动手了就绝不再抢视口缩放。
    bool hasUserInteracted() const
    {
      return m_userInteracted;
    }
    Tool tool() const
    {
      return m_tool;
    }
    /// 当前工具该用的光标。元件 / 标注悬停时也要用它 ——
    /// 画图工具下必须一直是十字，不能被悬停光标顶掉
    QCursor toolCursor() const;
    bool eventFilter(QObject * watched, QEvent * event) override;
    /// 按最近一次画布内鼠标位置重新落实工具/悬停光标（消除 QGraphicsView 延后 hover
    /// 派发 unsetCursor 时把光标恢复成默认箭头的竞态）
    void enforceHoverCursor();

    void zoomBy(double factor);
    void zoomFit();
    /// 适应图纸：把整张纸（页面设置里的纸张）铺满视图
    void zoomFitPage();
    /// 切主题后重新给画布右下角的悬浮按钮上色（图标按主题渲染）
    void refreshHudIcons();
    /// 拼出右键菜单（不弹出）。抽出来是为了能测：菜单里该有哪些项，
    /// 靠模态 exec 是测不到的
    QMenu * buildContextMenu(const QPoint & pos);
    void rotateSelection();
    void flipHorizontalSelection();
    void flipVerticalSelection();
    void deleteSelection();
    void cancelWire();
    /// 结束正在画的那条线：已经有两段以上就保留（和右键一样），否则直接丢掉。
    /// Esc 退出布线时用它 —— 只退出工具，不该把画好的线一起扔掉。
    void finishWireKeepingPoints();
    /// 放弃正在画的矩形 / 直线（预览图元一并删掉）
    void cancelShape();
    /// 当前是不是在画标注（矩形框 / 直线 / 圆形）
    bool isShapeTool() const;
    /// 进入「放置文本框」状态：一个半透明的文本框跟着光标走，左键落下
    void startTextPlacement();
    /// 收起随光标走的文本框
    void cancelTextPlacement();
    /// pos（控件坐标）下面有没有元件
    ComponentItem * componentAt(const QPoint & pos) const;
    /// scenePos 是不是落在元件引脚上；是的话把引脚位置写进 out
    bool pinNear(const QPointF & scenePos, QPointF * out = nullptr) const;

  signals:
    void scenePositionChanged(const QPointF & pos);
    void hintChanged(const QString & hint);
    void componentPlaced(ComponentItem * item);
    void scaleChanged(double scale);
    void toolChanged();
    void componentEditRequested(ComponentItem * item);
    /// 右键菜单里选了「页面设置」：由主窗口弹对话框并写回场景
    void pageSetupRequested();
    /// 仿真运行中点了一下开关：由上层决定怎么改电路
    void switchToggled(ComponentItem * item);
    /// 仿真运行中按住 / 松开按钮开关
    void pushButtonPressed(ComponentItem * item);
    void pushButtonReleased(ComponentItem * item);

  protected:
    void mousePressEvent(QMouseEvent * event) override;
    void mouseMoveEvent(QMouseEvent * event) override;
    void mouseReleaseEvent(QMouseEvent * event) override;
    void mouseDoubleClickEvent(QMouseEvent * event) override;
    void wheelEvent(QWheelEvent * event) override;
    void keyPressEvent(QKeyEvent * event) override;
    void contextMenuEvent(QContextMenuEvent * event) override;
    /// 在 pos（控件坐标）处弹出右键菜单：右键没拖动时也算一次普通点击
    void showContextMenuAt(const QPoint & pos);
    void dragEnterEvent(QDragEnterEvent * event) override;
    void dragMoveEvent(QDragMoveEvent * event) override;
    void dropEvent(QDropEvent * event) override;
    void resizeEvent(QResizeEvent * event) override;
    void drawForeground(QPainter * painter, const QRectF & rect) override;

  private:
    void startWire(const QPointF & scenePos);
    void addWirePoint(const QPointF & scenePos);
    void updatePreview(const QPointF & scenePos);
    void finishWire();
    /// 收掉画线时的两件临时图元（实线的已落段 + 虚线的橡皮筋）
    void clearWirePreview();
    void updateCursorAndHint();
    /// 画布右下角的悬浮缩放控件
    void layoutHud();
    void updateZoomHud();
    /// 把悬浮条里输入的百分比应用到视图
    void applyHudZoom();

    SchematicScene * m_scene = nullptr;
    Tool m_tool = Tool::Select;
    QString m_rotateKey;   // 旋转的按键文本，如「空格」
    QKeySequence m_flipHSeq = QKeySequence(Qt::Key_X);
    QKeySequence m_flipVSeq = QKeySequence(Qt::Key_Y);
    QString m_runKey;      // 运行仿真的按键文本，如「F5」
    /// 实时仿真是否在跑。跑的时候左键点开关就是拨动它，不进入拖动
    bool m_liveRunning = false;
    bool m_userInteracted = false;
    /// 当前被按住的那个按钮开关（松开时用来还原）；同时只会有一个
    ComponentItem * m_pressedButton = nullptr;

    /// 正在画的矩形 / 直线：起点 + 预览图元（松开鼠标才真正落进场景）
    /// 这一次右键已经被工具消费掉了（取消画标注 / 结束连线），
    /// 随后到达的 contextMenuEvent 不要再弹菜单
    bool m_suppressContextMenu = false;
    /// 框选：按下 / 松开时的场景坐标，用来判断哪些导线线段被框住
    QPointF m_rubberStart;
    bool m_rubberActive = false;
    QPointF m_shapeStart;
    ShapeItem * m_shapePreview = nullptr;
    /// 跟着光标走的文本框预览（左键落下才真正创建）。
    /// 用普通的 QGraphicsTextItem 而不是 TextItem —— 后者算「图纸上的标注」，
    /// 预览不该出现在 toCircuit() / 存盘 / 选中计数里。
    QGraphicsTextItem * m_textPreview = nullptr;
    QWidget * m_hudZoom = nullptr;
    QLineEdit * m_hudZoomEdit = nullptr;
    QToolButton * m_hudZoomOut = nullptr;
    QToolButton * m_hudZoomIn = nullptr;
    QPointF m_lastCursorScenePos;
    QPoint m_lastCursorViewPos{0, 0};
    bool m_hasCursorViewPos = false;
    bool m_enforcingCursor = false;
    bool m_cursorCheckScheduled = false;
    QVector<QPointF> m_wirePoints;
    /// 已经落下的那几段：实线（点了左键就该看到确定的线）
    QGraphicsPathItem * m_wirePlaced = nullptr;
    /// 从最后一个落点到光标的橡皮筋：虚线
    QGraphicsPathItem * m_preview = nullptr;
    /// 这一段的拐角选哪一边：0 = 还没定、1 = 先横后竖（拐角在右上）、2 = 先竖后横（左下）。
    /// 定下来就一直保持，只有光标和落点「对齐」（某条腿长度归零）时才重新认方向 ——
    /// 所以往下滑过去再往右拐，拐角会留在左下，不会跟着最后一段乱翻。
    int m_wireElbow = 0;

    bool m_panning = false;
    QPoint m_panStart;
    /// 正在拖动的是哪个键（中键 / 右键）
    Qt::MouseButton m_panButton = Qt::NoButton;
    /// 右键按下时的位置与「是否真的拖动过」：没拖动就当成普通右键菜单
    QPoint m_rightPressPos;
    bool m_rightMoved = false;
    /// 右键按下时如果先来了 contextMenuEvent，先记下位置，松手时再弹
    QPoint m_pendingMenuPos;
    bool m_menuPending = false;
};

} // namespace csm
