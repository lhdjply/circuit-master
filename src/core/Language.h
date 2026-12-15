#pragma once

// ---------------------------------------------------------------------------
//  界面语言
//
//  源码里的文案一律是英文，其他语言放在 resources/translations/*.ts（Qt Linguist
//  格式），构建时用 lrelease 编成 .qm，随包放在 translations/ 目录里（不编进
//  二进制）。运行时按设置装/卸 QTranslator 即可切换。
//
//  用 CSM_TR("Open File") 取文案 —— 它等价于 QCoreApplication::translate()，
//  上下文固定为 "csm"，这样 .ts 里的条目都归在同一个 context 下。
//  不要用它包 JSON 键、objectName 之类的数据。
// ---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QString>
#include <QVector>

namespace csm
{

enum class Language {
  SimplifiedChinese,
  TraditionalChinese,
  English,
  Japanese,
  Korean,
  German,
  French,
  Spanish,
  Russian,
  Italian,
  PortugueseBrazil,
};

/// 启动时读设置并装上对应的翻译
void loadLanguage();
Language language();

/// 存盘（界面重建由调用方负责）
void saveLanguage(Language value);

/// 语言在界面上的名字（各自用母语写，不认识这种语言也找得到）
QString languageDisplayName(Language value);

/// 语言代码，与 .ts / .qm 文件名一致：en / zh_CN / zh_TW / ja / ko / de / fr /
/// es / ru / it / pt_BR
QString languageCode(Language value);

/// 设置里列出的顺序
QVector<Language> allLanguages();

/// 是不是英文（英文是源码原文，不需要翻译文件）
bool isEnglish(Language value);

} // namespace csm

/// 取当前语言的文案。源码里写英文，翻译在 .ts 里。
#define CSM_TR(text) QCoreApplication::translate("csm", text)
