#include "ui/Symbols.h"
#include "ui/ComponentItem.h"
#include "core/ComponentLibrary.h"

#include <QFont>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QPainter>
#include <QPixmap>
#include <QtSvg/QSvgRenderer>
#include <QPolygonF>

#include <algorithm>

namespace csm
{

namespace
{

QPen symbolPen(const QColor & color, qreal width = 2.0)
{
  QPen pen(color, width);
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);
  return pen;
}

void drawPinDots(QPainter * p, const Component & comp, bool selected)
{
  const QVector<QPointF> offsets = pinOffsets(comp);
  if(offsets.isEmpty())
    return;
  const QColor color = selected ? Theme::selected() : Theme::pin();
  p->setPen(QPen(color, 1.3));
  p->setBrush(Theme::symbolFill());
  for(const QPointF & off : offsets)
    p->drawEllipse(off, 2.8, 2.8);
}

} // namespace

void paintVoltageSourceOverlay(QPainter * p, const Component & comp, const QColor & color)
{
  const bool generator = (comp.type == ComponentType::SignalGenerator);
  const bool currentSource = (comp.type == ComponentType::CurrentSource);
  if(comp.type != ComponentType::VoltageSource && !generator && !currentSource)
    return;

  // 交流 / 脉冲电流源：圆圈里已经有一支箭头，波形图案放不进圆心 —— 挪到
  // 圆圈右上方的外面，照样保持正立（和常见的 AC / 脉冲电流源画法一致）
  if(currentSource) {
    if(comp.enumRef<SourceFunction>("function") == SourceFunction::Constant)
      return;
    p->save();
    p->setPen(symbolPen(color, 1.8));
    p->setBrush(Qt::NoBrush);
    QPainterPath wave;
    if(comp.enumRef<SourceFunction>("function") == SourceFunction::Sine) {
      p->translate(11.4, -16.2);
      wave.moveTo(-5.8, 0.0);
      wave.cubicTo(-4.1, -4.07, -1.7, -4.07, 0.0, 0.0);
      wave.cubicTo(1.7, 4.07, 4.1, 4.07, 5.8, 0.0);
    }
    else {
      p->translate(12.55, -18.2);
      wave.moveTo(-5.0, 3.05);
      wave.lineTo(-2.1, 3.05);
      wave.lineTo(-2.1, -3.05);
      wave.lineTo(2.1, -3.05);
      wave.lineTo(2.1, 3.05);
      wave.lineTo(5.0, 3.05);
    }
    p->drawPath(wave);
    p->restore();
    return;
  }

  const bool centred = generator || (comp.enumRef<SourceFunction>("function") != SourceFunction::Constant);

  // 波形图案：画在圆心，保持正立
  if(centred) {
    p->save();
    p->setPen(symbolPen(color, 1.8));
    p->setBrush(Qt::NoBrush);
    if(generator) {
      // 四种波形各画一个小图案，一眼能认出是哪种
      QPainterPath wave;
      switch(comp.enumRef<Waveform>("waveform")) {
        case Waveform::Sine:
          wave.moveTo(-7.0, 0.0);
          wave.cubicTo(-5.0, -7.0, -2.0, -7.0, 0.0, 0.0);
          wave.cubicTo(2.0, 7.0, 5.0, 7.0, 7.0, 0.0);
          break;
        case Waveform::Square:
          wave.moveTo(-7.0, 3.0);
          wave.lineTo(-4.0, 3.0);
          wave.lineTo(-4.0, -3.0);
          wave.lineTo(1.0, -3.0);
          wave.lineTo(1.0, 3.0);
          wave.lineTo(7.0, 3.0);
          break;
        case Waveform::Triangle:
          wave.moveTo(-7.0, 3.0);
          wave.lineTo(-3.5, -4.0);
          wave.lineTo(0.0, 3.0);
          wave.lineTo(3.5, -4.0);
          wave.lineTo(7.0, 3.0);
          break;
        case Waveform::Sawtooth:
          // 两段斜坡 + 竖直回落，读起来才像锯齿
          wave.moveTo(-7.0, 3.0);
          wave.lineTo(-2.0, -4.0);
          wave.lineTo(-2.0, 3.0);
          wave.lineTo(3.0, -4.0);
          wave.lineTo(3.0, 3.0);
          wave.lineTo(7.0, -1.0);
          break;
        case Waveform::Spwm:
          // 宽窄不同的脉冲，读起来像 SPWM
          wave.moveTo(-7.0, 3.0);
          wave.lineTo(-6.0, 3.0);
          wave.lineTo(-6.0, -3.0);
          wave.lineTo(-5.0, -3.0);
          wave.lineTo(-5.0, 3.0);
          wave.lineTo(-2.0, 3.0);
          wave.lineTo(-2.0, -3.0);
          wave.lineTo(0.0, -3.0);
          wave.lineTo(0.0, 3.0);
          wave.lineTo(3.0, 3.0);
          wave.lineTo(3.0, -3.0);
          wave.lineTo(7.0, -3.0);
          break;
      }
      p->drawPath(wave);
    }
    else if(comp.enumRef<SourceFunction>("function") == SourceFunction::Sine) {
      QPainterPath wave;
      wave.moveTo(-7.0, 0.0);
      wave.cubicTo(-5.0, -7.0, -2.0, -7.0, 0.0, 0.0);
      wave.cubicTo(2.0, 7.0, 5.0, 7.0, 7.0, 0.0);
      p->drawPath(wave);
    }
    else {
      QPainterPath wave;
      wave.moveTo(-7.0, 2.0);
      wave.lineTo(-4.0, 2.0);
      wave.lineTo(-4.0, -4.0);
      wave.lineTo(1.0, -4.0);
      wave.lineTo(1.0, 2.0);
      wave.lineTo(7.0, 2.0);
      p->drawPath(wave);
    }
    p->restore();
  }

}

