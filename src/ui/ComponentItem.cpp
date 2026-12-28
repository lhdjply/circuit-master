#include "ui/ComponentItem.h"
#include "core/Grid.h"
#include "core/Language.h"
#include "ui/SchematicScene.h"

#include "ui/Symbols.h"

#include <QApplication>
#include <QFontMetrics>
#include <QFontMetricsF>
#include <QCursor>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QTransform>
#include <QtMath>

#include <cmath>

namespace csm
{

namespace
{

/// 网络标签旗标在元件局部坐标下的命中矩形。
/// 绘制旗标时先抵消元件旋转，再按 90° / 270° 竖起；这里按同一套变换还原。
QRectF netLabelFlagRect(const Component & comp, const QFont & baseFont)
{
  const QString name = comp.netLabel.isEmpty() ? QStringLiteral("NET") : comp.netLabel;
  QFont font = baseFont;
  font.setPointSizeF(7.5);
  font.setBold(true);
  const QFontMetricsF metrics(font);
  const qreal length = 18.0 + metrics.horizontalAdvance(name);
  const int rot = ((comp.rotation % 360) + 360) % 360;
  const bool positive = (rot != 180);
  const QRectF flag(positive ? 0.0 : -length, -8.0, length, 16.0);

  QTransform transform;
  transform.scale(comp.mirrorX ? -1.0 : 1.0, comp.mirrorY ? -1.0 : 1.0);
  if(rot == 90)
    transform.rotate(90.0);
  else if(rot == 270)
    transform.rotate(-90.0);
  if(comp.mirrorX)
    transform.scale(-1.0, 1.0);
  return transform.mapRect(flag);
}

struct GroundTextPlacement {
  QPointF center;
  double rotation = 0.0;
};

GroundTextPlacement groundTextPlacement(const Component & comp)
{
  const int rot = ((comp.rotation % 360) + 360) % 360;
  QPointF at(0.0, 34.0);
  double textRotation = 0.0;
  if(rot == 90) {
    at = QPointF(-34.0, 0.0);
    textRotation = -90.0;
  }
  else if(rot == 180) {
    at = QPointF(0.0, -34.0);
  }
  else if(rot == 270) {
    at = QPointF(34.0, 0.0);
    textRotation = -90.0;
  }
  return {at, textRotation};
}

} // namespace

ComponentItem::ComponentItem(const Component & comp, QGraphicsItem * parent)
  : QGraphicsObject(parent)
  , m_comp(comp)
{
  setFlags(ItemIsSelectable | ItemIsMovable | ItemSendsGeometryChanges);
  setAcceptHoverEvents(true);
  setZValue(1.0);
  setPos(comp.pos);
  m_lastPos = comp.pos;
}


QRectF ComponentItem::probePanelRect() const
{
  if(m_probeReadout.isEmpty())
    return QRectF();
  // 框的几何由符号定义 —— 它就是这个控件的样子。旋转时只是换个方向摆，
  // 框本身不歪，所以框里的字仍然是水平的。
  return probeReadoutBoxFor(m_comp.rotation);
}

void ComponentItem::paintProbeArrow(QPainter * painter) const
{
  if(m_comp.type != ComponentType::MeasureProbe || !m_probeOnWire)
    return;

  // 贴在导线上时，沿导线方向画一个绿色箭头：箭头指向就是「电流为正」的方向
  const double angle = std::atan2(m_probeArrowDir.y(), m_probeArrowDir.x()) * 180.0 / M_PI;
  painter->save();
  painter->translate(0.0, -4.0);
  painter->rotate(angle);
  painter->setPen(Qt::NoPen);
  painter->setBrush(QColor(0x16, 0xa3, 0x4a));
  QPolygonF arrow;
  arrow << QPointF(7.0, 0.0) << QPointF(-3.0, -4.0) << QPointF(-3.0, 4.0);
  painter->drawPolygon(arrow);
  painter->restore();
}

void ComponentItem::paintProbeReadout(QPainter * painter, bool selected) const
{
  if(m_probeReadout.isEmpty() || !isVoltageTap(m_comp.type))
    return;

  const QRectF box = probePanelRect();

  // 接点到框的一小段引线（在未旋转的坐标系里画，框转到哪一侧就朝哪一侧连）；
  // 颜色和线宽都跟着读数框边框走（选中时选中色 + 2.4）
  paintProbeLead(painter, box, selected ? Theme::selected() : Theme::symbol(),
                 selected ? 2.4 : 2.0);

  // 框始终是正的；颜色和线宽都跟符号走（选中时选中色 + 2.4），不再是黄框
  paintProbeBox(painter, box, selected ? Theme::selected() : Theme::symbol(),
                selected ? 2.4 : 2.0);

  // 框里的读数文字（和元件库图标共用同一套排版）
  paintProbeText(painter, box, m_probeReadout,
                 selected ? Theme::selected() : Theme::symbol());
}

QRectF ComponentItem::boundingRect() const
{
  if(isVoltageTap(m_comp.type)) {
    // 符号本体 + 标号（标号会随旋转跑到四个方向，或被拖到别处）
    QRectF r(-20.0, -30.0, 40.0, 40.0);
    const QRectF label = refLabelRect();
    if(!label.isEmpty())
      r = r.united(label);
    if(!m_probeReadout.isEmpty())
      r = r.united(probePanelRect());
    return r.adjusted(-8.0, -8.0, 8.0, 8.0);
  }
  if(m_comp.type == ComponentType::Ground)
    return QRectF(-60.0, -60.0, 120.0, 120.0); // 四个方向都要放得下符号与文字
  if(m_comp.type == ComponentType::NetLabel) {
    // 旗标可能朝四个方向伸出（0/90/180/270），按最长的名字留一个正方形
    const qreal half = 22.0 + 9.0 * m_comp.netLabel.size();
    return QRectF(-half, -half, 2.0 * half, 2.0 * half);
  }

  // 三绕组变压器更高（绕组 y −40…40，标签在 −62 与 +50），单独给一个包围盒
  if(m_comp.type == ComponentType::Transformer
     && m_comp.transformerKind == TransformerKind::PrimaryAuxSecondary)
    return QRectF(-95.0, -84.0, 190.0, 156.0);

  const int rot = ((m_comp.rotation % 360) + 360) % 360;
  QRectF base = (rot == 90 || rot == 270) ? QRectF(-168.0, -42.0, 336.0, 84.0)
                : QRectF(-86.0, -48.0, 172.0, 96.0);
  if(m_comp.type == ComponentType::Relay)
    base = base.united(symbolBounds(m_comp));
  // 标号 / 数值可以被拖到别处，包围盒要跟着放大，否则会被裁掉
  if(!m_comp.refdes.isEmpty())
    base = base.united(refLabelRect());
  if(!m_comp.displayValue().isEmpty())
    base = base.united(valueLabelRect());
  if(!m_blown)
    return base;
  return base.united(QRectF(-70.0, -125.0, 140.0, 150.0)); // 蘑菇云往上冒
}

QPainterPath ComponentItem::shape() const
{
  // 符号本体 + 两个标签的可点范围。
  //
  // 符号本体必须套上和 paint() 完全一样的变换：paint 里是
  //   scale(镜像) → rotate(角度) → paintSymbol(...)
  // 整块符号都被旋转过。这里只返回未旋转的 symbolShape() 的话，命中区还停在
  // 0° 的位置 —— 元件一转，可点范围就和画出来的图形错开了。测试点最明显：
  // 小圈画到 +x 方向去了，命中区还留在 -y 方向，差着三十多像素。
  QTransform symbolTransform;
  symbolTransform.scale(m_comp.mirrorX ? -1.0 : 1.0, m_comp.mirrorY ? -1.0 : 1.0);
  symbolTransform.rotate(double(m_comp.rotation));
  QPainterPath path;
  if(m_comp.type == ComponentType::MeasureProbe) {
    // 探针的画面不跟着转（只有接点小球与框，框按方位摆），
    // 命中区也要用同一个规则，否则一转就点不中了
    path.addEllipse(QPointF(0.0, 0.0), 5.0, 5.0);
    path.addRect(probePanelRect());
  }
  else {
    path = symbolTransform.map(symbolShape(m_comp));
  }
  if(m_comp.type == ComponentType::NetLabel) {
    const QFont baseFont = scene() ? scene()->font() : QApplication::font();
    path.addRect(netLabelFlagRect(m_comp, baseFont));
  }
  if(m_comp.type == ComponentType::Potentiometer)
    path.addRect(symbolTransform.mapRect(sliderRect()));

  // 标号也并进命中区 —— 点「TP1」这种文字应当能选中元件。
  // 关键是 refLabelRect() 给的是「贴着文字」的小矩形，
  // 而不是画文字用的那个 80 px 宽的空盒子，否则符号周围一大片空白都能点中。
  //
  // 用「加子路径 + Winding 填充」而不是 united()：标签贴得近时，标签矩形会和
  // 符号本体重叠一小块，而 united() 在这种贴边的情况下会算出退化的结果
  // （270° 时整块命中区高度变成 0，元件就点不中了）。Winding 下重叠部分
  // 的绕数更大，仍算「在里面」。
  path.setFillRule(Qt::WindingFill);
  const QRectF refRect = refLabelRect();
  if(!refRect.isEmpty())
    path.addRect(refRect);
  const QRectF valueRect = valueLabelRect();
  if(!valueRect.isEmpty())
    path.addRect(valueRect);
  return path;
}

void ComponentItem::setBlown(bool blown)
{
  if(m_blown == blown)
    return;
  prepareGeometryChange(); // 边界要跟着变，否则云会被裁掉
  m_blown = blown;
  if(!blown)
    m_blastProgress = 0.0;
  update();
}

void ComponentItem::setBlastProgress(double progress)
{
  const double clamped = std::max(0.0, std::min(progress, 1.0));
  if(qFuzzyCompare(clamped + 1.0, m_blastProgress + 1.0))
    return;
  m_blastProgress = clamped;
  update();
}

QStringList ComponentItem::placeholderProbeReadout()
{
  const QString dash = QStringLiteral("--");
  return {
    CSM_TR("Probe V(pp): %1").arg(dash),
    CSM_TR("Probe V(rms): %1").arg(dash),
    CSM_TR("Probe V(dc): %1").arg(dash),
    CSM_TR("Probe I(pp): %1").arg(dash),
    CSM_TR("Probe I(rms): %1").arg(dash),
    CSM_TR("Probe I(dc): %1").arg(dash),
  };
}

void ComponentItem::setProbeAttachment(bool onWire, const QPointF & arrowDir,
                                       const QVector<QPair<int, double>> & currentWeights)
{
  // 读数框一直在：没数据时先铺一层横杠占位。这一步必须放在「值没变就返回」
  // 之前 —— 探针一开始就在空白处时，下面的判断会直接返回，框就永远不出现。
  if(m_probeReadout.isEmpty()) {
    m_probeReadout = placeholderProbeReadout();
    prepareGeometryChange();
    update();
  }

  if(m_probeOnWire == onWire && m_probeArrowDir == arrowDir
     && m_probeCurrentWeights == currentWeights) {
    // 状态没变：但占位框可能还没铺上
    if(m_probeReadout.isEmpty()) {
      m_probeReadout = placeholderProbeReadout();
      prepareGeometryChange();
      update();
    }
    return;
  }
  m_probeOnWire = onWire;
  m_probeArrowDir = arrowDir;
  m_probeCurrentWeights = currentWeights;
  // 只有一个元件有贡献时，标签上就写出它；多个元件合成时不写
  m_probeTargetId = (currentWeights.size() == 1) ? currentWeights.first().first : -1;

  prepareGeometryChange();
  update();
}

void ComponentItem::setProbeReadout(const QStringList & lines)
{
  if(m_probeReadout == lines)
    return;
  m_probeReadout = lines;
  prepareGeometryChange();   // 面板会撑大 boundingRect
  update();
}

void ComponentItem::setLedBrightness(double brightness)
{
  const double clamped = std::max(0.0, std::min(brightness, 1.0));
  if(qFuzzyCompare(clamped + 1.0, m_ledBrightness + 1.0))
    return;
  m_ledBrightness = clamped;
  update();
}

void ComponentItem::setRelayPull(double pull)
{
  const double clamped = std::max(0.0, std::min(pull, 1.0));
  if(qFuzzyCompare(clamped + 1.0, m_relayPull + 1.0))
    return;
  m_relayPull = clamped;
  update();
}

void ComponentItem::setRelayEnergizedNow(bool energized)
{
  m_relayLatched = energized;
  setRelayPull(energized ? 1.0 : 0.0);
}

void ComponentItem::tickRelayCoil(double coilAmps)
{
  // 回差阈值与求解器 newtonSolve 保持一致：60% 额定电流吸合、15% 以下释放
  const double ratedI = m_comp.coilVoltage / std::max(m_comp.coilResistance, 1e-6);
  const double iMag = std::abs(coilAmps);
  if(!m_relayLatched && iMag >= 0.6 * ratedI)
    m_relayLatched = true;
  else if(m_relayLatched && iMag < 0.15 * ratedI)
    m_relayLatched = false;

  // 机械动作有行程过程：每拍（约 33 ms）挪 0.25，约 4 拍走完一次完整吸合/释放
  const double target = m_relayLatched ? 1.0 : 0.0;
  setRelayPull(m_relayPull + std::clamp(target - m_relayPull, -0.25, 0.25));
}

void ComponentItem::resetRelayVisual()
{
  m_relayLatched = false;
  setRelayPull(0.0);
}

void ComponentItem::paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget)
{
  Q_UNUSED(option);
  Q_UNUSED(widget);

  painter->setRenderHint(QPainter::Antialiasing, true);
  painter->setRenderHint(QPainter::TextAntialiasing, true);

  const bool selected = isSelected();

  // 击穿动画分两段：先「红温」把电容烧红，再突然炸开成蘑菇云
  constexpr double kHeatPhase = 0.45;
  const double blast = m_blown ? m_blastProgress : 0.0;
  double heat = 0.0;
  double cloud = 0.0;
  if(m_blown) {
    if(blast < kHeatPhase) {
      // 红温：亮度一路攀升，带一点抖动
      const double ramp = blast / kHeatPhase;
      heat = ramp * (0.82 + 0.18 * std::sin(blast * 90.0));
    }
    else {
      const double t = (blast - kHeatPhase) / (1.0 - kHeatPhase);
      heat = std::max(0.0, 1.0 - t / 0.18); // 炸开瞬间红温迅速退去
      cloud = t;
    }
  }

  // 红温：电容周围先烧出一圈红光
  if(heat > 0.01) {
    painter->save();
    painter->setPen(Qt::NoPen);
    const double radius = 24.0 + 12.0 * heat;
    QRadialGradient red(QPointF(0.0, 0.0), radius);
    red.setColorAt(0.0, QColor(255, 70, 30, int(190 * heat)));
    red.setColorAt(0.55, QColor(210, 40, 10, int(110 * heat)));
    red.setColorAt(1.0, QColor(140, 20, 0, 0));
    painter->setBrush(red);
    painter->drawEllipse(QPointF(0.0, 0.0), radius, radius);
    painter->restore();
  }

  // 点亮的 LED：先画一圈暖色光晕，符号再叠在上面
  if(m_comp.type == ComponentType::Led && m_ledBrightness > 0.01) {
    painter->save();
    painter->setPen(Qt::NoPen);
    const double radius = 26.0;
    QRadialGradient glow(QPointF(0.0, 0.0), radius);
    QColor core(255, 96, 40);
    core.setAlphaF(0.55 * m_ledBrightness);
    QColor edge(255, 140, 40);
    edge.setAlphaF(0.0);
    glow.setColorAt(0.0, core);
    glow.setColorAt(0.45, core);
    glow.setColorAt(1.0, edge);
    painter->setBrush(glow);
    painter->drawEllipse(QPointF(0.0, 0.0), radius, radius);
    painter->restore();
  }

  painter->save();
  // 屏幕坐标系镜像后再旋转：M = S · R
  painter->scale(m_comp.mirrorX ? -1.0 : 1.0, m_comp.mirrorY ? -1.0 : 1.0);
  painter->rotate(double(m_comp.rotation));
  paintSymbol(painter, m_comp, selected, true, m_comp.rotation, m_comp.mirrorX,
              m_comp.mirrorY, m_ledBrightness, heat, m_relayPull);

  // 电位器：符号下方画一根滑臂条，直接拖着就能改百分比
  if(m_comp.type == ComponentType::Potentiometer) {
    const QRectF track = sliderRect();
    const QColor ink = selected ? Theme::selected() : Theme::symbol();
    painter->setPen(QPen(ink, 1.2));
    painter->setBrush(Theme::surface());
    painter->drawRoundedRect(track, 3.0, 3.0);

    QRectF filled = track.adjusted(1.5, 1.5, -1.5, -1.5);
    filled.setWidth(filled.width() * std::clamp(m_comp.wiper, 0.0, 1.0));
    if(filled.width() > 0.5) {
      painter->setPen(Qt::NoPen);
      painter->setBrush(ink);
      painter->drawRoundedRect(filled, 2.0, 2.0);
    }

    const double knobX = track.left() + 1.5
                         + (track.width() - 3.0) * std::clamp(m_comp.wiper, 0.0, 1.0);
    painter->setPen(QPen(ink, 1.2));
    painter->setBrush(Theme::surface());
    painter->drawEllipse(QPointF(knobX, track.center().y()), 4.2, 4.2);
  }

  painter->restore();

  // 波形图案与极性标记画在未旋转的坐标系里：跟着转的话，90° 时减号会变成竖线
  paintVoltageSourceOverlay(painter, m_comp, selected ? Theme::selected() : Theme::symbol());

  // 斜放时引脚会吸附到网格，符号画出的引脚端点可能差几像素，补一小段引线
  if(m_comp.rotation % 90 != 0) {
    painter->save();
    painter->setPen(QPen(Theme::symbol(), 1.6));
    for(int i = 0; i < pinOffsets(m_comp).size(); ++i) {
      const QPointF raw = m_comp.pinPositionRaw(i) - m_comp.pos;
      const QPointF snapped = m_comp.pinPosition(i) - m_comp.pos;
      if(QLineF(raw, snapped).length() > 0.5)
        painter->drawLine(raw, snapped);
    }
    painter->restore();
  }

  // 红温时给符号本身罩一层红光：用径向渐变，边缘化开，像被烧红而不是盖了个红框
  if(heat > 0.01) {
    painter->save();
    painter->setPen(Qt::NoPen);
    QRadialGradient tint(QPointF(0.0, 0.0), 30.0);
    tint.setColorAt(0.0, QColor(255, 105, 45, int(165 * heat)));
    tint.setColorAt(0.55, QColor(255, 70, 25, int(120 * heat)));
    tint.setColorAt(1.0, QColor(220, 40, 10, 0));
    painter->setBrush(tint);
    painter->drawEllipse(QPointF(0.0, 0.0), 30.0, 26.0);
    painter->restore();
  }

  if(m_comp.type == ComponentType::Ground) {
    // 文字摆在符号外侧，朝向跟着符号走：
    // 朝下/朝上 → 文字水平（正着写）；朝左/朝右 → 文字竖排（自下而上），
    // 这样既不会压在符号上，也不会倒着写；用户也可以单独拖动它
    const GroundTextPlacement placement = groundTextPlacement(m_comp);
    const QPointF at = placement.center + m_comp.valueLabelOffset;
    const double textRotation = placement.rotation;

    QFont f = painter->font();
    f.setPointSizeF(8.5);
    f.setBold(false);
    painter->setFont(f);
    // 和位号 / 数值一样：选中时文字也用选中色
    painter->setPen(selected ? Theme::selected() : Theme::textSecondary());
    painter->save();
    painter->translate(at);
    painter->rotate(textRotation);
    painter->drawText(QRectF(-34.0, -8.0, 68.0, 16.0), Qt::AlignCenter,
                      groundKindName(m_comp.groundKind));
    painter->restore();
    return;
  }

  if(isVoltageTap(m_comp.type)) {
    // 标签随旋转方向摆放，避免压在导线上；用户还能再拖开
    const QPointF offset = probeLabelAnchor();
    QFont f = painter->font();
    f.setPointSizeF(8.5);
    f.setBold(true);
    painter->setFont(f);
    painter->setPen(selected ? Theme::selected() : Theme::textSecondary());
    painter->drawText(QRectF(offset.x() - 40.0, offset.y() - 9.0, 80.0, 18.0),
                      Qt::AlignCenter, m_comp.refdes);
    // 测量探针还有箭头与读数框，画完标号不能直接返回
    if(m_comp.type == ComponentType::MeasureProbe) {
      paintProbeArrow(painter);
      paintProbeReadout(painter, selected);
    }
    return;
  }

  if(cloud > 0.001) {
    // 蘑菇云：烟柱往上窜，云帽逐渐变大，之后化为灰烟留在画布上
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);

    const double k = cloud; // 爆炸段自己的进度
    const double rise = std::min(1.0, k * 1.35);
    const double capY = -16.0 - 46.0 * rise;
    const double capR = 9.0 + 19.0 * rise;
    // 淡入但不淡出：爆炸结束后云留在画布上，直到停止仿真才清除
    const int alpha = int(235.0 * std::min(1.0, k * 4.0));
    const double smoke = std::max(0.0, std::min(1.0, (k - 0.5) / 0.5)); // 火焰→烟

    // 烟柱
    const double halfBottom = 5.0 + 5.0 * rise;
    const double halfTop = 7.0 + 6.0 * rise;
    QPainterPath stem;
    stem.moveTo(-halfBottom, 10.0);
    stem.quadTo(-halfTop, (10.0 + capY) * 0.5, -halfTop, capY);
    stem.lineTo(halfTop, capY);
    stem.quadTo(halfTop, (10.0 + capY) * 0.5, halfBottom, 10.0);
    stem.closeSubpath();

    const auto mix = [smoke](int r0, int g0, int b0, int r1, int g1, int b1, int a) {
      return QColor(int(r0 + (r1 - r0) * smoke), int(g0 + (g1 - g0) * smoke),
                    int(b0 + (b1 - b0) * smoke), a);
    };
    QLinearGradient stemFill(QPointF(0.0, 10.0), QPointF(0.0, capY));
    stemFill.setColorAt(0.0, mix(140, 100, 80, 120, 110, 105, alpha / 3));
    stemFill.setColorAt(0.55, mix(210, 125, 60, 165, 150, 145, alpha * 2 / 3));
    stemFill.setColorAt(1.0, mix(255, 175, 75, 205, 190, 185, alpha));
    painter->setBrush(stemFill);
    painter->drawPath(stem);

    // 云帽
    QRadialGradient capFill(QPointF(0.0, capY), capR * 2.4);
    capFill.setColorAt(0.0, mix(255, 238, 175, 235, 226, 220, alpha));
    capFill.setColorAt(0.40, mix(255, 150, 50, 190, 176, 170, alpha));
    capFill.setColorAt(0.72, mix(150, 68, 40, 130, 118, 112, alpha * 3 / 4));
    capFill.setColorAt(1.0, mix(90, 78, 74, 80, 74, 72, 0));
    painter->setBrush(capFill);
    painter->drawEllipse(QPointF(0.0, capY), capR * 1.5, capR);
    painter->drawEllipse(QPointF(-capR * 1.05, capY + capR * 0.32), capR * 0.8, capR * 0.7);
    painter->drawEllipse(QPointF(capR * 1.05, capY + capR * 0.32), capR * 0.8, capR * 0.7);
    painter->drawEllipse(QPointF(0.0, capY - capR * 0.78), capR * 0.78, capR * 0.6);
    painter->restore();
  }

  // 网络标签的名字画在旗标里，不再另画 refdes / 数值
  if(m_comp.type == ComponentType::NetLabel)
    return;

  // 参考编号与数值：竖直放置时放到两侧，避免压住符号
  const int rot = ((m_comp.rotation % 360) + 360) % 360;
  const bool vertical = (rot == 90 || rot == 270);

  QFont f = painter->font();
  f.setPointSizeF(8.5);
  f.setBold(true);
  painter->setFont(f);
  painter->setPen(selected ? Theme::selected() : Theme::textSecondary());

  Q_UNUSED(vertical);
  QRectF refRect;
  QRectF valueRect;
  int refAlign = Qt::AlignCenter;
  int valueAlign = Qt::AlignCenter;
  labelLayout(&refRect, &refAlign, &valueRect, &valueAlign);

  painter->drawText(refRect, refAlign, m_comp.refdes);

  f.setBold(false);
  painter->setFont(f);
  // 选中时数值也跟着位号变选中色，两个标签看起来是一体的
  painter->setPen(selected ? Theme::selected() : Theme::textSecondary());
  const QString value = m_comp.displayValue();
  const QFontMetrics fm(f);
  const QString elided = fm.elidedText(value, Qt::ElideRight, int(valueRect.width()));
  painter->drawText(valueRect, valueAlign, elided);
  paintProbeArrow(painter);
  paintProbeReadout(painter, selected);
}

