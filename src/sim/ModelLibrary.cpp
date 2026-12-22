#include "sim/ModelLibrary.h"

#include "core/ComponentLibrary.h"

#include <QHash>
#include <QRegularExpression>
#include <QDebug>

#include <algorithm>
#include <cmath>

namespace csm
{

namespace
{

QHash<QString, Model> & models()
{
  static QHash<QString, Model> table;
  return table;
}

bool & modelsLoaded()
{
  static bool loaded = false;
  return loaded;
}

bool compileModelExpression(const QString & text, ModelExpression * expression);

void noteExpressionUsage(const ModelExpression & expression, Model * model)
{
  for(const ModelExprNode & node : expression.nodes) {
    if(node.kind != ModelExprNode::Variable)
      continue;
    switch(ModelVariable(node.variable)) {
      case ModelVariable::Source:
        model->usesSource = true;
        break;
      case ModelVariable::CapV:
        model->usesCapV = true;
        break;
      case ModelVariable::IndI:
        model->usesIndI = true;
        break;
      case ModelVariable::SwitchOn:
      case ModelVariable::SwitchOff:
        model->usesSwitch = true;
        break;
      case ModelVariable::Value:
        model->usesValue = true;
        break;
      case ModelVariable::Closed:
        model->usesClosed = true;
        break;
      case ModelVariable::H:
        model->usesH = true;
        break;
      case ModelVariable::Omega:
        model->usesOmega = true;
        break;
      case ModelVariable::T:
        model->usesT = true;
        break;
      default:
        break;
    }
  }
}

bool parseModelText(const QString & text, QHash<QString, Model> * out)
{
  const QStringList lines = text.split(QLatin1Char('\n'));
  Model * current = nullptr;
  QString block;
  for(QString line : lines) {
    const int hash = line.indexOf(QLatin1Char('#'));
    if(hash >= 0)
      line.truncate(hash);
    const int slashes = line.indexOf(QStringLiteral("//"));
    if(slashes >= 0)
      line.truncate(slashes);
    line = line.trimmed();
    if(line.isEmpty())
      continue;

    const QStringList tokens = line.split(QRegularExpression(QStringLiteral("\\s+")),
                                          Qt::SkipEmptyParts);
    if(tokens.isEmpty())
      continue;
    if(tokens.first() == QLatin1String("model")) {
      if(tokens.size() < 2) {
        qWarning() << "Bad model declaration";
        return false;
      }
      const QString name = tokens.at(1);
      Model & model = (*out)[name];
      model.name = name;
      current = &model;
      block.clear();
      continue;
    }
    if(!current)
      continue;
    if(line == QLatin1String("}")) {
      if(block.isEmpty())
        current = nullptr;
      else
        block.clear();
      continue;
    }
    if(line.endsWith(QLatin1Char('{'))) {
      block = tokens.first();
      if(block != QLatin1String("dc") && block != QLatin1String("transient")
         && block != QLatin1String("ac"))
        block.clear();
      continue;
    }
    if(tokens.first() == QLatin1String("pins"))
      continue;
    if(block.isEmpty())
      continue;

    ModelStatement statement;
    if(tokens.first() == QLatin1String("open")) {
      statement.kind = ModelStatement::Open;
    }
    else if(tokens.first() == QLatin1String("conductance")
            || tokens.first() == QLatin1String("current")
            || tokens.first() == QLatin1String("branch")) {
      if(tokens.size() < 4) {
        qWarning() << "Bad model statement:" << line;
        return false;
      }
      bool okA = false;
      bool okB = false;
      statement.a = tokens.at(1).toInt(&okA);
      statement.b = tokens.at(2).toInt(&okB);
      if(!okA || !okB) {
        qWarning() << "Bad model pin:" << line;
        return false;
      }
      statement.kind = tokens.first() == QLatin1String("conductance")
                       ? ModelStatement::Conductance
                       : tokens.first() == QLatin1String("current")
                       ? ModelStatement::Current : ModelStatement::Branch;
      const QString expressions = tokens.mid(3).join(QLatin1Char(' '));
      for(const QString & part : expressions.split(QLatin1Char('|'))) {
        ModelExpression compiled;
        if(!compileModelExpression(part.trimmed(), &compiled))
          return false;
        noteExpressionUsage(compiled, current);
        statement.expressions.append(compiled);
      }
    }
    else {
      qWarning() << "Unknown model statement:" << line;
      return false;
    }
    if(block == QLatin1String("dc"))
      current->dc.append(statement);
    else if(block == QLatin1String("transient"))
      current->transient.append(statement);
    else if(block == QLatin1String("ac"))
      current->ac.append(statement);
  }
  return true;
}

void loadModels()
{
  if(modelsLoaded())
    return;
  modelsLoaded() = true;
  const QHash<QString, QString> sources = componentModelSources();
  for(auto it = sources.constBegin(); it != sources.constEnd(); ++it) {
    if(!parseModelText(it.value(), &models()))
      qWarning() << "Cannot parse model" << it.key();
  }
}

double evaluateNode(const QVector<ModelExprNode> & nodes, int index,
                    const ModelEvalContext & context)
{
  if(index < 0 || index >= nodes.size())
    return 0.0;
  const ModelExprNode & node = nodes.at(index);
  switch(node.kind) {
    case ModelExprNode::Constant:
      return node.constant;
    case ModelExprNode::Variable:
      switch(ModelVariable(node.variable)) {
        case ModelVariable::Value:
          return context.value;
        case ModelVariable::Closed:
          return context.closed ? 1.0 : 0.0;
        case ModelVariable::Source:
          return context.source;
        case ModelVariable::CapV:
          return context.capV;
        case ModelVariable::IndI:
          return context.indI;
        case ModelVariable::H:
          return context.h;
        case ModelVariable::Omega:
          return context.omega;
        case ModelVariable::T:
          return context.t;
        case ModelVariable::SwitchOn:
          return context.switchOn;
        case ModelVariable::SwitchOff:
          return context.switchOff;
        case ModelVariable::Pi:
          return 3.14159265358979323846;
      }
      return 0.0;
    case ModelExprNode::Add:
      return evaluateNode(nodes, node.a, context) + evaluateNode(nodes, node.b, context);
    case ModelExprNode::Sub:
      return evaluateNode(nodes, node.a, context) - evaluateNode(nodes, node.b, context);
    case ModelExprNode::Mul:
      return evaluateNode(nodes, node.a, context) * evaluateNode(nodes, node.b, context);
    case ModelExprNode::Div:
      return evaluateNode(nodes, node.a, context) / evaluateNode(nodes, node.b, context);
    case ModelExprNode::Pow:
      return std::pow(evaluateNode(nodes, node.a, context),
                      evaluateNode(nodes, node.b, context));
    case ModelExprNode::Neg:
      return -evaluateNode(nodes, node.a, context);
    case ModelExprNode::Ternary:
      return evaluateNode(nodes, node.a, context) != 0.0
             ? evaluateNode(nodes, node.b, context)
             : evaluateNode(nodes, node.c, context);
    case ModelExprNode::Function: {
        const double a = evaluateNode(nodes, node.a, context);
        const double b = evaluateNode(nodes, node.b, context);
        const double c = evaluateNode(nodes, node.c, context);
        switch(ModelFunction(node.function)) {
          case ModelFunction::Max:
            return std::max(a, b);
          case ModelFunction::Min:
            return std::min(a, b);
          case ModelFunction::Pow:
            return std::pow(a, b);
          case ModelFunction::If:
            return a != 0.0 ? b : c;
          case ModelFunction::Abs:
            return std::abs(a);
          case ModelFunction::Sqrt:
            return std::sqrt(a);
          case ModelFunction::Sin:
            return std::sin(a);
          case ModelFunction::Cos:
            return std::cos(a);
          case ModelFunction::Exp:
            return std::exp(a);
          case ModelFunction::Log:
            return std::log(a);
        }
      }
  }
  return 0.0;
}

class ExpressionCompiler
{
  public:
    explicit ExpressionCompiler(const QString & expression)
      : m_expression(expression) {}

