#include "ui/DockWidgets.h"

#include "ui/Theme.h"

#include <QAbstractItemView>
#include <QDrag>
#include <QHBoxLayout>
#include <QListWidget>
#include <QLabel>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QVBoxLayout>

namespace csm
{

namespace
{

constexpr char kComponentMimeType[] = "application/x-csm-component";
constexpr char kCustomComponentMimeType[] = "application/x-csm-custom-component";

QByteArray componentMimeData(const QListWidgetItem * item)
{
  return QStringLiteral("%1:%2:%3:%4:%5")
         .arg(item->data(Qt::UserRole).toInt())
         .arg(item->data(Qt::UserRole + 1).toInt())
         .arg(item->data(Qt::UserRole + 2).toInt())
         .arg(item->data(Qt::UserRole + 3).toInt())
         .arg(item->data(Qt::UserRole + 4).toInt())
         .toUtf8();
}

class ComponentLibrary : public QListWidget
{
  public:
    explicit ComponentLibrary(QWidget * parent = nullptr)
      : QListWidget(parent)
    {
      setDragEnabled(true);
      setDragDropMode(QAbstractItemView::DragOnly);
      setDefaultDropAction(Qt::CopyAction);
    }

  protected:
    void resizeEvent(QResizeEvent * event) override
    {
      QListWidget::resizeEvent(event);
      updateResponsiveLayout();
    }

    QMimeData * mimeData(const QList<QListWidgetItem *> & items) const override
    {
      if(items.isEmpty())
        return nullptr;
      auto * mime = new QMimeData;
      const QString custom = items.first()->data(Qt::UserRole + 5).toString();
      if(!custom.isEmpty()) {
        mime->setData(QLatin1String(kCustomComponentMimeType), custom.toUtf8());
        return mime;
      }
      mime->setData(QLatin1String(kComponentMimeType), componentMimeData(items.first()));
      return mime;
    }

    /// 只把元件图标作为拖影，避免把列表项的选中背景一起拖出来。
    void startDrag(Qt::DropActions supportedActions) override
    {
      Q_UNUSED(supportedActions);

      QListWidgetItem * item = currentItem();
      if(!item)
        return;

      auto * mime = new QMimeData;
      mime->setData(QLatin1String(kComponentMimeType), componentMimeData(item));

      const qreal ratio = devicePixelRatioF();
      const QSize logical(72, 48);
      QPixmap pixmap(QSize(int(logical.width() * ratio), int(logical.height() * ratio)));
      pixmap.setDevicePixelRatio(ratio);
      pixmap.fill(Qt::transparent);

      QPainter painter(&pixmap);
      painter.setRenderHint(QPainter::Antialiasing, true);
      item->icon().paint(&painter, QRect(QPoint(0, 0), logical), Qt::AlignCenter);
      painter.end();

      auto * drag = new QDrag(this);
      drag->setMimeData(mime);
      drag->setPixmap(pixmap);
      drag->setHotSpot(QPoint(logical.width() / 2, logical.height() / 2));
      drag->exec(Qt::CopyAction);

      clearSelection();
      setCurrentItem(nullptr);
    }

  private:
    /// 按当前宽度在「双列卡片」和「紧凑单列」之间切换
    void updateResponsiveLayout()
    {
      const bool compact = viewport()->width() < 244;
      if(m_layoutReady && compact == m_compact)
        return;
      m_layoutReady = true;
      m_compact = compact;

      if(compact) {
        // 图标在左、名称在右的紧凑行，窄侧栏里仍然能一眼浏览很多元件
        setViewMode(QListView::ListMode);
        setFlow(QListView::TopToBottom);
        setWrapping(false);
        setResizeMode(QListView::Fixed);
        setGridSize(QSize());
        setIconSize(QSize(30, 24));
        setWordWrap(false);
        setSpacing(1);
      }
      else {
        setViewMode(QListView::IconMode);
        setFlow(QListView::LeftToRight);
        setWrapping(true);
        setResizeMode(QListView::Adjust);
        setGridSize(QSize(118, 94));
        setIconSize(QSize(50, 36));
        setWordWrap(true);
        setSpacing(4);
      }
      // 上面 setViewMode / setMovement 会把拖拽模式重置成 DropOnly，必须重新打开
      setMovement(QListView::Static);
      setDragEnabled(true);
      setDragDropMode(QAbstractItemView::DragOnly);
      setDefaultDropAction(Qt::CopyAction);

      const Qt::Alignment alignment = compact
                                      ? (Qt::AlignLeft | Qt::AlignVCenter) : (Qt::AlignHCenter | Qt::AlignTop);
      const QSize hint = compact ? QSize(0, 42) : QSize(112, 86);
      for(int i = 0; i < count(); ++i) {
        QListWidgetItem * entry = item(i);
        entry->setTextAlignment(alignment);
        entry->setSizeHint(hint);
      }
      setProperty("compact", compact);
      styleLibrary(this);
      viewport()->update();
    }

