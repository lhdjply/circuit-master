#include "core/ComponentLibrary.h"
#include "core/Language.h"
#include "core/Units.h"

#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QDebug>
#include <QDir>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace csm
{

namespace
{

bool modelTypeFromName(const QString & name, ComponentType * type)
{
  const QString key = name.trimmed().toLower();
  static const QHash<QString, ComponentType> models = {
    {QStringLiteral("resistor"), ComponentType::Resistor},
    {QStringLiteral("r"), ComponentType::Resistor},
    {QStringLiteral("capacitor"), ComponentType::Capacitor},
    {QStringLiteral("c"), ComponentType::Capacitor},
    {QStringLiteral("inductor"), ComponentType::Inductor},
    {QStringLiteral("l"), ComponentType::Inductor},
    {QStringLiteral("diode"), ComponentType::Diode},
    {QStringLiteral("d"), ComponentType::Diode},
    {QStringLiteral("zener"), ComponentType::Zener},
    {QStringLiteral("dz"), ComponentType::Zener},
    {QStringLiteral("led"), ComponentType::Led},
    {QStringLiteral("npn"), ComponentType::Npn},
    {QStringLiteral("q"), ComponentType::Npn},
    {QStringLiteral("pnp"), ComponentType::Pnp},
    {QStringLiteral("qp"), ComponentType::Pnp},
    {QStringLiteral("nmos"), ComponentType::Nmos},
    {QStringLiteral("m"), ComponentType::Nmos},
    {QStringLiteral("pmos"), ComponentType::Pmos},
    {QStringLiteral("mp"), ComponentType::Pmos},
    {QStringLiteral("igbt"), ComponentType::Igbt},
    {QStringLiteral("z"), ComponentType::Igbt},
    {QStringLiteral("opamp"), ComponentType::OpAmp},
    {QStringLiteral("u"), ComponentType::OpAmp},
    {QStringLiteral("tl431"), ComponentType::Tl431},
    {QStringLiteral("transformer"), ComponentType::Transformer},
    {QStringLiteral("trans"), ComponentType::Transformer},
    {QStringLiteral("ob2362"), ComponentType::Ob2362},
    {QStringLiteral("switch"), ComponentType::Switch},
    {QStringLiteral("sw"), ComponentType::Switch},
    {QStringLiteral("push_button"), ComponentType::PushButton},
    {QStringLiteral("pb"), ComponentType::PushButton},
    {QStringLiteral("spdt_switch"), ComponentType::SpdtSwitch},
    {QStringLiteral("spdt"), ComponentType::SpdtSwitch},
    {QStringLiteral("dpdt_switch"), ComponentType::DpdtSwitch},
    {QStringLiteral("dpdt"), ComponentType::DpdtSwitch},
    {QStringLiteral("voltage_source"), ComponentType::VoltageSource},
    {QStringLiteral("v"), ComponentType::VoltageSource},
    {QStringLiteral("current_source"), ComponentType::CurrentSource},
    {QStringLiteral("i"), ComponentType::CurrentSource},
    {QStringLiteral("signal_generator"), ComponentType::SignalGenerator},
    {QStringLiteral("sg"), ComponentType::SignalGenerator},
    {QStringLiteral("probe"), ComponentType::Probe},
    {QStringLiteral("tp"), ComponentType::Probe},
    {QStringLiteral("diff_probe"), ComponentType::DiffProbe},
    {QStringLiteral("dprobe"), ComponentType::DiffProbe},
    {QStringLiteral("current_probe"), ComponentType::CurrentProbe},
    {QStringLiteral("ip"), ComponentType::CurrentProbe},
    {QStringLiteral("measure_probe"), ComponentType::MeasureProbe},
    {QStringLiteral("mpr"), ComponentType::MeasureProbe},
    {QStringLiteral("multimeter"), ComponentType::Multimeter},
    {QStringLiteral("xmm"), ComponentType::Multimeter},
    {QStringLiteral("net_label"), ComponentType::NetLabel},
    {QStringLiteral("net"), ComponentType::NetLabel},
    {QStringLiteral("logic_gate"), ComponentType::LogicGate},
    {QStringLiteral("gate"), ComponentType::LogicGate},
    {QStringLiteral("ground"), ComponentType::Ground},
    {QStringLiteral("gnd"), ComponentType::Ground},
    {QStringLiteral("potentiometer"), ComponentType::Potentiometer},
    {QStringLiteral("pot"), ComponentType::Potentiometer},
    {QStringLiteral("vcvs"), ComponentType::Vcvs},
    {QStringLiteral("e"), ComponentType::Vcvs},
    {QStringLiteral("vccs"), ComponentType::Vccs},
    {QStringLiteral("g"), ComponentType::Vccs},
    {QStringLiteral("ccvs"), ComponentType::Ccvs},
    {QStringLiteral("h"), ComponentType::Ccvs},
    {QStringLiteral("cccs"), ComponentType::Cccs},
    {QStringLiteral("f"), ComponentType::Cccs},
    {QStringLiteral("optocoupler"), ComponentType::Optocoupler},
    {QStringLiteral("opto"), ComponentType::Optocoupler},
  };
  const auto it = models.constFind(key);
  if(it == models.constEnd())
    return false;
  *type = it.value();
  return true;
}

bool readPoint(const QJsonValue & value, QPointF * point)
{
  if(value.isArray()) {
    const QJsonArray array = value.toArray();
    if(array.size() < 2)
      return false;
    *point = QPointF(array.at(0).toDouble(), array.at(1).toDouble());
    return true;
  }
  if(value.isObject()) {
    const QJsonObject object = value.toObject();
    *point = QPointF(object.value(QStringLiteral("x")).toDouble(),
                     object.value(QStringLiteral("y")).toDouble());
    return true;
  }
  return false;
}

void applyProperties(const QJsonObject & properties, Component * component)
{
  if(properties.isEmpty())
    return;
  const auto number = [&properties](const char * key, double fallback) {
    return properties.value(QLatin1String(key)).toDouble(fallback);
  };
  component->number("value") = number("value", component->number("value"));
  component->number("beta") = number("beta", component->number("beta"));
  component->number("vth") = number("vth", component->number("vth"));
  component->number("k") = number("k", component->number("k"));
  component->number("rdsOn") = number("rdsOn", component->number("rdsOn"));
  component->number("vf") = number("vf", component->number("vf"));
  component->number("ctr") = number("ctr", component->number("ctr"));
  component->number("vceSat") = number("vceSat", component->number("vceSat"));
  component->number("lpri") = number("lpri", component->number("lpri"));
  component->number("auxRatio") = number("auxRatio", component->number("auxRatio"));
  component->number("turnsPrimary") = number("turnsPrimary", component->number("turnsPrimary"));
  component->number("logicHigh") = number("logicHigh", component->number("logicHigh"));
  component->number("dcValue") = number("dcValue", component->number("dcValue"));
  component->number("amplitude") = number("amplitude", component->number("amplitude"));
  component->number("offset") = number("offset", component->number("offset"));
  component->number("frequency") = number("frequency", component->number("frequency"));
  component->number("phaseDeg") = number("phaseDeg", component->number("phaseDeg"));
  component->number("pulseV1") = number("pulseV1", component->number("pulseV1"));
  component->number("pulseV2") = number("pulseV2", component->number("pulseV2"));
  component->number("pulseRise") = number("pulseRise", component->number("pulseRise"));
  component->number("pulseFall") = number("pulseFall", component->number("pulseFall"));
  component->number("pulseWidth") = number("pulseWidth", component->number("pulseWidth"));
  component->number("pulsePeriod") = number("pulsePeriod", component->number("pulsePeriod"));
  component->number("duty") = number("duty", component->number("duty"));
  component->number("carrierFrequency") = number("carrierFrequency", component->number("carrierFrequency"));
  component->number("modulationIndex") = number("modulationIndex", component->number("modulationIndex"));
  component->number("ratedVoltage") = number("ratedVoltage", component->number("ratedVoltage"));
  component->number("wiper") = number("wiper", component->number("wiper"));
  component->number("switchOnResistance") = number("switchOnResistance", component->number("switchOnResistance"));
  component->number("switchOffResistance") = number("switchOffResistance", component->number("switchOffResistance"));
  component->number("acFrequency") = number("acFrequency", component->number("acFrequency"));
  component->number("delayTime") = number("delayTime", component->number("delayTime"));
  component->number("damping") = number("damping", component->number("damping"));
  component->number("vSatHigh") = number("vSatHigh", component->number("vSatHigh"));
  component->number("vSatLow") = number("vSatLow", component->number("vSatLow"));
  component->number("gbw") = number("gbw", component->number("gbw"));
  component->number("slewRate") = number("slewRate", component->number("slewRate"));
  component->number("vos") = number("vos", component->number("vos"));
  component->number("ibias") = number("ibias", component->number("ibias"));
  component->number("rin") = number("rin", component->number("rin"));
  component->number("rout") = number("rout", component->number("rout"));
  if(properties.contains(QStringLiteral("closed")))
    component->flag("closed") = properties.value(QStringLiteral("closed")).toBool(component->flag("closed"));
}

} // namespace

bool parseComponentDefinition(const QJsonObject & object,
                              ComponentDefinition * definition,
                              QString * error)
{
  const auto fail = [error](const QString & message) {
    if(error)
      *error = message;
    return false;
  };
  if(!definition)
    return fail(QStringLiteral("No output for the component definition."));

  ComponentDefinition parsed;
  parsed.id = object.value(QStringLiteral("id")).toString().trimmed();
  parsed.name = object.value(QStringLiteral("name")).toString().trimmed();
  parsed.category = object.value(QStringLiteral("category")).toString().trimmed();
  parsed.prefix = object.value(QStringLiteral("prefix")).toString().trimmed();
  parsed.defaultValue = object.value(QStringLiteral("defaultValue")).toDouble(0.0);
  parsed.properties = object.value(QStringLiteral("properties")).toObject();
  if(parsed.id.isEmpty())
    return fail(QStringLiteral("A component is missing its \"id\"."));
  if(parsed.name.isEmpty())
    parsed.name = parsed.id;
  if(parsed.category.isEmpty())
    parsed.category = QStringLiteral("Custom");

  const QString model = object.value(QStringLiteral("model")).toString();
  parsed.modelName = model;
  if(!modelTypeFromName(model, &parsed.modelType))
    return fail(QStringLiteral("Unknown model \"%1\" in component \"%2\".")
                .arg(model, parsed.id));

  const QJsonArray pins = object.value(QStringLiteral("pins")).toArray();
  for(const QJsonValue & pinValue : pins) {
    QPointF point;
    if(!readPoint(pinValue, &point))
      return fail(QStringLiteral("Invalid pin in component \"%1\".").arg(parsed.id));
    parsed.pins.append(point);
  }
  if(parsed.pins.isEmpty())
    return fail(QStringLiteral("Component \"%1\" has no pins.").arg(parsed.id));
  const int expectedPins = pinOffsets(parsed.modelType).size();
  if(parsed.pins.size() != expectedPins)
    return fail(QStringLiteral("Component \"%1\" uses model \"%2\" with %3 pins, but defines %4.")
                .arg(parsed.id, model)
                .arg(expectedPins)
                .arg(parsed.pins.size()));

  parsed.symbol = object.value(QStringLiteral("symbol")).toArray();
  if(parsed.symbol.isEmpty())
    return fail(QStringLiteral("Component \"%1\" has no symbol.").arg(parsed.id));
  *definition = parsed;
  return true;
}

bool parseComponentLibrary(const QJsonObject & root,
                           QVector<ComponentDefinition> * definitions,
                           QString * error)
{
  const auto fail = [error](const QString & message) {
    if(error)
      *error = message;
    return false;
  };
  if(!definitions)
    return fail(QStringLiteral("No output list for component definitions."));
  definitions->clear();

  const QJsonArray components = root.value(QStringLiteral("components")).toArray();
  if(components.isEmpty()) {
    // 一个元件一个 .csmmodel 文件：根对象本身就是元件定义
    ComponentDefinition definition;
    if(!parseComponentDefinition(root, &definition, error))
      return false;
    definitions->append(definition);
    return true;
  }

  QSet<QString> seen;
  for(const QJsonValue & value : components) {
    ComponentDefinition definition;
    if(!parseComponentDefinition(value.toObject(), &definition, error))
      return false;
    if(seen.contains(definition.id))
      return fail(QStringLiteral("Duplicate component id \"%1\".").arg(definition.id));
    seen.insert(definition.id);
    definitions->append(definition);
  }
  return true;
}

bool loadComponentLibraryFile(const QString & path,
                              QVector<ComponentDefinition> * definitions,
                              QString * error)
{
  QFile file(path);
  if(!file.open(QIODevice::ReadOnly)) {
    if(error)
      *error = QStringLiteral("Cannot open component library \"%1\".").arg(path);
    return false;
  }
  QJsonParseError parseError;
  const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
  if(parseError.error != QJsonParseError::NoError) {
    if(error)
      *error = parseError.errorString();
    return false;
  }
  return parseComponentLibrary(document.object(), definitions, error);
}

QJsonObject componentDefinitionToJson(const ComponentDefinition & definition)
{
  QJsonObject object;
  object.insert(QStringLiteral("id"), definition.id);
  object.insert(QStringLiteral("name"), definition.name);
  object.insert(QStringLiteral("category"), definition.category);
  if(!definition.prefix.isEmpty())
    object.insert(QStringLiteral("prefix"), definition.prefix);
  object.insert(QStringLiteral("model"),
                definition.modelName.isEmpty() ? QStringLiteral("resistor")
                : definition.modelName);
  object.insert(QStringLiteral("defaultValue"), definition.defaultValue);
  if(!definition.properties.isEmpty())
    object.insert(QStringLiteral("properties"), definition.properties);
  QJsonArray pins;
  for(const QPointF & pin : definition.pins) {
    QJsonObject pinObject;
    pinObject.insert(QStringLiteral("x"), pin.x());
    pinObject.insert(QStringLiteral("y"), pin.y());
    pins.append(pinObject);
  }
  object.insert(QStringLiteral("pins"), pins);
  object.insert(QStringLiteral("symbol"), definition.symbol);
  return object;
}

Component componentFromDefinition(const ComponentDefinition & definition)
{
  Component component;
  component.type = definition.modelType;
  applyBuiltinDefaults(&component);
  component.number("value") = definition.defaultValue;
  component.customId = definition.id;
  component.customName = definition.name;
  component.customPrefix = definition.prefix;
  component.customPins = definition.pins;
  component.customSymbol = definition.symbol;
  applyProperties(definition.properties, &component);
  return component;
}

namespace
{

QHash<int, QVector<BuiltinSymbolDefinition>> & builtinSymbols()
{
  static QHash<int, QVector<BuiltinSymbolDefinition>> symbols;
  return symbols;
}

QVector<BuiltinComponentEntry> & builtinEntries()
{
  static QVector<BuiltinComponentEntry> entries;
  return entries;
}

QHash<QString, ComponentType> & typeByTag()
{
  static QHash<QString, ComponentType> types;
  return types;
}

QHash<int, QString> & tagByType()
{
  static QHash<int, QString> tags;
  return tags;
}

QHash<int, QString> & typeNameByType()
{
  static QHash<int, QString> names;
  return names;
}

QHash<int, QString> & prefixByType()
{
  static QHash<int, QString> prefixes;
  return prefixes;
}

QHash<int, QString> & unitByType()
{
  static QHash<int, QString> units;
  return units;
}

bool & builtinSymbolsLoaded()
{
  static bool loaded = false;
  return loaded;
}

} // namespace

namespace
{

bool parseBuiltinComponentObject(const QJsonObject & object,
                                 BuiltinComponentEntry * entry,
                                 QVector<BuiltinSymbolDefinition> * symbols,
                                 QString * error)
{
  const auto fail = [error](const QString & message) {
    if(error)
      *error = message;
    return false;
  };
  const QString typeName = object.value(QStringLiteral("type")).toString();
  if(!modelTypeFromName(typeName, &entry->type))
    return fail(QStringLiteral("Unknown built-in model \"%1\".").arg(typeName));
  entry->tag = typeName;
  entry->prefix = object.value(QStringLiteral("prefix")).toString();
  entry->unit = object.value(QStringLiteral("unit")).toString();
  entry->name = object.value(QStringLiteral("name")).toString().trimmed();
  entry->category = object.value(QStringLiteral("category")).toString().trimmed();
  entry->solverModel = object.value(QStringLiteral("solverModel")).toString();
  entry->solver = object.value(QStringLiteral("solver")).toString();
  if(entry->name.isEmpty() || entry->category.isEmpty())
    return fail(QStringLiteral("A built-in component is missing its name or category."));
  entry->order = object.value(QStringLiteral("order")).toInt(0);
  entry->polarized = object.value(QStringLiteral("polarized")).toBool(false);

  const QString gate = object.value(QStringLiteral("gateKind")).toString().toLower();
  if(gate == QLatin1String("or"))
    entry->gateKind = GateKind::Or;
  else if(gate == QLatin1String("not"))
    entry->gateKind = GateKind::Not;
  else if(gate == QLatin1String("xor"))
    entry->gateKind = GateKind::Xor;
  else if(gate == QLatin1String("xnor"))
    entry->gateKind = GateKind::Xnor;
  else
    entry->gateKind = GateKind::And;

  const QString function = object.value(QStringLiteral("function")).toString().toLower();
  if(function == QLatin1String("sine"))
    entry->function = SourceFunction::Sine;
  else if(function == QLatin1String("pulse"))
    entry->function = SourceFunction::Pulse;
  else
    entry->function = SourceFunction::Constant;
  entry->opampPowerPins = object.value(QStringLiteral("opampPowerPins")).toBool(false);
  entry->transformerKind =
    object.value(QStringLiteral("transformerKind")).toString()
    == QLatin1String("primary-aux-secondary")
    ? TransformerKind::PrimaryAuxSecondary : TransformerKind::Single;
  entry->secondaryInverted = object.value(QStringLiteral("secondaryInverted")).toBool(false);
  entry->hasDefaultValue = object.contains(QStringLiteral("defaultValue"));
  entry->defaultValue = object.value(QStringLiteral("defaultValue")).toDouble(0.0);
  entry->properties = object.value(QStringLiteral("properties")).toObject();
  entry->saveFields = object.value(QStringLiteral("saveFields")).toArray();
  entry->fields = object.value(QStringLiteral("fields")).toArray();
  entry->display = object.value(QStringLiteral("display")).toObject()
                   .value(QStringLiteral("parts")).toArray();

  const auto addSymbol = [&](const QJsonObject & symbolObject, bool topLevel) {
    BuiltinSymbolDefinition definition;
    definition.type = entry->type;
    definition.polarized = entry->polarized;
    definition.gateKind = entry->gateKind;
    definition.function = entry->function;
    definition.opampPowerPins = topLevel
                                ? entry->opampPowerPins
                                : symbolObject.value(QStringLiteral("opampPowerPins"))
                                .toBool(entry->opampPowerPins);
    definition.transformerKind = entry->transformerKind;
    if(!topLevel && symbolObject.contains(QStringLiteral("transformerKind"))) {
      definition.transformerKind =
        symbolObject.value(QStringLiteral("transformerKind")).toString()
        == QLatin1String("primary-aux-secondary")
        ? TransformerKind::PrimaryAuxSecondary : TransformerKind::Single;
    }
    definition.secondaryInverted = topLevel
                                   ? entry->secondaryInverted
                                   : symbolObject.value(QStringLiteral("secondaryInverted"))
                                   .toBool(entry->secondaryInverted);
    definition.closed = topLevel ? true : symbolObject.value(QStringLiteral("closed")).toBool(true);
    QJsonObject label = symbolObject.value(QStringLiteral("label")).toObject();
    if(label.isEmpty() && !topLevel)
      label = object.value(QStringLiteral("label")).toObject();
    if(label.contains(QStringLiteral("top")) && label.contains(QStringLiteral("bottom"))) {
      definition.hasLabelTopBottom = true;
      definition.labelTop = label.value(QStringLiteral("top")).toDouble();
      definition.labelBottom = label.value(QStringLiteral("bottom")).toDouble();
    }
    if(label.contains(QStringLiteral("verticalLeft"))
       && label.contains(QStringLiteral("verticalRight"))) {
      definition.hasVerticalLabel = true;
      definition.verticalLabelLeft = label.value(QStringLiteral("verticalLeft")).toDouble();
      definition.verticalLabelRight = label.value(QStringLiteral("verticalRight")).toDouble();
    }
    definition.symbol = symbolObject.value(QStringLiteral("symbol")).toArray();
    if(definition.symbol.isEmpty())
      return false;
    const QJsonArray pins = symbolObject.contains(QStringLiteral("pins"))
                            ? symbolObject.value(QStringLiteral("pins")).toArray()
                            : object.value(QStringLiteral("pins")).toArray();
    for(const QJsonValue & pinValue : pins) {
      QPointF point;
      if(!readPoint(pinValue, &point))
        return false;
      definition.pins.append(point);
    }
    symbols->append(definition);
    return true;
  };

  const QJsonArray symbolList = object.value(QStringLiteral("symbols")).toArray();
  if(!symbolList.isEmpty()) {
    for(const QJsonValue & value : symbolList) {
      if(!addSymbol(value.toObject(), false))
        return fail(QStringLiteral("Invalid symbol in built-in component \"%1\".").arg(typeName));
    }
  }
  else if(object.contains(QStringLiteral("symbol"))) {
    if(!addSymbol(object, true))
      return fail(QStringLiteral("Invalid symbol in built-in component \"%1\".").arg(typeName));
  }
  return true;
}

} // namespace

bool loadBuiltinComponentsDirectory(const QString & dirPath,
                                    QVector<BuiltinComponentEntry> * entries,
                                    QString * error)
{
  const auto fail = [error](const QString & message) {
    if(error)
      *error = message;
    return false;
  };
  if(!entries)
    return fail(QStringLiteral("No output list for built-in components."));
  entries->clear();

  QDir dir(dirPath);
  const QStringList files =
    dir.entryList(QStringList() << QStringLiteral("*.csmmodel"), QDir::Files, QDir::Name);
  if(files.isEmpty())
    return fail(QStringLiteral("The built-in component directory has no CSM model files."));

  QHash<int, QVector<BuiltinSymbolDefinition>> loadedSymbols;
  for(const QString & fileName : files) {
    QFile file(dir.filePath(fileName));
    if(!file.open(QIODevice::ReadOnly))
      return fail(QStringLiteral("Cannot open component file \"%1\".").arg(fileName));
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if(parseError.error != QJsonParseError::NoError)
      return fail(QStringLiteral("%1: %2").arg(fileName, parseError.errorString()));
    BuiltinComponentEntry entry;
    QVector<BuiltinSymbolDefinition> symbols;
    if(!parseBuiltinComponentObject(document.object(), &entry, &symbols, error))
      return false;
    entries->append(entry);
    for(const BuiltinSymbolDefinition & symbol : symbols)
      loadedSymbols[int(symbol.type)].append(symbol);
  }
  std::sort(entries->begin(), entries->end(),
            [](const BuiltinComponentEntry & a, const BuiltinComponentEntry & b) {
    return a.order < b.order;
  });
  builtinSymbols() = loadedSymbols;
  builtinEntries() = *entries;
  QHash<QString, ComponentType> byTag;
  QHash<int, QString> byType;
  typeNameByType().clear();
  prefixByType().clear();
  unitByType().clear();
  for(const BuiltinComponentEntry & entry : *entries) {
    byTag.insert(entry.tag, entry.type);
    byType.insert(int(entry.type), entry.tag);
    if(!entry.name.isEmpty() && !typeNameByType().contains(int(entry.type)))
      typeNameByType().insert(int(entry.type), entry.name);
    if(!entry.prefix.isEmpty())
      prefixByType().insert(int(entry.type), entry.prefix);
    unitByType().insert(int(entry.type), entry.unit);
  }
  typeByTag() = byTag;
  tagByType() = byType;
  builtinSymbolsLoaded() = true;
  return true;
}

const BuiltinSymbolDefinition * builtinSymbolFor(ComponentType type)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load built-in symbols" << error;
  }
  const auto it = builtinSymbols().constFind(int(type));
  if(it == builtinSymbols().constEnd() || it.value().isEmpty())
    return nullptr;
  return &it.value().first();
}

