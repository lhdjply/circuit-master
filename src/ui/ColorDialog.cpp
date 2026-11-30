#include "ui/ColorDialog.h"

#include "core/Language.h"
#include "ui/DialogFrame.h"
#include "ui/Dialogs.h"
#include "ui/Theme.h"

#include <QGridLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace csm {

// ------------------------------------------------------------------ 取色板

namespace {
constexpr int kSquareWidth = 300;
constexpr int kSquareHeight = 172;
constexpr int kBarWidth = 16;
constexpr int kGap = 8;
constexpr int kMargin = 4;
} // namespace

ColorBoard::ColorBoard(QWidget* parent)
    : QWidget(parent)
{
    setFixedSize(kSquareWidth + kGap + kBarWidth + kMargin * 2,
                 kSquareHeight + kMargin * 2);
    setCursor(Qt::CrossCursor);
    rebuildSquare();
}

QRect ColorBoard::squareRect() const
{
    return QRect(kMargin, kMargin, kSquareWidth, kSquareHeight);
}

QRect ColorBoard::barRect() const
{
    return QRect(kMargin + kSquareWidth + kGap, kMargin, kBarWidth, kSquareHeight);
}

void ColorBoard::rebuildSquare()
{
    // 网格直接按像素填：饱和度横向、明度纵向，色相取当前值
    m_square = QImage(squareRect().size(), QImage::Format_RGB32);
    for (int y = 0; y < m_square.height(); ++y) {
        const double value = 1.0 - double(y) / std::max(1, m_square.height() - 1);
        for (int x = 0; x < m_square.width(); ++x) {
            const double saturation = double(x) / std::max(1, m_square.width() - 1);
            m_square.setPixelColor(x, y, QColor::fromHsvF(m_hue / 359.0, saturation, value));
        }
    }
}

void ColorBoard::setColor(const QColor& color)
{
    if (!color.isValid())
        return;
    const int hue = color.hsvHue() < 0 ? m_hue : color.hsvHue();
    if (hue != m_hue) {
        m_hue = hue;
        rebuildSquare();
    }
    m_color = color;
    update();
}

void ColorBoard::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    const QRect square = squareRect();
    painter.drawImage(square, m_square);
    painter.setPen(QPen(Theme::border(), 1.0));
    painter.drawRect(square.adjusted(-1, -1, 0, 0));

    // 色相条：竖直渐变
    const QRect bar = barRect();
    for (int y = 0; y < bar.height(); ++y) {
        const double hue = double(y) / std::max(1, bar.height() - 1);
        painter.fillRect(QRect(bar.left(), bar.top() + y, bar.width(), 1),
                         QColor::fromHsvF(hue, 1.0, 1.0));
    }
    painter.setPen(QPen(Theme::border(), 1.0));
    painter.drawRect(bar.adjusted(-1, -1, 0, 0));

    // 当前位置：方块里一个十字，色相条上一个标记
    const int h = m_color.hsvHue() < 0 ? m_hue : m_color.hsvHue();
    const double s = m_color.hsvSaturationF();
    const double v = m_color.valueF();
    const QPoint cross(square.left() + int(std::lround(s * (square.width() - 1))),
                       square.top() + int(std::lround((1.0 - v) * (square.height() - 1))));
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(Qt::black, 1.0));
    painter.drawLine(cross + QPoint(-5, 0), cross + QPoint(5, 0));
    painter.drawLine(cross + QPoint(0, -5), cross + QPoint(0, 5));
    painter.setPen(QPen(Qt::white, 1.0));
    painter.drawLine(cross + QPoint(-4, 0), cross + QPoint(4, 0));
    painter.drawLine(cross + QPoint(0, -4), cross + QPoint(0, 4));

    const int barY = bar.top() + int(std::lround(h / 359.0 * (bar.height() - 1)));
    painter.setPen(QPen(Qt::black, 2.0));
    painter.drawLine(bar.left() - 2, barY, bar.right() + 2, barY);
}

void ColorBoard::applySquarePos(const QPoint& pos)
{
    const QRect square = squareRect();
    const double s = std::clamp(double(pos.x() - square.left()) / std::max(1, square.width() - 1),
                                0.0, 1.0);
    const double v = 1.0 - std::clamp(double(pos.y() - square.top())
                                         / std::max(1, square.height() - 1), 0.0, 1.0);
    m_color = QColor::fromHsvF(m_hue / 359.0, s, v);
    update();
    emit colorChanged(m_color);
}

void ColorBoard::applyBarPos(const QPoint& pos)
{
    const QRect bar = barRect();
    const double hue = std::clamp(double(pos.y() - bar.top()) / std::max(1, bar.height() - 1),
                                  0.0, 1.0);
    m_hue = std::min(359, int(std::lround(hue * 359.0)));
    rebuildSquare();
    m_color = QColor::fromHsv(m_hue, m_color.hsvSaturation(), m_color.value());
    update();
    emit colorChanged(m_color);
}

void ColorBoard::mousePressEvent(QMouseEvent* event)
{
    if (squareRect().adjusted(-4, -4, 4, 4).contains(event->pos())) {
        m_drag = 1;
        applySquarePos(event->pos());
    } else if (barRect().adjusted(-6, 0, 6, 0).contains(event->pos())) {
        m_drag = 2;
        applyBarPos(event->pos());
    }
}

