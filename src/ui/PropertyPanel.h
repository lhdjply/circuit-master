#pragma once

#include <QWidget>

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
    void updateSubtitle();
    void applyValue();
    void applyNetLabel();
    void applyRefdes();
    void applyClosed();
    void applySwitchOnResistance();
    void applySwitchOffResistance();
    void applyDc();
    void applySine();
    void applyGenerator();
    void applyRelay();
    void applyPulse();
    void markInvalid(QLineEdit * edit, const QString & reason = QString(),
                     bool takeFocus = true);
    void markValid(QLineEdit * edit);
    /// 标注页：刷新 / 应用
    void refreshFromAnnotation();
    void applyAnnotationStyle();
    void applyGain();
    void applyWiper();
    void applyRatedVoltage();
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
    QLineEdit * m_refdes = nullptr;
    QLineEdit * m_value = nullptr;
    /// 受控源：增益（量纲随类型不同）
    QLineEdit * m_gain = nullptr;
    /// 电位器：滑臂位置 0–100 %
    QLineEdit * m_wiper = nullptr;
    /// 电容：额定电压（留空 = 不限）
    QLineEdit * m_ratedVoltage = nullptr;
    QLineEdit * m_k = nullptr;
    QLineEdit * m_rdsOn = nullptr;
    QLineEdit * m_vf = nullptr;
    QLineEdit * m_ctr = nullptr;
    QLineEdit * m_vceSat = nullptr;
    QLineEdit * m_lpri = nullptr;
    // 运放：让模型不再「理想」的六个参数
    QCheckBox * m_opPowerPins = nullptr; // 运放：是否引出 V+ / V−
    QLineEdit * m_opVsatHigh = nullptr;
    QLineEdit * m_opVsatLow = nullptr;
    QLineEdit * m_opGbw = nullptr;
    QLineEdit * m_opSlew = nullptr;     // V/µs（存的是 V/s）
    QLineEdit * m_opVos = nullptr;
    QLineEdit * m_opIbias = nullptr;
    QLineEdit * m_opRin = nullptr;
    QLineEdit * m_opRout = nullptr;
    QComboBox * m_windings = nullptr;  // 变压器绕组形式
    QLineEdit * m_coilVoltage = nullptr;
    QLineEdit * m_coilResistance = nullptr;
    QLineEdit * m_coilInductance = nullptr;
    QComboBox * m_polarity = nullptr;  // 变压器次级同名端
    QComboBox * m_groundKind = nullptr; // 接地种类 / 测试点参考地
    QComboBox * m_meterMode = nullptr; // 万用表档位
    QCheckBox * m_normallyClosed = nullptr; // 按钮开关：常闭
    QLineEdit * m_logicHigh = nullptr; // 逻辑门输出高电平
    QLineEdit * m_acFrequency = nullptr; // 万用表交流档的测量频率
    QLineEdit * m_netLabel = nullptr;   // 网络标签的名字
    QLabel * m_valueLabel = nullptr;
    QComboBox * m_waveform = nullptr;   // 信号发生器的波形
    QLineEdit * m_peak = nullptr;       // 信号发生器的峰值幅值
    QLineEdit * m_duty = nullptr;       // 方波的占空比
    QLineEdit * m_carrierFrequency = nullptr; // SPWM 载波频率
    QLineEdit * m_modulationIndex = nullptr;  // SPWM 调制指数
    QLineEdit * m_dc = nullptr;
    QLineEdit * m_amplitude = nullptr;
    QLineEdit * m_frequency = nullptr;
    QLineEdit * m_phase = nullptr;
    QLineEdit * m_offset = nullptr;
    QLineEdit * m_delay = nullptr;
    QLineEdit * m_pulseV1 = nullptr;
    QLineEdit * m_pulseV2 = nullptr;
    QLineEdit * m_rise = nullptr;
    QLineEdit * m_fall = nullptr;
    QLineEdit * m_width = nullptr;
    QLineEdit * m_period = nullptr;
    QCheckBox * m_closed = nullptr;
    QLineEdit * m_switchOnResistance = nullptr;
    QLineEdit * m_switchOffResistance = nullptr;
};

} // namespace csm