namespace
{

struct VerticalLabelGaps {
  double left;
  double right;
};

/// 竖放时标签离符号中心要多远。三绕组变压器、TL431、OB2362 的引脚/绕组
/// 比命中区宽，电位器还要看滑臂条在左还是在右。
VerticalLabelGaps verticalLabelGaps(const Component & comp, int rot, const QRectF & bounds)
{
  double right = std::max(std::abs(bounds.top()), std::abs(bounds.bottom()));
  double left = right;
  if(comp.type == ComponentType::Transformer) {
    const bool tall = comp.transformerKind == TransformerKind::PrimaryAuxSecondary;
    // 三绕组竖起来横向到 ±60；普通双绕组只到 ±26（同名端编号）
    right = left = tall ? 66.0 : 28.0;
  }
  else if(comp.type == ComponentType::CurrentTransformer) {
    right = left = 28.0; // 与双绕组变压器相同的圆点 / 绕组外沿
  }
  else if(comp.type == ComponentType::Tl431) {
    right = left = 36.0;   // 引脚端还有个小圆点
  }
  else if(comp.type == ComponentType::Ob2362) {
    right = left = 34.0;   // 引脚伸到 ±30，标签要让开
  }
  else if(comp.type == ComponentType::Potentiometer) {
    // 竖起来之后两边都有东西：一侧是滑臂引脚（带箭头，到 ±30），
    // 另一侧是滑臂条（±32…±40）。转 90° 时滑臂条在左边、270° 在右边，
    // 所以要让的距离跟着滑臂条走
    const bool barRight = ((rot == 270) != comp.mirrorX);
    right = barRight ? 46.0 : 36.0;   // 位号在右
    left = barRight ? 36.0 : 46.0;    // 数值在左
  }
  return {left, right};
}

} // namespace

