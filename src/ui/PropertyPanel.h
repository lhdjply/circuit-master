#pragma once

#include <QWidget>
#include <QHash>
#include <QSet>
#include <QJsonArray>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QCheckBox;
class QFontComboBox;
class QLineEdit;
class QPushButton;
class QStackedWidget;

namespace csm
{

class ComponentItem;
class ShapeItem;
class TextItem;

/// 右侧属性面板：编辑选中元件的编号、数值与独立源波形参数。
class PropertyPanel : public QWidget
{
    Q_OBJECT
  public:
    explicit PropertyPanel(QWidget * parent = nullptr);

    void setComponent(ComponentItem * item);
    ComponentItem * component() const
    {
      return m_item;
    }

    /// 选中一个图形标注（矩形框 / 直线 / 圆形）时显示它的外观设置
    void setAnnotation(ShapeItem * item);
    ShapeItem * annotation() const
    {
      return m_annot;
    }

    /// 选中一个文本框时显示它的字体与颜色
    void setTextAnnotation(TextItem * item);

  signals:
    void changed();

  private:
    void buildUi();
    void refreshFromItem();
    void updateVisibility();
    void rebuildFieldRows(const QJsonArray & fields);
    QWidget * fieldWidget(const QString & key) const;
    void updateSubtitle();
    void applyField(const QString & key);
    void markInvalid(QLineEdit * edit, const QString & reason = QString(),
                     bool takeFocus = true);
    void markValid(QLineEdit * edit);
    /// 标注页：刷新 / 应用
    void refreshFromAnnotation();
    void applyAnnotationStyle();
    void refreshFromText();
    void applyTextStyle();

    ComponentItem * m_item = nullptr;
    ShapeItem * m_annot = nullptr;
    QWidget * m_annotPage = nullptr;
    QLineEdit * m_annotWidth = nullptr;
    QPushButton * m_annotStroke = nullptr;
    QCheckBox * m_annotFill = nullptr;
    QPushButton * m_annotFillColor = nullptr;

    TextItem * m_text = nullptr;
    QWidget * m_textPage = nullptr;
    QFontComboBox * m_textFont = nullptr;
    QLineEdit * m_textSize = nullptr;
    QPushButton * m_textColor = nullptr;
    bool m_updating = false;

    QStackedWidget * m_stack = nullptr;
    QLabel * m_placeholder = nullptr;
    QLabel * m_title = nullptr;
    QLabel * m_subtitle = nullptr;

    QFormLayout * m_form = nullptr;
    QHash<QString, QWidget *> m_fieldWidgets;
    QHash<QString, QLabel *> m_fieldLabels;
    QSet<QString> m_currentFieldKeys;
};

} // namespace csm