const BuiltinSymbolDefinition * builtinSymbolFor(const Component & component)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load built-in symbols" << error;
  }
  const auto it = builtinSymbols().constFind(int(component.type));
  if(it == builtinSymbols().constEnd() || it.value().isEmpty())
    return nullptr;
  for(const BuiltinSymbolDefinition & definition : it.value()) {
    if(definition.polarized == component.flag("polarized")
       && definition.gateKind == component.enumRef<GateKind>("gateKind")
       && definition.function == component.enumRef<SourceFunction>("function")
       && definition.opampPowerPins == component.flag("opampPowerPins")
       && definition.closed == component.flag("closed")
       && definition.transformerKind == component.enumRef<TransformerKind>("transformerKind")
       && definition.secondaryInverted == component.integer("secondaryInverted"))
      return &definition;
  }
  return nullptr;
}

QString componentTypeTag(ComponentType type)
{
  if(type == ComponentType::Ground)
    return QStringLiteral("GND");
  if(type == ComponentType::NetLabel)
    return QStringLiteral("NET");
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component type tags" << error;
  }
  const auto it = tagByType().constFind(int(type));
  return it == tagByType().constEnd() ? QStringLiteral("R") : it.value();
}

ComponentType componentTypeForTag(const QString & tag, bool * known)
{
  if(tag == QLatin1String("GND")) {
    if(known)
      *known = true;
    return ComponentType::Ground;
  }
  if(tag == QLatin1String("NET")) {
    if(known)
      *known = true;
    return ComponentType::NetLabel;
  }
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component type tags" << error;
  }
  const auto it = typeByTag().constFind(tag);
  if(it == typeByTag().constEnd()) {
    ComponentType type;
    if(modelTypeFromName(tag, &type)) {
      if(known)
        *known = true;
      return type;
    }
    if(known)
      *known = false;
    return ComponentType::Resistor;
  }
  if(known)
    *known = true;
  return it.value();
}

