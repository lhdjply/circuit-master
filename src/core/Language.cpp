#include "core/Language.h"

#include <QCoreApplication>
#include <QHash>
#include <QLibraryInfo>
#include <QSettings>
#include <QStringList>
#include <QTranslator>

namespace csm
{

namespace
{

Language g_language = Language::SimplifiedChinese;
QTranslator * g_translator = nullptr;

/// 代码 ↔ 枚举。代码同时也是 .qm 文件名的一部分（circuit-master_<code>.qm）
const QVector<QPair<Language, QString>> & table()
{
  static const QVector<QPair<Language, QString>> rows = {
    {Language::SimplifiedChinese, QStringLiteral("zh_CN")},
    {Language::TraditionalChinese, QStringLiteral("zh_TW")},
    {Language::English, QStringLiteral("en")},
    {Language::Japanese, QStringLiteral("ja")},
    {Language::Korean, QStringLiteral("ko")},
    {Language::German, QStringLiteral("de")},
    {Language::French, QStringLiteral("fr")},
    {Language::Spanish, QStringLiteral("es")},
    {Language::Russian, QStringLiteral("ru")},
    {Language::Italian, QStringLiteral("it")},
    {Language::PortugueseBrazil, QStringLiteral("pt_BR")},
  };
  return rows;
}

/// 装上某个语言的 .qm；英文是源码原文，找不到 .qm 时静默跳过（界面显示英文）
void install(Language value)
{
  if(g_translator) {
    QCoreApplication::removeTranslator(g_translator);
    delete g_translator;
    g_translator = nullptr;
  }
  if(isEnglish(value))
    return;

  auto * translator = new QTranslator(QCoreApplication::instance());
  // 翻译是文件，不编进二进制：用户可以直接替换或补一份，不用重新编译
  const QString name =
    QStringLiteral("circuit-master_%1.qm").arg(languageCode(value));
  QStringList dirs;
  dirs << QLibraryInfo::path(QLibraryInfo::TranslationsPath)
       << QCoreApplication::applicationDirPath() + QStringLiteral("/translations")
       // 装到 /usr/bin 时翻译在 /usr/share/circuit-master/translations
       << QCoreApplication::applicationDirPath()
       + QStringLiteral("/../share/circuit-master/translations");
#ifdef Q_OS_MACOS
  dirs << QCoreApplication::applicationDirPath()
       + QStringLiteral("/../Resources/translations");
#endif
  bool loaded = false;
  for(const QString & dir : dirs) {
    if(dir.isEmpty())
      continue;
    if(translator->load(dir + QLatin1Char('/') + name)) {
      loaded = true;
      break;
    }
  }
  if(loaded) {
    QCoreApplication::installTranslator(translator);
    g_translator = translator;
  }
  else {
    delete translator;
  }
}

Language fromKey(const QString & key)
{
  for(const auto & row : table()) {
    if(row.second == key)
      return row.first;
  }
  return Language::SimplifiedChinese;
}

} // namespace

void loadLanguage()
{
  g_language = fromKey(
                 QSettings().value(QStringLiteral("language/name"), QStringLiteral("zh_CN")).toString());
  install(g_language);
}

Language language()
{
  return g_language;
}

void saveLanguage(Language value)
{
  g_language = value;
  QSettings().setValue(QStringLiteral("language/name"), languageCode(value));
  install(value);
}

QString languageDisplayName(Language value)
{
  switch(value) {
    case Language::SimplifiedChinese:
      return QStringLiteral("简体中文");
    case Language::TraditionalChinese:
      return QStringLiteral("繁體中文");
    case Language::English:
      return QStringLiteral("English");
    case Language::Japanese:
      return QStringLiteral("日本語");
    case Language::Korean:
      return QStringLiteral("한국어");
    case Language::German:
      return QStringLiteral("Deutsch");
    case Language::French:
      return QStringLiteral("Français");
    case Language::Spanish:
      return QStringLiteral("Español");
    case Language::Russian:
      return QStringLiteral("Русский");
    case Language::Italian:
      return QStringLiteral("Italiano");
    case Language::PortugueseBrazil:
      return QStringLiteral("Português (Brasil)");
  }
  return QStringLiteral("English");
}

QString languageCode(Language value)
{
  for(const auto & row : table()) {
    if(row.first == value)
      return row.second;
  }
  return QStringLiteral("en");
}

QVector<Language> allLanguages()
{
  QVector<Language> out;
  out.reserve(table().size());
  for(const auto & row : table())
    out.append(row.first);
  return out;
}

bool isEnglish(Language value)
{
  return value == Language::English;
}

} // namespace csm
