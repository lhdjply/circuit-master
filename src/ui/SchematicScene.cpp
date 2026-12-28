#include "ui/SchematicScene.h"
#include "ui/SchematicView.h"
#include "core/Grid.h"

#include "ui/ComponentItem.h"
#include "ui/AnnotationItem.h"
#include "ui/Symbols.h"

#include <QTextDocument>
#include "ui/WireItem.h"

#include <QGraphicsItem>
#include <QGraphicsSceneMouseEvent>
#include <QPointer>
#include <QTimer>
#include <QHash>
#include <QSet>
#include <QLineF>
#include <QPainter>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace csm
{

namespace
{

bool strictlyInsideSegment(const QLineF & line, const QPointF & p)
{
  const QPointF d = line.p2() - line.p1();
  const QPointF q = p - line.p1();
  const double cross = d.x() * q.y() - d.y() * q.x();
  if(std::abs(cross) > 1e-6)
    return false;
  const double dot = d.x() * q.x() + d.y() * q.y();
  const double len2 = d.x() * d.x() + d.y() * d.y();
  return dot > 1e-6 && dot < len2 - 1e-6;
}

/// 点是否落在线段内部（容差 0.5 px，不含两端点）
bool pointOnSegmentInterior(const QPointF & a, const QPointF & b, const QPointF & point)
{
  const QPointF ab = b - a;
  const double length2 = ab.x() * ab.x() + ab.y() * ab.y();
  if(length2 < 1e-9)
    return false;
  const QPointF ap = point - a;
  const double t = (ap.x() * ab.x() + ap.y() * ab.y()) / length2;
  if(t <= 1e-6 || t >= 1.0 - 1e-6)
    return false;
  return QLineF(a + ab * t, point).length() <= 0.5;
}

/// 点是否落在折线上（端点、顶点或某段中间）
bool pointOnPolyline(const QVector<QPointF> & pts, const QPointF & point)
{
  for(const QPointF & p : pts)
    if(QLineF(p, point).length() <= 0.5)
      return true;
  for(int i = 1; i < pts.size(); ++i)
    if(pointOnSegmentInterior(pts.at(i - 1), pts.at(i), point))
      return true;
  return false;
}

QPoint gridKey(const QPointF & p)
{
  const double step = Grid::size();
  return QPoint(int(std::lround(p.x() / step)), int(std::lround(p.y() / step)));
}

} // namespace

SchematicScene::SchematicScene(QObject * parent)
  : QGraphicsScene(parent)
{
  m_clipboard = std::make_shared<SchematicClipboard>();
  setSceneRect(m_page.sceneRect());
  setBackgroundBrush(Qt::NoBrush);
}

void SchematicScene::setClipboard(std::shared_ptr<SchematicClipboard> clipboard)
{
  m_clipboard = clipboard ? std::move(clipboard) : std::make_shared<SchematicClipboard>();
}

void SchematicScene::setPageSetup(const PageSetup & page)
{
  m_page = page;
  updateCanvasRect();
  update();
}

void SchematicScene::updateCanvasRect()
{
  const QRectF page = m_page.sceneRect();
  const QRectF content = itemsBoundingRect();
  // 装得下就正好是这张纸；装不下（示例「220 V 转 12 V」就是）才扩大到
  // 内容范围，否则纸外的元件滚不过去、也就编辑不了
  if(!content.isNull() && !page.contains(content))
    setSceneRect(page.united(content.adjusted(-120.0, -120.0, 120.0, 120.0)));
  else
    setSceneRect(page);
}

void SchematicScene::clearAll()
{
  clear();
  m_junctions.clear();
  update();
}

void SchematicScene::load(const Circuit & circuit)
{
  clearAll();

  QVector<Component> comps = circuit.components;
  std::sort(comps.begin(), comps.end(), [](const Component & a, const Component & b) {
    return a.id < b.id;
  });
  for(const Component & comp : comps)
    addComponent(comp);

  for(const Wire & wire : circuit.wires) {
    if(wire.points.size() >= 2)
      addWire(wire.points);
  }
  protectSplitJunctions();
  adjustTjunctionBranches();
  for(const TextNote & note : circuit.texts)
    addText(note);
  for(const ShapeNote & shape : circuit.shapes)
    addShape(shape);

  // 载入的工程里可能已经有测量探针：导线是在元件之后才加进来的，
  // 这里必须重算一次，否则它们会一直显示「没贴在导线上」
  updateProbeAttachments();
  refresh();
  // 载入的图纸可能比默认的 A4 大（示例「220 V 转 12 V」就是）：画布按内容扩
  // 一次，超出的部分还能滚过去编辑。只在载入时算 —— 拖元件的过程中改
  // sceneRect 会让视图跳位。
  updateCanvasRect();
}

bool SchematicScene::isEmptyDocument() const
{
  const Circuit circuit = toCircuit();
  return circuit.components.isEmpty() && circuit.wires.isEmpty()
         && circuit.texts.isEmpty() && circuit.shapes.isEmpty();
}

Circuit SchematicScene::toCircuit() const
{
  Circuit circuit;
  QVector<ComponentItem *> comps = componentItems();
  std::sort(comps.begin(), comps.end(), [](ComponentItem * a, ComponentItem * b) {
    return a->component().id < b->component().id;
  });
  for(ComponentItem * item : comps)
    circuit.components.append(item->component());

  for(WireItem * wire : wireItems()) {
    Wire w;
    w.points = wire->scenePoints();
    if(w.points.size() >= 2)
      circuit.wires.append(w);
  }

  for(TextItem * item : textItems()) {
    TextNote note;
    note.text = item->toPlainText();
    note.pos = item->pos();
    note.fontFamily = item->font().family();
    note.fontSize = item->font().pointSizeF();
    note.color = item->defaultTextColor().name();
    note.rotation = item->rotationAngle();
    if(!note.text.isEmpty())
      circuit.texts.append(note);
  }

  for(ShapeItem * item : shapeItems())
    circuit.shapes.append(item->note());
  return circuit;
}

namespace
{
/// 把坐标按网格取整成整数键，和 Netlist 的做法保持一致
QPoint probeKey(const QPointF & p)
{
  const double grid = std::max(1e-6, Grid::size());
  return QPoint(int(std::lround(p.x() / grid)), int(std::lround(p.y() / grid)));
}

bool probePointOnSegment(const QPoint & p, const QPoint & a, const QPoint & b)
{
  const int abx = b.x() - a.x();
  const int aby = b.y() - a.y();
  const int apx = p.x() - a.x();
  const int apy = p.y() - a.y();
  const int cross = abx * apy - aby * apx;
  if(cross != 0)
    return false;
  return std::min(a.x(), b.x()) <= p.x() && p.x() <= std::max(a.x(), b.x())
         && std::min(a.y(), b.y()) <= p.y() && p.y() <= std::max(a.y(), b.y());
}

} // namespace

void SchematicScene::updateProbeAttachments()
{
  const QVector<WireItem *> wires = wireItems();
  const QVector<ComponentItem *> components = componentItems();

  // 收集所有导线的折线（按网格取整），后面用它们拼一张「导体图」
  struct Polyline {
    WireItem * wire = nullptr;
    QVector<QPoint> points;
  };
  QVector<Polyline> lines;
  for(WireItem * wire : wires) {
    QVector<QPoint> pts;
    for(const QPointF & p : wire->scenePoints())
      pts.append(probeKey(p));
    if(pts.size() >= 2)
      lines.append({wire, pts});
  }

  // 图的节点：所有导线顶点 + 所有元件引脚 + 探针自己
  QSet<QPoint> nodes;
  for(const Polyline & line : lines)
    for(const QPoint & p : line.points)
      nodes.insert(p);
  for(ComponentItem * item : components) {
    const Component & c = item->component();
    for(int pin = 0; pin < pinCount(c); ++pin)
      nodes.insert(probeKey(c.pinPosition(pin)));
  }
  for(ComponentItem * item : components) {
    if(item->component().type == ComponentType::MeasureProbe)
      nodes.insert(probeKey(item->component().pos));
  }

  // 每条导线段上被节点切开，相邻节点之间连一条边。
  // T 型分支、引脚落在段中间，都会因此成为一个真正的节点。
  QHash<QPoint, QSet<QPoint>> adjacency;
  auto connect = [&adjacency](const QPoint & a, const QPoint & b) {
    if(a == b)
      return;
    adjacency[a].insert(b);
    adjacency[b].insert(a);
  };
  for(const Polyline & line : lines) {
    for(int i = 1; i < line.points.size(); ++i) {
      const QPoint a = line.points.at(i - 1);
      const QPoint b = line.points.at(i);
      QVector<QPoint> onSegment;
      for(const QPoint & p : nodes) {
        if(probePointOnSegment(p, a, b))
          onSegment.append(p);
      }
      std::sort(onSegment.begin(), onSegment.end(),
                [&a, &b](const QPoint & u, const QPoint & v) {
        const int du = std::abs(u.x() - a.x()) + std::abs(u.y() - a.y());
        const int dv = std::abs(v.x() - a.x()) + std::abs(v.y() - a.y());
        return du < dv;
      });
      for(int k = 1; k < onSegment.size(); ++k)
        connect(onSegment.at(k - 1), onSegment.at(k));
    }
  }

  // 每个引脚落在哪个节点上：给后面的「注入电流」用
  struct PinRef {
    int id = -1;
    int pin = 0;
    QPoint at;
  };
  QVector<PinRef> pins;
  for(ComponentItem * item : components) {
    const Component & c = item->component();
    if(c.type == ComponentType::MeasureProbe || c.type == ComponentType::Ground)
      continue;
    for(int pin = 0; pin < pinCount(c); ++pin)
      pins.append({c.id, pin, probeKey(c.pinPosition(pin))});
  }

  for(ComponentItem * item : components) {
    if(item->component().type != ComponentType::MeasureProbe)
      continue;

    // 找最近的导线，记下最靠近探针的那一段
    const QPoint key = probeKey(item->component().pos);
    WireItem * bestWire = nullptr;
    // 距离在「网格键」空间里算：折线已经取整，混用真实坐标会比出几十倍的差
    const double grid = std::max(1e-6, Grid::size());
    double bestDistance = 8.0 / grid;   // 8 px 以内算「放在线上」
    const QPointF at(key.x(), key.y());
    QPoint segA, segB;
    for(const Polyline & line : lines) {
      for(int i = 1; i < line.points.size(); ++i) {
        const QPoint a = line.points.at(i - 1);
        const QPoint b = line.points.at(i);
        const QPointF af(a.x(), a.y());
        const QPointF bf(b.x(), b.y());
        const QPointF ab = bf - af;
        const double len2 = ab.x() * ab.x() + ab.y() * ab.y();
        double t = 0.0;
        if(len2 > 1e-9) {
          t = ((at.x() - af.x()) * ab.x() + (at.y() - af.y()) * ab.y()) / len2;
          t = std::clamp(t, 0.0, 1.0);
        }
        const double distance = QLineF(at, af + ab * t).length();
        if(distance < bestDistance) {
          bestDistance = distance;
          bestWire = line.wire;
          segA = a;
          segB = b;
        }
      }
    }
    if(!bestWire) {
      item->setProbeAttachment(false);
      continue;
    }

    // 箭头与「探针所在的那一段导线」平行 —— 折线拐弯时不能拿首尾连线当方向；
    // 但正负仍按整根线的走向统一，免得随线段存储顺序乱翻
    const QVector<QPointF> wirePts = bestWire->scenePoints();
    QPointF direction(segB.x() - segA.x(), segB.y() - segA.y());
    {
      const double length = std::hypot(direction.x(), direction.y());
      direction = (length > 1e-6) ? direction / length : QPointF(1.0, 0.0);
    }
    if(wirePts.size() >= 2) {
      const QPointF chord = wirePts.last() - wirePts.first();
      if(chord.x() * direction.x() + chord.y() * direction.y() < 0.0)
        direction = -direction;
    }
    const int angle = ((item->component().rotation % 360) + 360) % 360;
    if(angle == 180)
      direction = -direction;

    // 在「切开探针」之后，从某一侧能走到的所有节点。
    // 端点本身也要算上 —— 它上面往往就接着一个元件引脚。
    auto sideOf = [&adjacency, &key](const QPoint & seed) {
      QSet<QPoint> visited;
      if(seed == key)
        return visited;
      QVector<QPoint> stack{seed};
      visited.insert(seed);
      while(!stack.isEmpty()) {
        const QPoint cur = stack.takeLast();
        for(const QPoint & next : adjacency.value(cur)) {
          if(next == key || visited.contains(next))
            continue;
          visited.insert(next);
          stack.append(next);
        }
      }
      return visited;
    };
    // 这一侧的注入电流：从元件引脚 1 流出为正、从引脚 0 流出为负
    auto injectionsOn = [&pins](const QSet<QPoint> & side) {
      QHash<int, double> weights;
      for(const PinRef & ref : pins) {
        if(!side.contains(ref.at))
          continue;
        weights[ref.id] += (ref.pin == 1) ? 1.0 : -1.0;
      }
      return weights;
    };

    const QSet<QPoint> sideA = sideOf(segA);
    const QSet<QPoint> sideB = sideOf(segB);
    QHash<int, double> weights = injectionsOn(sideA);
    double sideFactor = 1.0;

    // 两侧的电流数值相同、方向相反；挑「涉及的元件更少」的那一侧来报，
    // 这样标签上能写清来源。数量相同时取离探针更近的一端。
    const QHash<int, double> weightsB = injectionsOn(sideB);
    if(weightsB.size() < weights.size()
       || (weightsB.size() == weights.size() && !weightsB.isEmpty()
           && QLineF(QPointF(key), QPointF(segB)).length()
           < QLineF(QPointF(key), QPointF(segA)).length())) {
      weights = weightsB;
      sideFactor = -1.0;
    }

    // 段方向与箭头方向相反时，正负号整体取反
    QPointF cutDir(segB.x() - segA.x(), segB.y() - segA.y());
    const double cutLen = std::hypot(cutDir.x(), cutDir.y());
    if(cutLen > 1e-9)
      cutDir /= cutLen;
    const bool flipped = (cutDir.x() * direction.x() + cutDir.y() * direction.y()) < 0.0;

    QVector<QPair<int, double>> list;
    for(auto it = weights.constBegin(); it != weights.constEnd(); ++it) {
      double weight = it.value() * sideFactor;
      if(flipped)
        weight = -weight;
      if(qFuzzyIsNull(weight))
        continue;
      list.append({it.key(), weight});
    }
    std::sort(list.begin(), list.end(), [](const QPair<int, double> & a, const QPair<int, double> & b) {
      return std::abs(a.second) > std::abs(b.second);
    });
    item->setProbeAttachment(true, direction, list);
  }
}

ComponentItem * SchematicScene::addComponent(const Component & component)
{
  Component comp = component;
  if(comp.id <= 0) {
    int maxId = 0;
    for(ComponentItem * existing : componentItems())
      maxId = std::max(maxId, existing->component().id);
    comp.id = maxId + 1;
  }
  auto * item = new ComponentItem(comp);
  connect(item, &ComponentItem::componentChanged, this, [this] {
    refresh();
    // 旋转 / 改参数都可能改变探针的箭头方向与电流符号，重算一次
    updateProbeAttachments();
    emit circuitChanged();
  });
  connect(item, &ComponentItem::editRequested, this, [this, item] { emit editRequested(item); });
  connect(item, &ComponentItem::movedBy, this,
          [this, item](const QPointF & delta) {
    followComponent(item, delta);
  });
  connect(item, &ComponentItem::moveStarted, this, [this] { beginComponentDrag(); });
  connect(item, &ComponentItem::moveFinished, this, [this] { endComponentDrag(); });
  addItem(item);
  updateProbeAttachments();   // 探针可能直接放在导线上
  return item;
}

ComponentItem * SchematicScene::placeComponent(ComponentType type, const QPointF & pos)
{
  Component comp;
  comp.type = type;
  comp.pos = snap(pos);
  comp.refdes = nextRefdes(type);
  comp.rotation = 0;

  switch(type) {
    case ComponentType::PushButton:
      comp.closed = comp.normallyClosed; // 静止状态 = 常开断开 / 常闭导通
      break;
    case ComponentType::LogicGate:
      // 门类型与高电平取默认值；从元件库拖进来时会带着具体类型
      break;
    case ComponentType::Vcvs:
    case ComponentType::Vccs:
    case ComponentType::Ccvs:
    case ComponentType::Cccs:
      comp.value = 1.0;   // 增益默认 1
      break;
    case ComponentType::Resistor:
    case ComponentType::Potentiometer:
      comp.value = 1000.0;
      break;
    case ComponentType::Capacitor:
      comp.value = 100e-9;
      break;
    case ComponentType::Inductor:
      comp.value = 10e-3;
      break;
    case ComponentType::VoltageSource:
      comp.function = SourceFunction::Constant;
      comp.dcValue = 5.0;
      break;
    case ComponentType::CurrentSource:
      comp.function = SourceFunction::Constant;
      comp.dcValue = 1e-3;
      break;
    case ComponentType::SignalGenerator:
      // 新放一个信号发生器：1 kHz、1 V 峰值正弦，占空比取半
      comp.waveform = Waveform::Sine;
      comp.amplitude = 1.0;
      comp.frequency = 1000.0;
      comp.offset = 0.0;
      comp.phaseDeg = 0.0;
      comp.duty = 0.5;
      break;
    case ComponentType::OpAmp:
      comp.value = 1e5;
      break;
    case ComponentType::Zener:
      comp.value = 5.1;   // 常见档位：5.1 V
      comp.vf = 0.7;
      break;
    case ComponentType::Led:
      comp.vf = 2.0;
      break;
    case ComponentType::Npn:
    case ComponentType::Pnp:
      comp.beta = 100.0;
      break;
    case ComponentType::Nmos:
    case ComponentType::Pmos:
      comp.vth = 2.0;
      comp.k = 2e-3;
      break;
    case ComponentType::Igbt:
      comp.vth = 5.0;
      comp.k = 0.05;
      comp.vf = 0.7;
      break;
    case ComponentType::Tl431:
      comp.value = 2.495; // 基准电压
      break;
    case ComponentType::Ob2362:
      comp.frequency = 65000.0; // 内部振荡器 65 kHz
      comp.value = 0.8;         // CS 限流阈值 0.8 V
      break;
    case ComponentType::Transformer:
      comp.value = 2.0;  // 匝数比 1:2
      comp.lpri = 1.0;   // 初级电感 1 H
      break;
    case ComponentType::CurrentTransformer:
      comp.value = 100.0;      // 变比 K = 100:1
      comp.turnsPrimary = 100.0;
      comp.lpri = 10.0;   // 次级励磁电感 10 H
      break;
    case ComponentType::Optocoupler:
      // 默认按 LTV-817S-TA1-C：Vf 典型 1.2 V，CTR 档位 C 为 200~400%（取 300%）
      comp.vf = 1.2;
      comp.ctr = 3.0;
      break;
    case ComponentType::Switch:
    case ComponentType::SpdtSwitch:
    case ComponentType::DpdtSwitch:
      comp.closed = true;
      break;
    case ComponentType::NetLabel: {
        // 网络标签没有编号，只有网络名。默认给一个不重名的名字，
        // 免得两个新建的标签自动并到一起
        comp.refdes.clear();
        QSet<QString> used;
        for(ComponentItem * other : componentItems()) {
          if(other->component().type == ComponentType::NetLabel)
            used.insert(other->component().netLabel);
        }
        int n = 1;
        while(used.contains(QStringLiteral("N%1").arg(n)))
          ++n;
        comp.netLabel = QStringLiteral("N%1").arg(n);
        break;
      }
    case ComponentType::MeasureProbe:
    case ComponentType::Probe:
    case ComponentType::DiffProbe:
    case ComponentType::CurrentProbe:
    case ComponentType::Multimeter:
    case ComponentType::Relay:
      // 默认一个常开、12 V 线圈（400 Ω / 0.5 H），从元件库拖入时可带具体触点配置
      break;
    case ComponentType::Diode:
    case ComponentType::Ground:
      break;
  }

  ComponentItem * item = addComponent(comp);
  refresh();
  emit circuitChanged();
  commitEdit();
  return item;
}

TextItem * SchematicScene::addText(const QPointF & pos, const QString & text)
{
  auto * item = new TextItem(text.isEmpty() ? CSM_TR("Text") : text);
  item->setPos(snap(pos));
  connect(item->document(), &QTextDocument::contentsChanged, this, [this, item] {
    emit circuitChanged();
    Q_UNUSED(item);
  });
  // 拖动结束 / 编辑结束各记一次历史
  connect(item, &TextItem::editingFinished, this, [this] { commitEdit(); });
  connect(item, &TextItem::moved, this, [this] { commitEdit(); });
  addItem(item);
  refresh();
  emit circuitChanged();
  return item;
}

ShapeItem * SchematicScene::addShape(const ShapeNote & note)
{
  ShapeItem * item = addShape(note.kind, note.start, note.end);
  if(item)
    item->applyStyle(note.penWidth, note.stroke, note.filled, note.fill);
  return item;
}

ShapeItem * SchematicScene::addShape(ShapeNote::Kind kind, const QPointF & start,
                                     const QPointF & end)
{
  const QPointF a = snap(start);
  const QPointF b = snap(end);
  if(a == b)
    return nullptr;
  auto * item = new ShapeItem(kind, a, b);
  // 拖角改大小：过程中标脏，松手记一次历史
  item->setChangedHandler([this] { emit circuitChanged(); });
  item->setResizeFinishedHandler([this] { commitEdit(); });
  addItem(item);
  refresh();
  emit circuitChanged();
  return item;
}

QVector<ShapeItem *> SchematicScene::shapeItems() const
{
  QVector<ShapeItem *> out;
  for(QGraphicsItem * item : items()) {
    if(item->type() == ShapeItem::Type)
      out.append(static_cast<ShapeItem * >(item));
  }
  std::sort(out.begin(), out.end(), [](ShapeItem * a, ShapeItem * b) {
    if(!qFuzzyCompare(a->note().start.y(), b->note().start.y()))
      return a->note().start.y() < b->note().start.y();
    return a->note().start.x() < b->note().start.x();
  });
  return out;
}

TextItem * SchematicScene::addText(const TextNote & note)
{
  TextItem * item = addText(note.pos, note.text);
  if(item) {
    item->applyStyle(note.fontFamily, note.fontSize, note.color);
    item->setRotationAngle(note.rotation);
  }
  return item;
}

QVector<TextItem *> SchematicScene::textItems() const
{
  QVector<TextItem *> out;
  for(QGraphicsItem * item : items()) {
    if(item->type() == TextItem::Type)
      out.append(static_cast<TextItem * >(item));
  }
  // 按位置排序，别用 items() 的 z 序：那个顺序存盘后会变，日志和存盘内容
  // 每次都不一样，diff 也跟着乱
  std::sort(out.begin(), out.end(), [](TextItem * a, TextItem * b) {
    if(!qFuzzyCompare(a->pos().y(), b->pos().y()))
      return a->pos().y() < b->pos().y();
    return a->pos().x() < b->pos().x();
  });
  return out;
}

WireItem * SchematicScene::addWire(const QVector<QPointF> & points)
{
  if(points.size() < 2)
    return nullptr;
  auto * item = new WireItem(Circuit::normalizeWire(points));
  hookWire(item);
  addItem(item);
  refresh();
  emit circuitChanged();
  return item;
  updateProbeAttachments();
}

QString SchematicScene::nextRefdes(ComponentType type) const
{
  if(type == ComponentType::NetLabel)
    return QString();
  const QString prefix = refPrefix(type);
  if(type == ComponentType::Ground)
    return QStringLiteral("GND");

  QSet<int> used;
  for(ComponentItem * item : componentItems()) {
    const QString ref = item->component().refdes;
    if(!ref.startsWith(prefix))
      continue;
    bool ok = false;
    const int n = ref.mid(prefix.size()).toInt(&ok);
    if(ok)
      used.insert(n);
  }
  int n = 1;
  while(used.contains(n))
    ++n;
  return prefix + QString::number(n);
}

QVector<ComponentItem *> SchematicScene::componentItems() const
{
  QVector<ComponentItem *> out;
  const QList<QGraphicsItem *> all = items();
  for(QGraphicsItem * item : all) {
    if(item->type() == ComponentItem::Type)
      out.append(static_cast<ComponentItem * >(item));
  }
  return out;
}

QVector<WireItem *> SchematicScene::wireItems() const
{
  QVector<WireItem *> out;
  const QList<QGraphicsItem *> all = items();
  for(QGraphicsItem * item : all) {
    if(item->type() == WireItem::Type)
      out.append(static_cast<WireItem * >(item));
  }
  return out;
}

QVector<ComponentItem *> SchematicScene::selectedComponents() const
{
  QVector<ComponentItem *> out;
  for(QGraphicsItem * item : selectedItems()) {
    if(item->type() == ComponentItem::Type)
      out.append(static_cast<ComponentItem * >(item));
  }
  return out;
}

namespace
{

/// 对齐 / 分布的参与对象：元件、图形标注、文本框（导线不参与 —— 它跟着元件走）
struct ArrangeTarget {
  QGraphicsItem * item = nullptr;
  QRectF rect;   // 元件用符号本体，标号文字的长短不参与
};

QVector<ArrangeTarget> collectArrangeTargets(const QList<QGraphicsItem *> & selection)
{
  QVector<ArrangeTarget> out;
  for(QGraphicsItem * item : selection) {
    if(item->type() == ComponentItem::Type) {
      auto * component = static_cast<ComponentItem *>(item);
      out.append({item, component->symbolRect()});
    }
    else if(item->type() == ShapeItem::Type || item->type() == TextItem::Type) {
      out.append({item, item->sceneBoundingRect()});
    }
  }
  return out;
}

} // namespace

int SchematicScene::arrangeableSelectionCount() const
{
  return collectArrangeTargets(selectedItems()).size();
}

void SchematicScene::alignSelection(AlignMode mode)
{
  QVector<ArrangeTarget> items = collectArrangeTargets(selectedItems());
  if(items.size() < 2)
    return;

  QRectF bounds = items.first().rect;
  for(const ArrangeTarget & target : items)
    bounds = bounds.united(target.rect);

  for(const ArrangeTarget & target : items) {
    const QRectF rect = target.rect;
    QPointF delta;
    switch(mode) {
      case AlignMode::Left:
        delta.setX(bounds.left() - rect.left());
        break;
      case AlignMode::CenterH:
        delta.setX(bounds.center().x() - rect.center().x());
        break;
      case AlignMode::Right:
        delta.setX(bounds.right() - rect.right());
        break;
      case AlignMode::Top:
        delta.setY(bounds.top() - rect.top());
        break;
      case AlignMode::CenterV:
        delta.setY(bounds.center().y() - rect.center().y());
        break;
      case AlignMode::Bottom:
        delta.setY(bounds.bottom() - rect.bottom());
        break;
    }
    if(qFuzzyIsNull(delta.x()) && qFuzzyIsNull(delta.y()))
      continue;
    // setPos 会被 itemChange 吸到 10 px 网格；导线由 movedBy → followComponent 带走
    target.item->setPos(target.item->pos() + delta);
  }
  commitEdit();
}

void SchematicScene::distributeSelection(Qt::Orientation orientation)
{
  QVector<ArrangeTarget> items = collectArrangeTargets(selectedItems());
  if(items.size() < 3)
    return;

  const bool horizontal = orientation == Qt::Horizontal;
  std::sort(items.begin(), items.end(), [horizontal](const ArrangeTarget & a,
                                                     const ArrangeTarget & b) {
    const QPointF ca = a.rect.center();
    const QPointF cb = b.rect.center();
    return horizontal ? ca.x() < cb.x() : ca.y() < cb.y();
  });

  const QRectF firstRect = items.first().rect;
  const QRectF lastRect = items.last().rect;
  const double firstCenter = horizontal ? firstRect.center().x() : firstRect.center().y();
  const double lastCenter = horizontal ? lastRect.center().x() : lastRect.center().y();
  const double step = (lastCenter - firstCenter) / double(items.size() - 1);
  if(qFuzzyIsNull(step))
    return; // 全都叠在一起，没有可分布的间距

  for(int i = 1; i < items.size() - 1; ++i) {
    const ArrangeTarget & item = items.at(i);
    const QRectF rect = item.rect;
    const double center = horizontal ? rect.center().x() : rect.center().y();
    const double target = firstCenter + step * i;
    QPointF delta = horizontal ? QPointF(target - center, 0.0) : QPointF(0.0, target - center);
    if(qFuzzyIsNull(delta.x()) && qFuzzyIsNull(delta.y()))
      continue;
    item.item->setPos(item.item->pos() + delta);
  }
  commitEdit();
}

void SchematicScene::mergeCollinearAfterDelete()
{
  // 删掉一根导线后，原来靠它成 T 形的两条共线线段会只剩彼此首尾相接：这时应当并回一条线，
  // 否则画面上看是一根线，实际是两根（再拖 / 再删都会出问题）。
  // 先按当前几何重新判定 T 形接头（仍有三根及以上汇聚的保留切开标记），再合并可并的线。
  for(WireItem * wire : wireItems())
    wire->setNoAutoMerge(false);
  protectSplitJunctions();
  QVector<QPointer<WireItem>> snapshot;
  for(WireItem * wire : wireItems())
    snapshot.append(QPointer<WireItem>(wire));
  for(const QPointer<WireItem> & wire : snapshot) {
    if(wire && wire->scene() == this)
      mergeWireWithNeighborsNow(wire.data());
  }
  refresh();
}

void SchematicScene::deleteSelection()
{
  const QList<QGraphicsItem *> selected = selectedItems();
  if(selected.isEmpty())
    return;
  for(QGraphicsItem * item : selected) {
    // 点中导线的某一段时只删这一段：把折线在段的两端拆开，剩下的部分保留。
    // 视觉上选中的只有那一段（橙色），删除却把整条折线一起删掉会让人意外。
    if(item->type() == WireItem::Type) {
      auto * wire = static_cast<WireItem *>(item);
      if(!wire->selectedSegments().isEmpty()) {
        const QVector<QVector<QPointF>> remaining = wire->remainingRuns();
        removeItem(wire);
        delete wire;
        for(const QVector<QPointF> & run : remaining) {
          if(run.size() >= 2)
            addWireRaw(run);
        }
        continue;
      }
    }
    if(item->type() != ComponentItem::Type && item->type() != WireItem::Type
       && item->type() != TextItem::Type && item->type() != ShapeItem::Type)
      continue;
    removeItem(item);
    delete item;
  }
  mergeCollinearAfterDelete();
  refresh();
  emit circuitChanged();
  commitEdit();
}

void SchematicScene::copySelection()
{
  SchematicClipboard & clipboard = *m_clipboard;
  clipboard.components.clear();
  clipboard.wires.clear();
  clipboard.texts.clear();
  clipboard.shapes.clear();

  for(QGraphicsItem * item : selectedItems()) {
    if(item->type() == ShapeItem::Type) {
      clipboard.shapes.append(static_cast<ShapeItem *>(item)->note());
    }
    else if(item->type() == TextItem::Type) {
      TextNote note;
      note.text = static_cast<TextItem *>(item)->toPlainText();
      note.pos = item->pos();
      if(!note.text.isEmpty())
        clipboard.texts.append(note);
    }
    else if(item->type() == ComponentItem::Type) {
      clipboard.components.append(static_cast<ComponentItem *>(item)->component());
    }
    else if(item->type() == WireItem::Type) {
      auto * wireItem = static_cast<WireItem *>(item);
      // 只点了某几段：复制 / 剪切也只针对这些段（与画面上的橙色一致）
      for(const QVector<QPointF> & run : wireItem->selectedRuns()) {
        if(run.size() < 2)
          continue;
        Wire wire;
        wire.points = run;
        clipboard.wires.append(wire);
      }
    }
  }
}

bool SchematicScene::hasClipboard() const
{
  const SchematicClipboard & clipboard = *m_clipboard;
  return !clipboard.components.isEmpty() || !clipboard.wires.isEmpty()
         || !clipboard.texts.isEmpty() || !clipboard.shapes.isEmpty();
}

void SchematicScene::cutSelection()
{
  if(selectedItems().isEmpty())
    return;
  copySelection();
  deleteSelection();
  commitEdit();
}

void SchematicScene::pasteClipboard()
{
  if(!hasClipboard())
    return;
  const SchematicClipboard & clipboard = *m_clipboard;

  // 落点：优先用鼠标位置（把复制内容的左上角对到这里），
  // 没有鼠标位置信息时退回原来的「右下偏移一点」
  QPointF offset(20.0, 20.0);
  if(m_hasCursorPos) {
    QRectF bounds;
    bool first = true;
    for(const Component & comp : clipboard.components) {
      const QRectF box(comp.pos.x() - 30.0, comp.pos.y() - 30.0, 60.0, 60.0);
      bounds = first ? box : bounds.united(box);
      first = false;
    }
    for(const Wire & wire : clipboard.wires) {
      for(const QPointF & p : wire.points) {
        const QRectF box(p.x(), p.y(), 0.0, 0.0);
        bounds = first ? box : bounds.united(box);
        first = false;
      }
    }
    for(const TextNote & note : clipboard.texts) {
      const QRectF box(note.pos, QSizeF(60.0, 20.0));
      bounds = first ? box : bounds.united(box);
      first = false;
    }
    for(const ShapeNote & shape : clipboard.shapes) {
      const QRectF box = QRectF(shape.start, shape.end).normalized();
      bounds = first ? box : bounds.united(box);
      first = false;
    }
    if(!first) {
      // 让粘贴内容的中心落在鼠标处，单个元件就是元件本身对准光标。
      // 偏移量必须是 10 px 的整数倍：元件位置会被 snap 到网格，而导线的点
      // 只是整体平移；两者步长不一致时，粘出来的线就会歪掉、和引脚对不上。
      const QPointF target = snap(m_cursorScenePos);
      offset = snap(target - bounds.center());
    }
  }

  clearSelection();

  for(Component comp : clipboard.components) {
    comp.id = 0; // 交给 addComponent 分配新 id
    comp.pos = snap(comp.pos + offset);
    comp.refdes = nextRefdes(comp.type);
    ComponentItem * item = addComponent(comp);
    item->setSelected(true);
  }

  for(Wire wire : clipboard.wires) {
    // 整体平移一个 10 px 整数倍的偏移：与原图完全一致，不会把悬空的线头
    // 拽到别的引脚上，也不会让线变歪
    for(QPointF & point : wire.points)
      point += offset;
    WireItem * item = addWire(wire.points);
    if(item)
      item->setSelected(true);
  }
  protectSplitJunctions();
  adjustTjunctionBranches();

  for(const TextNote & note : clipboard.texts) {
    TextNote moved = note;
    moved.pos += offset;
    TextItem * item = addText(moved);
    if(item)
      item->setSelected(true);
  }

  for(const ShapeNote & shape : clipboard.shapes) {
    ShapeNote moved = shape;
    moved.start += offset;
    moved.end += offset;
    ShapeItem * item = addShape(moved);
    if(item)
      item->setSelected(true);
  }

  refresh();
  emit circuitChanged();
  commitEdit();
}

void SchematicScene::snapWiresToGrid()
{
  if(wireItems().isEmpty())
    return;

  int changed = 0;
  const QList<WireItem *> wires = wireItems();
  QVector<QVector<QPointF>> repaired;
  for(WireItem * item : wires) {
    QVector<QPointF> points;
    for(const QPointF & p : item->scenePoints()) {
      const QPointF snapped = snap(p);
      if(QLineF(p, snapped).length() > 0.01)
        ++changed;
      if(points.isEmpty() || points.last() != snapped)
        points.append(snapped);
    }
    repaired.append(points);
  }
  if(changed == 0)
    return;

  // 重建导线（顺便去掉重合点）
  for(WireItem * item : wires)
    removeItem(item), delete item;
  for(const QVector<QPointF> & points : repaired) {
    if(points.size() >= 2)
      addWireRaw(points);
  }
  refresh();
  emit circuitChanged();
  commitEdit();
}

bool SchematicScene::hasCrossingAt(const QPointF & pos) const
{
  const QPointF point = snap(pos);
  int passing = 0;   // 有导线从中间穿过
  int touching = 0;  // 有导线的端点/顶点正好在这里
  for(WireItem * wire : wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    for(int i = 0; i < pts.size(); ++i) {
      if(QLineF(pts.at(i), point).length() <= 0.5) {
        ++touching;
        break;
      }
    }
    for(int i = 1; i < pts.size(); ++i) {
      if(pointOnSegmentInterior(pts.at(i - 1), pts.at(i), point)) {
        ++passing;
        break;
      }
    }
  }
  // 两条线在这里碰上（一条穿过 + 另一条穿过或端点）才值得打交点；
  // 两条线只是共享端点时本来就连着，不算交叉
  return passing >= 1 && (passing + touching) >= 2;
}

bool SchematicScene::connectWiresAt(const QPointF & pos)
{
  const QPointF point = snap(pos);
  QVector<WireItem *> wires = wireItems();

  // 先把「穿过该点」的导线切开，让两条线都有这个顶点
  bool changed = false;
  for(WireItem * wire : wires) {
    if(splitWireAt(wire, point))
      changed = true;
  }
  if(!changed)
    return false;

  refresh();
  emit circuitChanged();
  commitEdit();
  return true;
}

void SchematicScene::commitEdit()
{
  // 先把排队的导线合并做掉：否则撤销历史记的是「合并前」的状态，
  // 拖完自动合并后再按 Ctrl+Z 会退回合并前的中间状态（两条线贴在一起），而不是拖动前。
  flushPendingWireMerges();
  emit editCommitted();
}

WireItem * SchematicScene::setBridgeTrunk(double y, double lo, double hi,
                                          const QVector<WireItem *> & candidates,
                                          WireItem * vertical)
{
  if(hi - lo < 0.5) {
    // 新位置就在原连接点上：水平干线退化成一点，直接收掉，不留零长度残骸
    for(WireItem * w : candidates) {
      if(!w || w == vertical || w->scene() != this)
        continue;
      removeItem(w);
      w->deleteLater();
    }
    return nullptr;
  }
  WireItem * keep = nullptr;
  for(WireItem * w : candidates) {
    if(!w || w == vertical || w->scene() != this)
      continue;
    if(!keep) {
      keep = w;
      continue;
    }
    // 共线重叠的多余水平线并进同一条，不能留两根叠在一起
    removeItem(w);
    w->deleteLater();
  }
  if(!keep) {
    keep = addWireRaw({QPointF(lo, y), QPointF(hi, y)});
  }
  else {
    keep->setScenePoints({QPointF(lo, y), QPointF(hi, y)});
  }
  return keep;
}

void SchematicScene::trimWiresOverlapping(WireItem * wire)
{
  if(!wire || wire->scene() != this)
    return;
  const QVector<WireItem *> snapshot = wireItems();
  for(WireItem * other : snapshot) {
    if(!other || other == wire || other->scene() != this)
      continue;
    trimWireOverlaps(other, nullptr);
  }
  refresh();
}

void SchematicScene::mergePureCollinearDuplicates()
{
  // 只合并「真正重叠」的纯 2 点水平线 / 纯 2 点竖线（首尾相接不合并）
  for(int axisPass = 0; axisPass < 2; ++axisPass) {
    const bool horiz = (axisPass == 0);
    QHash<int, QVector<WireItem *>> byCoord;
    for(WireItem * w : wireItems()) {
      if(!w || w->scene() != this)
        continue;
      const QVector<QPointF> pts = w->scenePoints();
      if(pts.size() != 2)
        continue;
      if(horiz) {
        if(std::abs(pts[0].y() - pts[1].y()) > 0.5 || std::abs(pts[0].x() - pts[1].x()) < 0.5)
          continue;
        byCoord[qRound(pts[0].y())].append(w);
      }
      else {
        if(std::abs(pts[0].x() - pts[1].x()) > 0.5 || std::abs(pts[0].y() - pts[1].y()) < 0.5)
          continue;
        byCoord[qRound(pts[0].x())].append(w);
      }
    }
    for(auto it = byCoord.begin(); it != byCoord.end(); ++it) {
      QVector<WireItem *> group = it.value();
      bool changed = true;
      while(changed) {
        changed = false;
        for(int i = 0; i < group.size() && !changed; ++i) {
          for(int j = i + 1; j < group.size() && !changed; ++j) {
            WireItem * a = group[i];
            WireItem * b = group[j];
            if(!a || !b || a->scene() != this || b->scene() != this)
              continue;
            const double a1 = horiz ? a->scenePoints()[0].x() : a->scenePoints()[0].y();
            const double a2 = horiz ? a->scenePoints()[1].x() : a->scenePoints()[1].y();
            const double b1 = horiz ? b->scenePoints()[0].x() : b->scenePoints()[0].y();
            const double b2 = horiz ? b->scenePoints()[1].x() : b->scenePoints()[1].y();
            const double lo = std::max(std::min(a1, a2), std::min(b1, b2));
            const double hi = std::min(std::max(a1, a2), std::max(b1, b2));
            if(hi - lo > 0.5) {
              const double nlo = std::min({a1, a2, b1, b2});
              const double nhi = std::max({a1, a2, b1, b2});
              const double fixed = horiz ? a->scenePoints()[0].y() : a->scenePoints()[0].x();
              if(horiz)
                a->setScenePoints({QPointF(nlo, fixed), QPointF(nhi, fixed)});
              else
                a->setScenePoints({QPointF(fixed, nlo), QPointF(fixed, nhi)});
              removeItem(b);
              b->deleteLater();
              group.removeAt(j);
              changed = true;
            }
          }
        }
      }
    }
  }
  refresh();
}

void SchematicScene::hookWire(WireItem * item)
{
  connect(item, &WireItem::wireChanged, this, [this, item] {
    refresh();
    emit circuitChanged();
    // 拖动/改完几何后再整理一次：让共线相接的导线并起来。
    // 推迟到下个事件循环，因为合并会删掉当前正在发信号的图元；
    // 记录撤销历史前会先 flushPendingWireMerges()，把这次合并算进同一笔编辑。
    m_pendingWireMerges.append(QPointer<WireItem>(item));
    QTimer::singleShot(0, this, [this] { flushPendingWireMerges(); });
  });
}

void SchematicScene::flushPendingWireMerges()
{
  if(m_pendingWireMerges.isEmpty())
    return;
  const QVector<QPointer<WireItem>> pending = m_pendingWireMerges;
  m_pendingWireMerges.clear();
  for(const QPointer<WireItem> & guard : pending) {
    if(!guard || guard->scene() != this)
      continue;
    if(m_collinearOnlyMerge) {
      m_collinearOnlyMerge = false;
      // 桥接平移松手：只合并共线重叠的纯水平 / 纯竖线段，不把竖支路与上下干线拼成
      // 混合折线，否则下一次再抓这根线时它已经失去独立竖段结构（往返拖动会断线）
      mergePureCollinearDuplicates();
    }
    else {
      mergeWireWithNeighbors(guard.data());
      if(guard->noAutoMerge())
        adjustTjunctionBranches();
    }
  }
}

WireItem * SchematicScene::addWireRaw(const QVector<QPointF> & points)
{
  auto * item = new WireItem(points);
  hookWire(item);
  addItem(item);
  return item;
}

bool SchematicScene::splitWireAt(WireItem * wire, const QPointF & point)
{
  QVector<QPointF> pts = wire->scenePoints();
  if(pts.size() < 2)
    return false;

  int index = -1;
  for(int i = 0; i < pts.size(); ++i) {
    if(QLineF(pts.at(i), point).length() <= 0.5) {
      index = i;
      break;
    }
  }
  // 落在某段中间：插一个顶点再切
  for(int i = 1; i < pts.size() && index < 0; ++i) {
    if(pointOnSegmentInterior(pts.at(i - 1), pts.at(i), point)) {
      pts.insert(i, point);
      index = i;
    }
  }
  if(index <= 0 || index >= pts.size() - 1)
    return false; // 端点或不在线上

  QVector<QPointF> first(pts.begin(), pts.begin() + index + 1);
  QVector<QPointF> second(pts.begin() + index, pts.end());
  wire->setScenePoints(first);
  addWireRaw(second);
  return true;
}

void SchematicScene::splitWireAtJunctions(WireItem * wire,
                                          const QVector<QPointF> & joints,
                                          const QPointF & delta, bool keepSeparate)
{
  if(!wire || joints.isEmpty())
    return;
  QVector<QPointF> points = wire->scenePoints();
  if(points.size() < 2)
    return;

  // 先把连接点插进折线；已经在顶点上的不用重复插
  for(const QPointF & joint : joints) {
    bool present = false;
    for(const QPointF & point : points) {
      if(QLineF(point, joint).length() <= 0.5) {
        present = true;
        break;
      }
    }
    if(present)
      continue;
    for(int i = 1; i < points.size(); ++i) {
      if(pointOnSegmentInterior(points.at(i - 1), points.at(i), joint)) {
        points.insert(i, joint);
        break;
      }
    }
  }

  // 每个连接点都切成两段的公共端点，避免端点移动后整根线重新走直角
  QVector<QVector<QPointF>> pieces;
  QVector<QPointF> current;
  current.append(points.first());
  for(int i = 1; i < points.size(); ++i) {
    current.append(points.at(i));
    bool atJoint = false;
    if(i < points.size() - 1) {
      for(const QPointF & joint : joints) {
        if(QLineF(points.at(i), joint).length() <= 0.5) {
          atJoint = true;
          break;
        }
      }
    }
    if(atJoint) {
      pieces.append(current);
      current = {points.at(i)};
    }
  }
  pieces.append(current);
  if(pieces.size() < 2)
    return;

  // 拖动端点在折线开头时，默认的「先横后竖」可能会穿过元件本体；
  // 只有这种情况才把这一小段反过来，让拐点先竖后横。
  const auto anchorOwner = [this, delta](const QPointF & oldPin, QPointF * newPin)
                           -> ComponentItem * {
    for(ComponentItem * item : componentItems())
    {
      if(!item->isSelected())
        continue;
      for(const QPointF & pin : item->pinScenePositions()) {
        if(QLineF(pin - delta, oldPin).length() <= 0.5) {
          if(newPin)
            *newPin = pin;
          return item;
        }
      }
    }
    return nullptr;
  };
  const auto isAnchor = [this](const QPointF & point) {
    for(const QPointF & anchor : m_dragAnchors) {
      if(QLineF(anchor, point).length() <= 0.5)
        return true;
    }
    return false;
  };
  for(QVector<QPointF> & piece : pieces) {
    if(piece.size() < 2 || !isAnchor(piece.first()) || isAnchor(piece.last()))
      continue;
    QPointF newPin;
    ComponentItem * owner = anchorOwner(piece.first(), &newPin);
    if(!owner)
      continue;
    const QPointF next = piece.at(1);
    if(std::abs(newPin.x() - next.x()) <= 0.5
       || std::abs(newPin.y() - next.y()) <= 0.5)
      continue;
    const QPointF elbow(next.x(), newPin.y());
    const QRectF body = owner->mapRectToScene(owner->symbolRect())
                        .adjusted(1.0, 1.0, -1.0, -1.0);
    if(!body.isValid())
      continue;
    const double lo = std::min(newPin.x(), elbow.x());
    const double hi = std::max(newPin.x(), elbow.x());
    if(newPin.y() > body.top() && newPin.y() < body.bottom()
       && hi > body.left() && lo < body.right())
      std::reverse(piece.begin(), piece.end());
  }

  wire->setScenePoints(pieces.first());
  if(keepSeparate)
    wire->setNoAutoMerge(true);
  for(int i = 1; i < pieces.size(); ++i) {
    WireItem * piece = addWireRaw(pieces.at(i));
    if(keepSeparate && piece)
      piece->setNoAutoMerge(true);
  }
}

void SchematicScene::protectSplitJunctions()
{
  // 三根及以上的导线在同一端点汇聚，说明这里已经是切开的 T 形接头：
  // 保留各段独立，避免下一次拖动时又被自动合并/剪枝回一根线。
  QHash<QPoint, QVector<WireItem *>> ends;
  for(WireItem * wire : wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    if(pts.size() < 2)
      continue;
    ends[gridKey(pts.first())].append(wire);
    ends[gridKey(pts.last())].append(wire);
  }
  for(auto it = ends.begin(); it != ends.end(); ++it) {
    QVector<WireItem *> wires = it.value();
    QVector<WireItem *> unique;
    for(WireItem * wire : wires) {
      if(!unique.contains(wire))
        unique.append(wire);
    }
    if(unique.size() < 3)
      continue;
    QPointF joint;
    bool haveJoint = false;
    for(WireItem * wire : unique) {
      const QVector<QPointF> pts = wire->scenePoints();
      if(gridKey(pts.first()) == it.key()) {
        joint = pts.first();
        haveJoint = true;
        break;
      }
      if(gridKey(pts.last()) == it.key()) {
        joint = pts.last();
        haveJoint = true;
        break;
      }
    }
    if(!haveJoint)
      continue;
    for(WireItem * wire : unique) {
      const QVector<QPointF> pts = wire->scenePoints();
      QPointF otherEnd;
      bool haveOther = false;
      if(QLineF(pts.first(), joint).length() <= 0.5
         && QLineF(pts.last(), joint).length() > 0.5) {
        otherEnd = pts.last();
        haveOther = true;
      }
      else if(QLineF(pts.last(), joint).length() <= 0.5
              && QLineF(pts.first(), joint).length() > 0.5) {
        otherEnd = pts.first();
        haveOther = true;
      }
      bool branch = false;
      if(haveOther) {
        for(WireItem * other : wireItems()) {
          if(other == wire)
            continue;
          const QVector<QPointF> opts = other->scenePoints();
          for(int k = 1; k < opts.size(); ++k) {
            if(pointOnSegmentInterior(opts.at(k - 1), opts.at(k), otherEnd)) {
              branch = true;
              break;
            }
          }
          if(branch)
            break;
        }
      }
      if(branch)
        wire->addBranchJoint(joint);
      else
        wire->setNoAutoMerge(true);
    }
  }
}

void SchematicScene::refreshWireDrag()
{
  // 「拖动中刷新」入口：调整 T 形支路端点，并重算交点圆点 ——
  // 拖动侧离开旧交点后旧圆点要立即消失、新位置要立即出现，不能等松手。
  adjustTjunctionBranches(true);
  refresh();
}

void SchematicScene::finishWireDrag(WireItem * wire, bool collinearOnly)
{
  // 「松手合并」入口：把这次拖动排队的合并 / 重叠裁剪立刻做掉（撤销历史因此记的是
  // 合并后的状态，一步撤销就能回到拖动前）。
  if(collinearOnly) {
    // 桥接拖动松手：只合并共线重叠的纯线段，不把竖段与上下干线拼成混合折线，
    // 否则下一次再抓这根线时它已经失去独立竖段结构（往返拖动会断线）
    m_collinearOnlyMerge = true;
    flushPendingWireMerges();
    refresh();
    return;
  }
  // 这根线松手时刚发过 wireChanged，正常已经在排队里；没排队时补做一次
  bool queued = false;
  for(const QPointer<WireItem> & pending : m_pendingWireMerges) {
    if(pending.data() == wire) {
      queued = true;
      break;
    }
  }
  flushPendingWireMerges();
  if(!queued && wire && wire->scene() == this)
    mergeWireWithNeighbors(wire);
  removeCollapsedWires(); // 拖动中收成零长度的导线（搭接竖线收没了）在这里删掉
  refresh();
}

void SchematicScene::adjustTjunctionBranches(bool live)
{
  bool anyChanged = false;
  const QVector<WireItem *> wires = wireItems();
  for(WireItem * branch : wires) {
    if(!branch || branch->branchJoints().isEmpty())
      continue;
    QVector<QPointF> pts = branch->scenePoints();
    if(pts.size() < 2)
      continue;
    bool branchChanged = false;
    const QVector<QPointF> joints = branch->branchJoints();
    for(const QPointF & joint : joints) {
      int jointIndex = -1;
      if(QLineF(pts.first(), joint).length() <= 0.5)
        jointIndex = 0;
      else if(QLineF(pts.last(), joint).length() <= 0.5)
        jointIndex = int(pts.size()) - 1;
      if(jointIndex < 0)
        continue;
      const int otherIndex = jointIndex == 0 ? int(pts.size()) - 1 : 0;
      const QPointF other = pts.at(otherIndex);
      // 方向看接头相邻的那一段：L 形支路线（如 R7 右端经 (650,500) 下来）首尾
      // 连线是斜的，用首尾判断会直接跳过，支路就不再跟着伸缩、接头断开。
      const QPointF neighbor = pts.at(jointIndex == 0 ? 1 : int(pts.size()) - 2);
      const bool vertical = std::abs(joint.x() - neighbor.x()) <= 0.5;
      const bool horizontal = std::abs(joint.y() - neighbor.y()) <= 0.5;
      if(!vertical && !horizontal)
        continue;
      const bool jointIsStart = vertical ? (joint.y() < neighbor.y()) : (joint.x() < neighbor.x());
      double best = 0.0;
      bool found = false;
      for(WireItem * main : wires) {
        if(main == branch || !main->noAutoMerge())
          continue;
        for(const QPointF & p : main->scenePoints()) {
          if(vertical) {
            if(std::abs(p.x() - joint.x()) > 0.5)
              continue;
            if(jointIsStart) {
              if(!found || p.y() < best) {
                best = p.y();
                found = true;
              }
            }
            else if(!found || p.y() > best) {
              best = p.y();
              found = true;
            }
          }
          else {
            if(std::abs(p.y() - joint.y()) > 0.5)
              continue;
            if(jointIsStart) {
              if(!found || p.x() < best) {
                best = p.x();
                found = true;
              }
            }
            else if(!found || p.x() > best) {
              best = p.x();
              found = true;
            }
          }
        }
      }
      if(!found)
        continue;
      const QPointF target = vertical ? QPointF(joint.x(), best) : QPointF(best, joint.y());
      if(QLineF(target, other).length() <= 0.5)
        continue;
      if(vertical) {
        if(jointIsStart && target.y() > other.y() + 0.5)
          continue;
        if(!jointIsStart && target.y() < other.y() - 0.5)
          continue;
      }
      else {
        if(jointIsStart && target.x() > other.x() + 0.5)
          continue;
        if(!jointIsStart && target.x() < other.x() - 0.5)
          continue;
      }
      if(QLineF(pts.at(jointIndex), target).length() <= 0.5)
        continue;
      pts[jointIndex] = target;
      branch->replaceBranchJoint(joint, target);
      branchChanged = true;
    }
    if(branchChanged) {
      branch->setScenePoints(pts);
      anyChanged = true;
    }
  }
  if(anyChanged) {
    refresh();
    if(!live)
      emit circuitChanged();
  }
}

QVector<QPair<double, double>> SchematicScene::collinearCoverage(
  const QPointF & a, const QPointF & b, const WireItem * self) const
{
  QVector<QPair<double, double>> intervals;
  const bool horizontal = std::abs(a.y() - b.y()) < 0.5;
  const bool vertical = std::abs(a.x() - b.x()) < 0.5;
  if(!horizontal && !vertical)
    return intervals;
  const double length = horizontal ? std::abs(b.x() - a.x()) : std::abs(b.y() - a.y());
  if(length < 0.5)
    return intervals;

  for(WireItem * other : wireItems()) {
    if(other == self)
      continue;
    const QVector<QPointF> opts = other->scenePoints();
    for(int j = 1; j < opts.size(); ++j) {
      const QPointF c = opts.at(j - 1);
      const QPointF d = opts.at(j);
      double from = 0.0;
      double to = 0.0;
      if(horizontal) {
        if(std::abs(c.y() - a.y()) > 0.5 || std::abs(d.y() - a.y()) > 0.5)
          continue;
        from = std::max(std::min(a.x(), b.x()), std::min(c.x(), d.x()));
        to = std::min(std::max(a.x(), b.x()), std::max(c.x(), d.x()));
      }
      else {
        if(std::abs(c.x() - a.x()) > 0.5 || std::abs(d.x() - a.x()) > 0.5)
          continue;
        from = std::max(std::min(a.y(), b.y()), std::min(c.y(), d.y()));
        to = std::min(std::max(a.y(), b.y()), std::max(c.y(), d.y()));
      }
      if(to - from <= 0.5)
        continue;
      const double t0 = horizontal ? (from - a.x()) / (b.x() - a.x())
                        : (from - a.y()) / (b.y() - a.y());
      const double t1 = horizontal ? (to - a.x()) / (b.x() - a.x())
                        : (to - a.y()) / (b.y() - a.y());
      intervals.append({std::clamp(std::min(t0, t1), 0.0, 1.0),
                        std::clamp(std::max(t0, t1), 0.0, 1.0)});
    }
  }
  return intervals;
}

bool SchematicScene::isWireFullyCovered(const WireItem * wire) const
{
  if(!wire)
    return false;
  const QVector<QPointF> pts = wire->scenePoints();
  if(pts.size() < 2)
    return false;

  for(int i = 1; i < pts.size(); ++i) {
    const QPointF a = pts.at(i - 1);
    const QPointF b = pts.at(i);
    const bool horizontal = std::abs(a.y() - b.y()) < 0.5;
    const bool vertical = std::abs(a.x() - b.x()) < 0.5;
    if(!horizontal && !vertical)
      return false; // 斜线不参与这种合并
    if(horizontal ? std::abs(b.x() - a.x()) < 0.5 : std::abs(b.y() - a.y()) < 0.5)
      continue;

    QVector<QPair<double, double>> intervals = collinearCoverage(a, b, wire);
    std::sort(intervals.begin(), intervals.end());
    double covered = 0.0;
    for(const auto & interval : intervals) {
      if(interval.first > covered + 1e-6)
        break;
      covered = std::max(covered, interval.second);
    }
    if(covered < 1.0 - 1e-6)
      return false;
  }
  return true;
}

bool SchematicScene::trimWireOverlaps(WireItem * wire, QVector<WireItem *> * followUpOut)
{
  if(!wire)
    return false;
  const QVector<QPointF> pts = wire->scenePoints();
  if(pts.size() < 2)
    return false;

  bool coveredAny = false;
  QVector<QVector<QPointF>> pieces;
  QVector<QPointF> current;

  for(int i = 1; i < pts.size(); ++i) {
    const QPointF a = pts.at(i - 1);
    const QPointF b = pts.at(i);
    QVector<QPair<double, double>> intervals = collinearCoverage(a, b, wire);
    if(intervals.isEmpty()) {
      if(current.isEmpty())
        current = {a, b};
      else if(QLineF(current.last(), a).length() <= 0.5)
        current.append(b);
      else {
        pieces.append(current);
        current = {a, b};
      }
      continue;
    }

    coveredAny = true;
    std::sort(intervals.begin(), intervals.end());
    QVector<QPair<double, double>> merged;
    for(const auto & interval : intervals) {
      if(merged.isEmpty() || interval.first > merged.last().second + 1e-6)
        merged.append(interval);
      else
        merged.last().second = std::max(merged.last().second, interval.second);
    }

    // [0,1] 去掉被覆盖的区间，剩下的就是这根线还要保留的部分
    QVector<QPair<double, double>> uncovered;
    double cursor = 0.0;
    for(const auto & interval : merged) {
      if(interval.first > cursor + 1e-6)
        uncovered.append({cursor, interval.first});
      cursor = std::max(cursor, interval.second);
    }
    if(cursor < 1.0 - 1e-6)
      uncovered.append({cursor, 1.0});

    for(const auto & interval : uncovered) {
      const QPointF p0 = a + (b - a) * interval.first;
      const QPointF p1 = a + (b - a) * interval.second;
      if(QLineF(p0, p1).length() <= 0.5)
        continue;
      if(current.isEmpty())
        current = {p0, p1};
      else if(QLineF(current.last(), p0).length() <= 0.5)
        current.append(p1);
      else {
        pieces.append(current);
        current = {p0, p1};
      }
    }
  }
  if(!current.isEmpty())
    pieces.append(current);

  if(!coveredAny)
    return false;

  QVector<WireItem *> addedPieces;
  const bool wasNoAutoMerge = wire->noAutoMerge();
  for(const QVector<QPointF> & piece : pieces) {
    const QVector<QPointF> normalized = Circuit::normalizeWire(piece);
    if(normalized.size() < 2)
      continue;
    WireItem * item = addWireRaw(normalized);
    if(item) {
      if(wasNoAutoMerge)
        item->setNoAutoMerge(true); // 剪完仍保持 T 形切开段独立，不被自动拼回一根折线
      addedPieces.append(item);
    }
  }

  removeItem(wire);
  wire->deleteLater();
  refresh();
  emit circuitChanged();

  // 剪剩下的线继续做端点合并（比如和别的线首尾相接）
  if(followUpOut) {
    for(WireItem * item : addedPieces) {
      if(item && item->scene() == this)
        followUpOut->append(item);
    }
  }
  else {
    for(WireItem * item : addedPieces) {
      QPointer<WireItem> guard(item);
      QTimer::singleShot(0, this, [this, guard] {
        if(guard && guard->scene() == this)
          mergeWireWithNeighbors(guard.data());
      });
    }
  }
  return true;
}

void SchematicScene::mergeWireWithNeighbors(WireItem * wire,
                                            QVector<WireItem *> * followUpOut)
{
  if(!wire)
    return;

  // 整根线都已经被别的导线共线覆盖（例如把一根线拖到另一根线上）：
  // 它就是重复的线，直接并掉，不留下两根重叠的导线。
  // 这一步与下面的重叠裁剪对 noAutoMerge 的线也生效：拖元件时导线被折弯会跟原导线
  // 重叠出一段重复线，不剪掉就会留成两根叠在一起的线。
  if(isWireFullyCovered(wire)) {
    removeItem(wire);
    wire->deleteLater();
    refresh();
    emit circuitChanged();
    return;
  }

  // 只有一部分被别的导线盖住：把被盖住的那几段剪掉，剩下的保留
  if(trimWireOverlaps(wire, followUpOut))
    return;

  // T 形接头按下时切开的各段保持独立，不自动合并/剪枝回一根线（只跳过拼接，重叠已剪掉）。
  if(wire->noAutoMerge())
    return;

  const auto keyOf = [](const QPointF & p) {
    return QStringLiteral("%1,%2").arg(qRound(p.x())).arg(qRound(p.y()));
  };

  // 引脚处是真正的连接点：不从它上面动刀
  QSet<QString> pinKeys;
  for(ComponentItem * comp : componentItems()) {
    for(const QPointF & pin : comp->pinScenePositions())
      pinKeys.insert(keyOf(pin));
  }

  // 点是否在这根导线的「内部」（不是它能当端点的位置）
  const auto passesThrough = [](const QVector<QPointF> & pts, const QPointF & point) {
    if(pts.size() < 2)
      return false;
    if(QLineF(pts.first(), point).length() <= 0.5
       || QLineF(pts.last(), point).length() <= 0.5)
      return false;
    return true;
  };

  // 本次涉及的所有连接点：新线的每个顶点
  const QVector<QPointF> joints = wire->scenePoints();

  for(const QPointF & joint : joints) {
    if(pinKeys.contains(keyOf(joint)))
      continue;

    // 该点得有别的导线参与，否则不用管
    bool shared = false;
    for(WireItem * other : wireItems()) {
      if(other == wire || !other->scene())
        continue;
      if(pointOnPolyline(other->scenePoints(), joint)) {
        shared = true;
        break;
      }
    }
    if(!shared)
      continue;

    bool touchesProtected = false;
    for(WireItem * other : wireItems()) {
      if(other == wire || !other->noAutoMerge())
        continue;
      if(pointOnPolyline(other->scenePoints(), joint)) {
        touchesProtected = true;
        break;
      }
    }
    if(touchesProtected)
      continue;

    // 这个点如果已经是「交点」（有线从中间穿过、或有第三条线/引脚搭上来），
    // 就不能合并：合掉中间的顶点，交点会消失、电气上也就断了。
    // 只有单纯的两段相接（拐角 / 直通续画）才合并成一条线。
    // 这个点上有什么：
    //   endsAtJoint    —— 导线在这点收尾（端点）
    //   passingAtJoint —— 导线从这段中间直穿而过（连顶点都没有）
    int endsAtJoint = 0;
    int passingAtJoint = 0;
    QVector<WireItem *> interiorWires; // 这点是它们的中间顶点
    for(WireItem * other : wireItems()) {
      if(!other->scene())
        continue;
      const QVector<QPointF> pts = other->scenePoints();
      if(pts.size() < 2)
        continue;
      if(QLineF(pts.first(), joint).length() <= 0.5
         || QLineF(pts.last(), joint).length() <= 0.5) {
        ++endsAtJoint;
        continue;
      }
      bool interior = false;
      for(int i = 1; i < pts.size() - 1; ++i) {
        if(QLineF(pts.at(i), joint).length() <= 0.5) {
          interior = true;
          break;
        }
      }
      if(interior) {
        interiorWires.append(other);
      }
      else if(pointOnPolyline(pts, joint) && passesThrough(pts, joint)) {
        ++passingAtJoint; // 从这段中间直穿而过（连顶点都没有）
      }
    }

    // 线头搭在另一条直穿的线上（十字交叉）→ 这是交点，两边的线头不能并成一条，
    // 否则中间的顶点没了，交点也就消失了
    if(endsAtJoint >= 1 && passingAtJoint >= 1)
      continue;
    // 三条及以上的线头汇聚在一个点 → 也是交点
    if(endsAtJoint >= 3)
      continue;

    // 其余情况（拐角、直通续画、支路接到某根线的中间）可以合并：
    // 先把「中间顶点」处切开，让合并循环能看到端点，再把共线的两段并回去
    for(WireItem * candidate : interiorWires)
      splitWireAt(candidate, joint);

    // 3) 在这个点上反复合并「共线」的一对，直到没有可并的
    bool merged = true;
    int guard = 0;
    while(merged && guard++ < 32) {
      merged = false;
      QList<QPair<WireItem *, bool>> ends;
      for(WireItem * other : wireItems()) {
        const QVector<QPointF> pts = other->scenePoints();
        if(pts.size() < 2)
          continue;
        const bool front = QLineF(pts.first(), joint).length() <= 0.5;
        const bool back = QLineF(pts.last(), joint).length() <= 0.5;
        if(front)
          ends.append({other, true});
        else if(back)
          ends.append({other, false});
      }

      for(int i = 0; i < ends.size() && !merged; ++i) {
        for(int j = i + 1; j < ends.size() && !merged; ++j) {
          WireItem * wa = ends.at(i).first;
          WireItem * wb = ends.at(j).first;
          if(wa == wb)
            continue;
          if(wa->noAutoMerge() || wb->noAutoMerge())
            continue;

          QVector<QPointF> sa = wa->scenePoints();
          QVector<QPointF> sb = wb->scenePoints();
          if(ends.at(i).second)
            std::reverse(sa.begin(), sa.end());
          if(!ends.at(j).second)
            std::reverse(sb.begin(), sb.end());
          if(sa.size() < 2 || sb.size() < 2)
            continue;

          const QPointF d1 = sa.at(sa.size() - 1) - sa.at(sa.size() - 2);
          const QPointF d2 = sb.at(1) - sb.at(0);
          const double cross = d1.x() * d2.y() - d1.y() * d2.x();
          const bool collinear = std::abs(cross) < 1e-6
                                 && (d1.x() * d2.x() + d1.y() * d2.y()) > 0.0;
          // 两根线除了当前连接点还在另一个点相接：合并会把那个点吞掉
          // （例如 T 形接头两侧被切开后，顶边又折回交点），不能再并。
          bool sharesOtherPoint = false;
          for(const QPointF & pa : sa) {
            if(QLineF(pa, joint).length() <= 0.5)
              continue;
            for(const QPointF & pb : sb) {
              if(QLineF(pa, pb).length() <= 0.5) {
                sharesOtherPoint = true;
                break;
              }
            }
            if(sharesOtherPoint)
              break;
          }
          if(sharesOtherPoint)
            continue;
          // 共线（直通）总并；只剩两段相接（拐角）也并成折线；
          // 还有支路时只并共线的那一对，支路保持独立
          if(!collinear && ends.size() > 2)
            continue;

          const QPointF keepStart = wb->scenePoints().first();
          QVector<QPointF> combined = sa;
          for(int k = 1; k < sb.size(); ++k)
            combined.append(sb.at(k));

          removeItem(wa);
          wa->deleteLater();
          QVector<QPointF> mergedPts = Circuit::normalizeWire(combined);
          if(!mergedPts.isEmpty()
             && QLineF(mergedPts.first(), keepStart).length() > 0.5
             && QLineF(mergedPts.last(), keepStart).length() <= 0.5) {
            std::reverse(mergedPts.begin(), mergedPts.end());
          }
          wb->setScenePoints(mergedPts);
          if(followUpOut && !followUpOut->contains(wb))
            followUpOut->append(wb);
          merged = true;
        }
      }
    }
  }

  refresh();
  emit circuitChanged();
}

void SchematicScene::mergeWireWithNeighborsNow(WireItem * wire)
{
  QVector<WireItem *> queue;
  if(wire)
    queue.append(wire);
  QSet<WireItem *> seen;
  int guard = 0;
  while(!queue.isEmpty() && guard++ < 256) {
    WireItem * current = queue.takeFirst();
    if(!current || current->scene() != this || seen.contains(current))
      continue;
    seen.insert(current);
    QVector<WireItem *> followUp;
    mergeWireWithNeighbors(current, &followUp);
    for(WireItem * next : followUp) {
      if(next && next->scene() == this && !seen.contains(next))
        queue.append(next);
    }
  }
}



void SchematicScene::setShowGrid(bool show)
{
  if(m_showGrid == show)
    return;
  m_showGrid = show;
  update();
}

QPointF SchematicScene::snap(const QPointF & point) const
{
  const double step = Grid::size();
  return QPointF(std::round(point.x() / step) * step, std::round(point.y() / step) * step);
}

namespace
{
/// 收集落在这些引脚上的导线顶点（被选中、会整组平移的导线跳过）
QVector<QPointF> verticesAtPins(const QVector<QPointF> & pins,
                                const QVector<WireItem *> & wires)
{
  QVector<QPointF> out;
  for(WireItem * wire : wires) {
    if(wire->isSelected())
      continue;   // 整组平移的导线不用再补
    for(const QPointF & point : wire->scenePoints()) {
      for(const QPointF & pin : pins) {
        if(QLineF(point, pin).length() <= 0.5) {
          out.append(point);
          break;
        }
      }
    }
  }
  return out;
}

/// 引脚是否落在某根导线的内部（中间顶点、线段中间，或两根导线的公共端点）
bool pinOnWireInterior(const QPointF & pin, const QVector<WireItem *> & wires)
{
  int endpoints = 0;
  for(WireItem * wire : wires) {
    if(wire->isSelected())
      continue;
    const QVector<QPointF> pts = wire->scenePoints();
    for(int i = 1; i + 1 < pts.size(); ++i) {
      if(QLineF(pts.at(i), pin).length() <= 0.5)
        return true;
    }
    for(int i = 1; i < pts.size(); ++i) {
      if(pointOnSegmentInterior(pts.at(i - 1), pts.at(i), pin))
        return true;
    }
    // 一根导线在连接点被切开后，引脚会同时是两段导线的端点；
    // 这仍然是导线内部的连接点，拖元件时应当拉出分支而不是把两段都拽走。
    if(pts.size() >= 2
       && (QLineF(pts.first(), pin).length() <= 0.5
           || QLineF(pts.last(), pin).length() <= 0.5))
      ++endpoints;
  }
  return endpoints >= 2;
}
} // namespace

void SchematicScene::ensurePinVertices(const QVector<QPointF> & pins,
                                       QVector<QPointF> & anchors)
{
  if(pins.isEmpty())
    return;
  for(WireItem * wire : wireItems()) {
    if(wire->isSelected())
      continue;   // 被一起选中的导线整组平移，不用补顶点
    QVector<QPointF> pts = wire->scenePoints();
    bool changed = false;
    for(const QPointF & pin : pins) {
      bool atVertex = false;
      for(const QPointF & p : pts) {
        if(QLineF(p, pin).length() <= 0.5) {
          atVertex = true;
          break;
        }
      }
      if(atVertex) {
        bool present = false;
        for(const QPointF & anchor : anchors) {
          if(QLineF(anchor, pin).length() <= 0.5) {
            present = true;
            break;
          }
        }
        if(!present)
          anchors.append(pin);
        continue;
      }
      for(int i = 1; i < pts.size(); ++i) {
        if(pointOnSegmentInterior(pts.at(i - 1), pts.at(i), pin)) {
          pts.insert(i, pin);
          anchors.append(pin);
          changed = true;
          break;
        }
      }
    }
    if(changed)
      wire->setScenePoints(pts);
  }
}

void SchematicScene::prepareDragWires(const QPointF & delta)
{
  if(m_dragAnchors.isEmpty())
    return;

  // 未选中元件的引脚、未选中导线的端点，都是导线内部可能的支路连接点
  QVector<QPointF> joints;
  const auto addJoint = [&joints](const QPointF & point) {
    for(const QPointF & existing : joints) {
      if(QLineF(existing, point).length() <= 0.5)
        return;
    }
    joints.append(point);
  };
  for(ComponentItem * item : componentItems()) {
    if(item->isSelected())
      continue;
    for(const QPointF & pin : item->pinScenePositions())
      addJoint(pin);
  }
  for(WireItem * other : wireItems()) {
    if(other->isSelected())
      continue;
    const QVector<QPointF> points = other->scenePoints();
    if(points.size() < 2)
      continue;
    addJoint(points.first());
    addJoint(points.last());
  }

  bool splitAny = false;
  const QVector<WireItem *> wires = wireItems();
  for(WireItem * wire : wires) {
    if(wire->isSelected())
      continue;
    const QVector<QPointF> points = wire->scenePoints();
    if(points.size() < 2)
      continue;
    bool attached = false;
    for(const QPointF & anchor : m_dragAnchors) {
      if(QLineF(points.first(), anchor).length() <= 0.5
         || QLineF(points.last(), anchor).length() <= 0.5) {
        attached = true;
        break;
      }
    }
    if(!attached)
      continue;

    QVector<QPointF> interiorJoints;
    for(const QPointF & joint : joints) {
      if(QLineF(points.first(), joint).length() <= 0.5
         || QLineF(points.last(), joint).length() <= 0.5)
        continue;
      if(pointOnPolyline(points, joint))
        interiorJoints.append(joint);
    }
    if(interiorJoints.isEmpty())
      continue;
    splitWireAtJunctions(wire, interiorJoints, delta);
    splitAny = true;
  }
  if(splitAny)
    refresh();
}

void SchematicScene::beginComponentDrag()
{
  m_dragPrepared = false;
  m_dragWireBatchDepth = 0;
  m_dragBatchDirty = false;
  m_dragBatchDelta = QPointF();
  m_dragMovedWires.clear();
  // 拖动开始：把「现在正好接着某个引脚」的导线顶点记下来。
  // 之后整次拖动只动这些点 —— 否则每步都重新判断，元件扫过一根线时
  // 它的顶点会被临时认领，看起来就像线被吸过来了。
  QVector<QPointF> pins;
  for(ComponentItem * item : componentItems()) {
    if(!item->isSelected())
      continue;
    const QVector<QPointF> positions = item->pinScenePositions();
    for(const QPointF & pin : positions)
      pins.append(pin);
  }
  // 只有接在导线端点的引脚才带着导线端点走；接在导线中间（拐角 / 线段
  // 中间）的引脚改为拉出一条分支线，原导线保持不动
  QVector<QPointF> endpointPins;
  for(const QPointF & pin : pins) {
    if(pinOnWireInterior(pin, wireItems()))
      continue;
    endpointPins.append(pin);
  }
  m_dragAnchors = verticesAtPins(endpointPins, wireItems());
  m_dragActive = true;

  // 记下「两个引脚直接贴在一起」的连接：这种连接没有导线，元件被拖走之后
  // 必须补一根线，否则就悄悄断开了
  m_dragPinLinks.clear();
  for(ComponentItem * item : componentItems()) {
    if(!item->isSelected())
      continue;
    const QVector<QPointF> ownPins = item->pinScenePositions();
    for(int index = 0; index < ownPins.size(); ++index) {
      for(ComponentItem * other : componentItems()) {
        // 两个都选中 = 一起移动，位置关系不变，不用补线
        if(other == item || other->isSelected())
          continue;
        for(const QPointF & otherPin : other->pinScenePositions()) {
          if(QLineF(ownPins.at(index), otherPin).length() <= 0.5)
            m_dragPinLinks.append({item, index, otherPin, nullptr});
        }
      }
    }
  }

  // 引脚正好落在某根导线的内部（拐角顶点或某段中间）：拖走时从原位置
  // 拉出一条新线连到引脚，而不是把整根导线拽走
  for(ComponentItem * item : componentItems()) {
    if(!item->isSelected())
      continue;
    const QVector<QPointF> ownPins = item->pinScenePositions();
    for(int index = 0; index < ownPins.size(); ++index) {
      const QPointF pin = ownPins.at(index);
      if(!pinOnWireInterior(pin, wireItems()))
        continue;
      bool already = false;
      for(const PinLink & link : m_dragPinLinks) {
        if(link.item == item && link.pinIndex == index) {
          already = true;
          break;
        }
      }
      if(!already)
        m_dragPinLinks.append({item, index, pin, nullptr});
    }
  }
}

bool SchematicScene::hasWireBetween(const QPointF & a, const QPointF & b) const
{
  for(WireItem * wire : wireItems()) {
    const QVector<QPointF> points = Circuit::normalizeWire(wire->scenePoints());
    if(points.size() < 2)
      continue;   // 缩成一个点的残骸不算「连着」
    const bool atA = QLineF(points.first(), a).length() <= 0.5
                     || QLineF(points.last(), a).length() <= 0.5;
    const bool atB = QLineF(points.first(), b).length() <= 0.5
                     || QLineF(points.last(), b).length() <= 0.5;
    if(atA && atB)
      return true;
  }
  return false;
}

void SchematicScene::removeCollapsedWires()
{
  QVector<WireItem *> dead;
  for(WireItem * wire : wireItems()) {
    if(Circuit::normalizeWire(wire->scenePoints()).size() < 2)
      dead.append(wire);
  }
  for(WireItem * wire : dead) {
    // 拖动途中引线缩成零长度（例如把 GND 往它接着的那根横线拖过去）：直接删掉的话，
    // 继续往线另一侧拖时引线已经没了，元件会悄悄脱开。把它转成和「引脚搭在导线上」
    // 一样的 PinLink 接管：贴合时不留重复线，再拖开时自动把分支线拉回连接点 other。
    if(m_dragActive) {
      const QVector<QPointF> pts = wire->scenePoints();
      if(!pts.isEmpty()) {
        const QPointF point = pts.first();
        for(ComponentItem * item : componentItems()) {
          if(!item->isSelected())
            continue;
          const QVector<QPointF> pinPositions = item->pinScenePositions();
          for(int i = 0; i < pinPositions.size(); ++i) {
            if(QLineF(pinPositions.at(i), point).length() > 0.5)
              continue;
            bool known = false;
            for(const PinLink & link : m_dragPinLinks) {
              if(link.item == item && link.pinIndex == i) {
                known = true;
                break;
              }
            }
            if(!known)
              m_dragPinLinks.append({item, i, point, nullptr});
          }
        }
      }
    }
    removeItem(wire);
    delete wire;
  }
}

void SchematicScene::updatePinLinks()
{
  for(PinLink & link : m_dragPinLinks) {
    if(!link.item)
      continue;
    const QVector<QPointF> pins = link.item->pinScenePositions();
    if(link.pinIndex >= pins.size())
      continue;
    const QPointF now = pins.at(link.pinIndex);
    const bool apart = QLineF(now, link.other).length() > 0.5;

    if(!apart) {
      // 又挪回原处：补出来的线收掉，恢复「引脚直接相连」
      if(link.wire) {
        removeItem(link.wire);
        delete link.wire;
        link.wire = nullptr;
      }
      continue;
    }
    if(!link.wire && hasWireBetween(link.other, now))
      continue;   // 本来就有线连着

    // 直角两段的弯头：哪个方向跨得多就先走哪个，和手画线一致
    const QPointF elbow =
      std::abs(now.x() - link.other.x()) >= std::abs(now.y() - link.other.y())
      ? QPointF(now.x(), link.other.y())
      : QPointF(link.other.x(), now.y());
    const QVector<QPointF> points = Circuit::normalizeWire({link.other, elbow, now});

    if(!link.wire) {
      // 拖动过程中新建：用 raw 版本，避免每动一下都往撤销栈里塞一条；
      // 拖动途中不自动合并，免得 mergeDragWires 把它并掉后 link.wire 指针失效
      link.wire = addWireRaw(points);
      link.wire->setNoAutoMerge(true);
    }
    else {
      link.wire->setScenePoints(points);
    }
  }
  refresh();
}

void SchematicScene::finishPinLinks()
{
  bool created = false;
  QVector<WireItem *> wires;
  for(const PinLink & link : m_dragPinLinks) {
    if(link.wire) {
      created = true;
      wires.append(link.wire);
    }
  }
  m_dragPinLinks.clear();
  // 补出来的线可能和已有导线共线重叠（例如元件沿导线方向拖走）：
  // 松手后按普通导线一样合并 / 剪掉重复段
  for(WireItem * wire : wires) {
    if(wire && wire->scene() == this) {
      wire->setNoAutoMerge(false);
      mergeWireWithNeighborsNow(wire);
    }
  }
  if(created)
    commitEdit();   // 整次拖动只记一次历史
}

void SchematicScene::mergeDragWires()
{
  const QVector<QPointer<WireItem>> moved = m_dragMovedWires;
  m_dragMovedWires.clear();
  for(const QPointer<WireItem> & wire : moved) {
    if(wire && wire->scene() == this)
      mergeWireWithNeighborsNow(wire.data());
  }
}

void SchematicScene::endComponentDrag()
{
  m_dragAnchors.clear();
  m_dragActive = false;
  m_dragPrepared = false;
  mergeDragWires();
  finishPinLinks();
}

void SchematicScene::moveAttachedWireVertices(QVector<QPointF> & anchors, const QPointF & delta)
{
  if(anchors.isEmpty())
    return;
  // 用拖动开始时的锚点位置匹配；不能在循环里把 anchor 也往前挪，
  // 否则同一根线的另一个端点可能又对上刚挪过的 anchor，被重复带走。
  const QVector<QPointF> originalAnchors = anchors;
  for(WireItem * wire : wireItems()) {
    // 被一起选中的导线由 QGraphicsItem 自己整组平移，
    // 这里再补一次增量会走双倍距离
    if(wire->isSelected())
      continue;
    QVector<QPointF> points = wire->scenePoints();
    bool changed = false;
    for(QPointF & point : points) {
      for(const QPointF & anchor : originalAnchors) {
        if(QLineF(point, anchor).length() <= 0.5) {
          point += delta;
          changed = true;
          break;
        }
      }
    }
    if(changed) {
      bool recorded = false;
      for(const QPointer<WireItem> & moved : m_dragMovedWires) {
        if(moved.data() == wire) {
          recorded = true;
          break;
        }
      }
      if(!recorded)
        m_dragMovedWires.append(QPointer<WireItem>(wire));
      wire->setScenePoints(points);
      // 端点被带走后可能拉出斜段：立刻整理成横平竖直
      wire->orthogonalize();
    }
  }
  for(QPointF & anchor : anchors)
    anchor += delta;
}

void SchematicScene::beginDragWireBatch()
{
  ++m_dragWireBatchDepth;
}

void SchematicScene::endDragWireBatch()
{
  if(m_dragWireBatchDepth <= 0)
    return;
  --m_dragWireBatchDepth;
  if(m_dragWireBatchDepth > 0 || !m_dragBatchDirty)
    return;

  const QPointF delta = m_dragBatchDelta;
  m_dragBatchDirty = false;
  m_dragBatchDelta = QPointF();
  if(!m_dragActive)
    return;

  if(!m_dragPrepared) {
    prepareDragWires(delta);
    m_dragPrepared = true;
  }
  moveAttachedWireVertices(m_dragAnchors, delta);
  updatePinLinks();
  removeCollapsedWires();
  updatePinLinks();
  if(m_dragActive)
    mergeDragWires();
  refresh();
}

void SchematicScene::followComponent(ComponentItem * item, const QPointF & delta)
{
  if(!item || (qFuzzyIsNull(delta.x()) && qFuzzyIsNull(delta.y())))
    return;

  // 多选拖动时 Qt 在同一个鼠标事件里逐个 setPos 所有选中元件：N 个元件各回调一次，
  // 若每次都累加 m_dragAnchors 就会移动 N×delta，没被选中的引脚固定不动，导线就被扯飞。
  // 批次内只记录一次本次鼠标位移，等本批元件都落位后由 endDragWireBatch 统一移一次导线。
  if(m_dragActive && m_dragWireBatchDepth > 0) {
    if(!m_dragBatchDirty) {
      m_dragBatchDelta = delta;
      m_dragBatchDirty = true;
    }
    return;
  }

  if(m_dragActive) {
    if(!m_dragPrepared) {
      prepareDragWires(delta);
      m_dragPrepared = true;
    }
    // 用户拖动：只动按下时锁定的那些顶点
    moveAttachedWireVertices(m_dragAnchors, delta);
  }
  else {
    // 程序化的位移（对齐 / 分布、属性面板、撤销后的重定位）：
    // 按「移动前的几何」临时判断一次，行为与早先一致
    QVector<QPointF> pins = item->pinScenePositions();
    for(QPointF & pin : pins)
      pin -= delta;
    QVector<QPointF> anchors = verticesAtPins(pins, wireItems());
    ensurePinVertices(pins, anchors);
    moveAttachedWireVertices(anchors, delta);
  }
  updatePinLinks();
  removeCollapsedWires();
  updatePinLinks();
  if(m_dragActive)
    mergeDragWires();
  refresh();
}

QPointF SchematicScene::snapToPin(const QPointF & point, double tolerance) const
{
  QPointF best = snap(point);
  double bestDist = tolerance;

  for(ComponentItem * item : componentItems()) {
    for(const QPointF & pin : item->pinScenePositions()) {
      const double d = QLineF(point, pin).length();
      if(d < bestDist) {
        bestDist = d;
        best = pin;
      }
    }
  }
  for(WireItem * wire : wireItems()) {
    for(const QPointF & p : wire->scenePoints()) {
      const double d = QLineF(point, p).length();
      if(d < bestDist) {
        bestDist = d;
        best = p;
      }
    }
  }
  return best;
}

bool SchematicScene::isPinPoint(const QPointF & point, double tolerance) const
{
  for(ComponentItem * item : componentItems()) {
    for(const QPointF & pin : item->pinScenePositions()) {
      if(QLineF(point, pin).length() <= tolerance)
        return true;
    }
  }
  return false;
}

bool SchematicScene::isWirePoint(const QPointF & point, double tolerance,
                                 const WireItem * exclude) const
{
  for(WireItem * wire : wireItems()) {
    if(wire == exclude)
      continue;
    const QVector<QPointF> pts = wire->scenePoints();
    for(const QPointF & p : pts)
      if(QLineF(p, point).length() <= tolerance)
        return true;
    for(int i = 1; i < pts.size(); ++i) {
      const QPointF a = pts.at(i - 1);
      const QPointF b = pts.at(i);
      const QPointF ab = b - a;
      const double length2 = ab.x() * ab.x() + ab.y() * ab.y();
      if(length2 < 1e-9)
        continue;
      const QPointF ap = point - a;
      double t = (ap.x() * ab.x() + ap.y() * ab.y()) / length2;
      t = std::clamp(t, 0.0, 1.0);
      if(QLineF(a + ab * t, point).length() <= tolerance)
        return true;
    }
  }
  return false;
}

void SchematicScene::refresh()
{
  recomputeJunctions();
  update();
}

void SchematicScene::recomputeJunctions()
{
  m_junctions.clear();

  QHash<QPoint, int> incident; // 有多少条线段在这点结束（真正的分支）
  QHash<QPoint, int> passing;  // 有多少条线段从这点中间穿过
  QHash<QPoint, int> pins;     // 这点上有几个引脚

  QVector<QLineF> segments;
  for(WireItem * wire : wireItems()) {
    const QVector<QPointF> pts = wire->scenePoints();
    for(int i = 1; i < pts.size(); ++i) {
      segments.append(QLineF(pts.at(i - 1), pts.at(i)));
      // 每条线段都在两端各贡献一个分支：导线拐角（两条线段共用一个顶点）
      // 算两个分支，不能只按顶点个数算一个
      incident[gridKey(pts.at(i - 1))] += 1;
      incident[gridKey(pts.at(i))] += 1;
    }
  }

  for(ComponentItem * item : componentItems())
    for(const QPointF & pin : item->pinScenePositions())
      pins[gridKey(pin)] += 1;

  QSet<QPoint> keys;
  for(auto it = incident.constBegin(); it != incident.constEnd(); ++it)
    keys.insert(it.key());
  for(auto it = pins.constBegin(); it != pins.constEnd(); ++it)
    keys.insert(it.key());

  for(const QLineF & seg : segments) {
    for(const QPoint & key : keys) {
      const QPointF point(key.x() * Grid::size(), key.y() * Grid::size());
      if(strictlyInsideSegment(seg, point))
        passing[key] += 1;
    }
  }

  for(const QPoint & key : keys) {
    const int branches = incident.value(key);
    const int through = passing.value(key);
    const int pinCount = pins.value(key);
    // 三条及以上的分支 → 交点；一条线段从中间穿过、又有线头/引脚搭上来 → 交点；
    // 两条线只是十字交叉（各自都是直穿而过）则不是交点，电气上也不相连
    const bool dot = branches >= 3 || (branches >= 1 && through >= 1)
                     || (pinCount >= 1 && (branches >= 2 || through >= 1));
    if(dot)
      m_junctions.append(QPointF(key.x() * Grid::size(), key.y() * Grid::size()));
  }
}

void SchematicScene::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
  // 主线上有 T 形支路时，整根主线可能还是一条折线；按下时就在交点处切开，
  // 让点击和拖动都只作用于交点这一侧的线段。
  if(event->button() == Qt::LeftButton && !drawingToolActive()
     && !(event->modifiers() & Qt::ControlModifier)) {
    const QList<QGraphicsItem *> hit = items(event->scenePos());
    if(!hit.isEmpty() && hit.first()->type() == WireItem::Type) {
      auto * wire = static_cast<WireItem *>(hit.first());
      const int segment = wire->segmentAtScene(event->scenePos());
      const int endpoint = wire->endpointAtScene(event->scenePos());
      if(segment >= 0 && endpoint < 0) {
        const QVector<QPointF> points = wire->scenePoints();
        const QPointF a = points.at(segment);
        const QPointF b = points.at(segment + 1);
        QVector<QPointF> joints;
        for(WireItem * other : wireItems()) {
          if(other == wire)
            continue;
          const QVector<QPointF> otherPoints = other->scenePoints();
          if(otherPoints.size() < 2)
            continue;
          for(const QPointF & joint : {otherPoints.first(), otherPoints.last()}) {
            if(QLineF(a, joint).length() <= 0.5 || QLineF(b, joint).length() <= 0.5)
              continue;
            if(!pointOnSegmentInterior(a, b, joint))
              continue;
            bool duplicate = false;
            for(const QPointF & existing : joints) {
              if(QLineF(existing, joint).length() <= 0.5) {
                duplicate = true;
                break;
              }
            }
            if(!duplicate)
              joints.append(joint);
          }
        }
        if(!joints.isEmpty()) {
          std::sort(joints.begin(), joints.end(), [a](const QPointF & lhs, const QPointF & rhs) {
            return QLineF(a, lhs).length() < QLineF(a, rhs).length();
          });
          for(const QPointF & joint : joints) {
            for(WireItem * other : wireItems()) {
              if(other == wire)
                continue;
              const QVector<QPointF> otherPoints = other->scenePoints();
              if(otherPoints.size() < 2)
                continue;
              if(QLineF(otherPoints.first(), joint).length() <= 0.5
                 || QLineF(otherPoints.last(), joint).length() <= 0.5)
                other->addBranchJoint(joint);
            }
          }
          splitWireAtJunctions(wire, joints, QPointF(0.0, 0.0), true);
          refresh();
          emit circuitChanged();
        }
      }
    }
  }
  QGraphicsScene::mousePressEvent(event);
}