QString componentTypeName(ComponentType type)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component type names" << error;
  }
  const auto it = typeNameByType().constFind(int(type));
  return it == typeNameByType().constEnd() ? QString() : it.value();
}

QString componentTypeName(const Component & component)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component type names" << error;
  }
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(entry.type != component.type
       || entry.polarized != component.flag("polarized")
       || entry.gateKind != component.enumRef<GateKind>("gateKind")
       || entry.function != component.enumRef<SourceFunction>("function")
       || entry.opampPowerPins != component.flag("opampPowerPins")
       || entry.transformerKind != component.enumRef<TransformerKind>("transformerKind")
       || entry.secondaryInverted != component.integer("secondaryInverted"))
      continue;
    if(!entry.name.isEmpty())
      return entry.name;
  }
  return componentTypeName(component.type);
}

QString componentTypePrefix(ComponentType type)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component prefixes" << error;
  }
  const auto it = prefixByType().constFind(int(type));
  return it == prefixByType().constEnd() ? QString() : it.value();
}

QString componentTypeUnit(ComponentType type)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component units" << error;
  }
  const auto it = unitByType().constFind(int(type));
  return it == unitByType().constEnd() ? QString() : it.value();
}

QJsonArray componentSaveFields(const Component & component)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component save fields" << error;
  }
  const BuiltinComponentEntry * fallback = nullptr;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(entry.type != component.type)
      continue;
    if(!fallback)
      fallback = &entry;
    if(entry.polarized == component.flag("polarized")
       && entry.gateKind == component.enumRef<GateKind>("gateKind")
       && entry.function == component.enumRef<SourceFunction>("function")
       && entry.opampPowerPins == component.flag("opampPowerPins")
       && entry.transformerKind == component.enumRef<TransformerKind>("transformerKind")
       && entry.secondaryInverted == component.integer("secondaryInverted"))
      return entry.saveFields;
  }
  return fallback ? fallback->saveFields : QJsonArray();
}

