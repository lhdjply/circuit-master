#include "ui/PropertyPanel.h"
#include "core/ComponentLibrary.h"
#include "core/Language.h"

#include "ui/Theme.h"

#include "core/Units.h"
#include "ui/AnnotationItem.h"
#include "ui/ComponentItem.h"
#include "ui/SchematicScene.h"

#include <QCheckBox>
#include <QCoreApplication>
#include "ui/ColorDialog.h"
#include <QFontComboBox>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QComboBox>

#include <cmath>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QJsonArray>
#include <QJsonObject>
#include <QStackedWidget>
#include <QString>
#include <QStringList>
#include <QVBoxLayout>

namespace csm
{

PropertyPanel::PropertyPanel(QWidget * parent)
  : QWidget(parent)
{
  buildUi();
  m_placeholder->setVisible(true);
  m_stack->setVisible(false);
}

namespace
{

QString panelTitle(const Component & c)
{
  if(c.type == ComponentType::NetLabel)
    return typeName(c.type);
  const QString type = c.customName.isEmpty() ? typeName(c) : c.customName;
  return QStringLiteral("%1  ·  %2").arg(type, c.text("refdes"));
}

QString waveformTag(Waveform waveform)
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

QString functionTag(SourceFunction function)
{
  switch(function) {
    case SourceFunction::Constant:
      return QStringLiteral("DC");
    case SourceFunction::Sine:
      return QStringLiteral("SIN");
    case SourceFunction::Pulse:
      return QStringLiteral("PULSE");
  }
  return QStringLiteral("DC");
}

QString transformerKindTag(TransformerKind kind)
{
  return kind == TransformerKind::PrimaryAuxSecondary
         ? QStringLiteral("primary-aux-secondary") : QStringLiteral("single");
}

QJsonValue conditionValue(const Component & component, const QString & key, bool * ok)
{
  *ok = true;
  if(key == QLatin1String("function"))
    return functionTag(component.enumRef<SourceFunction>("function"));
  if(key == QLatin1String("waveform"))
    return waveformTag(component.enumRef<Waveform>("waveform"));
  if(key == QLatin1String("transformerKind"))
    return transformerKindTag(component.enumRef<TransformerKind>("transformerKind"));
  if(key == QLatin1String("type"))
    return componentTypeTag(component.type);
  if(key == QLatin1String("opampPowerPins"))
    return component.flag("opampPowerPins");
  if(key == QLatin1String("polarized"))
    return component.flag("polarized");
  if(key == QLatin1String("closed"))
    return component.flag("closed");
  if(key == QLatin1String("normallyClosed"))
    return component.flag("normallyClosed");
  if(key == QLatin1String("multimeterMode"))
    return int(component.enumRef<MultimeterMode>("multimeterMode"));
  if(key == QLatin1String("gateKind"))
    return int(component.enumRef<GateKind>("gateKind"));
  *ok = false;
  return QJsonValue();
}

bool propertyConditionMatches(const Component & component, const QJsonObject & condition)
{
  for(auto it = condition.begin(); it != condition.end(); ++it) {
    bool ok = false;
    const QJsonValue actual = conditionValue(component, it.key(), &ok);
    if(!ok)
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

QString fieldText(const QJsonObject & descriptor, const QString & key)
{
  const QString text = descriptor.value(key).toString();
  if(key == QLatin1String("placeholder")
     && !descriptor.value(QStringLiteral("translatePlaceholder")).toBool(true))
    return text;
  if(!descriptor.value(QStringLiteral("translate")).toBool(true))
    return text;
  return QCoreApplication::translate("csm", text.toUtf8().constData());
}

UnitKind unitKindForName(const QString & unit)
{
  if(unit == QLatin1String("ohm")) return UnitKind::Ohm;
  if(unit == QLatin1String("farad")) return UnitKind::Farad;
  if(unit == QLatin1String("henry")) return UnitKind::Henry;
  if(unit == QLatin1String("volt")) return UnitKind::Volt;
  if(unit == QLatin1String("ampere")) return UnitKind::Ampere;
  if(unit == QLatin1String("hertz")) return UnitKind::Hertz;
  if(unit == QLatin1String("second")) return UnitKind::Second;
  return UnitKind::None;
}

QString unitSuffixForName(const QString & unit)
{
  if(unit == QLatin1String("degree"))
    return QStringLiteral("°");
  return unitSymbol(unitKindForName(unit));
}

QString formatFieldNumber(const QJsonObject & descriptor, double stored)
{
  const double scale = descriptor.value(QStringLiteral("scale")).toDouble(1.0);
  const double display = stored * scale;
  const int precision = descriptor.value(QStringLiteral("precision")).toInt(6);
  if(descriptor.value(QStringLiteral("format")).toString() == QLatin1String("number"))
    return QString::number(display, 'g', precision);
  const QString unit = descriptor.value(QStringLiteral("unit")).toString();
  return formatEng(display, unitSuffixForName(unit), precision);
}

QString turnsRatioText(const Component & component)
{
  const double n1 = component.number("turnsPrimary") > 0.0 ? component.number("turnsPrimary") : 1.0;
  const double n2 = n1 * component.number("auxRatio");
  const double n3 = n1 * component.number("value");
  if(component.enumRef<TransformerKind>("transformerKind") == TransformerKind::PrimaryAuxSecondary)
    return QStringLiteral("%1:%2:%3").arg(n1, 0, 'g', 4).arg(n2, 0, 'g', 4)
           .arg(n3, 0, 'g', 4);
  return QStringLiteral("%1:%2").arg(n1, 0, 'g', 4).arg(n3, 0, 'g', 4);
}

QJsonValue componentTargetValue(const Component & component, const QJsonObject & descriptor,
                                bool * ok)
{
  *ok = true;
  const QString type = descriptor.value(QStringLiteral("type")).toString();
  const QString target = descriptor.value(QStringLiteral("target")).toString();
  if(target == QLatin1String("turnsRatio"))
    return turnsRatioText(component);
  if(type == QLatin1String("number"))
    return component.number(target);
  if(type == QLatin1String("bool"))
    return component.flag(target);
  if(type == QLatin1String("enum"))
    return component.integer(target);
  if(type == QLatin1String("string"))
    return component.text(target);
  *ok = false;
  return QJsonValue();
}

void setComponentTargetValue(Component & component, const QJsonObject & descriptor,
                             const QJsonValue & value)
{
  const QString type = descriptor.value(QStringLiteral("type")).toString();
  const QString target = descriptor.value(QStringLiteral("target")).toString();
  if(type == QLatin1String("number"))
    component.number(target) = value.toDouble();
  else if(type == QLatin1String("bool"))
    component.flag(target) = value.toBool();
  else if(type == QLatin1String("enum"))
    component.integer(target) = value.toInt();
  else if(type == QLatin1String("string"))
    component.text(target) = value.toString();
}

bool setTurnsRatio(Component & component, const QString & text, QString * error)
{
  const QStringList parts = text.trimmed().split(QLatin1Char(':'));
  if(parts.size() < 2 || parts.size() > 3) {
    if(error)
      *error = CSM_TR("Enter N1:N2 or N1:N2:N3");
    return false;
  }
  QVector<double> turns;
  for(const QString & part : parts) {
    bool ok = false;
    QString reason;
    const double value = parseQuantity(part, UnitKind::None, &ok, &reason);
    if(!ok || value <= 0.0) {
      if(error)
        *error = CSM_TR("The turns ratio must be positive");
      return false;
    }
    turns.append(value);
  }
  const double n1 = turns.first();
  component.number("turnsPrimary") = n1;
  if(turns.size() == 3) {
    component.number("auxRatio") = turns.at(1) / n1;
    component.number("value") = turns.at(2) / n1;
  }
  else {
    component.number("auxRatio") = 1.0;
    component.number("value") = turns.at(1) / n1;
  }
  return true;
}

QJsonArray fieldsForComponent(const Component & component)
{
  QJsonArray fields = componentFields(component);
  if(!fields.isEmpty())
    return fields;
  if(component.type == ComponentType::Ground) {
    return QJsonArray{
      QJsonObject{{QStringLiteral("key"), QStringLiteral("refdes")},
        {QStringLiteral("label"), QStringLiteral("Designator")},
        {QStringLiteral("type"), QStringLiteral("string")},
        {QStringLiteral("target"), QStringLiteral("refdes")}},
      QJsonObject{{QStringLiteral("key"), QStringLiteral("groundKind")},
        {QStringLiteral("label"), QStringLiteral("Ground type")},
        {QStringLiteral("type"), QStringLiteral("enum")},
        {QStringLiteral("target"), QStringLiteral("groundKind")}}
    };
  }
  if(component.type == ComponentType::NetLabel) {
    return QJsonArray{
      QJsonObject{{QStringLiteral("key"), QStringLiteral("netLabel")},
        {QStringLiteral("label"), QStringLiteral("Net name")},
        {QStringLiteral("placeholder"), QStringLiteral("e.g. VCC / GND_D / OUT")},
        {QStringLiteral("type"), QStringLiteral("string")},
        {QStringLiteral("target"), QStringLiteral("netLabel")}}
    };
  }
  return fields;
}

QJsonObject fieldDescriptorFor(const Component & component, const QString & key)
{
  for(const QJsonValue & value : fieldsForComponent(component)) {
    const QJsonObject descriptor = value.toObject();
    if(descriptor.value(QStringLiteral("key")).toString() != key)
      continue;
    if(descriptor.contains(QStringLiteral("when"))
       && !propertyConditionMatches(component,
                                    descriptor.value(QStringLiteral("when")).toObject()))
      continue;
    if(descriptor.contains(QStringLiteral("whenNot"))
       && propertyConditionMatches(component,
                                   descriptor.value(QStringLiteral("whenNot")).toObject()))
      continue;
    return descriptor;
  }
  return QJsonObject();
}

QLineEdit * makeEdit(const QString & placeholder = QString())
{
  auto * edit = new QLineEdit;
  edit->setPlaceholderText(placeholder);
  edit->setClearButtonEnabled(false);
  return edit;
}

/// 给「颜色…」按钮画一小块色块当图标：文字前面就是那块颜色本身。
/// 不用 stylesheet 的 border-left —— 那个在按钮上时有时无，色块图标稳。
QIcon colorSwatchIcon(const QColor & color)
{
  const int side = 14;
  QPixmap pix(side * 2, side * 2);
  pix.setDevicePixelRatio(2.0);          // 高分屏上也清楚
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.setPen(QPen(Theme::border(), 1.0));
  painter.setBrush(color);
  painter.drawRoundedRect(QRectF(0.5, 0.5, side - 1.0, side - 1.0), 2.5, 2.5);
  painter.end();
  return QIcon(pix);
}

} // namespace

void PropertyPanel::buildUi()
{
  auto * root = new QVBoxLayout(this);
  root->setContentsMargins(16, 16, 16, 16);
  root->setSpacing(10);

  // 表单标签统一用次级墨色；标题 / 空态等有自己的样式，会覆盖这一条。
  Theme::styleWidget(this, [] {
    return QStringLiteral("PropertyPanel { background:transparent; }"
                          "QLabel { color:%1; font-size:12px; }")
           .arg(Theme::textSecondary().name());
  });

  // 空态提示**不放进 QStackedWidget**：stack 的 sizeHint 取所有页里最大的，
  // 放进去会被表单页一起撑到上千像素高 —— 提示文字被顶到很下面，
  // 右边还多出一条滚动条。单独摆一个标签，没选中元件时它才是这一页的全部内容，
  // 于是面板只需要文字那么高，滚动区域再把它拉到视口大小，文字正好居中。
  m_placeholder = new QLabel(CSM_TR("Select a part on the schematic\nto edit its parameters"), this);
  m_placeholder->setObjectName(QStringLiteral("inspectorEmpty"));
  m_placeholder->setAlignment(Qt::AlignCenter);
  Theme::styleWidget(m_placeholder, [] {
    return QStringLiteral(
             "QLabel#inspectorEmpty { color:%1; font-size:12px; background:transparent;"
             " border:none; padding:0px; }")
           .arg(Theme::textMuted().name());
  });
  m_placeholder->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);
  root->addWidget(m_placeholder, 1, Qt::AlignCenter);

  m_stack = new QStackedWidget(this);

  auto * page = new QWidget(this);
  auto * pageLayout = new QVBoxLayout(page);
  pageLayout->setContentsMargins(0, 0, 0, 0);
  pageLayout->setSpacing(10);

  m_title = new QLabel(page);
  Theme::styleWidget(m_title, [] { return QStringLiteral("font-size:18px; font-weight:600; color:%1;").arg(Theme::textPrimary().name()); });
  pageLayout->addWidget(m_title);

  m_subtitle = new QLabel(page);
  Theme::styleWidget(m_subtitle, [] { return QStringLiteral("color:%1; font-size:11px;").arg(Theme::textMuted().name()); });
  pageLayout->addWidget(m_subtitle);

  auto * divider = new QFrame(page);
  divider->setFrameShape(QFrame::HLine);
  divider->setFixedHeight(1);
  Theme::styleWidget(divider, [] {
    return QStringLiteral("background:%1; border:none;").arg(Theme::border().name());
  });
  pageLayout->addWidget(divider);

  m_form = new QFormLayout();
  m_form->setLabelAlignment(Qt::AlignLeft);
  m_form->setFormAlignment(Qt::AlignTop);
  m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  m_form->setHorizontalSpacing(12);
  m_form->setVerticalSpacing(10);

  QJsonObject fieldDefinitions = componentFieldDefinitions();
  if(!fieldDefinitions.contains(QStringLiteral("netLabel"))) {
    fieldDefinitions.insert(QStringLiteral("netLabel"),
                            QJsonObject{{QStringLiteral("key"), QStringLiteral("netLabel")},
                                        {QStringLiteral("type"), QStringLiteral("string")},
                                        {QStringLiteral("label"), QStringLiteral("Net name")}});
  }
  for(const QString & key : fieldDefinitions.keys()) {
    if(!fieldDefinitions.contains(key))
      continue;
    const QJsonObject descriptor = fieldDefinitions.value(key).toObject();
    const QString type = descriptor.value(QStringLiteral("type")).toString();
    QWidget * widget = nullptr;
    if(type == QLatin1String("bool")) {
      widget = new QCheckBox(page);
    }
    else if(type == QLatin1String("enum")) {
      auto * combo = new QComboBox(page);
      for(const QJsonValue & optionValue : descriptor.value(QStringLiteral("options")).toArray()) {
        const QJsonObject option = optionValue.toObject();
        combo->addItem(fieldText(option, QStringLiteral("label")),
                       option.value(QStringLiteral("value")).toInt());
      }
      combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
      combo->setMinimumContentsLength(8);
      widget = combo;
    }
    else {
      widget = makeEdit();
    }
    QString objectName;
    if(key == QLatin1String("meterMode"))
      objectName = QStringLiteral("multimeterModeCombo");
    else if(type == QLatin1String("enum"))
      objectName = key + QStringLiteral("Combo");
    else if(type == QLatin1String("bool"))
      objectName = key + QStringLiteral("Check");
    else
      objectName = key + QStringLiteral("Edit");
    widget->setObjectName(objectName);
    m_fieldWidgets.insert(key, widget);
    auto * label = new QLabel(page);
    m_fieldLabels.insert(key, label);
  }

  pageLayout->addLayout(m_form);
  pageLayout->addStretch(1);

  auto * hint = new QLabel(
    CSM_TR("Tip: values may carry units (10kΩ, 4.7µF, 10mH, 5V, 1mA); "
           "without a unit the component default applies."),
    page);
  hint->setWordWrap(true);
  Theme::styleWidget(hint, [] { return QStringLiteral("color:%1; font-size:11px;").arg(Theme::textMuted().name()); });
  pageLayout->addWidget(hint);

  m_stack->addWidget(page);

  // ---- 第二页：图形标注（矩形框 / 直线 / 圆形）的外观 ----
  m_annotPage = new QWidget(this);
  auto * annotLayout = new QVBoxLayout(m_annotPage);
  annotLayout->setContentsMargins(10, 10, 10, 10);
  annotLayout->setSpacing(8);

  auto * annotTitle = new QLabel(CSM_TR("Shape"), m_annotPage);
  Theme::styleWidget(annotTitle, [] {
    return QStringLiteral("font-weight:600; color:%1;").arg(Theme::textPrimary().name());
  });
  annotLayout->addWidget(annotTitle);

  auto * annotForm = new QFormLayout;
  annotForm->setContentsMargins(0, 0, 0, 0);
  annotForm->setSpacing(8);
  annotForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

  m_annotWidth = new QLineEdit(m_annotPage);
  m_annotWidth->setToolTip(CSM_TR("Stroke width, in canvas units (0.5 to 20)"));
  annotForm->addRow(CSM_TR("Width"), m_annotWidth);

  m_annotStroke = new QPushButton(m_annotPage);
  m_annotStroke->setToolTip(CSM_TR("Stroke colour"));
  annotForm->addRow(CSM_TR("Colour"), m_annotStroke);

  m_annotFill = new QCheckBox(CSM_TR("Filled"), m_annotPage);
  annotForm->addRow(CSM_TR("Fill"), m_annotFill);

  m_annotFillColor = new QPushButton(m_annotPage);
  m_annotFillColor->setToolTip(CSM_TR("Fill colour"));
  annotForm->addRow(CSM_TR("Fill colour"), m_annotFillColor);

  annotLayout->addLayout(annotForm);
  annotLayout->addStretch(1);
  m_stack->addWidget(m_annotPage);

  // ---- 第三页：文本框的字体与颜色 ----
  m_textPage = new QWidget(this);
  auto * textLayout = new QVBoxLayout(m_textPage);
  textLayout->setContentsMargins(10, 10, 10, 10);
  textLayout->setSpacing(8);

  auto * textTitle = new QLabel(CSM_TR("Text box"), m_textPage);
  Theme::styleWidget(textTitle, [] {
    return QStringLiteral("font-weight:600; color:%1;").arg(Theme::textPrimary().name());
  });
  textLayout->addWidget(textTitle);

  auto * textForm = new QFormLayout;
  textForm->setContentsMargins(0, 0, 0, 0);
  textForm->setSpacing(8);
  textForm->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

  m_textFont = new QFontComboBox(m_textPage);
  // 只能从列表里选，别让它变成可以随手打字的编辑框
  m_textFont->setEditable(false);
  // 字体名可能很长（"Noto Sans CJK SC" 之类），限宽免得把面板顶宽
  m_textFont->setMaximumWidth(150);
  m_textFont->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  m_textFont->setMinimumContentsLength(8);
  textForm->addRow(CSM_TR("Font"), m_textFont);

  m_textSize = new QLineEdit(m_textPage);
  m_textSize->setToolTip(CSM_TR("Point size (4 to 200)"));
  textForm->addRow(CSM_TR("Size"), m_textSize);

  m_textColor = new QPushButton(m_textPage);
  m_textColor->setToolTip(CSM_TR("Text colour"));
  textForm->addRow(CSM_TR("Colour"), m_textColor);

  textLayout->addLayout(textForm);
  textLayout->addStretch(1);
  m_stack->addWidget(m_textPage);

  root->addWidget(m_stack, 1);

  // ---- 文本框页 ----
  connect(m_textFont, &QFontComboBox::currentFontChanged, this, [this](const QFont & f) {
    if(!m_text || m_updating)
      return;
    m_text->applyStyle(f.family(), m_text->font().pointSizeF(),
                       m_text->defaultTextColor().name());
    emit changed();
  });
  connect(m_textSize, &QLineEdit::editingFinished, this, &PropertyPanel::applyTextStyle);
  connect(m_textColor, &QPushButton::clicked, this, [this] {
    if(!m_text)
      return;
    const QColor picked = ColorDialog::pick(m_text->defaultTextColor(),
                                            CSM_TR("Text colour"), this);
    if(!picked.isValid())
      return;
    m_text->applyStyle(m_text->font().family(), m_text->font().pointSizeF(), picked.name());
    refreshFromText();
    emit changed();
  });

  // ---- 标注页 ----
  connect(m_annotWidth, &QLineEdit::editingFinished, this, &PropertyPanel::applyAnnotationStyle);
  connect(m_annotStroke, &QPushButton::clicked, this, [this] {
    if(!m_annot)
      return;
    const ShapeNote note = m_annot->note();
    const QColor initial(note.stroke.isEmpty() ? Theme::symbol().name() : note.stroke);
    const QColor picked = ColorDialog::pick(initial, CSM_TR("Stroke colour"), this);
    if(!picked.isValid())
      return;
    m_annot->applyStyle(note.penWidth, picked.name(), note.filled, note.fill);
    refreshFromAnnotation();
    emit changed();
  });
  connect(m_annotFill, &QCheckBox::toggled, this, [this](bool on) {
    if(!m_annot || m_updating)
      return;
    const ShapeNote note = m_annot->note();
    m_annot->applyStyle(note.penWidth, note.stroke, on, note.fill);
    m_annotFillColor->setEnabled(on);
    emit changed();
  });
  connect(m_annotFillColor, &QPushButton::clicked, this, [this] {
    if(!m_annot)
      return;
    const ShapeNote note = m_annot->note();
    const QColor initial(note.fill.isEmpty() ? QStringLiteral("#dbeafe") : note.fill);
    const QColor picked = ColorDialog::pick(initial, CSM_TR("Fill colour"), this);
    if(!picked.isValid())
      return;
    m_annot->applyStyle(note.penWidth, note.stroke, note.filled, picked.name());
    refreshFromAnnotation();
    emit changed();
  });

  for(auto it = m_fieldWidgets.constBegin(); it != m_fieldWidgets.constEnd(); ++it) {
    const QString key = it.key();
    QWidget * widget = it.value();
    if(auto * edit = qobject_cast<QLineEdit *>(widget)) {
      connect(edit, &QLineEdit::editingFinished, this, [this, key] { applyField(key); });
    }
    else if(auto * check = qobject_cast<QCheckBox *>(widget)) {
      connect(check, &QCheckBox::toggled, this, [this, key] { applyField(key); });
    }
    else if(auto * combo = qobject_cast<QComboBox *>(widget)) {
      connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
              [this, key](int) { applyField(key); });
    }
  }
}

void PropertyPanel::setComponent(ComponentItem * item)
{
  m_item = item;
  if(!item) {
    m_annot = nullptr;
    m_text = nullptr;
  }
  // 没选中：只显示空态提示；选中了：隐藏提示、显示表单页
  m_placeholder->setVisible(!item);
  m_stack->setVisible(item != nullptr);
  if(!item)
    return;
  m_stack->setCurrentIndex(0);
  m_annotPage->setVisible(false);
  if(m_textPage)
    m_textPage->setVisible(false);
  rebuildFieldRows(fieldsForComponent(item->component()));
  refreshFromItem();
  updateVisibility();
}

void PropertyPanel::setAnnotation(ShapeItem * item)
{
  m_annot = item;
  m_item = nullptr;
  m_placeholder->setVisible(item == nullptr);
  m_stack->setVisible(item != nullptr);
  if(!item)
    return;
  m_stack->setCurrentIndex(1);
  m_annotPage->setVisible(true);
  m_textPage->setVisible(false);
  refreshFromAnnotation();
}

void PropertyPanel::setTextAnnotation(TextItem * item)
{
  m_text = item;
  m_item = nullptr;
  m_annot = nullptr;
  m_placeholder->setVisible(item == nullptr);
  m_stack->setVisible(item != nullptr);
  if(!item)
    return;
  m_stack->setCurrentIndex(2);
  m_textPage->setVisible(true);
  refreshFromText();
}

void PropertyPanel::refreshFromText()
{
  if(!m_text)
    return;
  m_updating = true;
  const QFont f = m_text->font();
  m_textFont->setCurrentFont(f);
  m_textSize->setText(QString::number(f.pointSizeF(), 'g', 3));
  const QString color = m_text->defaultTextColor().name();
  m_textColor->setText(color + QStringLiteral(" …"));
  m_textColor->setIcon(colorSwatchIcon(QColor(color)));
  m_textColor->setIconSize(QSize(14, 14));
  m_textColor->setStyleSheet(QStringLiteral("text-align:left; padding-left:6px;"));
  m_updating = false;
}

void PropertyPanel::applyTextStyle()
{
  if(!m_text)
    return;
  QString reason;
  bool ok = false;
  const double size = parseQuantity(m_textSize->text(), UnitKind::None, &ok, &reason);
  if(!ok || size < 4.0 || size > 200.0) {
    markInvalid(m_textSize, CSM_TR("Size must be between 4 and 200"));
    return;
  }
  markValid(m_textSize);
  m_text->applyStyle(m_textFont->currentFont().family(), size,
                     m_text->defaultTextColor().name());
  emit changed();
}

void PropertyPanel::refreshFromAnnotation()
{
  if(!m_annot)
    return;
  m_updating = true;
  const ShapeNote note = m_annot->note();
  m_annotWidth->setText(QString::number(note.penWidth, 'g', 3));
  const QString stroke = note.stroke.isEmpty() ? Theme::symbol().name() : note.stroke;
  m_annotStroke->setText(stroke + QStringLiteral(" …"));
  m_annotStroke->setIcon(colorSwatchIcon(QColor(stroke)));
  m_annotStroke->setIconSize(QSize(14, 14));
  m_annotStroke->setStyleSheet(QStringLiteral("text-align:left; padding-left:6px;"));
  const bool canFill = note.kind != ShapeNote::Kind::Line;
  m_annotFill->setVisible(canFill);
  m_annotFill->setChecked(note.filled);
  const QString fill = note.fill.isEmpty() ? QStringLiteral("#dbeafe") : note.fill;
  m_annotFillColor->setText(fill + QStringLiteral(" …"));
  m_annotFillColor->setIcon(colorSwatchIcon(QColor(fill)));
  m_annotFillColor->setIconSize(QSize(14, 14));
  m_annotFillColor->setStyleSheet(QStringLiteral("text-align:left; padding-left:6px;"));
  m_annotFillColor->setEnabled(canFill && note.filled);
  m_updating = false;
}

void PropertyPanel::applyAnnotationStyle()
{
  if(!m_annot || m_updating)
    return;
  QString reason;
  bool ok = false;
  const double width = parseQuantity(m_annotWidth->text(), UnitKind::None, &ok, &reason);
  if(!ok || width < 0.5 || width > 20.0) {
    markInvalid(m_annotWidth, CSM_TR("Width must be between 0.5 and 20"));
    return;
  }
  markValid(m_annotWidth);
  const ShapeNote note = m_annot->note();
  m_annot->applyStyle(width, note.stroke, m_annotFill->isChecked(), note.fill);
  emit changed();
}

void PropertyPanel::refreshFromItem()
{
  if(!m_item)
    return;

  m_updating = true;
  const Component & c = m_item->component();
  m_title->setText(panelTitle(c));

  for(const QJsonValue & value : fieldsForComponent(c)) {
    const QJsonObject descriptor = value.toObject();
    const QString key = descriptor.value(QStringLiteral("key")).toString();
    QWidget * widget = fieldWidget(key);
    if(!widget)
      continue;
    const QString type = descriptor.value(QStringLiteral("type")).toString();
    const QString target = descriptor.value(QStringLiteral("target")).toString();
    bool ok = false;
    const QJsonValue targetValue = componentTargetValue(c, descriptor, &ok);
    if(!ok)
      continue;
    if(type == QLatin1String("number")) {
      if(auto * edit = qobject_cast<QLineEdit *>(widget)) {
        edit->setText(formatFieldNumber(descriptor, targetValue.toDouble()));
        edit->setStyleSheet(QString());
      }
    }
    else if(type == QLatin1String("string")) {
      if(auto * edit = qobject_cast<QLineEdit *>(widget)) {
        edit->setText(targetValue.toString());
        edit->setStyleSheet(QString());
      }
    }
    else if(type == QLatin1String("bool")) {
      if(auto * check = qobject_cast<QCheckBox *>(widget))
        check->setChecked(targetValue.toBool());
    }
    else if(type == QLatin1String("enum")) {
      if(auto * combo = qobject_cast<QComboBox *>(widget))
        combo->setCurrentIndex(combo->findData(targetValue.toInt()));
    }
  }

  m_updating = false;
  updateSubtitle();
}

void PropertyPanel::rebuildFieldRows(const QJsonArray & fields)
{
  while(m_form->rowCount() > 0)
    m_form->takeRow(0);
  // takeRow 会把控件从布局里摘掉；它们仍要被 findChild 找到，
  // 所以显式放回表单页，不能留在没有父级的游离状态。
  QWidget * page = m_form->parentWidget();
  for(QWidget * widget : m_fieldWidgets)
    widget->setParent(page);
  for(QLabel * label : m_fieldLabels)
    label->setParent(page);
  m_currentFieldKeys.clear();
  for(const QJsonValue & value : fields) {
    const QString key = value.toObject().value(QStringLiteral("key")).toString();
    if(key.isEmpty() || m_currentFieldKeys.contains(key))
      continue;
    QWidget * widget = m_fieldWidgets.value(key);
    QLabel * label = m_fieldLabels.value(key);
    if(!widget || !label)
      continue;
    m_form->addRow(label, widget);
    m_currentFieldKeys.insert(key);
  }
  for(auto it = m_fieldWidgets.constBegin(); it != m_fieldWidgets.constEnd(); ++it) {
    if(m_currentFieldKeys.contains(it.key()))
      continue;
    it.value()->hide();
    if(QLabel * label = m_fieldLabels.value(it.key()))
      label->hide();
  }
}

QWidget * PropertyPanel::fieldWidget(const QString & key) const
{
  return m_fieldWidgets.value(key);
}

void PropertyPanel::updateVisibility()
{
  if(!m_item)
    return;
  const Component c = m_item->component();
  for(auto it = m_fieldWidgets.constBegin(); it != m_fieldWidgets.constEnd(); ++it) {
    if(m_currentFieldKeys.contains(it.key())) {
      m_form->setRowVisible(it.value(), false);
    }
    else {
      it.value()->hide();
      if(QLabel * label = m_fieldLabels.value(it.key()))
        label->hide();
    }
  }

  const QJsonArray fields = fieldsForComponent(c);

  for(const QJsonValue & value : fields) {
    const QJsonObject descriptor = value.toObject();
    if(descriptor.contains(QStringLiteral("when"))
       && !propertyConditionMatches(c, descriptor.value(QStringLiteral("when")).toObject()))
      continue;
    if(descriptor.contains(QStringLiteral("whenNot"))
       && propertyConditionMatches(c, descriptor.value(QStringLiteral("whenNot")).toObject()))
      continue;
    const QString key = descriptor.value(QStringLiteral("key")).toString();
    QWidget * widget = fieldWidget(key);
    if(!widget)
      continue;
    m_form->setRowVisible(widget, true);
    if(auto * label = qobject_cast<QLabel *>(m_form->labelForField(widget))) {
      label->setText(fieldText(descriptor, QStringLiteral("label")));
    }
    if(descriptor.contains(QStringLiteral("tooltip")))
      widget->setToolTip(fieldText(descriptor, QStringLiteral("tooltip")));
    else
      widget->setToolTip(QString());
    if(auto * edit = qobject_cast<QLineEdit *>(widget)) {
      edit->setPlaceholderText(descriptor.contains(QStringLiteral("placeholder"))
                               ? fieldText(descriptor, QStringLiteral("placeholder"))
                               : QString());
    }
    if(auto * check = qobject_cast<QCheckBox *>(widget)) {
      if(descriptor.contains(QStringLiteral("text")))
        check->setText(fieldText(descriptor, QStringLiteral("text")));
    }
  }


}

void PropertyPanel::updateSubtitle()
{
  if(!m_item)
    return;
  const Component & c = m_item->component();
  m_subtitle->setText(c.displayValue());
}

void PropertyPanel::applyField(const QString & key)
{
  if(!m_item || m_updating)
    return;
  Component c = m_item->component();
  const QJsonObject descriptor = fieldDescriptorFor(c, key);
  if(descriptor.isEmpty())
    return;
  const QString type = descriptor.value(QStringLiteral("type")).toString();
  const QString target = descriptor.value(QStringLiteral("target")).toString();
  QWidget * widget = fieldWidget(key);
  if(!widget)
    return;

  if(type == QLatin1String("string")) {
    auto * edit = qobject_cast<QLineEdit *>(widget);
    if(!edit)
      return;
    const QString text = edit->text().trimmed();
    if(target == QLatin1String("refdes")) {
      if(text.isEmpty()) {
        markInvalid(edit, QString(), false);
        return;
      }
      markValid(edit);
      m_item->setRefdes(text);
      m_title->setText(panelTitle(m_item->component()));
      emit changed();
      return;
    }
    if(target == QLatin1String("netLabel")) {
      if(text.isEmpty()) {
        markInvalid(edit, CSM_TR("The net name cannot be empty"), false);
        return;
      }
      markValid(edit);
      c.text("netLabel") = text;
    }
    else if(target == QLatin1String("turnsRatio")) {
      QString error;
      if(!setTurnsRatio(c, text, &error)) {
        markInvalid(edit, error, false);
        return;
      }
      markValid(edit);
    }
    else {
      setComponentTargetValue(c, descriptor, text);
      markValid(edit);
    }
    m_item->setComponent(c);
    updateSubtitle();
    emit changed();
    refreshFromItem();
    updateVisibility();
    return;
  }

  if(type == QLatin1String("bool")) {
    auto * check = qobject_cast<QCheckBox *>(widget);
    if(!check)
      return;
    const bool on = check->isChecked();
    if(target == QLatin1String("closed")) {
      m_item->setClosed(on);
      updateSubtitle();
      emit changed();
      refreshFromItem();
      updateVisibility();
      return;
    }
    if(target == QLatin1String("normallyClosed")) {
      c.flag("normallyClosed") = on;
      c.flag("closed") = on;
    }
    else if(target == QLatin1String("opampPowerPins")) {
      c.flag("opampPowerPins") = on;
    }
    else {
      setComponentTargetValue(c, descriptor, on);
    }
    m_item->setComponent(c);
    updateSubtitle();
    emit changed();
    refreshFromItem();
    updateVisibility();
    return;
  }

  if(type == QLatin1String("enum")) {
    auto * combo = qobject_cast<QComboBox *>(widget);
    if(!combo)
      return;
    setComponentTargetValue(c, descriptor, combo->currentData().toInt());
    m_item->setComponent(c);
    updateSubtitle();
    emit changed();
    refreshFromItem();
    updateVisibility();
    return;
  }

  if(type != QLatin1String("number"))
    return;
  auto * edit = qobject_cast<QLineEdit *>(widget);
  if(!edit)
    return;

  const QString unitName = descriptor.value(QStringLiteral("unit")).toString();
  QString text = edit->text();
  if(unitName == QLatin1String("degree")) {
    text.remove(QStringLiteral("°"));
    text.remove(QStringLiteral("deg"), Qt::CaseInsensitive);
  }
  bool ok = false;
  QString reason;
  const double parsed = parseQuantity(text, unitKindForName(unitName), &ok, &reason);
  if(!ok) {
    markInvalid(edit, reason, false);
    return;
  }
  const double scale = descriptor.value(QStringLiteral("scale")).toDouble(1.0);
  double value = scale != 0.0 ? parsed / scale : parsed;

  const bool clamp = descriptor.value(QStringLiteral("clamp")).toBool(false);
  if(descriptor.contains(QStringLiteral("min")) || descriptor.contains(QStringLiteral("max"))) {
    const double minimum = descriptor.value(QStringLiteral("min")).toDouble();
    const double maximum = descriptor.value(QStringLiteral("max")).toDouble();
    if(clamp) {
      if(descriptor.contains(QStringLiteral("min")))
        value = std::max(value, minimum);
      if(descriptor.contains(QStringLiteral("max")))
        value = std::min(value, maximum);
    }
    else {
      const QString message = target == QLatin1String("acFrequency")
                              ? CSM_TR("AC frequency must be between %1 and %2 Hz")
                              .arg(minimum, 0, 'g', 3).arg(maximum, 0, 'g', 3)
                              : CSM_TR("Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg");
      if(descriptor.contains(QStringLiteral("min")) && value < minimum) {
        markInvalid(edit, message, false);
        return;
      }
      if(descriptor.contains(QStringLiteral("max")) && value > maximum) {
        markInvalid(edit, message, false);
        return;
      }
    }
  }
  if(descriptor.contains(QStringLiteral("minExclusive"))
     && !(value > descriptor.value(QStringLiteral("minExclusive")).toDouble())) {
    QString message = CSM_TR("Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg");
    if(target == QLatin1String("ratedVoltage"))
      message = CSM_TR("Rated voltage must be greater than 0");
    else if(target == QLatin1String("logicHigh"))
      message = CSM_TR("High level must be greater than 0");
    else if(target == QLatin1String("rdsOn") || target == QLatin1String("switchOnResistance")
            || target == QLatin1String("switchOffResistance"))
      message = CSM_TR("Resistance must be greater than 0");
    markInvalid(edit, message, false);
    return;
  }
  if(descriptor.contains(QStringLiteral("positiveDefault")) && !(value > 0.0))
    value = descriptor.value(QStringLiteral("positiveDefault")).toDouble();

  if(descriptor.contains(QStringLiteral("lessThan"))) {
    const double other = c.number(descriptor.value(QStringLiteral("lessThan")).toString());
    if(value >= other) {
      markInvalid(edit, CSM_TR("Off resistance must be greater than the on resistance"), false);
      return;
    }
  }
  if(descriptor.contains(QStringLiteral("greaterThan"))) {
    const double other = c.number(descriptor.value(QStringLiteral("greaterThan")).toString());
    if(value <= other) {
      markInvalid(edit, CSM_TR("Off resistance must be greater than the on resistance"), false);
      return;
    }
  }

  markValid(edit);
  setComponentTargetValue(c, descriptor, value);
  if(target == QLatin1String("vSatHigh") && c.number("vSatHigh") <= c.number("vSatLow"))
    std::swap(c.number("vSatHigh"), c.number("vSatLow"));
  if(target == QLatin1String("vSatLow") && c.number("vSatHigh") <= c.number("vSatLow"))
    std::swap(c.number("vSatHigh"), c.number("vSatLow"));
  m_item->setComponent(c);
  updateSubtitle();
  emit changed();
  refreshFromItem();
  updateVisibility();
}

void PropertyPanel::markInvalid(QLineEdit * edit, const QString & reason, bool takeFocus)
{
  edit->setStyleSheet(QStringLiteral("border:1px solid ") + Theme::danger().name() +
                      QStringLiteral("; border-radius:3px;"));
  edit->setToolTip(reason.isEmpty()
                   ? CSM_TR("Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg")
                   : reason);
  if(takeFocus)
    edit->setFocus();
}

void PropertyPanel::markValid(QLineEdit * edit)
{
  edit->setStyleSheet(QString());
  edit->setToolTip(QString());
}

} // namespace csm
