#pragma once

#include "core/Circuit.h"

#include <QVector>

namespace csm
{

/// 一个主窗口内所有标签页共享的剪贴板内容。
/// 每个 MainWindow 持有一份，创建标签页时交给对应的 SchematicScene。
struct SchematicClipboard {
  QVector<Component> components;
  QVector<Wire> wires;
  QVector<TextNote> texts;
  QVector<ShapeNote> shapes;
};

} // namespace csm