QJsonArray componentFields(const Component & component)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component fields" << error;
  }
  const BuiltinComponentEntry * fallback = nullptr;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(entry.type != component.type)
      continue;
    if(!fallback)
      fallback = &entry;
    if(entry.polarized == component.flag("polarized")
       && entry.gateKind == component.enumRef<GateKind>("gateKind")
       && entry.function == component.enumRef<SourceFunction>("function")
       && entry.opampPowerPins == component.flag("opampPowerPins")
       && entry.transformerKind == component.enumRef<TransformerKind>("transformerKind")
       && entry.secondaryInverted == component.integer("secondaryInverted"))
      return entry.fields;
  }
  return fallback ? fallback->fields : QJsonArray();
}

QJsonObject componentFieldDefinitions()
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component field definitions" << error;
  }
  QJsonObject definitions;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    for(const QJsonValue & value : entry.fields) {
      const QJsonObject field = value.toObject();
      const QString key = field.value(QStringLiteral("key")).toString();
      if(!key.isEmpty() && !definitions.contains(key))
        definitions.insert(key, field);
    }
  }
  return definitions;
}

QString displayTurnsRatio(const Component & component)
{
  const double n1 = component.number("turnsPrimary") > 0.0 ? component.number("turnsPrimary") : 1.0;
  if(component.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary)
    return QStringLiteral("%1:%2:%3")
           .arg(QString::number(n1, 'g', 4),
                QString::number(n1 * component.number("auxRatio"), 'g', 4),
                QString::number(n1 * component.number("value"), 'g', 4));
  return QStringLiteral("%1:%2")
         .arg(QString::number(n1, 'g', 4),
              QString::number(n1 * component.number("value"), 'g', 4));
}