void ComponentItem::labelLayout(QRectF * refRect, int * refAlign, QRectF * valueRect,
                                int * valueAlign) const
{
  // 标签位置按符号实际占的范围算：贴着符号、留 5 px 缝，不再统一写死 ±43/±25。
  // 这样大符号（运放、三极管）不会离得老远，小符号（电阻）也不会压上去。
  QRectF bounds = symbolShape(m_comp).boundingRect();
  // 电感的弧线只画到 ±7（命中区是 ±12），按命中区排会让标签空出一截。
  // 电容的极板本来就是 ±13，不用动
  if(m_comp.type == ComponentType::Inductor)
    bounds.adjust(0.0, 5.0, 0.0, -5.0);
  constexpr double kGap = 1.0;
  constexpr double kHeight = 16.0;

  // 竖直放置时把标签放到两侧，避免压住符号
  const int rot = ((m_comp.rotation % 360) + 360) % 360;
  const bool vertical = (rot == 90 || rot == 270);
  if(vertical) {
    // 转 90° 之后，符号的横向宽度来自它原来的高度 —— 用 bounds.right() 的话
    // 会按「躺着的」宽度去排，标签离竖起来的符号空出一大截
    const VerticalLabelGaps gaps = verticalLabelGaps(m_comp, rot, bounds);
    *refRect = QRectF(gaps.right + kGap, -9.0, 140.0, kHeight);
    *valueRect = QRectF(-gaps.left - kGap - 140.0, -9.0, 140.0, kHeight);
    *refAlign = Qt::AlignLeft | Qt::AlignVCenter;
    *valueAlign = Qt::AlignRight | Qt::AlignVCenter;
  }
  else {
    double top = bounds.top() - kGap - kHeight;
    double bottom = bounds.bottom() + kGap;

    // 几个手调过的手位保持不变：
    //  - 三绕组变压器比 symbolShape 报的还高（绕组 y −40…40）
    //  - 电位器下方还有滑臂条，数值要落在条上面
    //  - 测试点与接地按原来的位置，它们的读数框/文字另有安排
    const bool tallTransformer = m_comp.type == ComponentType::Transformer
                                 && m_comp.transformerKind == TransformerKind::PrimaryAuxSecondary;
    if(m_comp.type == ComponentType::Relay) {
      double yMin = 0.0, yMax = 0.0;
      for(const QPointF & pin : pinOffsets(m_comp)) {
        yMin = std::min(yMin, pin.y());
        yMax = std::max(yMax, pin.y());
      }
      top = yMin - 26.0;      // 让开上方触点引线、圆点与常开触刀翘起 12 px 的顶端
      bottom = yMax + 14.0;   // 线圈盒比线圈引脚还往下伸 10 px，数值标签再让开一段
    }
    else if(tallTransformer) {
      top = -76.0;
      bottom = 62.0;
    }
    else if(m_comp.type == ComponentType::Potentiometer) {
      top = -54.0;
      bottom = 10.0;
    }
    else if(m_comp.type == ComponentType::Ob2362
            || isControlledSource(m_comp.type)) {
      // 这两个符号的引脚名 / 极性标记就在盒子上下沿，标签要让开一点
      top = -52.0;
      bottom = isControlledSource(m_comp.type) ? 34.0 : 40.0;
    }
    else if(m_comp.type == ComponentType::Tl431) {
      // 符号自己在下方印了「Vref」，数值再往下让一档
      top = -54.0;
      bottom = 40.0;
    }
    else if(m_comp.type == ComponentType::Multimeter) {
      // 表盘半径 15，档位字母离圆圈留一点空，看着才不挤
      top = -34.0;
      bottom = 21.0;
    }
    else if(m_comp.type == ComponentType::Ground
            || m_comp.type == ComponentType::MeasureProbe) {
      top = -43.0;
      bottom = 25.0;
    }

    *refRect = QRectF(-75.0, top, 150.0, kHeight);
    *valueRect = QRectF(-80.0, bottom, 160.0, kHeight);
    *refAlign = Qt::AlignCenter;
    *valueAlign = Qt::AlignCenter;
  }
  // 用户拖动出来的偏移
  refRect->translate(m_comp.refLabelOffset);
  valueRect->translate(m_comp.valueLabelOffset);
}

