#pragma once

// ---------------------------------------------------------------------------
//  取色对话框
//
//  Qt 自带的 QColorDialog 是系统样式的窗口（系统标题栏 + 默认按钮），和本程序
//  其它窗口不一致。这里自己画一个：左侧取色板（色相条 + 饱和度/明度方块），
//  下面一排预设色块，再加十六进制输入。
// ---------------------------------------------------------------------------

#include <QColor>
#include <QDialog>
#include <QImage>
#include <QWidget>

class QLineEdit;
class QPushButton;

namespace csm
{

/// 取色板：右边一条色相条，左边一块饱和度 / 明度方块
class ColorBoard : public QWidget
{
    Q_OBJECT

  public:
    explicit ColorBoard(QWidget * parent = nullptr);

    QColor color() const
    {
      return m_color;
    }
    void setColor(const QColor & color);

  signals:
    void colorChanged(const QColor & color);

  protected:
    void paintEvent(QPaintEvent * event) override;
    void mousePressEvent(QMouseEvent * event) override;
    void mouseMoveEvent(QMouseEvent * event) override;

  private:
    QRect squareRect() const;
    QRect barRect() const;
    void rebuildSquare();
    void applySquarePos(const QPoint & pos);
    void applyBarPos(const QPoint & pos);

    QColor m_color = QColor::fromHsv(0, 0, 0);
    int m_hue = 0;
    QImage m_square;
    int m_drag = 0;   // 0 = 没在拖，1 = 拖动方块，2 = 拖动色相条
};

class ColorDialog : public QDialog
{
    Q_OBJECT

  public:
    ColorDialog(const QColor & current, const QString & title, QWidget * parent = nullptr);

    /// 选中的颜色（取消时是传进来的那个）
    QColor color() const
    {
      return m_color;
    }

    /// 便捷入口：直接弹窗并返回颜色；取消时返回无效色
    static QColor pick(const QColor & current, const QString & title, QWidget * parent);

  private:
    void setColor(const QColor & color, bool updateHex);

    QColor m_color;
    ColorBoard * m_board = nullptr;
    QLineEdit * m_hex = nullptr;
    QPushButton * m_preview = nullptr;
};

} // namespace csm
