#pragma once

#include <QTabBar>
#include <QTabWidget>

class QToolButton;

namespace csm
{

/// 文档标签栏：布局时 QTabBar 会重设滚动按钮的箭头类型，这里每次布局完
/// 再换回资源图标，否则切标签、加标签后图标又变回系统箭头。
class DocumentTabBar : public QTabBar
{
  public:
    explicit DocumentTabBar(QWidget * parent = nullptr);

    /// 主题切换或布局变化后，把滚动按钮换回资源里的蓝色箭头图标。
    void refreshScrollIcons();

  protected:
    void tabLayoutChange() override;
    void paintEvent(QPaintEvent * event) override;

  private:
    QToolButton * m_scrollLeft = nullptr;
    QToolButton * m_scrollRight = nullptr;
};

/// QTabWidget 的 setTabBar() 是 protected 的，包一层换掉默认标签栏。
class DocumentTabWidget : public QTabWidget
{
  public:
    explicit DocumentTabWidget(QWidget * parent = nullptr);
};

} // namespace csm
