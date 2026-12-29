#include "ui/Symbols.h"
#include "ui/ComponentItem.h"

#include <QFont>
#include <QGuiApplication>
#include <QImage>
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

/// 引脚极性标记：0 号引脚是「+」、1 号是「−」。
/// 万用表与电压源共用同一套位置，免得同一个极性在两处画得高低不一。
/// 调用时画笔已处在「符号被旋转过」的坐标系里，文字再反着转回来，
/// 保证转到哪个角度都正着读。
void drawPinPolarity(QPainter * p, int rotation, bool mirrorX, bool mirrorY)
{
  QFont font = p->font();
  font.setPointSizeF(7.0);
  font.setBold(true);
  p->save();
  p->setFont(font);
  const auto mark = [&](const QPointF & at, const QString & text) {
    p->save();
    p->translate(at);
    p->rotate(-double(rotation));
    p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
    p->drawText(QRectF(-7.0, -7.0, 14.0, 14.0), Qt::AlignCenter, text);
    p->restore();
  };
  mark(QPointF(-21.0, -8.0), QStringLiteral("+"));
  mark(QPointF(21.0, -8.0), QStringLiteral("−"));
  p->restore();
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
    if(comp.function == SourceFunction::Constant)
      return;
    p->save();
    p->setPen(symbolPen(color, 1.8));
    p->setBrush(Qt::NoBrush);
    QPainterPath wave;
    if(comp.function == SourceFunction::Sine) {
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

  const bool centred = generator || (comp.function != SourceFunction::Constant);

  // 波形图案：画在圆心，保持正立
  if(centred) {
    p->save();
    p->setPen(symbolPen(color, 1.8));
    p->setBrush(Qt::NoBrush);
    if(generator) {
      // 每种波形各画一个小图案，一眼能认出是哪种
      QPainterPath wave;
      switch(comp.waveform) {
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
        case Waveform::Noise:
          // 不规则高低折线，读起来像随机噪声
          wave.moveTo(-7.0, 2.0);
          wave.lineTo(-5.2, -3.2);
          wave.lineTo(-3.4, 1.4);
          wave.lineTo(-1.8, -2.6);
          wave.lineTo(-0.2, 3.4);
          wave.lineTo(1.4, -3.6);
          wave.lineTo(3.2, 0.8);
          wave.lineTo(4.8, -2.4);
          wave.lineTo(7.0, 2.6);
          break;
      }
      p->drawPath(wave);
    }
    else if(comp.function == SourceFunction::Sine) {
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
  QRectF bounds(-42.0, -27.0, 84.0, 54.0);
  if(comp.type == ComponentType::MeasureProbe)
    bounds = bounds.united(probeReadoutBox());
  else if(comp.type == ComponentType::DpdtSwitch)
    bounds = QRectF(-35.0, -35.0, 70.0, 70.0);
  else if(comp.type == ComponentType::Relay) {
    const QVector<QPointF> pins = pinOffsets(comp);
    double yMin = 0.0, yMax = 0.0;
    for(const QPointF & pin : pins) {
      yMin = std::min(yMin, pin.y());
      yMax = std::max(yMax, pin.y());
    }
    // 底部线圈盒比线圈引脚还要往下伸 10 px，外框多留一点
    bounds = QRectF(-38.0, yMin - 10.0, 76.0, (yMax - yMin) + 28.0);
  }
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

QPainterPath symbolShape(const Component & comp)
{
  if(comp.type != ComponentType::Relay)
    return symbolShape(comp.type);
  // 命中区覆盖线圈、引线、触点与所有引脚端点，高度随触点形式变化
  const QVector<QPointF> pins = pinOffsets(comp);
  double yMin = 0.0, yMax = 0.0;
  for(const QPointF & pin : pins) {
    yMin = std::min(yMin, pin.y());
    yMax = std::max(yMax, pin.y());
  }
  QPainterPath path;
  path.addRoundedRect(QRectF(-34.0, yMin - 6.0, 68.0, (yMax - yMin) + 24.0), 4.0, 4.0);
  return path;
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
  if(type == ComponentType::Transformer || type == ComponentType::CurrentTransformer) {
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

void paintSymbol(QPainter * p, const Component & comp, bool selected, bool showPins, int rotation,
                 bool mirrorX, bool mirrorY, double glow, double heat, double relayPull)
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

  switch(comp.type) {
    case ComponentType::Potentiometer: {
        // 和电阻一样的折线本体，滑臂从上方箭头指到本体中间 —— 一眼能认出「可调」
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-20.0, 0.0));
        p->drawLine(QPointF(20.0, 0.0), QPointF(30.0, 0.0));
        QPolygonF zigzag;
        zigzag << QPointF(-20.0, 0.0) << QPointF(-15.0, -8.0) << QPointF(-5.0, 8.0)
               << QPointF(5.0, -8.0) << QPointF(15.0, 8.0) << QPointF(20.0, 0.0);
        p->drawPolyline(zigzag);

        // 滑臂：引线 + 向下的实心箭头，箭尖落在本体上
        p->drawLine(QPointF(0.0, -30.0), QPointF(0.0, -14.0));
        p->setPen(Qt::NoPen);
        p->setBrush(color);
        QPolygonF head;
        head << QPointF(0.0, -7.0) << QPointF(-4.5, -14.0) << QPointF(4.5, -14.0);
        p->drawPolygon(head);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(color, selected ? 2.4 : 2.0));
        break;
      }

    case ComponentType::Resistor: {
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-20.0, 0.0));
        p->drawLine(QPointF(20.0, 0.0), QPointF(30.0, 0.0));
        QPolygonF zigzag;
        zigzag << QPointF(-20.0, 0.0) << QPointF(-15.0, -8.0) << QPointF(-5.0, 8.0)
               << QPointF(5.0, -8.0) << QPointF(15.0, 8.0) << QPointF(20.0, 0.0);
        p->drawPolyline(zigzag);
        break;
      }

    case ComponentType::Capacitor: {
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-5.0, 0.0));
        p->drawLine(QPointF(6.0, 0.0), QPointF(30.0, 0.0));
        p->setPen(symbolPen(color, 2.8));

        if(comp.polarized) {
          // 电解电容：正极是直板（引脚 0），负极是弯板（引脚 1）
          p->drawLine(QPointF(-5.0, -13.0), QPointF(-5.0, 13.0));
          QPainterPath arc;
          arc.moveTo(6.0, -13.0);
          arc.quadTo(-1.0, 0.0, 6.0, 13.0);
          p->setBrush(Qt::NoBrush);
          p->drawPath(arc);
          p->setPen(symbolPen(color, 1.8));
          // 正极标记
          p->drawLine(QPointF(-19.0, -18.0), QPointF(-11.0, -18.0));
          p->drawLine(QPointF(-15.0, -22.0), QPointF(-15.0, -14.0));
        }
        else {
          p->drawLine(QPointF(-5.0, -13.0), QPointF(-5.0, 13.0));
          p->drawLine(QPointF(5.0, -13.0), QPointF(5.0, 13.0));
        }
        break;
      }

    case ComponentType::Inductor: {
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-20.0, 0.0));
        p->drawLine(QPointF(20.0, 0.0), QPointF(30.0, 0.0));
        QPainterPath coil;
        coil.moveTo(-20.0, 0.0);
        for(int i = 0; i < 4; ++i) {
          const qreal x = -20.0 + i * 10.0;
          coil.cubicTo(x + 2.5, -10.0, x + 7.5, -10.0, x + 10.0, 0.0);
        }
        p->drawPath(coil);
        break;
      }

    case ComponentType::Led: {
        // 和普通二极管完全一致的画法：实心三角形朝右 + 右侧阴极竖条
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-8.0, 0.0));
        p->drawLine(QPointF(8.0, 0.0), QPointF(30.0, 0.0));
        QPolygonF triangle;
        triangle << QPointF(-8.0, -11.0) << QPointF(-8.0, 11.0) << QPointF(8.0, 0.0);

        // 点亮时三角形从主题色过渡到暖红，亮度越高越红
        QColor fill = color;
        QColor stroke = color;
        if(glow > 0.01) {
          const QColor hot(255, 72, 24);
          fill = QColor(int(color.red() + (hot.red() - color.red()) * glow),
                        int(color.green() + (hot.green() - color.green()) * glow),
                        int(color.blue() + (hot.blue() - color.blue()) * glow));
          stroke = fill;
        }
        p->setBrush(fill);
        p->drawPolygon(triangle);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(stroke, 2.8));
        p->drawLine(QPointF(8.0, -11.0), QPointF(8.0, 11.0));

        // 两个 45° 斜向右上的箭头，表示发光
        p->setPen(symbolPen(color, 1.6));
        for(int i = 0; i < 2; ++i) {
          const double dy = i * 7.0;
          p->drawLine(QPointF(12.0, -12.0 - dy), QPointF(22.0, -20.0 - dy));
          QPolygonF head;
          head << QPointF(22.0, -20.0 - dy) << QPointF(16.0, -18.0 - dy)
               << QPointF(20.0, -14.0 - dy);
          p->setBrush(color);
          p->drawPolygon(head);
          p->setBrush(Qt::NoBrush);
        }
        p->setPen(pen);
        break;
      }

    case ComponentType::Diode: {
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-8.0, 0.0));
        p->drawLine(QPointF(8.0, 0.0), QPointF(30.0, 0.0));
        QPolygonF triangle;
        triangle << QPointF(-8.0, -11.0) << QPointF(-8.0, 11.0) << QPointF(8.0, 0.0);
        p->setBrush(color);
        p->drawPolygon(triangle);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(color, 2.8));
        p->drawLine(QPointF(8.0, -11.0), QPointF(8.0, 11.0));
        break;
      }

    case ComponentType::Zener: {
        // 与普通二极管相同，只是阴极横线两端折出稳压管的「Z」形
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-8.0, 0.0));
        p->drawLine(QPointF(8.0, 0.0), QPointF(30.0, 0.0));
        QPolygonF triangle;
        triangle << QPointF(-8.0, -11.0) << QPointF(-8.0, 11.0) << QPointF(8.0, 0.0);
        p->setBrush(color);
        p->drawPolygon(triangle);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(color, 2.8));
        QPolygonF bar;
        bar << QPointF(3.0, 11.0) << QPointF(8.0, 11.0) << QPointF(8.0, -11.0)
            << QPointF(13.0, -11.0);
        p->drawPolyline(bar);
        break;
      }

    case ComponentType::OpAmp: {
        p->drawLine(QPointF(-30.0, -20.0), QPointF(-18.0, -20.0));
        p->drawLine(QPointF(-30.0, 20.0), QPointF(-18.0, 20.0));
        p->drawLine(QPointF(18.0, 0.0), QPointF(30.0, 0.0));
        QPolygonF triangle;
        triangle << QPointF(-18.0, -22.0) << QPointF(-18.0, 22.0) << QPointF(18.0, 0.0);
        p->setBrush(Theme::symbolFill());
        p->drawPolygon(triangle);
        p->setBrush(Qt::NoBrush);
        // 同相输入 +
        p->drawLine(QPointF(-13.0, -12.0), QPointF(-7.0, -12.0));
        p->drawLine(QPointF(-10.0, -15.0), QPointF(-10.0, -9.0));
        // 反相输入 −
        p->drawLine(QPointF(-13.0, 12.0), QPointF(-7.0, 12.0));
        // 电源引脚：从三角形上／下边引到 ±30，和引脚坐标一致
        if(comp.opampPowerPins) {
          p->drawLine(QPointF(0.0, -30.0), QPointF(0.0, -11.0));
          p->drawLine(QPointF(0.0, 30.0), QPointF(0.0, 11.0));
          // 小字标注，否则两个光秃秃的引脚分不清正负
          QFont small = p->font();
          small.setPointSizeF(6.0);
          p->save();
          p->setFont(small);
          p->drawText(QRectF(-18.0, -30.0, 16.0, 12.0), Qt::AlignRight | Qt::AlignVCenter,
                      QStringLiteral("V+"));
          p->drawText(QRectF(-18.0, 18.0, 16.0, 12.0), Qt::AlignRight | Qt::AlignVCenter,
                      QStringLiteral("V−"));
          p->restore();
        }
        break;
      }

    case ComponentType::LogicGate: {
        const GateKind kind = comp.gateKind;
        const int inputs = gateInputCount(kind);
        const bool curved = kind == GateKind::Or || kind == GateKind::Xor
                            || kind == GateKind::Xnor;

        // 输入 / 输出引线
        const double bodyLeft = (kind == GateKind::Xor || kind == GateKind::Xnor) ? -27.0 : -18.0;
        if(inputs == 1) {
          p->drawLine(QPointF(-30.0, 0.0), QPointF(bodyLeft, 0.0));
        }
        else {
          p->drawLine(QPointF(-30.0, -10.0), QPointF(bodyLeft, -10.0));
          p->drawLine(QPointF(-30.0, 10.0), QPointF(bodyLeft, 10.0));
        }

        QPainterPath body;
        if(kind == GateKind::Not) {
          QPolygonF tri;
          tri << QPointF(-18.0, 15.0) << QPointF(-18.0, -15.0) << QPointF(14.0, 0.0);
          body.addPolygon(tri);
          body.closeSubpath();
        }
        else if(!curved) {
          // 与门：左直边 + 右半圆。用三次贝塞尔画那半个圆 ——
          // arcTo 的扫掠方向在屏幕坐标系里容易画反，写死曲线更稳
          body.moveTo(-18.0, 16.0);
          body.lineTo(-2.0, 16.0);
          body.cubicTo(QPointF(17.0, 16.0), QPointF(17.0, -16.0), QPointF(-2.0, -16.0));
          body.lineTo(-18.0, -16.0);
          body.closeSubpath();
        }
        else {
          // 或门：右侧收成尖角，后沿内凹
          body.moveTo(-20.0, 16.0);
          body.quadTo(-8.0, 16.0, 18.0, 0.0);
          body.quadTo(-8.0, -16.0, -20.0, -16.0);
          body.quadTo(-12.0, 0.0, -20.0, 16.0);
          body.closeSubpath();
        }

        p->setBrush(Theme::symbolFill());
        p->drawPath(body);
        p->setBrush(Qt::NoBrush);

        // 异或 / 同或：后沿外面再加一条弧
        if(kind == GateKind::Xor || kind == GateKind::Xnor) {
          QPainterPath back;
          back.moveTo(-27.0, 16.0);
          back.quadTo(-19.0, 0.0, -27.0, -16.0);
          p->drawPath(back);
        }

        // 非门 / 同或门：输出端的小圆圈，再补一截引线到引脚
        if(kind == GateKind::Not) {
          p->drawEllipse(QPointF(18.0, 0.0), 4.0, 4.0);
          p->drawLine(QPointF(22.0, 0.0), QPointF(30.0, 0.0));
        }
        else if(kind == GateKind::Xnor) {
          p->drawEllipse(QPointF(22.0, 0.0), 4.0, 4.0);
          p->drawLine(QPointF(26.0, 0.0), QPointF(30.0, 0.0));
        }
        else {
          // 与门 / 或门 / 异或门的输出引脚从符号最右端算起
          // 与门的右缘在 x≈16，或门 / 异或门的尖角在 18
          p->drawLine(QPointF(kind == GateKind::And ? 16.0 : 18.0, 0.0),
                      QPointF(30.0, 0.0));
        }
        break;
      }

    case ComponentType::Npn:
    case ComponentType::Pnp: {
        const bool pnp = comp.type == ComponentType::Pnp;
        // 基极引线 + 竖条
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-8.0, 0.0));
        p->setPen(symbolPen(color, 3.0));
        p->drawLine(QPointF(-8.0, -15.0), QPointF(-8.0, 15.0));
        p->setPen(pen);
        // 集电极 / 发射极引线
        p->drawLine(QPointF(30.0, -30.0), QPointF(30.0, -14.0));
        p->drawLine(QPointF(30.0, -14.0), QPointF(-8.0, -7.0));
        p->drawLine(QPointF(30.0, 30.0), QPointF(30.0, 14.0));
        p->drawLine(QPointF(30.0, 14.0), QPointF(-8.0, 7.0));

        // 箭头：NPN 指向发射极（朝外），PNP 指向基极（朝内）
        QPolygonF arrow;
        if(pnp) {
          arrow << QPointF(-8.0, 7.0) << QPointF(6.0, 3.4) << QPointF(6.0, 10.6);
        }
        else {
          arrow << QPointF(30.0, 14.0) << QPointF(16.0, 7.4) << QPointF(16.0, 14.6);
        }
        p->setBrush(color);
        p->drawPolygon(arrow);
        p->setBrush(Qt::NoBrush);
        break;
      }

    case ComponentType::Igbt: {
        // 按常见 IGBT 符号画：栅极板 + 沟道板，集电极 / 发射极从沟道板斜着接到
        // 右侧竖线，体二极管画在那条竖线上（三角形朝下 = 集电极到发射极导通）。
        // 引脚：0 = 集电极（右上）、1 = 栅极（左）、2 = 发射极（右下）。
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0));   // 栅极引线
        p->setPen(symbolPen(color, 2.6));
        p->drawLine(QPointF(-14.0, -18.0), QPointF(-14.0, 18.0)); // 栅极板
        p->setPen(symbolPen(color, 3.0));
        p->drawLine(QPointF(-7.0, -18.0), QPointF(-7.0, 18.0));   // 沟道板
        p->setPen(pen);

        // 集电极 / 发射极：斜线 + 右侧竖线
        p->drawLine(QPointF(-7.0, -12.0), QPointF(30.0, -20.0));
        p->drawLine(QPointF(30.0, -20.0), QPointF(30.0, -30.0));
        p->drawLine(QPointF(-7.0, 12.0), QPointF(30.0, 20.0));
        p->drawLine(QPointF(30.0, 20.0), QPointF(30.0, 30.0));

        // 发射极箭头：尖端朝右下（指向发射极那一端）
        QPolygonF arrow;
        arrow << QPointF(27.0, 19.4) << QPointF(14.7, 22.3) << QPointF(17.1, 11.6);
        p->setBrush(color);
        p->drawPolygon(arrow);
        p->setBrush(Qt::NoBrush);

        // 体二极管：串在右侧竖线上，三角形朝上（阴极横线在上）
        p->drawLine(QPointF(30.0, -20.0), QPointF(30.0, -5.0));
        p->drawLine(QPointF(25.0, -5.0), QPointF(35.0, -5.0));
        QPolygonF diode;
        diode << QPointF(30.0, -5.0) << QPointF(25.0, 5.0) << QPointF(35.0, 5.0);
        p->setBrush(color);
        p->drawPolygon(diode);
        p->setBrush(Qt::NoBrush);
        p->drawLine(QPointF(30.0, 5.0), QPointF(30.0, 20.0));
        break;
      }

    case ComponentType::Nmos:
    case ComponentType::Pmos: {
        // 按常见画法：栅极板 + 三段**分开**的沟道，漏极 / 源极从上下两段横着接
        // 出去，中间那段（衬底）接到源极，体二极管单独挂在右边。
        // 引脚：0 = 漏极（右上）、1 = 栅极（左）、2 = 源极（右下）。
        const bool pChannel = comp.type == ComponentType::Pmos;

        p->drawLine(QPointF(-30.0, 0.0), QPointF(-18.0, 0.0));    // 栅极引线
        p->setPen(symbolPen(color, 2.6));
        p->drawLine(QPointF(-18.0, -18.0), QPointF(-18.0, 18.0)); // 栅极板
        p->setPen(symbolPen(color, 3.0));
        for(int i = -1; i <= 1; ++i) {                            // 三段沟道（中间留缝）
          const double y = i * 14.0;
          p->drawLine(QPointF(-10.0, y - 4.0), QPointF(-10.0, y + 4.0));
        }
        p->setPen(pen);

        // 漏极 / 源极：从上下两段横着接出去
        p->drawLine(QPointF(-10.0, -14.0), QPointF(30.0, -14.0));
        p->drawLine(QPointF(30.0, -14.0), QPointF(30.0, -30.0));
        p->drawLine(QPointF(-10.0, 14.0), QPointF(30.0, 14.0));
        p->drawLine(QPointF(30.0, 14.0), QPointF(30.0, 30.0));

        // 衬底：中间那段接到源极
        p->drawLine(QPointF(-10.0, 0.0), QPointF(14.0, 0.0));
        p->drawLine(QPointF(14.0, 0.0), QPointF(14.0, 14.0));

        // 箭头：贴着沟道画。N 沟道指向沟道（朝左），P 沟道背离沟道（朝右）
        QPolygonF arrow;
        if(pChannel)
          arrow << QPointF(6.0, 0.0) << QPointF(-8.0, -5.0) << QPointF(-8.0, 5.0);
        else
          arrow << QPointF(-8.0, 0.0) << QPointF(6.0, -5.0) << QPointF(6.0, 5.0);
        p->setBrush(color);
        p->drawPolygon(arrow);
        p->setBrush(Qt::NoBrush);

        // 体二极管：串在漏极 / 源极那条竖线上（2、3 之间），和 IGBT 的画法一致
        const double dx = 30.0;
        p->drawLine(QPointF(dx, -14.0), QPointF(dx, -6.0));
        p->drawLine(QPointF(dx, 4.0), QPointF(dx, 14.0));
        if(pChannel) {
          // P 沟道：阳极在上，三角形朝下
          p->drawLine(QPointF(dx - 5.0, 4.0), QPointF(dx + 5.0, 4.0));
          QPolygonF diode;
          diode << QPointF(dx, 4.0) << QPointF(dx - 5.0, -6.0) << QPointF(dx + 5.0, -6.0);
          p->setBrush(color);
          p->drawPolygon(diode);
          p->setBrush(Qt::NoBrush);
        }
        else {
          // N 沟道：阴极在上，三角形朝上
          p->drawLine(QPointF(dx - 5.0, -6.0), QPointF(dx + 5.0, -6.0));
          QPolygonF diode;
          diode << QPointF(dx, -6.0) << QPointF(dx - 5.0, 4.0) << QPointF(dx + 5.0, 4.0);
          p->setBrush(color);
          p->drawPolygon(diode);
          p->setBrush(Qt::NoBrush);
        }
        break;
      }

    case ComponentType::Transformer: {
        // 三绕组：左边初级（1、2）与辅助绕组（4、5），右边次级（8、6）；单绕组只有一组
        const bool dual = comp.transformerKind == TransformerKind::PrimaryAuxSecondary;
        p->setPen(symbolPen(color, 1.4));

        const auto lead = [&](const QPointF & from, const QPointF & to) {
          p->drawLine(from, to);
        };

        if(dual) {
          // 初级（y −50 … −20）
          lead(QPointF(-30.0, -50.0), QPointF(-16.0, -50.0));
          lead(QPointF(-16.0, -50.0), QPointF(-16.0, -20.0));
          lead(QPointF(-16.0, -20.0), QPointF(-30.0, -20.0));
          // 辅助绕组（y 20 … 50）
          lead(QPointF(-30.0, 20.0), QPointF(-16.0, 20.0));
          lead(QPointF(-16.0, 20.0), QPointF(-16.0, 50.0));
          lead(QPointF(-16.0, 50.0), QPointF(-30.0, 50.0));
          // 次级（y −50 … 50）
          lead(QPointF(30.0, -50.0), QPointF(16.0, -50.0));
          lead(QPointF(16.0, -50.0), QPointF(16.0, 50.0));
          lead(QPointF(16.0, 50.0), QPointF(30.0, 50.0));

          p->setPen(symbolPen(color, 2.0));
          for(int i = 0; i < 5; ++i) {
            p->drawArc(QRectF(-16.0, -50.0 + i * 6.0, 8.0, 6.0), 90 * 16, 180 * 16);
            p->drawArc(QRectF(-16.0, 20.0 + i * 6.0, 8.0, 6.0), 90 * 16, 180 * 16);
          }
          for(int i = 0; i < 10; ++i)
            p->drawArc(QRectF(8.0, -50.0 + i * 10.0, 8.0, 10.0), 90 * 16, 180 * 16);

          // 铁芯：两组绕组各一对，次级整条
          p->setPen(symbolPen(color, 2.4));
          for(const double top : {
            -50.0, 20.0
          }) {
            p->drawLine(QPointF(-2.0, top), QPointF(-2.0, top + 30.0));
            p->drawLine(QPointF(2.0, top), QPointF(2.0, top + 30.0));
          }
        }
        else {
          p->drawLine(QPointF(-30.0, -10.0), QPointF(-16.0, -10.0));
          p->drawLine(QPointF(-16.0, -10.0), QPointF(-16.0, 10.0));
          p->drawLine(QPointF(-16.0, 10.0), QPointF(-30.0, 10.0));
          p->drawLine(QPointF(30.0, -10.0), QPointF(16.0, -10.0));
          p->drawLine(QPointF(16.0, -10.0), QPointF(16.0, 10.0));
          p->drawLine(QPointF(16.0, 10.0), QPointF(30.0, 10.0));

          p->setPen(symbolPen(color, 2.0));
          for(int i = 0; i < 3; ++i) {
            const double y = -9.0 + i * 6.0;
            p->drawArc(QRectF(-16.0, y, 8.0, 6.0), 90 * 16, 180 * 16);
            p->drawArc(QRectF(8.0, y, 8.0, 6.0), 90 * 16, 180 * 16);
          }
          p->setPen(symbolPen(color, 2.4));
          p->drawLine(QPointF(-2.0, -12.0), QPointF(-2.0, 12.0));
          p->drawLine(QPointF(2.0, -12.0), QPointF(2.0, 12.0));
        }

        // 同名端圆点 + 绕组编号（数字要抵消旋转与镜像，始终正着写）
        // 次级同名端在下方时，圆点画到下端（文字仍放在上端，避免压住符号）
        const bool inverted = comp.secondaryInverted;
        QVector<QPair<QPointF, QString>> marks;
        QVector<QPointF> dots;
        if(dual) {
          // 编号与属性面板的 N1 / N2 / N3 对应
          marks = {{QPointF(-22.0, -60.0), QStringLiteral("1")},
            {QPointF(-22.0, 10.0), QStringLiteral("2")},
            {QPointF(22.0, -60.0), QStringLiteral("3")}
          };
          // 初级 1 的同名端在下端（与辅助绕组反相）
          dots = {QPointF(-22.0, -20.0), QPointF(-22.0, 20.0),
                  inverted ? QPointF(22.0, 50.0) : QPointF(22.0, -50.0)
                 };
        }
        else {
          marks = {{QPointF(-22.0, -21.0), QStringLiteral("1")},
            {QPointF(22.0, -21.0), QStringLiteral("2")}
          };
          dots = {QPointF(-22.0, -10.0),
                  inverted ? QPointF(22.0, 10.0) : QPointF(22.0, -10.0)
                 };
        }
        p->setPen(Qt::NoPen);
        p->setBrush(color);
        for(const QPointF & dot : dots)
          p->drawEllipse(dot, 2.4, 2.4);
        p->setBrush(Qt::NoBrush);

        QFont f = p->font();
        f.setPointSizeF(6.0);
        f.setBold(true);
        p->setFont(f);
        p->setPen(color);
        for(const auto & mark : marks) {
          p->save();
          p->translate(mark.first);
          p->rotate(-double(rotation));
          p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
          p->drawText(QRectF(-8.0, -5.0, 16.0, 10.0), Qt::AlignCenter, mark.second);
          p->restore();
        }
        break;
      }

    case ComponentType::CurrentTransformer: {
        // 电流互感器：左侧 1 匝穿心初级 + 右侧多匝次级，共用一对铁芯，
        // 圆点标同名端（P1 与 S1，次级反相时 S 侧圆点移到下方）
        p->setPen(symbolPen(color, 1.6));
        p->drawLine(QPointF(-30.0, -10.0), QPointF(-15.0, -10.0));
        p->drawLine(QPointF(-15.0, -10.0), QPointF(-15.0, 10.0));
        p->drawLine(QPointF(-15.0, 10.0), QPointF(-30.0, 10.0));
        p->drawLine(QPointF(30.0, -10.0), QPointF(16.0, -10.0));
        p->drawLine(QPointF(16.0, -10.0), QPointF(16.0, 10.0));
        p->drawLine(QPointF(16.0, 10.0), QPointF(30.0, 10.0));

        p->setPen(symbolPen(color, 2.0));
        // 初级：1 大匝（穿心导体一圈）
        p->drawArc(QRectF(-16.0, -10.0, 9.0, 20.0), 90 * 16, 180 * 16);
        // 次级：5 小匝
        for(int i = 0; i < 5; ++i) {
          const double y = -10.0 + i * 4.0;
          p->drawArc(QRectF(8.0, y, 8.0, 4.0), 90 * 16, 180 * 16);
        }
        // 铁芯
        p->setPen(symbolPen(color, 2.4));
        p->drawLine(QPointF(-2.0, -13.0), QPointF(-2.0, 13.0));
        p->drawLine(QPointF(2.0, -13.0), QPointF(2.0, 13.0));

        p->setPen(Qt::NoPen);
        p->setBrush(color);
        p->drawEllipse(QPointF(-21.0, -10.0), 2.4, 2.4);
        p->drawEllipse(comp.secondaryInverted ? QPointF(21.0, 10.0)
                       : QPointF(21.0, -10.0),
                       2.4, 2.4);
        break;
      }

    case ComponentType::Ob2362: {
        // SOT23-6：上 VCC、下 GND、左 FB/PRT、右 GATE/CS
        p->setPen(symbolPen(color, 1.5));
        p->setBrush(Theme::symbolFill());
        p->drawRect(QRectF(-22.0, -26.0, 44.0, 52.0));

        p->setPen(pen);
        p->drawLine(QPointF(0.0, -30.0), QPointF(0.0, -26.0));   // VCC
        p->drawLine(QPointF(0.0, 26.0), QPointF(0.0, 30.0));     // GND
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-22.0, 0.0));   // FB
        p->drawLine(QPointF(-30.0, 20.0), QPointF(-22.0, 20.0)); // PRT
        p->drawLine(QPointF(22.0, -10.0), QPointF(30.0, -10.0)); // GATE
        p->drawLine(QPointF(22.0, 10.0), QPointF(30.0, 10.0));   // CS

        QFont f = p->font();
        f.setPointSizeF(5.0);
        f.setBold(false);
        p->setFont(f);
        p->setPen(color);
        // 5pt 字的整行高度约 10px，文本框至少要有这么高，否则 Qt 会把字裁掉
        // （GND 原来只有 7px 高，小图标或高 DPI 下缺笔画）；对齐方式不变，
        // 只把框上下放宽，字的位置仍和原来一致
        p->drawText(QRectF(-20.0, -24.0, 40.0, 12.0), Qt::AlignHCenter | Qt::AlignTop,
                    QStringLiteral("VCC"));
        p->drawText(QRectF(-20.0, 13.0, 40.0, 12.0), Qt::AlignHCenter | Qt::AlignBottom,
                    QStringLiteral("GND"));
        p->drawText(QRectF(-20.0, -8.0, 18.0, 12.0), Qt::AlignLeft | Qt::AlignVCenter,
                    QStringLiteral("FB"));
        p->drawText(QRectF(-20.0, 4.0, 18.0, 12.0), Qt::AlignLeft | Qt::AlignVCenter,
                    QStringLiteral("PRT"));
        p->drawText(QRectF(2.0, -18.0, 19.0, 12.0), Qt::AlignRight | Qt::AlignVCenter,
                    QStringLiteral("GATE"));
        p->drawText(QRectF(2.0, 2.0, 19.0, 12.0), Qt::AlignRight | Qt::AlignVCenter,
                    QStringLiteral("CS"));
        break;
      }

    case ComponentType::Tl431: {
        // 可调基准：三角形（阴极朝上）+ 阴极横杠 + 左侧参考端
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0)); // 参考端引线
        p->setPen(pen);
        p->drawLine(QPointF(0.0, -30.0), QPointF(0.0, -12.0)); // 阴极
        p->drawLine(QPointF(0.0, 12.0), QPointF(0.0, 30.0));   // 阳极
        QPolygonF tri;
        tri << QPointF(-11.0, 10.0) << QPointF(11.0, 10.0) << QPointF(0.0, -10.0);
        p->setBrush(Theme::symbolFill());
        p->drawPolygon(tri);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(color, 2.6));
        p->drawLine(QPointF(-11.0, -10.0), QPointF(11.0, -10.0)); // 阴极横杠
        // 参考端接到三角形侧边，末端画一个小折角表示「取样」
        p->setPen(pen);
        p->drawLine(QPointF(-14.0, 0.0), QPointF(-14.0, 0.0));
        QPolygonF ref;
        ref << QPointF(-14.0, 0.0) << QPointF(-6.0, -3.0) << QPointF(-6.0, 3.0);
        p->setBrush(color);
        p->drawPolygon(ref);
        p->setBrush(Qt::NoBrush);
        break;
      }

    case ComponentType::Optocoupler: {
        // 参考常见画法：外框 + 左侧输入 LED + 两支斜向箭头 + 右侧光敏三极管
        p->setPen(symbolPen(color, 1.4));
        p->setBrush(Theme::symbolFill());
        p->drawRect(QRectF(-24.0, -19.0, 48.0, 38.0));
        p->setBrush(Qt::NoBrush);

        // 输入侧 LED：阳极在上（引脚 0），阴极在下（引脚 1），三角形朝下
        p->setPen(pen);
        p->drawLine(QPointF(-30.0, -10.0), QPointF(-16.0, -10.0));
        p->drawLine(QPointF(-16.0, -10.0), QPointF(-16.0, -5.0));
        p->drawLine(QPointF(-16.0, 5.0), QPointF(-16.0, 10.0));
        p->drawLine(QPointF(-16.0, 10.0), QPointF(-30.0, 10.0));
        QPolygonF led;
        led << QPointF(-21.0, -5.0) << QPointF(-11.0, -5.0) << QPointF(-16.0, 5.0);
        p->setBrush(color);
        p->drawPolygon(led);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(color, 2.2));
        p->drawLine(QPointF(-21.0, 5.0), QPointF(-11.0, 5.0));

        // 两支斜向右下的箭头：光从 LED 射向三极管
        p->setPen(symbolPen(color, 1.5));
        for(int i = 0; i < 2; ++i) {
          const QPointF from(-6.0 + i * 1.5, -7.0 + i * 7.0);
          const QPointF to(5.0 + i * 1.5, 1.0 + i * 7.0);
          p->drawLine(from, to);
          const QPointF dir = to - from;
          const double len = std::hypot(dir.x(), dir.y());
          if(len > 0.1) {
            const QPointF unit = dir / len;
            const QPointF normal(-unit.y(), unit.x());
            QPolygonF head;
            head << to << (to - unit * 4.2 + normal * 2.4)
                 << (to - unit * 4.2 - normal * 2.4);
            p->setBrush(color);
            p->drawPolygon(head);
            p->setBrush(Qt::NoBrush);
          }
        }

        // 输出侧光敏三极管：集电极在上（引脚 2），发射极在下（引脚 3）
        p->setPen(symbolPen(color, 2.4));
        p->drawLine(QPointF(12.0, -8.0), QPointF(12.0, 8.0)); // 基极板（光照射到这里）
        p->setPen(pen);
        p->drawLine(QPointF(30.0, -10.0), QPointF(22.0, -10.0));
        p->drawLine(QPointF(22.0, -10.0), QPointF(12.0, -5.0));
        p->drawLine(QPointF(30.0, 10.0), QPointF(22.0, 10.0));
        p->drawLine(QPointF(22.0, 10.0), QPointF(12.0, 5.0));
        // 发射极箭头：指向外（朝引脚 3）
        QPolygonF arrow;
        arrow << QPointF(22.0, 10.0) << QPointF(14.0, 9.0) << QPointF(18.0, 4.0);
        p->setBrush(color);
        p->drawPolygon(arrow);
        p->setBrush(Qt::NoBrush);
        break;
      }

    case ComponentType::Switch: {
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-12.0, 0.0));
        p->drawLine(QPointF(12.0, 0.0), QPointF(30.0, 0.0));
        p->setBrush(color);
        p->drawEllipse(QPointF(-12.0, 0.0), 2.6, 2.6);
        p->drawEllipse(QPointF(12.0, 0.0), 2.6, 2.6);
        p->setBrush(Qt::NoBrush);
        if(comp.closed)
          p->drawLine(QPointF(-12.0, 0.0), QPointF(12.0, 0.0));
        else
          p->drawLine(QPointF(-12.0, 0.0), QPointF(9.0, -12.0));
        break;
      }

    case ComponentType::PushButton: {
        // 两个触点 + 一根横杠（按下去才搭上）+ 顶上的按杆
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-12.0, 0.0));
        p->drawLine(QPointF(12.0, 0.0), QPointF(30.0, 0.0));
        p->setBrush(color);
        p->drawEllipse(QPointF(-12.0, 0.0), 2.6, 2.6);
        p->drawEllipse(QPointF(12.0, 0.0), 2.6, 2.6);
        p->setBrush(Qt::NoBrush);

        // 横杠的位置直接反映当前通断：搭在触点上 = 导通，抬起来 = 断开
        const double barY = comp.closed ? 0.0 : -9.0;
        p->setPen(symbolPen(color, 2.6));
        p->drawLine(QPointF(-13.0, barY), QPointF(13.0, barY));
        // 按杆：从横杠中间往上，顶端一小段横杠表示手指按的地方
        p->drawLine(QPointF(0.0, barY), QPointF(0.0, -22.0));
        p->setPen(symbolPen(color, 2.4));
        p->drawLine(QPointF(-8.0, -22.0), QPointF(8.0, -22.0));
        break;
      }

    case ComponentType::SpdtSwitch: {
        // 公共端在左，两个掷在右；动臂指向当前接通的那一掷
        const QPointF pivot(-10.0, 0.0);
        const QPointF throw1(12.0, -20.0);
        const QPointF throw2(12.0, 20.0);
        p->drawLine(QPointF(-30.0, 0.0), pivot);
        p->drawLine(throw1, QPointF(30.0, -20.0));
        p->drawLine(throw2, QPointF(30.0, 20.0));
        p->setBrush(color);
        p->drawEllipse(pivot, 2.6, 2.6);
        p->drawEllipse(throw1, 2.6, 2.6);
        p->drawEllipse(throw2, 2.6, 2.6);
        p->setBrush(Qt::NoBrush);
        p->drawLine(pivot, comp.closed ? throw1 : throw2);
        break;
      }

    case ComponentType::DpdtSwitch: {
        // 两组单刀双掷上下叠放，两刀共用连通状态，虚线表示机械联动
        const QPointF pivots[2] = {QPointF(-10.0, -20.0), QPointF(-10.0, 20.0)};
        const QPointF throws[2][2] = {
          {QPointF(12.0, -30.0), QPointF(12.0, -10.0)},
          {QPointF(12.0, 10.0), QPointF(12.0, 30.0)},
        };
        const QPointF active[2] = {
          throws[0][comp.closed ? 0 : 1],
          throws[1][comp.closed ? 0 : 1],
        };
        for(int pole = 0; pole < 2; ++pole) {
          p->drawLine(QPointF(-30.0, pivots[pole].y()), pivots[pole]);
          for(int i = 0; i < 2; ++i)
            p->drawLine(throws[pole][i], QPointF(30.0, throws[pole][i].y()));
          p->setBrush(color);
          p->drawEllipse(pivots[pole], 2.6, 2.6);
          for(int i = 0; i < 2; ++i)
            p->drawEllipse(throws[pole][i], 2.6, 2.6);
          p->setBrush(Qt::NoBrush);
          p->drawLine(pivots[pole], active[pole]);
        }
        const QPointF mid0((pivots[0].x() + active[0].x()) / 2.0,
                           (pivots[0].y() + active[0].y()) / 2.0);
        const QPointF mid1((pivots[1].x() + active[1].x()) / 2.0,
                           (pivots[1].y() + active[1].y()) / 2.0);
        p->save();
        p->setPen(QPen(color, 1.2, Qt::DashLine));
        p->drawLine(mid0, mid1);
        p->restore();
        break;
      }

    case ComponentType::Relay: {
        // 参考单刀 / 双刀双掷开关画法：上方是刀口开关触点组，下方是矩形线圈，
        // 机械虚线连接线圈与触刀。relayPull = 0 为静止位置（NO 断、NC 通、SPDT 接 NC），
        // relayPull = 1 为吸合位置，中间行程平滑插值。
        const double pull = std::clamp(relayPull, 0.0, 1.0);
        const QVector<QPointF> pins = pinOffsets(comp);
        const double yCoil = pins.at(0).y();
        const QRectF coilRect(-16.0, yCoil - 10.0, 32.0, 20.0);

        p->setBrush(Theme::symbolFill());
        p->drawRect(coilRect);
        if(pull > 0.01) {
          // 线圈带电提示：柔和的暖黄色填充随吸合程度加深
          p->save();
          p->setPen(Qt::NoPen);
          p->setBrush(QColor(255, 176, 46, int(115 * pull)));
          p->drawRect(coilRect.adjusted(0.8, 0.8, -0.8, -0.8));
          p->restore();
        }
        p->setBrush(Qt::NoBrush);
        p->drawLine(pins.at(0), QPointF(-16.0, yCoil));
        p->drawLine(QPointF(16.0, yCoil), pins.at(1));

        const auto dot = [&](const QPointF & at) {
          p->save();
          p->setBrush(color);
          p->drawEllipse(at, 2.5, 2.5);
          p->restore();
        };

        QVector<QPointF> mids;
        double bottomY = -1000.0;   // 最下面一组触点的参考 y（用于接到线圈的机械虚线）
        for(const RelayContactGroup & g : relayContactGroups(comp.relayKind)) {
          if(g.isSpdt) {
            // 与 SpdtSwitch 完全一致的画法：公共端在左、两个掷在右
            const double yC = pins.at(g.com).y();
            const double yNo = pins.at(g.no).y();
            const double yNc = pins.at(g.nc).y();
            const QPointF pivot(-10.0, yC);
            const QPointF throw1(12.0, yNo);
            const QPointF throw2(12.0, yNc);
            p->drawLine(pins.at(g.com), pivot);
            p->drawLine(throw1, pins.at(g.no));
            p->drawLine(throw2, pins.at(g.nc));
            // 静止接常闭（throw2），吸合后转到常开（throw1）
            const QPointF bladeEnd = throw2 + (throw1 - throw2) * pull;
            p->drawLine(pivot, bladeEnd);
            dot(pivot);
            dot(throw1);
            dot(throw2);
            mids.append(0.5 * (pivot + bladeEnd));
            bottomY = std::max(bottomY, yNc);
          }
          else {
            // 与两端开关 Switch 完全一致的画法：左右引脚、中间刀口
            const double y = pins.at(g.pinA).y();
            const QPointF leftDot(-12.0, y);
            const QPointF rightDot(12.0, y);
            p->drawLine(pins.at(g.pinA), leftDot);
            p->drawLine(rightDot, pins.at(g.pinB));
            const QPointF openEnd(9.0, y - 12.0);
            const QPointF bladeEnd = g.noContact
                                     ? openEnd + (rightDot - openEnd) * pull
                                     : rightDot + (openEnd - rightDot) * pull;
            p->drawLine(leftDot, bladeEnd);
            dot(leftDot);
            dot(rightDot);
            mids.append(0.5 * (leftDot + bladeEnd));
            bottomY = std::max(bottomY, y);
          }
        }

        // 机械联动虚线：多组触点之间竖直连起来（同双刀双掷），再向下连到线圈盒顶
        p->save();
        p->setPen(QPen(color, 1.2, Qt::DashLine));
        if(mids.size() >= 2)
          p->drawLine(mids.first(), mids.last());
        p->drawLine(QPointF(-4.0, bottomY + 4.0), QPointF(-4.0, coilRect.top()));
        p->restore();
        break;
      }

    case ComponentType::VoltageSource: {
        if(comp.function == SourceFunction::Constant) {
          // 直流：画电池（长片为正、短片为负），再配 + / −
          p->setPen(symbolPen(color, 1.6));
          p->drawLine(QPointF(-30.0, 0.0), QPointF(-3.5, 0.0));
          p->drawLine(QPointF(3.5, 0.0), QPointF(30.0, 0.0));
          p->setPen(symbolPen(color, 1.8));
          p->drawLine(QPointF(-3.5, -11.0), QPointF(-3.5, 11.0));   // 长片：正极
          p->setPen(symbolPen(color, 4.0));
          p->drawLine(QPointF(3.5, -6.0), QPointF(3.5, 6.0));       // 短片：负极
        }
        else {
          // 正弦 / 脉冲：只画引线与圆圈，波形图案由 overlay 画（保持正立）
          p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0));
          p->drawLine(QPointF(14.0, 0.0), QPointF(30.0, 0.0));
          p->setBrush(Theme::symbolFill());
          p->drawEllipse(QPointF(0.0, 0.0), 14.0, 14.0);
          p->setBrush(Qt::NoBrush);
        }
        // 极性标记与万用表共用同一套位置
        drawPinPolarity(p, rotation, mirrorX, mirrorY);
        break;
      }

    case ComponentType::SignalGenerator: {
        // 仪器外观：圆角矩形机身 + 圈内波形。用方形而不是圆圈，
        // 是为了和正弦电压源（同样的圆圈 + 正弦）一眼分开。
        // 机身宽度收到 ±13.5：极性标记画在 ±21（文字宽 14，从 14 起），
        // 机身再宽就会把 + / − 压住
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-13.5, 0.0));
        p->drawLine(QPointF(13.5, 0.0), QPointF(30.0, 0.0));
        p->setBrush(Theme::symbolFill());
        p->drawRoundedRect(QRectF(-13.5, -12.0, 27.0, 24.0), 5.0, 5.0);
        p->setBrush(Qt::NoBrush);
        drawPinPolarity(p, rotation, mirrorX, mirrorY);
        break;
      }

    case ComponentType::Vcvs:
    case ComponentType::Vccs:
    case ComponentType::Ccvs:
    case ComponentType::Cccs: {
        // 参照常见画法：不画外框，四条引线进来，中间并排两支路 ——
        // 右边是「输出」（电压型画圆圈、电流型圈里画箭头），
        // 左边是「控制」（电压型画向下的箭头并标 +/−，电流型用虚线表示测的是电流）
        const bool voltageControlled = isVoltageControlledSource(comp.type);
        const bool voltageOutput = comp.type == ComponentType::Vcvs
                                   || comp.type == ComponentType::Ccvs;

        // 不画外框：左右各一条「横—竖—横」的连续折线，箭头 / 圆圈另画
        // 引脚在正方形四角（±20,±20）：宽高一致。引线横着进来，两支路竖着并排
        QPainterPath rightBranch;
        rightBranch.moveTo(20.0, -20.0);
        rightBranch.lineTo(10.0, -20.0);
        rightBranch.lineTo(10.0, -8.0);
        rightBranch.moveTo(10.0, 8.0);
        rightBranch.lineTo(10.0, 20.0);
        rightBranch.lineTo(20.0, 20.0);

        QPainterPath leftBranch;
        leftBranch.moveTo(-20.0, -20.0);
        leftBranch.lineTo(-10.0, -20.0);
        leftBranch.lineTo(-10.0, 20.0);
        leftBranch.lineTo(-20.0, 20.0);

        p->setBrush(Qt::NoBrush);
        p->drawPath(rightBranch);
        p->drawPath(leftBranch);

        // 极性标记像电压源那样画在引线上（引脚旁边），不画在方框里
        const auto mark = [&](double x, double y, const QString & text) {
          QFont font = p->font();
          font.setPointSizeF(7.0);
          font.setBold(true);
          p->save();
          p->setFont(font);
          p->translate(x, y);
          p->rotate(-double(rotation));
          p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
          p->drawText(QRectF(-7.0, -7.0, 14.0, 14.0), Qt::AlignCenter, text);
          p->restore();
        };
        // 输出支路（右）：竖线上骑一个圆圈，电压型留空、电流型圈里画箭头
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(10.0, 0.0), 8.0, 8.0);
        p->setBrush(Qt::NoBrush);
        if(!voltageOutput) {
          p->drawLine(QPointF(10.0, -4.5), QPointF(10.0, 0.6));
          QPolygonF head;
          head << QPointF(10.0, 4.6) << QPointF(7.2, 0.2) << QPointF(12.8, 0.2);
          p->setPen(Qt::NoPen);
          p->setBrush(color);
          p->drawPolygon(head);
          p->setBrush(Qt::NoBrush);
          p->setPen(symbolPen(color, 2.0));
        }

        // 引脚旁边的 + / −（和电压源同一套画法）。
        // 只有「电压」侧才标极性：电流源 / 电流控制端靠箭头表示方向，没有正负
        if(voltageControlled) {
          mark(-15.0, -26.0, QStringLiteral("+"));
          mark(-15.0, 26.0, QStringLiteral("−"));
        }
        if(voltageOutput) {
          mark(15.0, -26.0, QStringLiteral("+"));
          mark(15.0, 26.0, QStringLiteral("−"));
        }

        // 控制支路（左）：箭头单独画在竖线上，箭尖稍微离底边远一点
        if(voltageControlled) {
          QPolygonF head;
          head << QPointF(-10.0, 12.0) << QPointF(-13.4, 6.4) << QPointF(-6.6, 6.4);
          p->setPen(Qt::NoPen);
          p->setBrush(color);
          p->drawPolygon(head);
          p->setBrush(Qt::NoBrush);
          p->setPen(pen);
        }
        else {
          QPolygonF head;
          head << QPointF(-10.0, 12.0) << QPointF(-13.4, 6.4) << QPointF(-6.6, 6.4);
          p->setPen(Qt::NoPen);
          p->setBrush(color);
          p->drawPolygon(head);
          p->setBrush(Qt::NoBrush);
          p->setPen(pen);
        }

        break;
      }

    case ComponentType::CurrentSource: {
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0));
        p->drawLine(QPointF(14.0, 0.0), QPointF(30.0, 0.0));
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(0.0, 0.0), 14.0, 14.0);
        p->setBrush(Qt::NoBrush);

        // 圈里画一支「顺着导线」的实心箭头：箭头指向就是电流的参考方向
        // （求解器里电流从引脚 0 经元件流向引脚 1，所以 0° 时朝右）
        p->setPen(symbolPen(color, 2.2));
        p->drawLine(QPointF(-7.5, 0.0), QPointF(1.0, 0.0));
        QPolygonF head;
        head << QPointF(10.0, 0.0) << QPointF(1.0, -5.2) << QPointF(1.0, 5.2);
        p->setPen(Qt::NoPen);
        p->setBrush(color);
        p->drawPolygon(head);
        p->setBrush(Qt::NoBrush);
        break;
      }

    case ComponentType::MeasureProbe: {
        // 测量探针 = 读数框 + 下面一个小圆球（接点）。不再画圆圈字母 ——
        // 框本身就是它的样子，多一个圈反而抢眼
        // 只有接点小球：引线与读数框由调用方在「未旋转」的坐标系里画，
        // 否则框转了、字还是正的，就错位了
        p->setPen(symbolPen(color, 1.6));
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(0.0, 0.0), 3.5, 3.5);
        p->setBrush(Qt::NoBrush);
        break;
      }

    case ComponentType::DiffProbe: {
        // 两端测试点：两根引线各接一个端子，中间一个带「V」的圆圈 ——
        // 和单端测试点（只有一根引线）一眼分开。
        // 笔画用默认线宽（和电压源、其它元件一样，选中时更粗）
        // 圆圈和电压源（交流）一样大：半径 14，引线接到圆边
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0));
        p->drawLine(QPointF(14.0, 0.0), QPointF(30.0, 0.0));
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(0.0, 0.0), 14.0, 14.0);
        p->setBrush(Qt::NoBrush);
        QFont font = p->font();
        font.setPointSizeF(8.0);
        font.setBold(true);
        p->setFont(font);
        p->save();
        p->translate(0.0, 0.0);
        p->rotate(-double(rotation));
        p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
        p->drawText(QRectF(-11.0, -9.0, 22.0, 18.0), Qt::AlignCenter, QStringLiteral("V"));
        p->restore();

        // 两端各一个小「+」「−」，一眼看出量的是哪一个方向
        QFont tiny = p->font();
        tiny.setPointSizeF(7.0);
        p->setFont(tiny);
        const auto mark = [&](double x, const QString & text) {
          p->save();
          p->translate(x, -8.0);
          p->rotate(-double(rotation));
          p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
          p->drawText(QRectF(-7.0, -7.0, 14.0, 14.0), Qt::AlignCenter, text);
          p->restore();
        };
        mark(-20.0, QStringLiteral("+"));
        mark(20.0, QStringLiteral("−"));
        break;
      }

    case ComponentType::Probe: {
        p->setPen(symbolPen(color, 1.6));
        p->drawLine(QPointF(0.0, 0.0), QPointF(0.0, -8.0));
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(0.0, -16.0), 7.0, 7.0);
        p->setBrush(Qt::NoBrush);
        QFont font = p->font();
        font.setPointSizeF(7.0);
        font.setBold(true);
        p->setFont(font);
        p->save();
        p->translate(0.0, -16.0);
        p->rotate(-double(rotation));
        p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
        p->drawText(QRectF(-7.0, -6.0, 14.0, 12.0), Qt::AlignCenter, QStringLiteral("V"));
        p->restore();
        break;
      }

    case ComponentType::CurrentProbe: {
        // 圆圈和电压源（交流）一样大：半径 14，引线接到圆边
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0));
        p->drawLine(QPointF(14.0, 0.0), QPointF(30.0, 0.0));
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(0.0, 0.0), 14.0, 14.0);
        p->setBrush(Qt::NoBrush);
        QFont font = p->font();
        font.setPointSizeF(8.0);
        font.setBold(true);
        p->setFont(font);
        p->save();
        p->translate(0.0, 0.0);
        p->rotate(-double(rotation));
        p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
        p->drawText(QRectF(-11.0, -9.0, 22.0, 18.0), Qt::AlignCenter, QStringLiteral("A"));
        p->restore();
        // 极性：0 号引脚是「+」，电流沿 + → − 为正（与万用表、电压源同一套位置）
        drawPinPolarity(p, rotation, mirrorX, mirrorY);
        break;
      }

    case ComponentType::Multimeter: {
        // 圆形表盘（双圈，与电压/电流测试点区分），中间是档位字母
        p->drawLine(QPointF(-30.0, 0.0), QPointF(-14.0, 0.0));
        p->drawLine(QPointF(14.0, 0.0), QPointF(30.0, 0.0));
        p->setBrush(Theme::symbolFill());
        p->drawEllipse(QPointF(0.0, 0.0), 15.0, 15.0);
        p->setBrush(Qt::NoBrush);
        p->setPen(symbolPen(color, 1.0));
        p->drawEllipse(QPointF(0.0, 0.0), 12.0, 12.0);
        p->setPen(symbolPen(color, 1.8));

        const QString letter = multimeterModeLetter(comp.multimeterMode);
        QFont font = p->font();
        // 交流档的 "V~" / "A~" 是两个字符，字号收小一点才塞得进表盘
        font.setPointSizeF(letter.size() > 1 ? 6.5 : 8.0);
        font.setBold(true);
        p->setFont(font);

        // 表盘里的档位字母：逆着旋转摆正
        p->save();
        p->rotate(-double(rotation));
        p->scale(mirrorX ? -1.0 : 1.0, mirrorY ? -1.0 : 1.0);
        p->drawText(QRectF(-11.0, -9.0, 22.0, 18.0), Qt::AlignCenter, letter);
        p->restore();

        // 引脚极性：0 号引脚是「+」（红表笔），1 号是「−」（COM / 黑表笔）
        drawPinPolarity(p, rotation, mirrorX, mirrorY);
        break;
      }

    case ComponentType::NetLabel: {
        // 网络标签的旗标跟着元件转，但文字永远不倒着写：
        //   0°   旗标向右、文字横排
        //   90°  旗标向上、文字竖排（自下而上）
        //   180° 旗标向左、文字仍然横排（只翻位置不翻字）
        //   270° 旗标向下、文字竖排
        const QString name = comp.netLabel.isEmpty() ? QStringLiteral("NET") : comp.netLabel;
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
        if(comp.groundKind == GroundKind::Earth) {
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
        if(comp.groundKind == GroundKind::Agnd) {
          // 模拟地：两横杠 + 一个小三角（空心）
          p->drawLine(QPointF(-7.0, 18.0), QPointF(7.0, 18.0));
          QPolygonF tri;
          tri << QPointF(-4.0, 21.0) << QPointF(4.0, 21.0) << QPointF(0.0, 26.0);
          p->setBrush(Qt::NoBrush);
          p->drawPolygon(tri);
        }
        else if(comp.groundKind == GroundKind::Dgnd) {
          // 数字地：三横杠，最下面一杠画成虚线状（两段）
          p->drawLine(QPointF(-7.0, 18.0), QPointF(7.0, 18.0));
          p->drawLine(QPointF(-5.0, 23.0), QPointF(-1.0, 23.0));
          p->drawLine(QPointF(1.0, 23.0), QPointF(5.0, 23.0));
        }
        else if(comp.groundKind == GroundKind::Pgnd) {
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
  comp.value = 1000.0;
  comp.function = SourceFunction::Sine;
  comp.closed = true;
  return componentIcon(comp, size);
}

namespace
{

/// 元件库图标要画的内容（符号 + 波形叠加 + 测量探针的读数框）。
/// 调用者的画笔已在符号坐标里。
void paintIconArt(QPainter * p, const Component & comp)
{
  paintSymbol(p, comp, false, false);
  paintVoltageSourceOverlay(p, comp, Theme::symbol());
  if(comp.type == ComponentType::MeasureProbe) {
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