/// 把「对齐用的宽矩形」收成「文字实际占的那一块」，用于命中测试
static QRectF tightenLabelRect(const QRectF & base, int align, const QString & text, bool bold)
{
  QFont font;
  font.setPointSizeF(8.5);
  font.setBold(bold);
  const qreal w = QFontMetricsF(font).horizontalAdvance(text) + 10.0;
  QRectF r = base;
  if(align & Qt::AlignLeft) {
    r.setWidth(w);
  }
  else if(align & Qt::AlignRight) {
    r.setLeft(r.right() - w);
  }
  else {
    r = QRectF(base.center().x() - w / 2.0, base.top(), w, base.height());
  }
  return r;
}

bool ComponentItem::symbolContains(const QPointF & itemPos) const
{
  // 与 paint()/shape() 相同的变换：先镜像再旋转
  QTransform t;
  t.scale(m_comp.mirrorX ? -1.0 : 1.0, m_comp.mirrorY ? -1.0 : 1.0);
  t.rotate(double(m_comp.rotation));
  return t.map(symbolShape(m_comp.type)).contains(itemPos);
}

QPointF ComponentItem::probeLabelAnchor() const
{
  // 标签放到「和引脚相反」的方向：0° 在上、90° 在右、180° 在下、270° 在左。
  if(m_comp.type == ComponentType::MeasureProbe) {
    // 测量探针的标号要避开读数框 —— 框转到哪一侧，标号就贴到那一侧的外沿，
    // 否则 90° / 270° 时标号正好被框整个盖住（转一下就「看不见 MP1」了）
    const QRectF box = probeReadoutBoxFor(m_comp.rotation);
    if(box.center().y() < 0.0)
      return QPointF(0.0, box.top() - 14.0) + m_comp.refLabelOffset;    // 框在上
    if(box.center().y() > 0.0)
      return QPointF(0.0, box.bottom() + 14.0) + m_comp.refLabelOffset; // 框在下
    return QPointF(box.center().x(), box.top() - 14.0) + m_comp.refLabelOffset; // 框在左/右
  }
  // 距引脚 33：标签底边离小圆圈只差一点点（原来是 40，看着空出一截）
  const double rad = qDegreesToRadians(double(m_comp.rotation));
  return QPointF(33.0 * std::sin(rad), -33.0 * std::cos(rad)) + m_comp.refLabelOffset;
}