QString displaySpecialValue(const Component & component, const QString & value, bool * ok)
{
  *ok = true;
  if(value == QLatin1String("turnsRatio"))
    return displayTurnsRatio(component);
  if(value == QLatin1String("waveformName"))
    return waveformName(component.enumRef<Waveform>("waveform"));
  if(value == QLatin1String("gateKindName"))
    return gateKindName(component.enumRef<GateKind>("gateKind"));
  if(value == QLatin1String("closedText"))
    return component.flag("closed") ? CSM_TR("Closed") : CSM_TR("Open");
  if(value == QLatin1String("pushButtonStateText"))
    return component.flag("normallyClosed") ? CSM_TR("Normally closed")
           : CSM_TR("Normally open");
  if(value == QLatin1String("switchPositionText"))
    return component.flag("closed") ? QStringLiteral("1") : QStringLiteral("2");
  if(value == QLatin1String("multimeterModeLetter"))
    return multimeterModeLetter(component.enumRef<MultimeterMode>("multimeterMode"));
  if(value == QLatin1String("netLabel"))
    return component.text("netLabel");
  *ok = false;
  return QString();
}

bool displayNumberValue(const Component & component, const QString & value, double * out)
{
  if(value == QLatin1String("value")) *out = component.number("value");
  else if(value == QLatin1String("vf")) *out = component.number("vf");
  else if(value == QLatin1String("beta")) *out = component.number("beta");
  else if(value == QLatin1String("rdsOn")) *out = component.number("rdsOn");
  else if(value == QLatin1String("vth")) *out = component.number("vth");
  else if(value == QLatin1String("ctr")) *out = component.number("ctr");
  else if(value == QLatin1String("logicHigh")) *out = component.number("logicHigh");
  else if(value == QLatin1String("frequency")) *out = component.number("frequency");
  else if(value == QLatin1String("amplitude")) *out = component.number("amplitude");
  else if(value == QLatin1String("pulseV1")) *out = component.number("pulseV1");
  else if(value == QLatin1String("pulseV2")) *out = component.number("pulseV2");
  else if(value == QLatin1String("dcValue")) *out = component.number("dcValue");
  else if(value == QLatin1String("wiper")) *out = component.number("wiper");
  else
    return false;
  return true;
}

