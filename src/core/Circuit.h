#pragma once

#include "core/Component.h"
#include "core/Netlist.h"

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace csm {

struct Wire {
    QVector<QPointF> points;
};

/// 图上的文字标注。不是元件：没有引脚、不进网表，只是画在图纸上的字。
struct TextNote {
    QString text;
    QPointF pos;   // 左上角
    /// 字体族、字号（pt）、颜色（#RRGGBB）。空字符串 / 0 = 跟随默认
    QString fontFamily;
    double fontSize = 0.0;
    QString color;
    /// 旋转角度（度，0/90/180/270，逆时针为正）
    int rotation = 0;
};

/// 图上的图形标注：矩形框或直线。同样不是元件，只是画在图纸上的线。
struct ShapeNote {
    enum class Kind { Rect, Line, Circle };
    Kind kind = Kind::Rect;
    QPointF start;   // 矩形 / 圆：一个角；直线：起点
    QPointF end;     // 矩形 / 圆：对角；直线：终点
    /// 外观：线宽（画布单位）与描边颜色（#RRGGBB）。空字符串 = 跟随主题
    double penWidth = 2.0;
    QString stroke;
    /// 是否填充 + 填充颜色（只对矩形 / 圆有意义）
    bool filled = false;
    QString fill;
};

/// 一份完整的电路文档：元件 + 导线。负责编号、网表生成与序列化。
class Circuit {
public:
    static constexpr double kGrid = 10.0;

    QVector<Component> components;
    QVector<Wire> wires;
    QVector<TextNote> texts;
    QVector<ShapeNote> shapes;

    void clear();
    const Component* find(int id) const;
    Component* find(int id);
    QString nextRefdes(ComponentType type) const;

    Netlist buildNetlist() const;

    QJsonObject toJson() const;
    /// warnings 收集「能读但不对劲」的情况（重复 id、认不出的型号、非有限数值），
    /// 传 nullptr 就丢掉；error 只表示整份文件读不了
    static Circuit fromJson(const QJsonObject& obj, QString* error = nullptr,
                            QStringList* warnings = nullptr);

    /// 依据电源频率/脉冲周期建议的最大步长，用于避免采样混叠。
    /// 没有动态电源时返回 0。
    double suggestedMaxStep() const;

    /// grid = 0 表示用当前设置里的网格间距（见 core/Grid.h）
    static QPointF snapPoint(const QPointF& p, double grid = 0.0);
    static QVector<QPointF> normalizeWire(const QVector<QPointF>& points);
};

} // namespace csm