QRectF ComponentItem::sliderRect() const
{
  // 数值文字在符号正下方，滑臂条再往下一条 —— 顺序是「符号 → 数值 → 滑臂条」
  return QRectF(-20.0, 32.0, 40.0, 8.0);
}

QRectF ComponentItem::symbolRect() const
{
  // 变换必须和 shape() / paint() 一致：先镜像再旋转
  QTransform symbolTransform;
  symbolTransform.scale(m_comp.mirrorX ? -1.0 : 1.0, m_comp.mirrorY ? -1.0 : 1.0);
  symbolTransform.rotate(double(m_comp.rotation));
  const QRectF local = symbolTransform.mapRect(symbolShape(m_comp.type).boundingRect());
  return mapRectToScene(local);
}

QRectF ComponentItem::refLabelRect() const
{
  if(m_comp.type == ComponentType::Ground)
    return QRectF();   // 接地文字按 value 标签处理
  if(m_comp.refdes.isEmpty())
    return QRectF();
  // 测试点的标号是单独画的（位置随旋转走），这里按同一套规则算出来，
  // 否则光点符号那根小棍儿根本点不中
  if(isVoltageTap(m_comp.type)) {
    const QPointF at = probeLabelAnchor();
    // 画的时候文字是居中排在 80×18 的盒子里，命中区只取文字本身那么宽：
    // 否则 90° / 270° 时那个大盒子会盖住符号，按本体反倒拖走了标号
    QFont font;
    font.setPointSizeF(8.5);
    font.setBold(true);
    const qreal w = QFontMetricsF(font).horizontalAdvance(m_comp.refdes) + 10.0;
    return QRectF(at.x() - w / 2.0, at.y() - 9.0, w, 18.0);
  }
  QRectF refRect, valueRect;
  int refAlign = 0, valueAlign = 0;
  labelLayout(&refRect, &refAlign, &valueRect, &valueAlign);
  return tightenLabelRect(refRect, refAlign, m_comp.refdes, true);
}

