#pragma once

// ---------------------------------------------------------------------------
//  QTabWidget 外框覆盖层
//
//  把「选中标签 + 内容区」画成一条连续的浅灰描边：标签像文件夹标签一样从
//  内容区顶边凸起，圆角在顶部，底部与内容区连通。文档区和设置对话框共用。
//  只画描边，鼠标事件全部穿透；标签位置、尺寸由 QTabWidget 决定。
// ---------------------------------------------------------------------------

#include "ui/Theme.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTabBar>
#include <QTabWidget>

namespace csm
{

class TabOutlineOverlay : public QWidget
{
  public:
    explicit TabOutlineOverlay(QTabWidget * tabs)
      : QWidget(tabs)
      , m_tabs(tabs)
    {
      setObjectName(QStringLiteral("tabOutline"));
      setAttribute(Qt::WA_TransparentForMouseEvents);
      setAttribute(Qt::WA_NoSystemBackground);
      setFocusPolicy(Qt::NoFocus);
      if(m_tabs) {
        setGeometry(m_tabs->rect());
        m_tabs->installEventFilter(this);
        QObject::connect(m_tabs, &QTabWidget::currentChanged, this, [this](int) {
          updateTabGeometry();
        });
      }
    }

  protected:
    bool eventFilter(QObject * watched, QEvent * event) override
    {
      if(watched == m_tabs
         && (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest
             || event->type() == QEvent::Show)) {
        updateTabGeometry();
      }
      return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
      if(!m_tabs)
        return;
      QWidget * page = m_tabs->currentWidget();
      if(!page)
        return;
      const QRect pageRect(page->mapTo(m_tabs, QPoint(0, 0)), page->size());
      if(pageRect.isEmpty())
        return;

      const qreal dpr = devicePixelRatioF();
      const int thickness = qMax(1, qRound(1.0 * dpr));   // 物理像素，四边同粗
      const qreal half = thickness / 2.0;

      bool haveTab = false;
      QRect tabRect;
      QPoint tabOrigin;
      if(QTabBar * bar = m_tabs->tabBar()) {
        const int index = m_tabs->currentIndex();
        if(index >= 0 && index < bar->count()) {
          tabRect = bar->tabRect(index);
          tabOrigin = bar->mapTo(m_tabs, tabRect.topLeft());
          haveTab = tabRect.isValid() && !tabRect.isEmpty();
        }
      }

      // 全部用设备像素坐标绘制，保证 125% 等缩放下四边一样粗。
      const auto dev = [dpr](qreal value) { return qRound(value * dpr); };
      const qreal xL = dev(pageRect.left());
      const qreal xR = dev(pageRect.left() + pageRect.width()) - 1.0;
      const qreal yT = dev(pageRect.top());
      const qreal yB = dev(pageRect.top() + pageRect.height()) - 1.0;
      const qreal leftCenter = xL + half;
      const qreal rightCenter = xR + 1.0 - half;
      const qreal topCenter = yT + half;
      const qreal bottomCenter = yB + 1.0 - half;

      // 整个「内容区外框 + 选中标签」是一条连续闭合路径，一次描边，不存在拼接缝。
      QPainterPath path;
      path.moveTo(leftCenter, bottomCenter);
      if(!haveTab) {
        path.lineTo(leftCenter, topCenter);
        path.lineTo(rightCenter, topCenter);
      }
      else {
        const qreal tabLeftDev = dev(tabOrigin.x());
        const qreal tabRightDev = dev(tabOrigin.x() + tabRect.width()) - 1.0;
        const qreal tabTopDev = dev(tabOrigin.y());
        const qreal tabLeft = tabLeftDev + half;
        const qreal tabRight = tabRightDev + 1.0 - half;
        const qreal tabTop = tabTopDev + half;
        qreal radius = 8.0 * dpr;
        radius = qMin(radius, (tabRight - tabLeft) / 2.0);
        radius = qMin(radius, qMax<qreal>(0.0, topCenter - tabTop - 1.0));
        const bool tabAtLeft = tabLeft <= leftCenter + 0.5;

        if(tabAtLeft) {
          path.lineTo(tabLeft, tabTop + radius);
          path.arcTo(QRectF(tabLeft, tabTop, 2 * radius, 2 * radius), 180, -90);
        }
        else {
          path.lineTo(leftCenter, topCenter);
          path.lineTo(tabLeft, topCenter);
          path.lineTo(tabLeft, tabTop + radius);
          path.arcTo(QRectF(tabLeft, tabTop, 2 * radius, 2 * radius), 180, -90);
        }
        path.lineTo(tabRight - radius, tabTop);
        path.arcTo(QRectF(tabRight - 2 * radius, tabTop, 2 * radius, 2 * radius), 90, -90);
        path.lineTo(tabRight, topCenter);
        path.lineTo(rightCenter, topCenter);
      }
      path.lineTo(rightCenter, bottomCenter);
      path.closeSubpath();

      QPainter painter(this);
      painter.setRenderHint(QPainter::Antialiasing, true);
      painter.scale(1.0 / dpr, 1.0 / dpr);
      QPen pen(Theme::outline());
      pen.setWidthF(thickness);
      pen.setJoinStyle(Qt::MiterJoin);
      pen.setCapStyle(Qt::FlatCap);
      painter.strokePath(path, pen);
    }

  private:
    void updateTabGeometry()
    {
      if(!m_tabs)
        return;
      if(geometry() != m_tabs->rect())
        setGeometry(m_tabs->rect());
      raise();
      update();
    }

    QTabWidget * m_tabs = nullptr;
};

} // namespace csm