QString displayFormatNumber(const QJsonObject & part, double value,
                            const Component & component)
{
  const double scale = part.value(QStringLiteral("scale")).toDouble(1.0);
  const double display = value * scale;
  const int precision = part.value(QStringLiteral("precision")).toInt(3);
  const QString format = part.value(QStringLiteral("format")).toString(QStringLiteral("eng"));
  if(format == QLatin1String("number"))
    return QString::number(display, 'g', precision);
  if(format == QLatin1String("percent"))
    return QString::number(std::lround(display * 100.0)) + QStringLiteral("%");
  const QString unit = part.value(QStringLiteral("unit")).toString();
  QString suffix;
  if(unit == QLatin1String("component"))
    suffix = component.unitName();
  else if(unit != QLatin1String("none") && !unit.isEmpty())
    suffix = unit;
  return formatEng(display, suffix, precision);
}

QString componentDisplayValue(const Component & component)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component display values" << error;
  }
  const BuiltinComponentEntry * fallback = nullptr;
  const BuiltinComponentEntry * match = nullptr;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(entry.type != component.type)
      continue;
    if(!fallback)
      fallback = &entry;
    if(entry.polarized == component.flag("polarized")
       && entry.gateKind == component.enumRef<GateKind>("gateKind")
       && entry.function == component.enumRef<SourceFunction>("function")
       && entry.opampPowerPins == component.flag("opampPowerPins")
       && entry.transformerKind == component.enumRef<TransformerKind>("transformerKind")
       && entry.secondaryInverted == component.integer("secondaryInverted")) {
      match = &entry;
      break;
    }
  }
  if(!match)
    match = fallback;
  if(match) {
    QString out;
    for(const QJsonValue & value : match->display) {
      const QJsonObject part = value.toObject();
      if(part.contains(QStringLiteral("text"))) {
        out += part.value(QStringLiteral("text")).toString();
        continue;
      }
      const QString valueName = part.value(QStringLiteral("value")).toString();
      if(valueName.isEmpty())
        continue;
      bool ok = false;
      const QString special = displaySpecialValue(component, valueName, &ok);
      if(ok) {
        out += special;
        continue;
      }
      double number = 0.0;
      if(displayNumberValue(component, valueName, &number))
        out += displayFormatNumber(part, number, component);
    }
    return out;
  }
  if(component.type == ComponentType::Ground)
    return QStringLiteral("0");
  if(component.type == ComponentType::NetLabel)
    return component.text("netLabel");
  return QString();
}

