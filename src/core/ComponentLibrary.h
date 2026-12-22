#pragma once

#include "core/Component.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QHash>
#include <QPointF>
#include <QString>
#include <QVector>

namespace csm
{

/// 一个 JSON 元件库条目。modelType 指向现有仿真模型，自定义的是符号 / 引脚 /
/// 默认参数；求解器仍然按 modelType 走现有模型。
struct ComponentDefinition {
  QString id;
  QString name;
  QString category;
  QString prefix;
  QString modelName;
  ComponentType modelType = ComponentType::Resistor;
  double defaultValue = 0.0;
  QJsonObject properties;
  QVector<QPointF> pins;
  QJsonArray symbol;
};

/// 内置元件库条目：符号 / 引脚 / 求解器仍在 C++ 里，库列表的名称、分类和
/// 变体参数由 JSON 提供。
struct BuiltinComponentEntry {
  ComponentType type = ComponentType::Resistor;
  QString tag;
  QString prefix;
  QString unit;
  QString name;
  QString category;
  QString solverModel;
  QString solver;
  GroundKind groundKind = GroundKind::Gnd;
  GateKind gateKind = GateKind::And;
  bool polarized = false;
  SourceFunction function = SourceFunction::Constant;
  bool opampPowerPins = false;
  int order = 0;
  TransformerKind transformerKind = TransformerKind::Single;
  bool secondaryInverted = false;
  bool hasDefaultValue = false;
  double defaultValue = 0.0;
  QJsonObject properties;
  QJsonArray saveFields;
  QJsonArray fields;
  QJsonArray display;
};

/// 内置元件迁移到 JSON 的符号 / 引脚定义；没有条目的类型继续走 C++ 绘制。
struct BuiltinSymbolDefinition {
  ComponentType type = ComponentType::Resistor;
  QJsonArray symbol;
  QVector<QPointF> pins;
  bool polarized = false;
  GateKind gateKind = GateKind::And;
  SourceFunction function = SourceFunction::Constant;
  bool opampPowerPins = false;
  bool closed = true;
  TransformerKind transformerKind = TransformerKind::Single;
  bool secondaryInverted = false;
  bool hasLabelTopBottom = false;
  double labelTop = 0.0;
  double labelBottom = 0.0;
  bool hasVerticalLabel = false;
  double verticalLabelLeft = 0.0;
  double verticalLabelRight = 0.0;
};

bool parseComponentLibrary(const QJsonObject & root,
                           QVector<ComponentDefinition> * definitions,
                           QString * error);
bool parseComponentDefinition(const QJsonObject & object,
                              ComponentDefinition * definition,
                              QString * error);
bool loadComponentLibraryFile(const QString & path,
                              QVector<ComponentDefinition> * definitions,
                              QString * error);
bool loadBuiltinComponentsDirectory(const QString & dirPath,
                                    QVector<BuiltinComponentEntry> * entries,
                                    QString * error);
const BuiltinSymbolDefinition * builtinSymbolFor(ComponentType type);
const BuiltinSymbolDefinition * builtinSymbolFor(const Component & component);
QString componentTypeTag(ComponentType type);
ComponentType componentTypeForTag(const QString & tag, bool * known = nullptr);
QString componentTypeName(ComponentType type);
QString componentTypeName(const Component & component);
QString componentTypePrefix(ComponentType type);
QString componentTypeUnit(ComponentType type);
QJsonArray componentSaveFields(const Component & component);
QJsonArray componentFields(const Component & component);
QJsonObject componentFieldDefinitions();
QString componentDisplayValue(const Component & component);
QString componentModelName(const Component & component);
QHash<QString, QString> componentModelSources();
/// 按内置元件 JSON 里的 defaultValue / properties 给新放置的元件设默认参数。
bool applyBuiltinDefaults(Component * component);
QJsonObject componentDefinitionToJson(const ComponentDefinition & definition);
Component componentFromDefinition(const ComponentDefinition & definition);

} // namespace csm
