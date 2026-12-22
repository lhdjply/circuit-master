#include "core/Circuit.h"
#include "core/ComponentLibrary.h"

#include <algorithm>

#include "core/Grid.h"
#include "core/Language.h"

#include "core/Units.h"

#include <QJsonArray>
#include <QLineF>
#include <QSet>
#include <QtMath>

#include <cmath>

namespace csm
{

namespace
{

QString functionToTag(SourceFunction f)
{
  switch(f) {
    case SourceFunction::Constant:
      return QStringLiteral("DC");
    case SourceFunction::Sine:
      return QStringLiteral("SIN");
    case SourceFunction::Pulse:
      return QStringLiteral("PULSE");
  }
  return QStringLiteral("DC");
}

QString waveformToTag(Waveform waveform)
{
  switch(waveform) {
    case Waveform::Sine:
      return QStringLiteral("sine");
    case Waveform::Square:
      return QStringLiteral("square");
    case Waveform::Triangle:
      return QStringLiteral("triangle");
    case Waveform::Sawtooth:
      return QStringLiteral("sawtooth");
    case Waveform::Spwm:
      return QStringLiteral("spwm");
  }
  return QStringLiteral("sine");
}

Waveform tagToWaveform(const QString & tag)
{
  if(tag == QLatin1String("square"))   return Waveform::Square;
  if(tag == QLatin1String("triangle")) return Waveform::Triangle;
  if(tag == QLatin1String("sawtooth")) return Waveform::Sawtooth;
  if(tag == QLatin1String("spwm"))     return Waveform::Spwm;
  return Waveform::Sine;
}

SourceFunction tagToFunction(const QString & s)
{
  if(s == QLatin1String("SIN")) return SourceFunction::Sine;
  if(s == QLatin1String("PULSE")) return SourceFunction::Pulse;
  return SourceFunction::Constant;
}

} // namespace

void Circuit::clear()
{
  components.clear();
  wires.clear();
  texts.clear();
  shapes.clear();
}

const Component * Circuit::find(int id) const
{
  for(const Component & c : components) {
    if(c.id == id)
      return &c;
  }
  return nullptr;
}

Component * Circuit::find(int id)
{
  for(Component & c : components) {
    if(c.id == id)
      return &c;
  }
  return nullptr;
}

QString Circuit::nextRefdes(ComponentType type) const
{
  if(type == ComponentType::NetLabel)
    return QString();
  const QString prefix = refPrefix(type);
  if(type == ComponentType::Ground)
    return QStringLiteral("GND");

  QSet<int> used;
  for(const Component & c : components) {
    if(!c.text("refdes").startsWith(prefix))
      continue;
    bool ok = false;
    const int n = c.text("refdes").mid(prefix.size()).toInt(&ok);
    if(ok)
      used.insert(n);
  }
  int n = 1;
  while(used.contains(n))
    ++n;
  return prefix + QString::number(n);
}

Netlist Circuit::buildNetlist() const
{
  return Netlist::build(*this);
}

namespace
{

/// 把一个元件的「自己用得到的」参数写进 JSON。
/// 只写相关的键：电阻不会有 vos，运放不会有 pulseWidth —— 之前每个元件都写
/// 全量 40 多个字段，一个两管小电路的文件就有十几 KB，读的时候也全是噪音。
/// 读那边一律按缺省值兜底，所以少写键不影响兼容（老文件照旧能读）。
bool componentFieldValue(const Component & c, const QString & key, QJsonValue * value)
{
  const auto number = [value](double v) {
    *value = v;
    return true;
  };
  if(key == QLatin1String("value")) return number(c.number("value"));
  if(key == QLatin1String("polarized")) {
    *value = c.flag("polarized");
    return true;
  }
  if(key == QLatin1String("ratedVoltage")) return number(c.number("ratedVoltage"));
  if(key == QLatin1String("wiper")) return number(c.number("wiper"));
  if(key == QLatin1String("vf")) return number(c.number("vf"));
  if(key == QLatin1String("beta")) return number(c.number("beta"));
  if(key == QLatin1String("vth")) return number(c.number("vth"));
  if(key == QLatin1String("rdsOn")) return number(c.number("rdsOn"));
  if(key == QLatin1String("k")) return number(c.number("k"));
  if(key == QLatin1String("ctr")) return number(c.number("ctr"));
  if(key == QLatin1String("vceSat")) return number(c.number("vceSat"));
  if(key == QLatin1String("lpri")) return number(c.number("lpri"));
  if(key == QLatin1String("turnsPrimary")) return number(c.number("turnsPrimary"));
  if(key == QLatin1String("auxRatio")) return number(c.number("auxRatio"));
  if(key == QLatin1String("secondaryInverted")) {
    *value = c.integer("secondaryInverted");
    return true;
  }
  if(key == QLatin1String("frequency")) return number(c.number("frequency"));
  if(key == QLatin1String("opampPowerPins")) {
    *value = c.flag("opampPowerPins");
    return true;
  }
  if(key == QLatin1String("vSatHigh")) return number(c.number("vSatHigh"));
  if(key == QLatin1String("vSatLow")) return number(c.number("vSatLow"));
  if(key == QLatin1String("gbw")) return number(c.number("gbw"));
  if(key == QLatin1String("slewRate")) return number(c.number("slewRate"));
  if(key == QLatin1String("vos")) return number(c.number("vos"));
  if(key == QLatin1String("ibias")) return number(c.number("ibias"));
  if(key == QLatin1String("rin")) return number(c.number("rin"));
  if(key == QLatin1String("rout")) return number(c.number("rout"));
  if(key == QLatin1String("closed")) {
    *value = c.flag("closed");
    return true;
  }
  if(key == QLatin1String("normallyClosed")) {
    *value = c.flag("normallyClosed");
    return true;
  }
  if(key == QLatin1String("switchOnResistance")) return number(c.number("switchOnResistance"));
  if(key == QLatin1String("switchOffResistance")) return number(c.number("switchOffResistance"));
  if(key == QLatin1String("function")) {
    *value = functionToTag(c.enumRef<SourceFunction>("function"));
    return true;
  }
  if(key == QLatin1String("dcValue")) return number(c.number("dcValue"));
  if(key == QLatin1String("amplitude")) return number(c.number("amplitude"));
  if(key == QLatin1String("offset")) return number(c.number("offset"));
  if(key == QLatin1String("phaseDeg")) return number(c.number("phaseDeg"));
  if(key == QLatin1String("delayTime")) return number(c.number("delayTime"));
  if(key == QLatin1String("damping")) return number(c.number("damping"));
  if(key == QLatin1String("pulseV1")) return number(c.number("pulseV1"));
  if(key == QLatin1String("pulseV2")) return number(c.number("pulseV2"));
  if(key == QLatin1String("pulseRise")) return number(c.number("pulseRise"));
  if(key == QLatin1String("pulseFall")) return number(c.number("pulseFall"));
  if(key == QLatin1String("pulseWidth")) return number(c.number("pulseWidth"));
  if(key == QLatin1String("pulsePeriod")) return number(c.number("pulsePeriod"));
  if(key == QLatin1String("waveform")) {
    *value = waveformToTag(c.enumRef<Waveform>("waveform"));
    return true;
  }
  if(key == QLatin1String("duty")) return number(c.number("duty"));
  if(key == QLatin1String("carrierFrequency")) return number(c.number("carrierFrequency"));
  if(key == QLatin1String("modulationIndex")) return number(c.number("modulationIndex"));
  if(key == QLatin1String("gateKind")) {
    *value = int(c.enumRef<GateKind>("gateKind"));
    return true;
  }
  if(key == QLatin1String("logicHigh")) return number(c.number("logicHigh"));
  if(key == QLatin1String("multimeterMode")) {
    *value = int(c.enumRef<MultimeterMode>("multimeterMode"));
    return true;
  }
  if(key == QLatin1String("acFrequency")) return number(c.number("acFrequency"));
  if(key == QLatin1String("groundKind")) {
    *value = int(c.enumRef<GroundKind>("groundKind"));
    return true;
  }
  if(key == QLatin1String("netLabel")) {
    *value = c.text("netLabel");
    return true;
  }
  if(key == QLatin1String("transformerKind")) {
    *value = c.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary
             ? QStringLiteral("primary-aux-secondary") : QStringLiteral("single");
    return true;
  }
  return false;
}

bool conditionMatches(const Component & c, const QJsonObject & condition)
{
  for(auto it = condition.begin(); it != condition.end(); ++it) {
    QJsonValue actual;
    if(!componentFieldValue(c, it.key(), &actual))
      return false;
    const QJsonValue expected = it.value();
    if(expected.isArray()) {
      bool found = false;
      for(const QJsonValue & candidate : expected.toArray()) {
        if(actual == candidate) {
          found = true;
          break;
        }
      }
      if(!found)
        return false;
    }
    else if(actual != expected) {
      return false;
    }
  }
  return true;
}

void writeComponentFields(QJsonObject & o, const Component & c)
{
  // Ground / NetLabel 不在元件库 JSON 里，保留 C++ 保存逻辑。
  if(c.type == ComponentType::Ground) {
    o.insert(QStringLiteral("groundKind"), int(c.enumRef<GroundKind>("groundKind")));
    return;
  }
  if(c.type == ComponentType::NetLabel) {
    o.insert(QStringLiteral("netLabel"), c.text("netLabel"));
    return;
  }
  const QJsonArray fields = componentSaveFields(c);
  for(const QJsonValue & value : fields) {
    QString key;
    if(value.isString()) {
      key = value.toString();
    }
    else {
      const QJsonObject descriptor = value.toObject();
      if(descriptor.contains(QStringLiteral("when"))
         && !conditionMatches(c, descriptor.value(QStringLiteral("when")).toObject()))
        continue;
      if(descriptor.contains(QStringLiteral("whenNot"))
         && conditionMatches(c, descriptor.value(QStringLiteral("whenNot")).toObject()))
        continue;
      key = descriptor.value(QStringLiteral("key")).toString();
    }
    QJsonValue fieldValue;
    if(componentFieldValue(c, key, &fieldValue))
      o.insert(key, fieldValue);
  }
}

} // namespace

QJsonObject Circuit::toJson() const
{
  QJsonArray compArray;
  for(const Component & c : components) {
    QJsonObject o;
    // 公共部分：身份与摆放
    o.insert(QStringLiteral("id"), c.id);
    o.insert(QStringLiteral("type"), componentTypeTag(c.type));
    o.insert(QStringLiteral("x"), c.pos.x());
    o.insert(QStringLiteral("y"), c.pos.y());
    if(c.rotation != 0)
      o.insert(QStringLiteral("rotation"), c.rotation);
    if(c.mirrorX)
      o.insert(QStringLiteral("mirrorX"), true);
    if(c.mirrorY)
      o.insert(QStringLiteral("mirrorY"), true);
    if(c.type != ComponentType::NetLabel)
      o.insert(QStringLiteral("refdes"), c.text("refdes"));
    if(!c.customId.isEmpty()) {
      o.insert(QStringLiteral("customId"), c.customId);
      if(!c.customName.isEmpty())
        o.insert(QStringLiteral("customName"), c.customName);
      if(!c.customPrefix.isEmpty())
        o.insert(QStringLiteral("customPrefix"), c.customPrefix);
      if(!c.customPins.isEmpty()) {
        QJsonArray pins;
        for(const QPointF & pin : c.customPins) {
          QJsonObject pinObject;
          pinObject.insert(QStringLiteral("x"), pin.x());
          pinObject.insert(QStringLiteral("y"), pin.y());
          pins.append(pinObject);
        }
        o.insert(QStringLiteral("customPins"), pins);
      }
      if(!c.customSymbol.isEmpty())
        o.insert(QStringLiteral("customSymbol"), c.customSymbol);
    }

    writeComponentFields(o, c);

    // 画布上拖过的标签位置
    if(!c.refLabelOffset.isNull()) {
      o.insert(QStringLiteral("refLabelDx"), c.refLabelOffset.x());
      o.insert(QStringLiteral("refLabelDy"), c.refLabelOffset.y());
    }
    if(!c.valueLabelOffset.isNull()) {
      o.insert(QStringLiteral("valueLabelDx"), c.valueLabelOffset.x());
      o.insert(QStringLiteral("valueLabelDy"), c.valueLabelOffset.y());
    }
    compArray.append(o);
  }

  QJsonArray wireArray;
  for(const Wire & w : wires) {
    QJsonArray pointArray;
    for(const QPointF & p : w.points) {
      QJsonArray pair;
      pair.append(p.x());
      pair.append(p.y());
      pointArray.append(pair);
    }
    wireArray.append(pointArray);
  }

  // 文字标注：不是元件，单独一节
  QJsonArray textArray;
  for(const TextNote & note : texts) {
    if(note.text.isEmpty())
      continue;
    QJsonObject o;
    o.insert(QStringLiteral("text"), note.text);
    o.insert(QStringLiteral("x"), note.pos.x());
    o.insert(QStringLiteral("y"), note.pos.y());
    if(!note.fontFamily.isEmpty())
      o.insert(QStringLiteral("font"), note.fontFamily);
    if(note.fontSize > 0.0)
      o.insert(QStringLiteral("fontSize"), note.fontSize);
    if(!note.color.isEmpty())
      o.insert(QStringLiteral("color"), note.color);
    if(note.rotation % 360 != 0)
      o.insert(QStringLiteral("rotation"), note.rotation % 360);
    textArray.append(o);
  }

  // 图形标注：矩形框 / 直线
  QJsonArray shapeArray;
  for(const ShapeNote & shape : shapes) {
    QJsonObject o;
    const char * kind = shape.kind == ShapeNote::Kind::Rect   ? "rect"
                        : shape.kind == ShapeNote::Kind::Circle ? "circle"
                        : "line";
    o.insert(QStringLiteral("kind"), QLatin1String(kind));
    o.insert(QStringLiteral("x1"), shape.start.x());
    o.insert(QStringLiteral("y1"), shape.start.y());
    o.insert(QStringLiteral("x2"), shape.end.x());
    o.insert(QStringLiteral("y2"), shape.end.y());
    o.insert(QStringLiteral("penWidth"), shape.penWidth);
    if(!shape.stroke.isEmpty())
      o.insert(QStringLiteral("stroke"), shape.stroke);
    if(shape.filled) {
      o.insert(QStringLiteral("filled"), true);
      if(!shape.fill.isEmpty())
        o.insert(QStringLiteral("fill"), shape.fill);
    }
    shapeArray.append(o);
  }

  QJsonObject root;
  root.insert(QStringLiteral("format"), QStringLiteral("circuit-master"));
  // 版本 2 起 amplitude 存有效值（RMS）；版本 1 存的是峰值
  root.insert(QStringLiteral("version"), 2);
  root.insert(QStringLiteral("components"), compArray);
  root.insert(QStringLiteral("wires"), wireArray);
  if(!textArray.isEmpty())
    root.insert(QStringLiteral("texts"), textArray);
  if(!shapeArray.isEmpty())
    root.insert(QStringLiteral("shapes"), shapeArray);
  return root;
}

Circuit Circuit::fromJson(const QJsonObject & obj, QString * error, QStringList * warnings)
{
  Circuit circuit;
  const auto warn = [warnings](const QString & text) {
    if(warnings)
      warnings->append(text);
  };
  if(obj.value(QStringLiteral("format")).toString() != QLatin1String("circuit-master")) {
    if(error)
      *error = CSM_TR("Not a Circuit Master circuit file.");
    return circuit;
  }

  // 版本 2 起正弦源的 amplitude 是有效值；老文件存的是峰值，读入时换算
  const int formatVersion = obj.value(QStringLiteral("version")).toInt(1);
  const bool legacyPeakAmplitude = formatVersion < 2;

  const QJsonArray compArray = obj.value(QStringLiteral("components")).toArray();
  QSet<int> usedIds;
  int nextFreeId = 1;

  for(const QJsonValue & v : compArray) {
    const QJsonObject o = v.toObject();
    // 读一个数值：写不下的（inf / nan）退回默认值。.csm 是文本格式，
    // QJsonDocument 本来就拒绝 1e400 这种字面量，这里是兜底 —— 文件也可能
    // 被别的工具改写，一旦 inf 混进矩阵，解出来全是 nan，用户只会看到
    // 「不收敛」，根本不知道是文件的问题。
    const auto num = [&o, &warn](const char * key, double fallback = 0.0) {
      const double v = o.value(QLatin1String(key)).toDouble(fallback);
      if(std::isfinite(v))
        return v;
      warn(CSM_TR("\"%1\" is not a finite number, using %2.")
           .arg(QLatin1String(key))
           .arg(fallback));
      return fallback;
    };
    Component c;
    const QString tag = o.value(QStringLiteral("type")).toString();
    bool knownTag = false;
    c.type = componentTypeForTag(tag, &knownTag);
    if(!knownTag) {
      // 认不出的型号以前会静悄悄变成「0 Ω 电阻」，电路照画、结果全错
      warn(CSM_TR("Unknown component type \"%1\" (skipped).").arg(tag));
      continue;
    }
    // 先用 JSON 元件库填一遍默认参数；下面读取 .csm 字段时，
    // 文件里缺的字段就保留这里的 JSON 默认值。
    applyBuiltinDefaults(&c);
    c.id = o.value(QStringLiteral("id")).toInt();
    if(c.id <= 0 || usedIds.contains(c.id)) {
      // id 是网络表的键：重复的话后一个会把前一个的引脚覆盖掉，
      // 两个元件都接到同一个位置，电路静悄悄地变了（实测 2.5 V 变 0 V）
      const int original = c.id;
      while(usedIds.contains(nextFreeId) || nextFreeId <= 0)
        ++nextFreeId;
      c.id = nextFreeId++;
      warn(CSM_TR("Duplicate component id %1, renumbered to %2.")
           .arg(original)
           .arg(c.id));
    }
    usedIds.insert(c.id);
    c.pos = QPointF(num("x"), num("y"));
    c.rotation = o.value(QStringLiteral("rotation")).toInt();
    c.mirrorX = o.value(QStringLiteral("mirrorX")).toBool(false);
    c.mirrorY = o.value(QStringLiteral("mirrorY")).toBool(false);
    c.text("refdes") = o.value(QStringLiteral("refdes")).toString();
    if(c.type == ComponentType::NetLabel)
      c.text("refdes").clear();
    c.customId = o.value(QStringLiteral("customId")).toString();
    c.customName = o.value(QStringLiteral("customName")).toString();
    c.customPrefix = o.value(QStringLiteral("customPrefix")).toString();
    for(const QJsonValue & pinValue : o.value(QStringLiteral("customPins")).toArray()) {
      const QJsonObject pinObject = pinValue.toObject();
      if(!pinObject.isEmpty())
        c.customPins.append(QPointF(pinObject.value(QStringLiteral("x")).toDouble(),
                                    pinObject.value(QStringLiteral("y")).toDouble()));
    }
    c.customSymbol = o.value(QStringLiteral("customSymbol")).toArray();
    c.number("value") = num("value", c.number("value"));
    c.enumRef<SourceFunction>("function") = tagToFunction(o.value(QStringLiteral("function")).toString());
    c.number("dcValue") = num("dcValue", c.number("dcValue"));
    c.number("amplitude") = num("amplitude", c.number("amplitude"));
    if(legacyPeakAmplitude && c.enumRef<SourceFunction>("function") == SourceFunction::Sine)
      c.number("amplitude") /= std::sqrt(2.0);
    c.number("offset") = num("offset", c.number("offset"));
    c.number("frequency") = num("frequency", c.number("frequency"));
    c.number("phaseDeg") = num("phaseDeg", c.number("phaseDeg"));
    c.number("delayTime") = num("delayTime", c.number("delayTime"));
    c.number("damping") = num("damping", c.number("damping"));
    c.number("pulseV1") = num("pulseV1", c.number("pulseV1"));
    c.number("pulseV2") = num("pulseV2", c.number("pulseV2"));
    c.number("pulseRise") = num("pulseRise", c.number("pulseRise"));
    c.number("pulseFall") = num("pulseFall", c.number("pulseFall"));
    c.number("pulseWidth") = num("pulseWidth", c.number("pulseWidth"));
    c.number("pulsePeriod") = num("pulsePeriod", c.number("pulsePeriod"));
    c.enumRef<Waveform>("waveform") = tagToWaveform(o.value(QStringLiteral("waveform")).toString());
    c.number("duty") = num("duty", c.number("duty"));
    c.number("carrierFrequency") = num("carrierFrequency", c.number("carrierFrequency"));
    if(!(c.number("carrierFrequency") > 0.0))
      c.number("carrierFrequency") = 10000.0;
    c.number("modulationIndex") = std::clamp(num("modulationIndex", c.number("modulationIndex")), 0.0, 1.0);
    c.flag("closed") = o.value(QStringLiteral("closed")).toBool(c.flag("closed"));
    // 开关 / 按钮的导通 / 断开电阻：坏数据回退到默认值，别让求解器除零
    const double defaultSwitchOn = c.number("switchOnResistance");
    const double defaultSwitchOff = c.number("switchOffResistance");
    c.number("switchOnResistance") = num("switchOnResistance", defaultSwitchOn);
    if(!(c.number("switchOnResistance") > 0.0))
      c.number("switchOnResistance") = defaultSwitchOn;
    c.number("switchOffResistance") = num("switchOffResistance", defaultSwitchOff);
    if(!(c.number("switchOffResistance") > c.number("switchOnResistance")))
      c.number("switchOffResistance") = std::max(defaultSwitchOff,
                                                 c.number("switchOnResistance") * 1e3);
    c.flag("polarized") = o.value(QStringLiteral("polarized")).toBool(c.flag("polarized"));
    c.number("ratedVoltage") = num("ratedVoltage", c.number("ratedVoltage"));
    // 滑臂位置夹到 0..1，坏数据不至于把电阻算成负数
    c.number("wiper") = std::clamp(num("wiper", c.number("wiper")), 0.0, 1.0);
    const double defaultRdsOn = c.number("rdsOn");
    c.number("beta") = num("beta", c.number("beta"));
    c.number("vth") = num("vth", c.number("vth"));
    c.number("k") = num("k", c.number("k"));
    c.number("vf") = num("vf", c.number("vf"));
    c.number("rdsOn") = num("rdsOn", defaultRdsOn);
    if(c.type == ComponentType::Nmos || c.type == ComponentType::Pmos) {
      if(!(c.number("rdsOn") > 0.0))
        c.number("rdsOn") = defaultRdsOn;
      c.number("rdsOn") = std::max(c.number("rdsOn"), 1e-6);
    }
    c.number("ctr") = num("ctr", c.number("ctr"));
    c.number("vceSat") = num("vceSat", c.number("vceSat"));
    c.number("lpri") = num("lpri", c.number("lpri"));
    c.integer("secondaryInverted") = o.value(QStringLiteral("secondaryInverted")).toBool(c.integer("secondaryInverted"));
    c.number("auxRatio") = num("auxRatio", c.number("auxRatio"));
    c.number("turnsPrimary") = num("turnsPrimary", c.number("turnsPrimary"));
    c.number("vSatHigh") = num("vSatHigh", c.number("vSatHigh"));
    c.number("vSatLow") = num("vSatLow", c.number("vSatLow"));
    c.number("gbw") = num("gbw", c.number("gbw"));
    c.number("slewRate") = num("slewRate", c.number("slewRate"));
    c.number("vos") = num("vos", c.number("vos"));
    c.number("ibias") = num("ibias", c.number("ibias"));
    c.number("rin") = num("rin", c.number("rin"));
    c.number("rout") = num("rout", c.number("rout"));
    c.flag("opampPowerPins") = o.value(QStringLiteral("opampPowerPins")).toBool(c.flag("opampPowerPins"));
    // 枚举越界钳到合法范围：以前直接把任意整数 static_cast 进去，
    // 越界值在 switch 里没有分支，行为就没定义了
    c.enumRef<GroundKind>("groundKind") = static_cast<GroundKind>(
                                            std::clamp(o.value(QStringLiteral("groundKind")).toInt(
                                                         c.integer(QStringLiteral("groundKind"))), 0,
                                                       int(GroundKind::Earth)));
    c.enumRef<MultimeterMode>("multimeterMode") = static_cast<MultimeterMode>(
                                                    std::clamp(o.value(QStringLiteral("multimeterMode")).toInt(
                                                                 c.integer(QStringLiteral("multimeterMode"))), 0,
                                                               int(MultimeterMode::AcCurrent)));
    // 交流档的测量频率：以前写出去了却从来没人读回来，存盘一次就退回 50 Hz
    c.number("acFrequency") = std::clamp(num("acFrequency", c.number("acFrequency")), Component::kAcFrequencyMin,
                                         Component::kAcFrequencyMax);
    c.text("netLabel") = o.value(QStringLiteral("netLabel")).toString();
    c.flag("normallyClosed") = o.value(QStringLiteral("normallyClosed")).toBool(c.flag("normallyClosed"));
    c.enumRef<GateKind>("gateKind") = static_cast<GateKind>(
                                        std::clamp(o.value(QStringLiteral("gateKind")).toInt(
                                                     c.integer(QStringLiteral("gateKind"))), 0, int(GateKind::Xnor)));
    c.number("logicHigh") = num("logicHigh", c.number("logicHigh"));
    c.refLabelOffset = QPointF(num("refLabelDx"),
                               num("refLabelDy"));
    c.valueLabelOffset = QPointF(num("valueLabelDx"),
                                 num("valueLabelDy"));
    c.enumRef<TransformerKind>("transformerKind") =
      o.value(QStringLiteral("transformerKind")).toString() == QLatin1String("primary-aux-secondary")
      ? TransformerKind::PrimaryAuxSecondary
      : TransformerKind::Single;
    circuit.components.append(c);
  }

  const QJsonArray wireArray = obj.value(QStringLiteral("wires")).toArray();
  for(const QJsonValue & v : wireArray) {
    Wire w;
    for(const QJsonValue & pv : v.toArray()) {
      const QJsonArray pair = pv.toArray();
      if(pair.size() == 2)
        w.points.append(QPointF(pair.at(0).toDouble(), pair.at(1).toDouble()));
    }
    if(w.points.size() >= 2)
      circuit.wires.append(w);
  }

  // 文字标注（老文件没有这一节，留空即可）
  const QJsonArray textArray = obj.value(QStringLiteral("texts")).toArray();
  for(const QJsonValue & v : textArray) {
    const QJsonObject o = v.toObject();
    TextNote note;
    note.text = o.value(QStringLiteral("text")).toString();
    note.pos = QPointF(o.value(QStringLiteral("x")).toDouble(),
                       o.value(QStringLiteral("y")).toDouble());
    note.fontFamily = o.value(QStringLiteral("font")).toString();
    const double size = o.value(QStringLiteral("fontSize")).toDouble(0.0);
    note.fontSize = std::isfinite(size) ? std::clamp(size, 0.0, 200.0) : 0.0;
    note.color = o.value(QStringLiteral("color")).toString();
    const int rotation = o.value(QStringLiteral("rotation")).toInt(0) % 360;
    note.rotation = rotation < 0 ? rotation + 360 : rotation;
    if(!note.text.isEmpty())
      circuit.texts.append(note);
  }

  const QJsonArray shapeArray = obj.value(QStringLiteral("shapes")).toArray();
  for(const QJsonValue & v : shapeArray) {
    const QJsonObject o = v.toObject();
    ShapeNote shape;
    const QString kind = o.value(QStringLiteral("kind")).toString();
    shape.kind = kind == QLatin1String("line")   ? ShapeNote::Kind::Line
                 : kind == QLatin1String("circle") ? ShapeNote::Kind::Circle
                 : ShapeNote::Kind::Rect;
    shape.start = QPointF(o.value(QStringLiteral("x1")).toDouble(),
                          o.value(QStringLiteral("y1")).toDouble());
    shape.end = QPointF(o.value(QStringLiteral("x2")).toDouble(),
                        o.value(QStringLiteral("y2")).toDouble());
    // 线宽：非有限值退回默认，再夹到 0.5~20
    const double pen = o.value(QStringLiteral("penWidth")).toDouble(2.0);
    shape.penWidth = std::isfinite(pen) ? std::clamp(pen, 0.5, 20.0) : 2.0;
    shape.stroke = o.value(QStringLiteral("stroke")).toString();
    shape.filled = o.value(QStringLiteral("filled")).toBool(false);
    shape.fill = o.value(QStringLiteral("fill")).toString();
    if(shape.start != shape.end)
      circuit.shapes.append(shape);
  }

  return circuit;
}

double Circuit::suggestedMaxStep() const
{
  double fmax = 0.0;
  double widthStep = 0.0; // 由脉宽决定的上限：窄脉冲不能被整个跨过去
  double fineStep = 0.0;  // SPWM 的载波边沿需要更细的步长
  for(const Component & comp : components) {
    // 开关控制器内部有几十 kHz 的振荡器：步长必须比它的周期细得多，
    // 否则每个开关周期都被跨过去，波形直接算成直流
    if(comp.type == ComponentType::Ob2362) {
      if(comp.number("frequency") > 0.0)
        fmax = std::max(fmax, comp.number("frequency"));
      continue;
    }
    if(!isSource(comp.type))
      continue;
    if(comp.type == ComponentType::SignalGenerator) {
      if(comp.enumRef<Waveform>("waveform") == Waveform::Spwm) {
        const double carrier = comp.number("carrierFrequency") > 0.0 ? comp.number("carrierFrequency") : 10000.0;
        fmax = std::max(fmax, carrier);
        const double s = 1.0 / (carrier * 50.0);
        fineStep = fineStep > 0.0 ? std::min(fineStep, s) : s;
      }
      else if(comp.number("frequency") > 0.0) {
        fmax = std::max(fmax, comp.number("frequency"));
      }
      continue;
    }
    if(comp.enumRef<SourceFunction>("function") == SourceFunction::Sine && comp.number("frequency") > 0.0) {
      fmax = std::max(fmax, comp.number("frequency"));
    }
    else if(comp.enumRef<SourceFunction>("function") == SourceFunction::Pulse) {
      if(comp.number("pulsePeriod") > 0.0)
        fmax = std::max(fmax, 1.0 / comp.number("pulsePeriod"));
      // 高电平期间至少 4 个采样点，否则窄脉冲会被跨过去
      const double width = comp.number("pulseWidth") > 0.0 ? comp.number("pulseWidth")
                           : comp.number("pulsePeriod") * 0.5;
      if(width > 0.0) {
        const double w = width / 4.0;
        widthStep = widthStep > 0.0 ? std::min(widthStep, w) : w;
      }
    }
  }

  // 注意：这里**不用**上升/下降沿来约束步长。以前按 1/(edge·4) 算，
  // 1 µs 的沿就要求 200 ns 步长 —— 而电路的时间常数往往在毫秒量级，
  // 根本响应不了这么陡的沿，等于是白算（5 s 的仿真要 2500 万步）。
  // 实测那个 RC 电路：25 µs 与 200 ns 的结果完全一致，1 ms 也只差 0.18%。
  // 真正要防的是「窄脉冲被整个跨过去」，所以用脉宽而不是沿。
  double step = 0.0;
  if(fmax > 0.0)
    step = 1.0 / (fmax * 20.0); // 每个周期至少 20 个采样点
  if(widthStep > 0.0)
    step = step > 0.0 ? std::min(step, widthStep) : widthStep;
  if(fineStep > 0.0)
    step = step > 0.0 ? std::min(step, fineStep) : fineStep;

  // 运放：压摆率给出另一个上限。一步最多走输出量程的 1/20 ——
  // 压摆限速和饱和是「继电器型」非线性，步子太粗时牛顿会在两个轨之间
  // 来回跳（实测 ±5 V 限幅、50 V/µs 的运放，40 ns 就发散，20 ns 正常）。
  for(const Component & comp : components) {
    if(comp.type != ComponentType::OpAmp || comp.number("slewRate") <= 0.0)
      continue;
    const double span = std::max(comp.number("vSatHigh") - comp.number("vSatLow"), 1.0);
    const double slewStep = 0.05 * span / comp.number("slewRate");
    if(slewStep > 0.0)
      step = step > 0.0 ? std::min(step, slewStep) : slewStep;
  }
  return step;
}

QPointF Circuit::snapPoint(const QPointF & p, double grid)
{
  const double step = grid > 0.0 ? grid : csm::Grid::size();
  return QPointF(std::round(p.x() / step) * step, std::round(p.y() / step) * step);
}

QVector<QPointF> Circuit::normalizeWire(const QVector<QPointF> & points)
{
  QVector<QPointF> out;
  for(const QPointF & p : points) {
    if(!out.isEmpty() && QLineF(out.last(), p).length() < 0.5)
      continue;
    out.append(p);
  }
  // 去掉共线的中间点
  if(out.size() >= 3) {
    QVector<QPointF> reduced;
    reduced.append(out.first());
    for(int i = 1; i < out.size() - 1; ++i) {
      const QPointF & a = reduced.last();
      const QPointF & b = out.at(i);
      const QPointF & c = out.at(i + 1);
      const double cross = (b.x() - a.x()) * (c.y() - b.y())
                           - (b.y() - a.y()) * (c.x() - b.x());
      if(std::abs(cross) < 1e-6)
        continue;
      reduced.append(b);
    }
    reduced.append(out.last());
    out = reduced;
  }
  return out;
}

} // namespace csm