QRectF ComponentItem::valueLabelRect() const
{
  if(m_comp.type == ComponentType::Ground) {
    const GroundTextPlacement placement = groundTextPlacement(m_comp);
    const QString label = groundKindName(m_comp.groundKind);
    QFont font;
    font.setPointSizeF(8.5);
    font.setBold(false);
    const qreal w = QFontMetricsF(font).horizontalAdvance(label) + 10.0;
    QRectF rect(-w / 2.0, -9.0, w, 18.0);
    QTransform transform;
    transform.translate(placement.center.x() + m_comp.valueLabelOffset.x(),
                        placement.center.y() + m_comp.valueLabelOffset.y());
    transform.rotate(placement.rotation);
    return transform.mapRect(rect);
  }
  const QString text = m_comp.displayValue();
  if(text.isEmpty())
    return QRectF();
  QRectF refRect, valueRect;
  int refAlign = 0, valueAlign = 0;
  labelLayout(&refRect, &refAlign, &valueRect, &valueAlign);
  return tightenLabelRect(valueRect, valueAlign, text, false);
}

bool ComponentItem::sliderContains(const QPointF & itemPos) const
{
  if(m_comp.type != ComponentType::Potentiometer)
    return false;
  return sliderRect().adjusted(-3.0, -3.0, 3.0, 3.0).contains(itemPos);
}