QString componentModelName(const Component & component)
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component model names" << error;
  }
  const BuiltinComponentEntry * fallback = nullptr;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(entry.type != component.type)
      continue;
    if(!fallback)
      fallback = &entry;
    if(entry.polarized == component.flag(QStringLiteral("polarized"))
       && entry.gateKind == component.enumRef<GateKind>(QStringLiteral("gateKind"))
       && entry.function == component.enumRef<SourceFunction>(QStringLiteral("function"))
       && entry.opampPowerPins == component.flag(QStringLiteral("opampPowerPins"))
       && entry.transformerKind
       == component.enumRef<TransformerKind>(QStringLiteral("transformerKind"))
       && entry.secondaryInverted
       == (component.integer(QStringLiteral("secondaryInverted")) != 0))
      return entry.solverModel;
  }
  return fallback ? fallback->solverModel : QString();
}

QHash<QString, QString> componentModelSources()
{
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load component model sources" << error;
  }
  QHash<QString, QString> sources;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(!entry.solverModel.isEmpty() && !entry.solver.isEmpty()
       && !sources.contains(entry.solverModel))
      sources.insert(entry.solverModel, entry.solver);
  }
  return sources;
}

bool applyBuiltinDefaults(Component * component)
{
  if(!component)
    return false;
  if(!builtinSymbolsLoaded()) {
    builtinSymbolsLoaded() = true;
    QString error;
    QVector<BuiltinComponentEntry> ignored;
    if(!loadBuiltinComponentsDirectory(QStringLiteral(":/libraries"),
                                       &ignored, &error))
      qWarning() << "Cannot load built-in component defaults" << error;
  }
  const BuiltinComponentEntry * fallback = nullptr;
  for(const BuiltinComponentEntry & entry : builtinEntries()) {
    if(entry.type != component->type)
      continue;
    if(!fallback)
      fallback = &entry;
    if(entry.polarized != component->flag("polarized")
       || entry.gateKind != component->enumRef<GateKind>("gateKind")
       || entry.function != component->enumRef<SourceFunction>("function")
       || entry.opampPowerPins != component->flag("opampPowerPins"))
      continue;
    if(entry.hasDefaultValue)
      component->number("value") = entry.defaultValue;
    applyProperties(entry.properties, component);
    return true;
  }
  if(fallback) {
    if(fallback->hasDefaultValue)
      component->number("value") = fallback->defaultValue;
    applyProperties(fallback->properties, component);
    return true;
  }
  return false;
}

} // namespace csm