    ModelExpression compile()
    {
      const int root = parseTernary();
      skipSpaces();
      if(m_pos != m_expression.size())
        m_ok = false;
      m_result.root = root;
      m_result.valid = m_ok;
      return m_result;
    }

  private:
    int addNode(const ModelExprNode & node)
    {
      m_result.nodes.append(node);
      return m_result.nodes.size() - 1;
    }

    void skipSpaces()
    {
      while(m_pos < m_expression.size() && m_expression.at(m_pos).isSpace())
        ++m_pos;
    }

    QChar peek()
    {
      skipSpaces();
      return m_pos < m_expression.size() ? m_expression.at(m_pos) : QChar();
    }

    bool consume(QChar expected)
    {
      skipSpaces();
      if(m_pos < m_expression.size() && m_expression.at(m_pos) == expected) {
        ++m_pos;
        return true;
      }
      m_ok = false;
      return false;
    }

    int parseTernary()
    {
      const int condition = parseAdd();
      if(peek() == QLatin1Char('?')) {
        ++m_pos;
        const int yes = parseTernary();
        if(!consume(QLatin1Char(':')))
          return condition;
        const int no = parseTernary();
        ModelExprNode node;
        node.kind = ModelExprNode::Ternary;
        node.a = condition;
        node.b = yes;
        node.c = no;
        return addNode(node);
      }
      return condition;
    }