void SchematicScene::drawBackground(QPainter * painter, const QRectF & rect)
{
  painter->save();
  // 打印 / 导出：纸是白的，不能跟着深色主题变成深灰
  painter->fillRect(rect, m_printMode ? QColor(Qt::white) : Theme::canvas());

  // 纸张矩形：网格与边框都要用
  const QRectF paper = m_page.sceneRect();
  // 内框离纸边 10 mm —— 网格只画到内框为止，图框外面那圈留白
  const qreal frameInset = std::round(10.0 * PageSetup::pixelsPerMm());
  const QRectF drawingArea = paper.adjusted(frameInset, frameInset, -frameInset, -frameInset);

  if(m_showGrid && !rect.isEmpty()) {
    const qreal scale = painter->worldTransform().m11();
    const qreal grid = Grid::size();
    // 屏幕上每格不足 4 px 时按 5 格画一次：1 px 的网格按原样画会糊成一片，
    // 也白白多画几百条线
    const qreal step = scale * grid < 4.0 ? grid * 5.0 : grid;

    QPen minorPen(Theme::gridMinor(), 0.0);
    QPen majorPen(Theme::gridMajor(), 0.0);

    // 网格只画在**图框以内**：图框与纸边之间那一圈留白，和工程图纸一样。
    // 以前画到纸边，图框外面还铺着格子，看着像纸没裁干净。
    const QRectF gridRect = paper.isValid() ? rect.intersected(drawingArea) : rect;
    // 用 ceil 而不是 floor：网格线要落在区域**里面**。取 floor 的话第一条线
    // 会落在区域左/上边界之外 —— 画出来就是图框外面那一圈留白里凭空多出一条
    // 网格线（画笔并没有被裁剪到 gridRect）。
    const qreal startX = std::ceil(gridRect.left() / step) * step;
    const qreal startY = std::ceil(gridRect.top() / step) * step;

    // 两个方向的循环都按 gridRect 收边。横线的循环以前漏写成 rect.bottom()，
    // 于是纸下面的空地会拉出一条条横线，看着像纸外多了个网格块。
    for(qreal x = startX; x <= gridRect.right(); x += step) {
      const bool major = std::abs(std::fmod(std::abs(x), grid * 5.0)) < 0.01;
      painter->setPen(major ? majorPen : minorPen);
      painter->drawLine(QPointF(x, gridRect.top()), QPointF(x, gridRect.bottom()));
    }
    for(qreal y = startY; y <= gridRect.bottom(); y += step) {
      const bool major = std::abs(std::fmod(std::abs(y), grid * 5.0)) < 0.01;
      painter->setPen(major ? majorPen : minorPen);
      painter->drawLine(QPointF(gridRect.left(), y), QPointF(gridRect.right(), y));
    }
  }

  // 纸张的边框：外框贴着纸边，内框往里缩 5 mm，两圈都是实线 ——
  // 和工程图纸的画法一致。只画框，不铺底色、不印规格文字。
  // 必须画在网格之后：先画框的话，网格的浅色线会把框「切」成一截一截的。
  if(paper.isValid() && rect.intersects(paper)) {
    // 比网格深一点才看得出是「图纸边框」，用淡灰蓝；线宽 1 个像素。
    // 关掉抗锯齿：1 px 的线落在像素边界上时，AA 会把它摊成两个半透明的
    // 像素，看着像虚线
    const bool hadAA = painter->testRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::Antialiasing, false);
    // 线宽 2 个画布单位：1 px 在缩放后几乎看不见，2 看着才是「图框」
    QPen borderPen(Theme::textMuted(), 3.0, Qt::SolidLine);
    borderPen.setJoinStyle(Qt::MiterJoin);
    painter->setPen(borderPen);
    painter->setBrush(Qt::NoBrush);
    // 外框离纸边 5 mm、内框 10 mm：打印机打不到纸边（A4 每边约 4.2 mm），
    // 图框贴着纸边的话 1:1 打印时最外那条线必被裁掉。往里让 5 mm 之后
    // 「适应图纸」和「实际大小」都能完整印出双线框。
    const double outerInset = std::round(5.0 * PageSetup::pixelsPerMm());
    painter->drawRect(paper.adjusted(outerInset, outerInset, -outerInset, -outerInset));

    // 内框再往里 5 mm（离纸边共 10 mm）；取整到 1 个单位，
    // 免得抗锯齿把细线糊成半透明
    const QRectF inner = drawingArea;
    if(inner.width() > 1.0 && inner.height() > 1.0)
      painter->drawRect(inner);
    painter->setRenderHint(QPainter::Antialiasing, hadAA);
  }

  painter->restore();
}