void ComponentItem::setWiperFromSlider(const QPointF & itemPos)
{
  const QRectF track = sliderRect();
  const double wiper = std::clamp((itemPos.x() - track.left() - 1.5)
                                  / (track.width() - 3.0),
                                  0.0, 1.0);
  if(qFuzzyCompare(wiper + 1.0, m_comp.wiper + 1.0))
    return;
  m_comp.wiper = wiper;
  update();
  emit componentChanged();
}

void ComponentItem::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
  // 按在标号 / 数值上时拖的是标签，不是元件本身
  if(event->button() == Qt::LeftButton) {
    const QPointF p = event->pos();
    // 电位器的滑臂条：先按坐标换算到符号空间（它跟着符号一起转）
    QTransform symbolTransform;
    symbolTransform.scale(m_comp.mirrorX ? -1.0 : 1.0, m_comp.mirrorY ? -1.0 : 1.0);
    symbolTransform.rotate(double(m_comp.rotation));
    const QPointF symbolPoint = symbolTransform.inverted().map(p);
    if(sliderContains(symbolPoint)) {
      m_sliderDrag = true;
      setWiperFromSlider(symbolPoint);
      setSelected(true);
      event->accept();
      return;
    }
    // 压在符号本体上一律算拖元件；只有落在符号外面、又确实在文字上时才拖标签，
    // 免得旋转之后「拖本体」变成「拖位号」
    if(symbolContains(p)) {
      QGraphicsObject::mousePressEvent(event);
      emit moveStarted();   // 先让基类处理（它会更新选中状态）
      return;
    }
    if(refLabelRect().contains(p)) {
      m_labelDrag = LabelDrag::Refdes;
      m_labelPressPos = p;
      m_labelStartOffset = m_comp.refLabelOffset;
      event->accept();
      return;
    }
    if(valueLabelRect().contains(p)) {
      m_labelDrag = LabelDrag::Value;
      m_labelPressPos = p;
      m_labelStartOffset = m_comp.valueLabelOffset;
      event->accept();
      return;
    }
  }
  QGraphicsObject::mousePressEvent(event);
}

void ComponentItem::mouseMoveEvent(QGraphicsSceneMouseEvent * event)
{
  if(m_sliderDrag) {
    QTransform symbolTransform;
    symbolTransform.scale(m_comp.mirrorX ? -1.0 : 1.0, m_comp.mirrorY ? -1.0 : 1.0);
    symbolTransform.rotate(double(m_comp.rotation));
    setWiperFromSlider(symbolTransform.inverted().map(event->pos()));
    event->accept();
    return;
  }

  if(m_labelDrag == LabelDrag::None) {
    QGraphicsObject::mouseMoveEvent(event);
    return;
  }
  const QPointF offset = m_labelStartOffset + (event->pos() - m_labelPressPos);
  if(m_labelDrag == LabelDrag::Refdes)
    m_comp.refLabelOffset = offset;
  else
    m_comp.valueLabelOffset = offset;

  prepareGeometryChange(); // 标签跑远了包围盒要跟着变大
  update();
  emit componentChanged();
  event->accept();
}

void ComponentItem::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
  if(m_sliderDrag) {
    m_sliderDrag = false;
    event->accept();
    emit componentChanged();   // 拖动结束再记一次，历史里落在最终位置
    return;
  }
  if(m_labelDrag != LabelDrag::None) {
    m_labelDrag = LabelDrag::None;
    event->accept();
    return;
  }
  QGraphicsObject::mouseReleaseEvent(event);
  emit moveFinished();
}