QRectF symbolBounds(const Component & comp)
{
  if(!comp.customSymbol.isEmpty())
    return componentSymbolShape(comp).boundingRect().adjusted(-4.0, -4.0, 4.0, 4.0);
  QRectF bounds(-42.0, -27.0, 84.0, 54.0);
  if(comp.type == ComponentType::MeasureProbe)
    bounds = bounds.united(probeReadoutBox());
  else if(comp.type == ComponentType::DpdtSwitch)
    bounds = QRectF(-35.0, -35.0, 70.0, 70.0);
  return bounds;
}

QRectF probeReadoutBox()
{
  // 居中放在探针接点正上方，够放 6 行读数（画布 1 单位 ≈ 1 px，5.5pt 一行约 8 px）
  return QRectF(-46.0, -74.0, 92.0, 50.0);
}

QRectF probeReadoutBoxFor(int rotation)
{
  const QRectF box = probeReadoutBox();
  const int angle = ((rotation % 360) + 360) % 360;
  // 只按 90° 的整数倍摆：斜着放时框取最近的 90°，免得框跟着歪
  const QPointF center = box.center();
  QPointF rotated;
  switch(angle) {
    case 90:
      rotated = QPointF(-center.y(), center.x());
      break;
    case 180:
      rotated = QPointF(-center.x(), -center.y());
      break;
    case 270:
      rotated = QPointF(center.y(), -center.x());
      break;
    default:
      rotated = center;
      break;
  }
  // 尺寸不跟着转：框里是横排的一行行读数，转成竖条就装不下了。
  // 旋转只改变框摆在哪一侧。
  return QRectF(rotated.x() - box.width() / 2.0, rotated.y() - box.height() / 2.0,
                box.width(), box.height());
}

void paintProbeBox(QPainter * p, const QRectF & box, const QColor & color, qreal width)
{
  p->save();
  p->setPen(QPen(color.isValid() ? color : Theme::symbol(), width));
  p->setBrush(Theme::symbolFill());   // 框里填符号底色（和别的元件一样）
  p->drawRoundedRect(box, 3.0, 3.0);
  p->restore();
}

void paintProbeLead(QPainter * p, const QRectF & box, const QColor & color, qreal width)
{
  // 接点（原点）到框最近那一边的一小段
  const QPointF attach(std::clamp(0.0, box.left(), box.right()),
                       std::clamp(0.0, box.top(), box.bottom()));
  p->save();
  p->setPen(QPen(color.isValid() ? color : Theme::symbol(), width));
  p->drawLine(QPointF(0.0, 0.0), attach);
  p->restore();
}

void paintProbeText(QPainter * p, const QRectF & box, const QStringList & lines,
                    const QColor & color)
{
  if(lines.isEmpty())
    return;
  p->save();
  QFont font = p->font();
  font.setPointSizeF(5.5);
  p->setFont(font);
  p->setPen(color);
  const double lineHeight = box.height() / std::max<qsizetype>(1, lines.size());
  double y = box.top();
  for(const QString & line : lines) {
    p->drawText(QRectF(box.left() + 3.0, y, box.width() - 6.0, lineHeight),
                Qt::AlignLeft | Qt::AlignVCenter, line);
    y += lineHeight;
  }
  p->restore();
}