    bool m_compact = false;
    bool m_layoutReady = false;
};

/// 停靠面板标题：自己按基线画字，不用 QLabel 的默认垂直居中。
/// 部分字体（中文 Source Han Sans 等）的墨迹底部会超出 QLabel 计算出的
/// 文本行框，导致文字底部被裁一截；这里按真实墨迹外框定位基线，
/// 并整体略微上移，保证任何字体下都完整显示。
class DockTitleLabel : public QLabel
{
  public:
    explicit DockTitleLabel(const QString & text, QWidget * parent = nullptr)
      : QLabel(text, parent)
    {
      setAttribute(Qt::WA_TransparentForMouseEvents);
      setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }

  protected:
    void paintEvent(QPaintEvent *) override
    {
      QPainter painter(this);
      painter.setRenderHint(QPainter::TextAntialiasing, true);
      painter.setFont(font());
      painter.setPen(Theme::textPrimary());
      const QFontMetrics fm(font());
      const QRect ink = fm.boundingRect(text());
      // 按真实墨迹外框在控件内垂直居中：上下留白相等，笔画不裁切。
      const qreal baseline = (height() - ink.height()) / 2.0 - ink.top();
      painter.drawText(QPointF(0.0, baseline), text());
    }
};

/// 停靠面板标题条容器。
/// QDockWidget 按 titleBarWidget 的 sizeHint 分配标题区高度，而不是看
/// setFixedHeight；这里把 sizeHint 高度固定成与外层一致，否则内容区会从
/// 30px 处开始压住标题条底部，标题看起来就偏下。
class DockHeader : public QWidget
{
  public:
    explicit DockHeader(QWidget * parent = nullptr) : QWidget(parent) {}

    QSize sizeHint() const override
    {
      QSize size = QWidget::sizeHint();
      size.setHeight(48);
      return size;
    }

    QSize minimumSizeHint() const override
    {
      QSize size = QWidget::minimumSizeHint();
      size.setHeight(48);
      return size;
    }
};

} // namespace

/// 元件库的配色：透明底融入侧栏，条目做成双列卡片。
void styleLibrary(QListWidget * library)
{
  if(!library)
    return;
  const QColor accent = Theme::accent();
  // 窄下来时是「图标在左、名称在右」的紧凑行；宽的时候是图标在上的双列卡片。
  const bool compact = library->property("compact").toBool();
  const QString padding = compact ? QStringLiteral("5px 8px 5px 8px")
                          : QStringLiteral("8px 4px 6px 4px");
  const QString radius = compact ? QStringLiteral("8px") : QStringLiteral("11px");
  // outline: none —— 选中时别在文字周围画那圈焦点框，只留整行的底色
  library->setStyleSheet(
    QStringLiteral("QListWidget { background: transparent; border: none; outline: none; }"
                   "QListWidget::item { color: %1; border: 1px solid transparent;"
                   " border-radius: %9; padding: %10; }"
                   "QListWidget::item:hover { background: %2; border-color: %3; color: %4; }"
                   "QListWidget::item:selected { background: rgba(%5,%6,%7,0.15);"
                   " border-color: rgba(%5,%6,%7,0.40); color: %8; }")
    .arg(Theme::textSecondary().name(), Theme::surfaceAlt().name(),
         Theme::border().name(), Theme::textPrimary().name())
    .arg(accent.red()).arg(accent.green()).arg(accent.blue())
    .arg(Theme::accentStrong().name(), radius, padding));
}

QListWidget * createComponentLibrary(QWidget * parent)
{
  return new ComponentLibrary(parent);
}

QLabel * createDockTitleLabel(const QString & text, QWidget * parent)
{
  return new DockTitleLabel(text, parent);
}

QWidget * createDockHeader(QWidget * parent)
{
  return new DockHeader(parent);
}

} // namespace csm