bool SchematicScene::drawingToolActive() const
{
  for(QGraphicsView * view : views()) {
    if(auto * schematic = qobject_cast<SchematicView * >(view))
      return schematic->tool() != SchematicView::Tool::Select;
  }
  return false;
}

QCursor SchematicScene::drawingToolCursor() const
{
  for(QGraphicsView * view : views()) {
    if(auto * schematic = qobject_cast<SchematicView * >(view)) {
      if(schematic->tool() != SchematicView::Tool::Select)
        return schematic->toolCursor();
    }
  }
  return QCursor();
}

void SchematicScene::drawForeground(QPainter * painter, const QRectF & rect)
{
  Q_UNUSED(rect);

  // 交点画在导线上面，所以单独统计「哪些交点压在选中的东西上」——
  // 选中的导线变橙色时，它上面的小圆点也得跟着变，否则中间留一个蓝点
  QVector<QLineF> selectedSegments;
  QVector<QPointF> selectedPins;
  for(QGraphicsItem * item : selectedItems()) {
    if(item->type() == WireItem::Type) {
      const QVector<QPointF> pts = static_cast<WireItem *>(item)->scenePoints();
      for(int i = 1; i < pts.size(); ++i)
        selectedSegments.append(QLineF(pts.at(i - 1), pts.at(i)));
    }
    else if(item->type() == ComponentItem::Type) {
      selectedPins += static_cast<ComponentItem *>(item)->pinScenePositions();
    }
  }

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);
  // 引脚白圈画在导线上面：导线端点落在引脚中心时，线不能盖住白圈
  for(ComponentItem * item : componentItems()) {
    const QColor color = item->isSelected() ? Theme::selected() : Theme::pin();
    painter->setPen(QPen(color, 1.3));
    painter->setBrush(Theme::symbolFill());
    for(const QPointF & pin : item->pinScenePositions())
      painter->drawEllipse(pin, 2.8, 2.8);
  }
  painter->setPen(QPen(Qt::white, 1.5));
  for(const QPointF & p : m_junctions) {
    bool onSelection = false;
    for(const QPointF & pin : selectedPins) {
      if(QLineF(pin, p).length() < 0.5) {
        onSelection = true;
        break;
      }
    }
    for(int i = 0; i < selectedSegments.size() && !onSelection; ++i) {
      const QLineF & seg = selectedSegments.at(i);
      if(strictlyInsideSegment(seg, p) || QLineF(seg.p1(), p).length() < 0.5
         || QLineF(seg.p2(), p).length() < 0.5) {
        onSelection = true;
      }
    }
    painter->setBrush(onSelection ? Theme::selected() : Theme::junction());
    painter->drawEllipse(p, 3.4, 3.4);
  }
  painter->restore();
}

} // namespace csm
