#pragma once

#include "core/Component.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace csm
{

enum class ModelVariable {
  Value,
  Closed,
  Source,
  CapV,
  IndI,
  H,
  Omega,
  T,
  SwitchOn,
  SwitchOff,
  Pi,
};

enum class ModelFunction {
  Max,
  Min,
  Pow,
  If,
  Abs,
  Sqrt,
  Sin,
  Cos,
  Exp,
  Log,
};

struct ModelEvalContext {
  const Component * component = nullptr;
  double value = 0.0;
  bool closed = false;
  double h = 0.0;
  double omega = 0.0;
  double t = 0.0;
  double source = 0.0;
  double capV = 0.0;
  double indI = 0.0;
  double switchOn = 0.0;
  double switchOff = 0.0;
};

/// 一个已编译的表达式节点。表达式在模型加载时解析一次，求解器热循环里只做
/// 节点求值，不再反复解析字符串。
struct ModelExprNode {
  enum Kind { Constant, Variable, Add, Sub, Mul, Div, Pow, Neg, Ternary, Function };
  Kind kind = Constant;
  double constant = 0.0;
  int variable = 0;
  int function = 0;
  int a = -1;
  int b = -1;
  int c = -1;
};

struct ModelExpression {
  QVector<ModelExprNode> nodes;
  int root = -1;
  bool valid = false;
  double evaluate(const ModelEvalContext & context) const;
};

/// 一个模型 stamp 语句。conductance / current / branch 的表达式由 `|` 分隔：
/// 直流和瞬态只有实部；交流是实部 | 虚部。
struct ModelStatement {
  enum Kind { Conductance, Current, Branch, Open };
  Kind kind = Open;
  int a = 0;
  int b = 0;
  QVector<ModelExpression> expressions;
};

struct Model {
  QString name;
  QVector<ModelStatement> dc;
  QVector<ModelStatement> transient;
  QVector<ModelStatement> ac;
  bool usesSource = false;
  bool usesCapV = false;
  bool usesIndI = false;
  bool usesSwitch = false;
  bool usesValue = false;
  bool usesClosed = false;
  bool usesH = false;
  bool usesOmega = false;
  bool usesT = false;
  bool dynamic() const
  {
    return usesSource || usesCapV || usesIndI || usesH || usesOmega || usesT;
  }
};

const Model * modelForName(const QString & name);
const Model * modelForComponent(const Component & component);
double evaluateModelExpression(const QString & expression, const ModelEvalContext & context,
                               bool * ok = nullptr);

} // namespace csm