    int parseAdd()
    {
      int left = parseMul();
      while(m_ok) {
        const QChar op = peek();
        if(op != QLatin1Char('+') && op != QLatin1Char('-'))
          break;
        ++m_pos;
        const int right = parseMul();
        ModelExprNode node;
        node.kind = op == QLatin1Char('+') ? ModelExprNode::Add : ModelExprNode::Sub;
        node.a = left;
        node.b = right;
        left = addNode(node);
      }
      return left;
    }

    int parseMul()
    {
      int left = parseUnary();
      while(m_ok) {
        const QChar op = peek();
        if(op != QLatin1Char('*') && op != QLatin1Char('/'))
          break;
        ++m_pos;
        const int right = parseUnary();
        ModelExprNode node;
        node.kind = op == QLatin1Char('*') ? ModelExprNode::Mul : ModelExprNode::Div;
        node.a = left;
        node.b = right;
        left = addNode(node);
      }
      return left;
    }

    int parseUnary()
    {
      const QChar op = peek();
      if(op == QLatin1Char('+')) {
        ++m_pos;
        return parseUnary();
      }
      if(op == QLatin1Char('-')) {
        ++m_pos;
        const int child = parseUnary();
        ModelExprNode node;
        node.kind = ModelExprNode::Neg;
        node.a = child;
        return addNode(node);
      }
      return parsePower();
    }

    int parsePower()
    {
      const int base = parsePrimary();
      if(peek() == QLatin1Char('^')) {
        ++m_pos;
        const int exponent = parseUnary();
        ModelExprNode node;
        node.kind = ModelExprNode::Pow;
        node.a = base;
        node.b = exponent;
        return addNode(node);
      }
      return base;
    }

    int parseNumber()
    {
      skipSpaces();
      const int start = m_pos;
      while(m_pos < m_expression.size()
            && (m_expression.at(m_pos).isDigit() || m_expression.at(m_pos) == QLatin1Char('.')))
        ++m_pos;
      if(m_pos < m_expression.size()
         && (m_expression.at(m_pos) == QLatin1Char('e')
             || m_expression.at(m_pos) == QLatin1Char('E'))) {
        ++m_pos;
        if(m_pos < m_expression.size()
           && (m_expression.at(m_pos) == QLatin1Char('+')
               || m_expression.at(m_pos) == QLatin1Char('-')))
          ++m_pos;
        while(m_pos < m_expression.size() && m_expression.at(m_pos).isDigit())
          ++m_pos;
      }
      bool ok = false;
      const double value = m_expression.mid(start, m_pos - start).toDouble(&ok);
      if(!ok)
        m_ok = false;
      ModelExprNode node;
      node.kind = ModelExprNode::Constant;
      node.constant = value;
      return addNode(node);
    }

    int parsePrimary()
    {
      const QChar ch = peek();
      if(ch.isNull()) {
        m_ok = false;
        return -1;
      }
      if(ch == QLatin1Char('(')) {
        ++m_pos;
        const int value = parseTernary();
        consume(QLatin1Char(')'));
        return value;
      }
      if(ch.isDigit() || ch == QLatin1Char('.'))
        return parseNumber();
      if(ch.isLetter() || ch == QLatin1Char('_')) {
        const int start = m_pos;
        while(m_pos < m_expression.size()
              && (m_expression.at(m_pos).isLetterOrNumber()
                  || m_expression.at(m_pos) == QLatin1Char('_')))
          ++m_pos;
        const QString name = m_expression.mid(start, m_pos - start);
        if(peek() == QLatin1Char('('))
          return parseFunction(name);
        return variableNode(name);
      }
      m_ok = false;
      return -1;
    }

