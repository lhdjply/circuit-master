#pragma once

#include <QHash>
#include <QIcon>
#include <QString>
#include <QStyle>

namespace csm
{

/// 优先使用内置 SVG 图标，缺失时回退到系统主题图标。
/// 图标规格：切主题时要按同样的参数重新生成。
struct IconSpec {
  QString name;
  QString themeName;
  QStyle::StandardPixmap fallback = QStyle::SP_CustomBase;
};

/// 用 QIcon::cacheKey() 当键，就不用去改二十多个创建动作的地方。
QHash<qint64, IconSpec> & iconSpecs();

QIcon buildActionIcon(const IconSpec & spec);
QIcon actionIcon(const QString & name, const QString & themeName,
                 QStyle::StandardPixmap fallback);

} // namespace csm