void ColorBoard::mouseMoveEvent(QMouseEvent* event)
{
    if (m_drag == 1)
        applySquarePos(event->pos());
    else if (m_drag == 2)
        applyBarPos(event->pos());
}


namespace {

/// 预设色块：12 列 × 2 行。上一行是常用色，下一行是同色系的浅色
QVector<QColor> presetSwatches()
{
    QVector<QColor> top;
    // 灰阶 5 档 + 7 个色相
    for (int v : {0x00, 0x33, 0x66, 0xb3, 0xff})
        top.append(QColor(v, v, v));
    const double hues[] = {0.0, 28.0, 50.0, 95.0, 170.0, 210.0, 275.0};
    for (double hue : hues)
        top.append(QColor::fromHsvF(hue / 360.0, 0.88, 0.92));

    QVector<QColor> out = top;
    for (int i = 0; i < top.size(); ++i) {
        if (i < 5) {
            // 灰阶：往白色方向提亮
            const QColor c = top.at(i);
            out.append(QColor((c.red() + 255 * 2) / 3, (c.green() + 255 * 2) / 3,
                              (c.blue() + 255 * 2) / 3));
        } else {
            const double hue = hues[i - 5];
            out.append(QColor::fromHsvF(hue / 360.0, 0.30, 1.0));
        }
    }
    return out;
}

} // namespace

ColorDialog::ColorDialog(const QColor& current, const QString& title, QWidget* parent)
    : QDialog(parent)
    , m_color(current.isValid() ? current : Theme::symbol())
{
    setWindowTitle(title);
    Dialogs::applyStyle(*this);

    auto* outer = makeFramelessShell(*this, title, QMargins(16, 14, 16, 14), 12);

    // ---- 取色板 ----
    m_board = new ColorBoard(this);
    outer->addWidget(m_board, 0, Qt::AlignHCenter);
    connect(m_board, &ColorBoard::colorChanged, this, [this](const QColor& color) {
        m_color = color;
        m_hex->setText(color.name());
        m_preview->setStyleSheet(
            QStringLiteral("QPushButton { min-width:0; padding:0; border:1px solid %1;"
                           " border-radius:3px; background:%2; }")
                .arg(Theme::border().name(), color.name()));
    });

    // ---- 预设色板 ----
    auto* grid = new QGridLayout;
    grid->setSpacing(4);
    constexpr int kColumns = 12;
    int index = 0;
    for (const QColor& color : presetSwatches()) {
        auto* swatch = new QPushButton(this);
        swatch->setObjectName(QStringLiteral("swatch"));   // 测试用它找色块
        swatch->setFixedSize(22, 20);
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setToolTip(color.name());
        swatch->setStyleSheet(
            QStringLiteral("QPushButton { min-width:0; padding:0; border:1px solid %1;"
                           " border-radius:3px; background:%2; }"
                           "QPushButton:hover { border:2px solid %3; }")
                .arg(Theme::border().name(), color.name(), Theme::accent().name()));
        connect(swatch, &QPushButton::clicked, this,
                [this, color] { setColor(color, true); });
        grid->addWidget(swatch, index / kColumns, index % kColumns);
        ++index;
    }
    outer->addLayout(grid);

    // ---- 十六进制输入 + 预览 ----
    auto* hexRow = new QHBoxLayout;
    hexRow->setSpacing(8);
    auto* label = new QLabel(CSM_TR("Hex"), this);
    hexRow->addWidget(label);

    m_preview = new QPushButton(this);
    m_preview->setFixedSize(28, 24);
    m_preview->setEnabled(false);   // 只用来看颜色，不做按钮
    hexRow->addWidget(m_preview);

    m_hex = new QLineEdit(this);
    m_hex->setMaxLength(7);
    // 只允许 #RRGGBB
    auto* validator = new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^#[0-9A-Fa-f]{0,6}$")), m_hex);
    m_hex->setValidator(validator);
    m_hex->setPlaceholderText(QStringLiteral("#1e3a5f"));
    hexRow->addWidget(m_hex, 1);
    outer->addLayout(hexRow);

    // ---- 按钮 ----
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto* okButton = new QPushButton(CSM_TR("OK"), this);
    okButton->setDefault(true);
    auto* cancelButton = new QPushButton(CSM_TR("Cancel"), this);
    cancelButton->setAutoDefault(false);
    buttons->addWidget(okButton);
    buttons->addWidget(cancelButton);
    outer->addLayout(buttons);

    connect(m_hex, &QLineEdit::textEdited, this, [this](const QString& text) {
        if (QColor::isValidColorName(text) && text.size() == 7)
            setColor(QColor(text), false);
    });
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    setColor(m_color, true);

    // 色板与色块都是固定排布，锁成内容大小
    Dialogs::lockSize(*this);
}

void ColorDialog::setColor(const QColor& color, bool updateHex)
{
    m_color = color;
    if (m_board)
        m_board->setColor(color);
    if (updateHex)
        m_hex->setText(color.name());
    m_preview->setStyleSheet(
        QStringLiteral("QPushButton { min-width:0; padding:0; border:1px solid %1;"
                       " border-radius:3px; background:%2; }")
            .arg(Theme::border().name(), color.name()));
}

QColor ColorDialog::pick(const QColor& current, const QString& title, QWidget* parent)
{
    ColorDialog dialog(current, title, parent);
    if (dialog.exec() != QDialog::Accepted)
        return QColor();
    return dialog.color();
}

} // namespace csm