    int parseFunction(const QString & name)
    {
      consume(QLatin1Char('('));
      QVector<int> args;
      if(peek() != QLatin1Char(')')) {
        for(;;) {
          args.append(parseTernary());
          if(peek() == QLatin1Char(',')) {
            ++m_pos;
            continue;
          }
          break;
        }
      }
      consume(QLatin1Char(')'));
      if(!m_ok)
        return -1;
      int function = -1;
      int expected = 0;
      if(name == QLatin1String("max")) {
        function = int(ModelFunction::Max);
        expected = 2;
      }
      else if(name == QLatin1String("min")) {
        function = int(ModelFunction::Min);
        expected = 2;
      }
      else if(name == QLatin1String("pow")) {
        function = int(ModelFunction::Pow);
        expected = 2;
      }
      else if(name == QLatin1String("if")) {
        function = int(ModelFunction::If);
        expected = 3;
      }
      else if(name == QLatin1String("abs")) {
        function = int(ModelFunction::Abs);
        expected = 1;
      }
      else if(name == QLatin1String("sqrt")) {
        function = int(ModelFunction::Sqrt);
        expected = 1;
      }
      else if(name == QLatin1String("sin")) {
        function = int(ModelFunction::Sin);
        expected = 1;
      }
      else if(name == QLatin1String("cos")) {
        function = int(ModelFunction::Cos);
        expected = 1;
      }
      else if(name == QLatin1String("exp")) {
        function = int(ModelFunction::Exp);
        expected = 1;
      }
      else if(name == QLatin1String("log")) {
        function = int(ModelFunction::Log);
        expected = 1;
      }
      if(function < 0 || args.size() != expected) {
        m_ok = false;
        return -1;
      }
      ModelExprNode node;
      node.kind = ModelExprNode::Function;
      node.function = function;
      node.a = args.value(0, -1);
      node.b = args.value(1, -1);
      node.c = args.value(2, -1);
      return addNode(node);
    }

    int variableNode(const QString & name)
    {
      int variable = -1;
      if(name == QLatin1String("value")) variable = int(ModelVariable::Value);
      else if(name == QLatin1String("closed")) variable = int(ModelVariable::Closed);
      else if(name == QLatin1String("source")) variable = int(ModelVariable::Source);
      else if(name == QLatin1String("capV")) variable = int(ModelVariable::CapV);
      else if(name == QLatin1String("indI")) variable = int(ModelVariable::IndI);
      else if(name == QLatin1String("h")) variable = int(ModelVariable::H);
      else if(name == QLatin1String("omega")) variable = int(ModelVariable::Omega);
      else if(name == QLatin1String("t")) variable = int(ModelVariable::T);
      else if(name == QLatin1String("switchOn")) variable = int(ModelVariable::SwitchOn);
      else if(name == QLatin1String("switchOff")) variable = int(ModelVariable::SwitchOff);
      else if(name == QLatin1String("pi")) variable = int(ModelVariable::Pi);
      if(variable < 0) {
        m_ok = false;
        return -1;
      }
      ModelExprNode node;
      node.kind = ModelExprNode::Variable;
      node.variable = variable;
      return addNode(node);
    }

    const QString & m_expression;
    ModelExpression m_result;
    int m_pos = 0;
    bool m_ok = true;
};

bool compileModelExpression(const QString & text, ModelExpression * expression)
{
  ExpressionCompiler compiler(text);
  *expression = compiler.compile();
  return expression->valid;
}

} // namespace

double ModelExpression::evaluate(const ModelEvalContext & context) const
{
  return valid ? evaluateNode(nodes, root, context) : 0.0;
}

const Model * modelForName(const QString & name)
{
  loadModels();
  const auto it = models().constFind(name);
  return it == models().constEnd() ? nullptr : &it.value();
}

const Model * modelForComponent(const Component & component)
{
  const QString name = componentModelName(component);
  return name.isEmpty() ? nullptr : modelForName(name);
}

double evaluateModelExpression(const QString & expression, const ModelEvalContext & context,
                               bool * ok)
{
  ModelExpression compiled;
  if(!compileModelExpression(expression, &compiled)) {
    if(ok)
      *ok = false;
    return 0.0;
  }
  if(ok)
    *ok = true;
  return compiled.evaluate(context);
}

} // namespace csm