void ComponentItem::setComponent(const Component & comp)
{
  const bool geometryChanged = comp.rotation != m_comp.rotation
                               || comp.relayKind != m_comp.relayKind
                               || comp.refLabelOffset != m_comp.refLabelOffset
                               || comp.valueLabelOffset != m_comp.valueLabelOffset;
  if(geometryChanged)
    prepareGeometryChange();
  m_comp = comp;
  if(pos() != comp.pos)
    setPos(comp.pos);
  update();
  emit componentChanged();
}

void ComponentItem::setRefdes(const QString & refdes)
{
  if(m_comp.refdes == refdes)
    return;
  m_comp.refdes = refdes;
  update();
  emit componentChanged();
}

void ComponentItem::setValue(double value)
{
  if(qFuzzyCompare(m_comp.value, value))
    return;
  m_comp.value = value;
  update();
  emit componentChanged();
}

void ComponentItem::setRotationAngle(int degrees)
{
  // 允许任意角度（15°、45°…），不再吸附到 90° 的整数倍。
  // 引脚会跟着转；网表按 10 px 网格取整，所以只要导线端点落在这个网格点上就能连上。
  int normalized = ((degrees % 360) + 360) % 360;
  if(!supportsRotation(m_comp.type))
    normalized = 0;
  if(m_comp.rotation == normalized)
    return;
  prepareGeometryChange();
  m_comp.rotation = normalized;
  // 旋转会换掉标签的默认摆放位置（横放时在上/下，竖放时在左/右），
  // 之前拖出来的偏移就失去意义了，这里一并还原
  m_comp.refLabelOffset = QPointF();
  m_comp.valueLabelOffset = QPointF();
  update();
  emit componentChanged();
}

void ComponentItem::setClosed(bool closed)
{
  if(m_comp.closed == closed)
    return;
  m_comp.closed = closed;
  update();
  emit componentChanged();
}

QVector<QPointF> ComponentItem::pinScenePositions() const
{
  return m_comp.pinPositions();
}

void ComponentItem::resetLabelOffsets()
{
  if(m_comp.refLabelOffset.isNull() && m_comp.valueLabelOffset.isNull())
    return;
  prepareGeometryChange();
  m_comp.refLabelOffset = QPointF();
  m_comp.valueLabelOffset = QPointF();
  update();
  emit componentChanged();
}

void ComponentItem::setMirrored(bool horizontal, bool vertical)
{
  if(m_comp.mirrorX == horizontal && m_comp.mirrorY == vertical)
    return;
  prepareGeometryChange();
  m_comp.mirrorX = horizontal;
  m_comp.mirrorY = vertical;
  // 翻转同样会打乱标签的默认位置，一起还原
  m_comp.refLabelOffset = QPointF();
  m_comp.valueLabelOffset = QPointF();
  update();
  emit componentChanged();
}

QVariant ComponentItem::itemChange(GraphicsItemChange change, const QVariant & value)
{
  if(change == ItemPositionChange && scene()) {
    if(Grid::snappingSuppressed())
      return value;   // 整体旋转等操作期间不做吸附，否则刚体变换会被打散
    const QPointF p = value.toPointF();
    const double step = Grid::size();
    return QPointF(std::round(p.x() / step) * step, std::round(p.y() / step) * step);
  }
  if(change == ItemPositionHasChanged) {
    const QPointF delta = pos() - m_lastPos;
    m_lastPos = pos();
    m_comp.pos = pos();
    emit componentChanged();
    if(!qFuzzyIsNull(delta.x()) || !qFuzzyIsNull(delta.y()))
      emit movedBy(delta);
    // 探针挪了位置：重新判断它有没有落在导线上
    if(m_comp.type == ComponentType::MeasureProbe) {
      if(auto * schematic = qobject_cast<SchematicScene * >(scene()))
        schematic->updateProbeAttachments();
    }
  }
  return QGraphicsObject::itemChange(change, value);
}

void ComponentItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
  emit editRequested();
  event->accept();
}

void ComponentItem::hoverEnterEvent(QGraphicsSceneHoverEvent * event)
{
  m_hover = true;
  updateHoverCursor(event->pos());
  update();
  QGraphicsObject::hoverEnterEvent(event);
}

void ComponentItem::hoverMoveEvent(QGraphicsSceneHoverEvent * event)
{
  updateHoverCursor(event->pos());
  QGraphicsObject::hoverMoveEvent(event);
}

void ComponentItem::updateHoverCursor(const QPointF & itemPos)
{
  // 画图工具下保持工具的十字，别被元件的手形光标抢走
  auto * schematic = scene() ? qobject_cast<SchematicScene *>(scene()) : nullptr;
  if(schematic && schematic->drawingToolActive()) {
    setCursor(schematic->drawingToolCursor());
    return;
  }
  // 选择模式下把光标停在引脚上：十字光标，提示「点这里可以直接连线」。
  // 抓取半径与 SchematicView::pinNear 一致，免得看着是十字、点下去却没反应。
  // 取 9，和导线端点的抓手半径一致 —— 引脚很小，默认缩放下太难点中。
  // 注意：itemPos 在未旋转的 QGraphicsItem 局部坐标系里，而符号是按 m_comp.rotation
  // 旋转后画出来的 —— 必须先映射到场景坐标再跟 pinScenePositions() 比，否则旋转 90° 后
  // 元件两侧标签的位置会被误判成「未旋转的左右引脚」而错误显示十字光标。
  constexpr double kPinGrab = 9.0;
  const QPointF scenePos = mapToScene(itemPos);
  for(const QPointF & pin : pinScenePositions()) {
    if(QLineF(pin, scenePos).length() <= kPinGrab) {
      setCursor(QCursor(Qt::CrossCursor));
      return;
    }
  }
  setCursor(QCursor(Qt::PointingHandCursor));
}

void ComponentItem::hoverLeaveEvent(QGraphicsSceneHoverEvent * event)
{
  m_hover = false;
  unsetCursor();
  update();
  QGraphicsObject::hoverLeaveEvent(event);
}

} // namespace csm