QPainterPath symbolShape(ComponentType type)
{
  QPainterPath path;
  if(type == ComponentType::Ground) {
    path.addRoundedRect(QRectF(-14.0, -6.0, 28.0, 34.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::NetLabel) {
    // 引脚附近先给一个方块；旗标本体的命中区由 ComponentItem::shape()
    // 按当前旋转和名字长度补上
    path.addRoundedRect(QRectF(-26.0, -26.0, 52.0, 52.0), 4.0, 4.0);
    return path;
  }
  if(isControlledSource(type)) {
    // 没有外框了，命中区由几段窄条组成：上下引线、左右两支路、圆圈
    path.addRect(QRectF(-20.0, -22.0, 40.0, 4.0));
    path.addRect(QRectF(-20.0, 18.0, 40.0, 4.0));
    path.addRect(QRectF(-12.0, -20.0, 4.0, 40.0));
    path.addRect(QRectF(8.0, -20.0, 4.0, 40.0));
    path.addEllipse(QPointF(10.0, 0.0), 9.0, 9.0);
    return path;
  }
  if(type == ComponentType::OpAmp) {
    // 三角形本体即可，别把整块外接矩形都算成命中区，否则会把背后的导线抢走
    QPolygonF tri;
    tri << QPointF(-26.0, -22.0) << QPointF(-26.0, 22.0) << QPointF(24.0, 0.0);
    path.addPolygon(tri);
    path.closeSubpath();
    return path;
  }
  if(type == ComponentType::PushButton) {
    // 符号比两端元件高（按杆伸到 -24），命中区也跟着高一点
    path.addRoundedRect(QRectF(-30.0, -24.0, 60.0, 30.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::SpdtSwitch || type == ComponentType::DpdtSwitch) {
    // 两掷开关比两端元件高，命中区按整个符号的外框给；引脚处再加小圆
    const QRectF box = type == ComponentType::SpdtSwitch
                       ? QRectF(-30.0, -20.0, 60.0, 40.0)
                       : QRectF(-30.0, -30.0, 60.0, 60.0);
    path.addRoundedRect(box, 4.0, 4.0);
    for(const QPointF & pin : pinOffsets(type))
      path.addEllipse(pin, 5.0, 5.0);
    return path;
  }
  if(type == ComponentType::LogicGate) {
    path.addRoundedRect(QRectF(-24.0, -18.0, 48.0, 36.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::Transformer) {
    path.addRoundedRect(QRectF(-30.0, -22.0, 60.0, 44.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::Ob2362) {
    path.addRoundedRect(QRectF(-24.0, -26.0, 48.0, 52.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::Tl431) {
    path.addRoundedRect(QRectF(-22.0, -20.0, 44.0, 40.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::Optocoupler) {
    path.addRoundedRect(QRectF(-30.0, -22.0, 60.0, 44.0), 4.0, 4.0);
    return path;
  }
  if(isThreeTerminalDevice(type)) {
    // 体二极管画在 x = 25~35，命中区跟着往右让到 36，
    // 否则点在二极管上选不中这个元件
    path.addRoundedRect(QRectF(-16.0, -16.0, 52.0, 32.0), 4.0, 4.0);
    return path;
  }
  if(type == ComponentType::Potentiometer) {
    path.addRoundedRect(QRectF(-22.0, -10.0, 44.0, 20.0), 3.0, 3.0);
    path.addRect(QRectF(-6.0, -30.0, 12.0, 22.0));
    return path;
  }
  if(type == ComponentType::Multimeter) {
    // 表盘半径 15，比通用两端元件的命中区（±12）大一圈，按通用的给会
    // 既点不中表盘上下沿、标签也会压在圆圈上
    path.addEllipse(QPointF(0.0, 0.0), 16.0, 16.0);
    path.addRect(QRectF(-30.0, -11.0, 60.0, 22.0));
    return path;
  }
  if(type == ComponentType::DiffProbe || type == ComponentType::CurrentProbe) {
    // 圆圈半径 14（和电压源一样），命中区跟着高一点
    path.addEllipse(QPointF(0.0, 0.0), 15.0, 15.0);
    path.addRect(QRectF(-30.0, -12.0, 60.0, 24.0));
    return path;
  }
  if(type == ComponentType::MeasureProbe) {
    // 探针本体 = 读数框 + 一小段引线 + 接点小球
    QPainterPath probe;
    probe.addRoundedRect(probeReadoutBox(), 3.0, 3.0);
    probe.addRect(QRectF(-5.0, probeReadoutBox().bottom() - 2.0, 10.0,
                         -probeReadoutBox().bottom() + 6.0));
    return probe;
  }
  if(isVoltageTap(type)) {
    // 符号本体只有一根短棍 + 一个小圈，命中区给得比图形略大一点（还是贴着它），
    // 免得必须点在那条细线上
    path.addRoundedRect(QRectF(-9.0, -24.0, 18.0, 27.0), 6.0, 6.0);
    return path;
  }
  // 两端元件：贴着符号本体，高度收到 ±12，避免把旁边经过的导线挡住
  path.addRoundedRect(QRectF(-30.0, -12.0, 60.0, 24.0), 4.0, 4.0);
  path.addEllipse(QPointF(-30.0, 0.0), 5.0, 5.0);
  path.addEllipse(QPointF(30.0, 0.0), 5.0, 5.0);
  return path;
}

namespace
{

QPolygonF jsonPolygon(const QJsonArray & points)
{
  QPolygonF polygon;
  for(const QJsonValue & value : points) {
    QPointF point;
    if(value.isArray()) {
      const QJsonArray pair = value.toArray();
      if(pair.size() >= 2)
        point = QPointF(pair.at(0).toDouble(), pair.at(1).toDouble());
    }
    else if(value.isObject()) {
      const QJsonObject object = value.toObject();
      point = QPointF(object.value(QStringLiteral("x")).toDouble(),
                      object.value(QStringLiteral("y")).toDouble());
    }
    polygon.append(point);
  }
  return polygon;
}

QPainterPath pathFromCommands(const QJsonArray & commands)
{
  QPainterPath path;
  for(const QJsonValue & value : commands) {
    const QJsonArray command = value.toArray();
    if(command.isEmpty())
      continue;
    const QString op = command.at(0).toString().toUpper();
    const auto number = [&command](int index) {
      return index < command.size() ? command.at(index).toDouble() : 0.0;
    };
    if(op == QLatin1String("M")) {
      path.moveTo(number(1), number(2));
    }
    else if(op == QLatin1String("L")) {
      path.lineTo(number(1), number(2));
    }
    else if(op == QLatin1String("Q")) {
      path.quadTo(number(1), number(2), number(3), number(4));
    }
    else if(op == QLatin1String("C")) {
      path.cubicTo(number(1), number(2), number(3), number(4), number(5), number(6));
    }
    else if(op == QLatin1String("Z")) {
      path.closeSubpath();
    }
  }
  return path;
}

QColor glowColor(const QColor & base, double glow)
{
  if(glow <= 0.01)
    return base;
  const QColor hot(255, 72, 24);
  const double amount = std::min(1.0, glow);
  return QColor(int(base.red() + (hot.red() - base.red()) * amount),
                int(base.green() + (hot.green() - base.green()) * amount),
                int(base.blue() + (hot.blue() - base.blue()) * amount));
}

QPainterPath customSymbolPath(const QJsonArray & symbol)
{
  QPainterPath path;
  for(const QJsonValue & value : symbol) {
    const QJsonObject object = value.toObject();
    const QString type = object.value(QStringLiteral("type")).toString();
    if(type == QLatin1String("line")) {
      path.moveTo(object.value(QStringLiteral("x1")).toDouble(),
                  object.value(QStringLiteral("y1")).toDouble());
      path.lineTo(object.value(QStringLiteral("x2")).toDouble(),
                  object.value(QStringLiteral("y2")).toDouble());
    }
    else if(type == QLatin1String("polyline")) {
      const QPolygonF polygon = jsonPolygon(object.value(QStringLiteral("points")).toArray());
      if(!polygon.isEmpty()) {
        path.moveTo(polygon.first());
        for(int i = 1; i < polygon.size(); ++i)
          path.lineTo(polygon.at(i));
      }
    }
    else if(type == QLatin1String("polygon")) {
      const QPolygonF polygon = jsonPolygon(object.value(QStringLiteral("points")).toArray());
      if(!polygon.isEmpty()) {
        path.addPolygon(polygon);
        path.closeSubpath();
      }
    }
    else if(type == QLatin1String("path")) {
      path.addPath(pathFromCommands(object.value(QStringLiteral("commands")).toArray()));
    }
    else if(type == QLatin1String("arc")) {
      const QRectF rect(object.value(QStringLiteral("x")).toDouble(),
                        object.value(QStringLiteral("y")).toDouble(),
                        object.value(QStringLiteral("w")).toDouble(),
                        object.value(QStringLiteral("h")).toDouble());
      const double start = object.value(QStringLiteral("start")).toDouble(90.0);
      const double span = object.value(QStringLiteral("span")).toDouble(180.0);
      path.arcMoveTo(rect, start);
      path.arcTo(rect, start, span);
    }
    else if(type == QLatin1String("rect")) {
      const QRectF rect(object.value(QStringLiteral("x")).toDouble(),
                        object.value(QStringLiteral("y")).toDouble(),
                        object.value(QStringLiteral("w")).toDouble(),
                        object.value(QStringLiteral("h")).toDouble());
      const double radius = object.value(QStringLiteral("radius")).toDouble(0.0);
      if(radius > 0.0)
        path.addRoundedRect(rect, radius, radius);
      else
        path.addRect(rect);
    }
    else if(type == QLatin1String("circle")) {
      const double radius = object.value(QStringLiteral("r")).toDouble();
      path.addEllipse(QPointF(object.value(QStringLiteral("x")).toDouble(),
                              object.value(QStringLiteral("y")).toDouble()),
                      radius, radius);
    }
    else if(type == QLatin1String("ellipse")) {
      path.addEllipse(QPointF(object.value(QStringLiteral("x")).toDouble(),
                              object.value(QStringLiteral("y")).toDouble()),
                      object.value(QStringLiteral("rx")).toDouble(),
                      object.value(QStringLiteral("ry")).toDouble());
    }
    else if(type == QLatin1String("text")) {
      QFont font;
      font.setPointSizeF(8.5);
      const QString text = object.value(QStringLiteral("text")).toString();
      const double w = object.value(QStringLiteral("w")).toDouble(0.0);
      const double h = object.value(QStringLiteral("h")).toDouble(0.0);
      if(w > 0.0 && h > 0.0) {
        path.addRect(QRectF(object.value(QStringLiteral("x")).toDouble(),
                            object.value(QStringLiteral("y")).toDouble(), w, h));
      }
      else {
        const double width = QFontMetricsF(font).horizontalAdvance(text) + 8.0;
        path.addRect(QRectF(object.value(QStringLiteral("x")).toDouble() - width / 2.0,
                            object.value(QStringLiteral("y")).toDouble() - 9.0,
                            width, 18.0));
      }
    }
  }
  return path;
}

void paintCustomSymbol(QPainter * painter, const QJsonArray & symbol,
                       int rotation = 0, bool mirrorX = false, bool mirrorY = false,
                       const Component * component = nullptr, double glow = 0.0)
{
  for(const QJsonValue & value : symbol) {
    const QJsonObject object = value.toObject();
    const QString type = object.value(QStringLiteral("type")).toString();
    painter->save();
    QPen pen = painter->pen();
    if(object.contains(QStringLiteral("penWidth")))
      pen.setWidthF(object.value(QStringLiteral("penWidth")).toDouble(pen.widthF()));
    if(object.value(QStringLiteral("dash")).toBool(false))
      pen.setStyle(Qt::DashLine);
    if(object.value(QStringLiteral("glowStroke")).toBool(false))
      pen.setColor(glowColor(pen.color(), glow));
    painter->setPen(pen);
    const QString fill = object.value(QStringLiteral("fill")).toString();
    if(fill == QLatin1String("symbolFill"))
      painter->setBrush(Theme::symbolFill());
    else if(fill == QLatin1String("ledGlow"))
      painter->setBrush(glowColor(pen.color(), glow));
    else if(object.value(QStringLiteral("filled")).toBool(false))
      painter->setBrush(pen.color());
    else
      painter->setBrush(Qt::NoBrush);
    if(type == QLatin1String("line")) {
      painter->drawLine(QPointF(object.value(QStringLiteral("x1")).toDouble(),
                                object.value(QStringLiteral("y1")).toDouble()),
                        QPointF(object.value(QStringLiteral("x2")).toDouble(),
                                object.value(QStringLiteral("y2")).toDouble()));
    }
    else if(type == QLatin1String("polyline")) {
      const QPolygonF polygon = jsonPolygon(object.value(QStringLiteral("points")).toArray());
      if(!polygon.isEmpty())
        painter->drawPolyline(polygon);
    }
    else if(type == QLatin1String("polygon")) {
      const QPolygonF polygon = jsonPolygon(object.value(QStringLiteral("points")).toArray());
      if(!polygon.isEmpty())
        painter->drawPolygon(polygon);
    }
    else if(type == QLatin1String("path")) {
      painter->drawPath(pathFromCommands(object.value(QStringLiteral("commands")).toArray()));
    }
    else if(type == QLatin1String("arc")) {
      const QRectF rect(object.value(QStringLiteral("x")).toDouble(),
                        object.value(QStringLiteral("y")).toDouble(),
                        object.value(QStringLiteral("w")).toDouble(),
                        object.value(QStringLiteral("h")).toDouble());
      const double start = object.value(QStringLiteral("start")).toDouble(90.0);
      const double span = object.value(QStringLiteral("span")).toDouble(180.0);
      painter->drawArc(rect, int(start * 16.0), int(span * 16.0));
    }
    else if(type == QLatin1String("rect")) {
      const QRectF rect(object.value(QStringLiteral("x")).toDouble(),
                        object.value(QStringLiteral("y")).toDouble(),
                        object.value(QStringLiteral("w")).toDouble(),
                        object.value(QStringLiteral("h")).toDouble());
      const double radius = object.value(QStringLiteral("radius")).toDouble(0.0);
      if(radius > 0.0)
        painter->drawRoundedRect(rect, radius, radius);
      else
        painter->drawRect(rect);
    }
    else if(type == QLatin1String("circle")) {
      const double radius = object.value(QStringLiteral("r")).toDouble();
      painter->drawEllipse(QPointF(object.value(QStringLiteral("x")).toDouble(),
                                   object.value(QStringLiteral("y")).toDouble()),
                           radius, radius);
    }
    else if(type == QLatin1String("ellipse")) {
      painter->drawEllipse(QPointF(object.value(QStringLiteral("x")).toDouble(),
                                   object.value(QStringLiteral("y")).toDouble()),
                           object.value(QStringLiteral("rx")).toDouble(),
                           object.value(QStringLiteral("ry")).toDouble());
    }
    else if(type == QLatin1String("text")) {
      QString text = object.value(QStringLiteral("text")).toString();
      if(text.isEmpty() && component
         && object.value(QStringLiteral("variable")).toString()
         == QLatin1String("multimeterModeLetter"))
        text = multimeterModeLetter(component->enumRef<MultimeterMode>("multimeterMode"));
      QFont font = painter->font();
      font.setPointSizeF(object.value(QStringLiteral("fontSize")).toDouble(8.5));
      if(object.value(QStringLiteral("shrinkForLongText")).toBool(false) && text.size() > 1)
        font.setPointSizeF(6.5);
      font.setBold(object.value(QStringLiteral("bold")).toBool(false));
      painter->setFont(font);
      const double x = object.value(QStringLiteral("x")).toDouble();
      const double y = object.value(QStringLiteral("y")).toDouble();
      const double w = object.value(QStringLiteral("w")).toDouble(0.0);
      const double h = object.value(QStringLiteral("h")).toDouble(0.0);
      QRectF rect;
      if(w > 0.0 && h > 0.0) {
        rect = QRectF(x, y, w, h);
      }
      else {
        const double width = QFontMetricsF(font).horizontalAdvance(text) + 8.0;
        rect = QRectF(x - width / 2.0, y - 9.0, width, 18.0);
      }
      const QString halign = object.value(QStringLiteral("align")).toString().toLower();
      const QString valign = object.value(QStringLiteral("valign")).toString().toLower();
      Qt::Alignment align = Qt::AlignHCenter;
      if(halign == QLatin1String("left"))
        align = Qt::AlignLeft;
      else if(halign == QLatin1String("right"))
        align = Qt::AlignRight;
      if(valign == QLatin1String("top"))
        align |= Qt::AlignTop;
      else if(valign == QLatin1String("bottom"))
        align |= Qt::AlignBottom;
      else
        align |= Qt::AlignVCenter;
      if(object.value(QStringLiteral("counterRotate")).toBool(false)) {
        painter->save();
        painter->translate(rect.center());
        painter->rotate(-double(rotation));
        painter->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
        painter->drawText(QRectF(-rect.width() / 2.0, -rect.height() / 2.0,
                                 rect.width(), rect.height()),
                          align, text);
        painter->restore();
      }
      else {
        painter->drawText(rect, align, text);
      }
    }
    painter->restore();
  }
}

} // namespace

QPainterPath componentSymbolShape(const Component & comp)
{
  if(comp.customSymbol.isEmpty())
    return symbolShape(comp.type);
  QPainterPath path = customSymbolPath(comp.customSymbol);
  for(const QPointF & pin : pinOffsets(comp))
    path.addEllipse(pin, 5.0, 5.0);
  return path;
}

void paintSymbol(QPainter * p, const Component & comp, bool selected, bool showPins, int rotation,
                 bool mirrorX, bool mirrorY, double glow, double heat)
{
  QColor color = selected ? Theme::selected() : Theme::symbol();
  if(heat > 0.01) {
    // 红温：符号颜色朝炽红过渡，heat = 1 时基本是暗红
    const QColor hot(200, 30, 10);
    const double h = std::min(1.0, heat);
    color = QColor(int(color.red() + (hot.red() - color.red()) * h),
                   int(color.green() + (hot.green() - color.green()) * h),
                   int(color.blue() + (hot.blue() - color.blue()) * h));
  }
  const QPen pen = symbolPen(color, selected ? 2.4 : 2.0);

  p->save();
  p->setPen(pen);
  p->setBrush(Qt::NoBrush);

  if(!comp.customSymbol.isEmpty()) {
    paintCustomSymbol(p, comp.customSymbol, rotation, mirrorX, mirrorY, &comp, glow);
    p->restore();
    return;
  }
  if(const BuiltinSymbolDefinition * definition = builtinSymbolFor(comp)) {
    paintCustomSymbol(p, definition->symbol, rotation, mirrorX, mirrorY, &comp, glow);
    p->restore();
    return;
  }

  switch(comp.type) {
    case ComponentType::NetLabel: {
        // 网络标签的旗标跟着元件转，但文字永远不倒着写：
        //   0°   旗标向右、文字横排
        //   90°  旗标向上、文字竖排（自下而上）
        //   180° 旗标向左、文字仍然横排（只翻位置不翻字）
        //   270° 旗标向下、文字竖排
        const QString name = comp.text("netLabel").isEmpty() ? QStringLiteral("NET") : comp.text("netLabel");
        QFont font = p->font();
        font.setPointSizeF(7.5);
        font.setBold(true);
        p->setFont(font);
        const QFontMetricsF fm(font);
        const qreal textW = fm.horizontalAdvance(name);
        const qreal h = 16.0;
        const qreal x0 = 6.0;
        const qreal w = textW + 12.0;

        const int rot = ((rotation % 360) + 360) % 360;
        // 旗标朝向（逆时针）：0° 右、90° 上、180° 左、270° 下
        // 整个标签当作一块整体转：90° 时文字自下而上，270° 时自上而下，
        // 这样四个角度看着都是「跟着元件转」，而不是文字一直横着拧。
        const bool positive = (rot != 180); // 180° 时画在 -x
        const qreal dx = positive ? 1.0 : -1.0;
        const qreal bx = positive ? x0 : -(x0 + w);

        p->save();
        // 元件整体是按 painter->rotate(+rotation) 转的，而且「旋转」动作给的是
        // rotation-90（逆时针），于是 R=270 才是「转一次」。旗标必须跟着同一套
        // 变换走：R=90 朝下、R=270 朝上，否则和别的元件转起来方向相反。
        p->rotate(-double(rotation)); // 先抵消元件自身的旋转
        if(rot == 90)
          p->rotate(90.0); // 顺时针竖起（文字自上而下）
        else if(rot == 270)
          p->rotate(-90.0); // 逆时针竖起（文字自下而上）
        if(mirrorX)
          p->scale(-1.0, 1.0);

        p->drawLine(QPointF(0.0, 0.0), QPointF(dx * x0, 0.0));
        p->setBrush(Theme::symbolFill());
        p->drawRoundedRect(QRectF(bx, -h / 2.0, w, h), 3.0, 3.0);
        p->setBrush(Qt::NoBrush);
        p->drawText(QRectF(bx + 6.0, -h / 2.0, textW + 1.0, h),
                    Qt::AlignVCenter | Qt::AlignLeft, name);
        p->restore();
        break;
      }

    case ComponentType::Ground: {
        p->drawLine(QPointF(0.0, 0.0), QPointF(0.0, 13.0));
        if(comp.enumRef<GroundKind>("groundKind") == GroundKind::Earth) {
          // 保护地/大地：一条横杠 + 三道斜线
          p->setPen(symbolPen(color, 2.6));
          p->drawLine(QPointF(-11.0, 13.0), QPointF(11.0, 13.0));
          p->setPen(symbolPen(color, 2.2));
          for(int i = 0; i < 3; ++i) {
            const double x = -8.0 + i * 8.0;
            p->drawLine(QPointF(x, 15.0), QPointF(x - 3.0, 22.0));
          }
          break;
        }
        p->setPen(symbolPen(color, 2.6));
        p->drawLine(QPointF(-11.0, 13.0), QPointF(11.0, 13.0));
        if(comp.enumRef<GroundKind>("groundKind") == GroundKind::Agnd) {
          // 模拟地：两横杠 + 一个小三角（空心）
          p->drawLine(QPointF(-7.0, 18.0), QPointF(7.0, 18.0));
          QPolygonF tri;
          tri << QPointF(-4.0, 21.0) << QPointF(4.0, 21.0) << QPointF(0.0, 26.0);
          p->setBrush(Qt::NoBrush);
          p->drawPolygon(tri);
        }
        else if(comp.enumRef<GroundKind>("groundKind") == GroundKind::Dgnd) {
          // 数字地：三横杠，最下面一杠画成虚线状（两段）
          p->drawLine(QPointF(-7.0, 18.0), QPointF(7.0, 18.0));
          p->drawLine(QPointF(-5.0, 23.0), QPointF(-1.0, 23.0));
          p->drawLine(QPointF(1.0, 23.0), QPointF(5.0, 23.0));
        }
        else if(comp.enumRef<GroundKind>("groundKind") == GroundKind::Pgnd) {
          // 功率地：三横杠加粗
          p->setPen(symbolPen(color, 3.4));
          p->drawLine(QPointF(-7.0, 18.0), QPointF(7.0, 18.0));
          p->drawLine(QPointF(-3.0, 23.0), QPointF(3.0, 23.0));
        }
        else {
          p->drawLine(QPointF(-7.0, 18.0), QPointF(7.0, 18.0));
          p->drawLine(QPointF(-3.0, 23.0), QPointF(3.0, 23.0));
        }
        break;
      }
    default:
      break;
  }

  if(showPins)
    drawPinDots(p, comp, selected);

  p->restore();
}

QIcon svgIcon(const QString & path, bool forceFallback)
{
  if(!forceFallback) {
    QIcon icon(path);
    // 光看 isNull() 不够：没有 SVG 图标插件时 QIcon 可能既不为空、又渲染不出
    // 任何像素（pixmap 尺寸为 0）。两种情况下都要走下面的兜底。
    if(!icon.isNull() && !icon.pixmap(24, 24).isNull()
       && icon.pixmap(24, 24).width() > 0)
      return icon;
  }

  QIcon icon;
  QSvgRenderer renderer(path);
  if(!renderer.isValid())
    return icon;

  for(int size : {
    16, 22, 24, 32, 48, 64, 128
  }) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&painter);
    painter.end();
    icon.addPixmap(pixmap);
  }
  return icon;
}

QIcon iconForDarkSurface(const QIcon & source, int size)
{
  if(source.isNull())
    return source;

  const qreal ratio = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
  QImage image = source.pixmap(QSize(size, size), ratio).toImage().convertToFormat(QImage::Format_ARGB32);
  if(image.isNull())
    return source;

  for(int y = 0; y < image.height(); ++y) {
    for(int x = 0; x < image.width(); ++x) {
      QColor color = image.pixelColor(x, y);
      if(color.alpha() == 0)
        continue;
      float h = 0.0F;
      float s = 0.0F;
      float l = 0.0F;
      float a = 0.0F;
      color.getHslF(&h, &s, &l, &a);
      if(s < 0.25F) {
        // 中性色：深浅对调（#334155 → 浅灰、#e2e8f0 → 深灰）
        l = 1.0F - l;
      }
      else {
        // 有彩色：保住色相，把亮度抬到深底上看得清的位置
        l = qBound(0.0F, l * 0.45F + 0.45F, 0.85F);
      }
      color.setHslF(h < 0 ? 0 : h, s, l, a);
      image.setPixelColor(x, y, color);
    }
  }

  QPixmap pixmap = QPixmap::fromImage(image);
  pixmap.setDevicePixelRatio(ratio);
  return QIcon(pixmap);
}

QIcon tintIcon(const QIcon & source, const QColor & color, int size)
{
  if(source.isNull())
    return source;

  const qreal ratio = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
  QPixmap pixmap = source.pixmap(QSize(size, size), ratio);
  if(pixmap.isNull())
    return source;
  pixmap.setDevicePixelRatio(ratio);

  QPainter painter(&pixmap);
  painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
  painter.fillRect(pixmap.rect(), color);
  painter.end();

  return QIcon(pixmap);
}

QIcon themedSvgIcon(const QString & path, int size, const QColor & color)
{
  QSvgRenderer renderer(path);
  if(!renderer.isValid())
    return QIcon();

  const qreal ratio = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
  QPixmap pixmap(QSize(size, size) * ratio);
  pixmap.setDevicePixelRatio(ratio);
  pixmap.fill(Qt::transparent);

  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing, true);
  renderer.render(&painter, QRectF(0, 0, size, size));
  // 用源像素的 alpha 当蒙版，整体刷成主题色
  painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
  painter.fillRect(QRectF(0, 0, size, size), color.isValid() ? color : Theme::symbol());
  painter.end();

  return QIcon(pixmap);
}

QIcon componentIcon(ComponentType type, const QSize & size)
{
  Component comp;
  comp.type = type;
  comp.number("value") = 1000.0;
  comp.enumRef<SourceFunction>("function") = SourceFunction::Sine;
  comp.flag("closed") = true;
  return componentIcon(comp, size);
}

namespace
{

/// 元件库图标要画的内容（符号 + 波形叠加 + 测量探针的读数框）。
/// 调用者的画笔已在符号坐标里。
void paintIconArt(QPainter * p, const Component & comp)
{
  paintSymbol(p, comp, false, false);
  if(comp.customSymbol.isEmpty())
    paintVoltageSourceOverlay(p, comp, Theme::symbol());
  if(comp.type == ComponentType::MeasureProbe && comp.customSymbol.isEmpty()) {
    // 读数框、接到接点的小引线、框里的读数占位文字：画布上有的这里也画
    const QRectF box = probeReadoutBox();
    paintProbeLead(p, box, Theme::symbol(), 2.0);
    paintProbeBox(p, box);
    paintProbeText(p, box, ComponentItem::placeholderProbeReadout(), Theme::symbol());
  }
}

/// 实际画出来的墨迹范围的中心（符号坐标）。有些符号并不围绕原点对称
/// （接地、测试点、网络标签……），图标要按墨迹居中，不能按固定外框。
QPointF iconInkCenter(const Component & comp)
{
  const int side = 400;   // 符号坐标 ±200，足够放下任何符号
  QImage image(side, side, QImage::Format_ARGB32);
  image.fill(Qt::transparent);
  QPainter p(&image);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.translate(side / 2.0, side / 2.0);
  paintIconArt(&p, comp);
  p.end();

  int minX = side, maxX = -1, minY = side, maxY = -1;
  for(int y = 0; y < side; ++y) {
    for(int x = 0; x < side; ++x) {
      if(qAlpha(image.pixel(x, y)) != 0) {
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
      }
    }
  }
  if(maxX < 0)
    return QPointF(0.0, 0.0);
  // 像素 x 覆盖 [x, x+1)，所以墨迹范围是 [minX, maxX+1)
  return QPointF((minX + maxX + 1) / 2.0 - side / 2.0,
                 (minY + maxY + 1) / 2.0 - side / 2.0);
}

} // namespace

QIcon componentIcon(const Component & comp, const QSize & size)
{
  QPixmap pm(size);
  pm.fill(Qt::transparent);

  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);

  // 按符号实际占的范围定缩放（测量探针多了个读数框，用固定比例会被切掉），
  // 再按实际画出来的墨迹中心摆进格子 —— 所有图标左右、上下都居中
  const QRectF bounds = symbolBounds(comp);
  const double sx = size.width() / bounds.width();
  const double sy = size.height() / bounds.height();
  const double scale = std::min(sx, sy);
  const QPointF center = iconInkCenter(comp);
  p.translate(size.width() / 2.0, size.height() / 2.0);
  p.scale(scale, scale);
  p.translate(-center.x(), -center.y());
  paintIconArt(&p, comp);
  p.end();

  return QIcon(pm);
}

} // namespace csm
