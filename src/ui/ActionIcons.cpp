#include "ui/ActionIcons.h"

#include "ui/Symbols.h"
#include "ui/Theme.h"

#include <QApplication>

namespace csm
{

QHash<qint64, IconSpec> & iconSpecs()
{
  static QHash<qint64, IconSpec> map;
  return map;
}

QIcon buildActionIcon(const IconSpec & spec)
{
  // 恢复原有彩色图标：浅色主题使用仓库里那套配色（蓝色描边、绿色播放…），
  // 深色主题下统一提亮，保证深底上看得清。
  const bool dark = Theme::isDark();
  const auto remember = [&](QIcon icon) {
    iconSpecs().insert(icon.cacheKey(), spec);
    return icon;
  };

  QIcon icon = svgIcon(QStringLiteral(":/icons/%1.svg").arg(spec.name));
  if(!icon.isNull()) {
    if(dark)
      icon = iconForDarkSurface(icon);
    return remember(icon);
  }
  icon = QIcon::fromTheme(spec.themeName);
  if(!icon.isNull()) {
    if(dark)
      icon = iconForDarkSurface(icon);
    return remember(icon);
  }
  icon = qApp->style()->standardIcon(spec.fallback);
  if(dark)
    icon = iconForDarkSurface(icon);
  return remember(icon);
}

QIcon actionIcon(const QString & name, const QString & themeName,
                 QStyle::StandardPixmap fallback)
{
  return buildActionIcon(IconSpec{name, themeName, fallback});
}

} // namespace csm
