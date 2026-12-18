#include "ui/DocumentTabs.h"

#include "core/Language.h"
#include "ui/ActionIcons.h"
#include "ui/Theme.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QStyle>
#include <QToolButton>

namespace csm
{

namespace
{

/// 标签栏最右边的「新建标签页」区域。固定在右上角，宽度只留出按钮本身，
/// 高度与标签栏一致，这样按钮能垂直居中，标签多到需要滚动时也不会被挤到。
class NewTabCorner : public QWidget
{
  public:
    explicit NewTabCorner(QWidget * parent = nullptr)
      : QWidget(parent)
    {
      setAttribute(Qt::WA_StyledBackground, true);
      Theme::styleWidget(this, [] {
        return QStringLiteral("background:%1;").arg(Theme::chrome().name());
      });
      auto * layout = new QHBoxLayout(this);
      layout->setContentsMargins(6, 0, 6, 0);
      layout->setSpacing(0);
      m_newTab = new QToolButton(this);
      m_newTab->setObjectName(QStringLiteral("newTabButton"));
      m_newTab->setIcon(actionIcon(QStringLiteral("new_tab"), QStringLiteral("tab-new"),
                                   QStyle::SP_FileDialogNewFolder));
      m_newTab->setIconSize(QSize(16, 16));
      m_newTab->setFixedSize(28, 28);
      m_newTab->setAutoRaise(true);
      m_newTab->setFocusPolicy(Qt::NoFocus);
      m_newTab->setCursor(Qt::PointingHandCursor);
      m_newTab->setToolTip(CSM_TR("New Tab"));
      m_newTab->setAccessibleName(CSM_TR("New Tab"));
      layout->addWidget(m_newTab, 0, Qt::AlignVCenter);
      layout->addStretch(1);
    }

    QSize sizeHint() const override
    {
      const int minimum = 6 + m_newTab->width() + 6;
      const auto * tabs = qobject_cast<const QTabWidget *>(parentWidget());
      // 角落控件要和标签栏一样高，QTabWidget 才会把它从标签栏顶部开始摆；
      // 否则它会被贴到底部，按钮跟着偏下。
      const int height = tabs && tabs->tabBar()
                         ? qMax(m_newTab->height(), tabs->tabBar()->sizeHint().height())
                         : m_newTab->height();
      return QSize(minimum, height);
    }

  private:
    QToolButton * m_newTab = nullptr;
};

} // namespace

DocumentTabBar::DocumentTabBar(QWidget * parent)
  : QTabBar(parent)
{
  setObjectName(QStringLiteral("documentTabBar"));
  setProperty("edgeScrollButtons", true);
  // QTabBar 在构造时就建好了左右滚动按钮；缓存指针，避免每次
  // tabLayoutChange() 都 findChild() 两次。
  m_scrollLeft = findChild<QToolButton *>(QStringLiteral("ScrollLeftButton"));
  m_scrollRight = findChild<QToolButton *>(QStringLiteral("ScrollRightButton"));
  refreshScrollIcons();
}

void DocumentTabBar::refreshScrollIcons()
{
  if(m_scrollLeft) {
    m_scrollLeft->setArrowType(Qt::NoArrow);
    m_scrollLeft->setIcon(actionIcon(QStringLiteral("tab_scroll_left"),
                                     QStringLiteral("go-previous"), QStyle::SP_ArrowLeft));
    m_scrollLeft->setIconSize(QSize(14, 14));
  }
  if(m_scrollRight) {
    m_scrollRight->setArrowType(Qt::NoArrow);
    m_scrollRight->setIcon(actionIcon(QStringLiteral("tab_scroll_right"),
                                      QStringLiteral("go-next"), QStyle::SP_ArrowRight));
    m_scrollRight->setIconSize(QSize(14, 14));
  }
}

void DocumentTabBar::tabLayoutChange()
{
  QTabBar::tabLayoutChange();
  refreshScrollIcons();
}

void DocumentTabBar::paintEvent(QPaintEvent * event)
{
  QTabBar::paintEvent(event);
  // 只给两个都未选中的标签之间画分隔线：选中标签有自己的外框，
  // 旁边再画线会和外框叠在一起。
  const int current = currentIndex();
  const QRect bounds = rect();
  const int lineHeight = qMin(20, height() - 12);
  const int top = (height() - lineHeight) / 2;
  QPainter painter(this);
  painter.setPen(QPen(Theme::border(), 1));
  for(int i = 0; i + 1 < count(); ++i) {
    if(i == current || i + 1 == current)
      continue;
    const QRect left = tabRect(i);
    const QRect right = tabRect(i + 1);
    if(!left.isValid() || !right.isValid())
      continue;
    const int x = (left.right() + right.left()) / 2;
    if(x <= bounds.left() || x >= bounds.right())
      continue;
    painter.drawLine(x, top, x, top + lineHeight);
  }
}

DocumentTabWidget::DocumentTabWidget(QWidget * parent)
  : QTabWidget(parent)
{
  setTabBar(new DocumentTabBar(this));
  setCornerWidget(new NewTabCorner(this), Qt::TopRightCorner);
}

} // namespace csm
