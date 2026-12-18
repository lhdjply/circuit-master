#pragma once

#include <QLabel>
#include <QListWidget>
#include <QWidget>

namespace csm
{

/// 元件库列表的样式（窄侧栏和宽侧栏两种密度）。
void styleLibrary(QListWidget * library);

QListWidget * createComponentLibrary(QWidget * parent);
QLabel * createDockTitleLabel(const QString & text, QWidget * parent);
QWidget * createDockHeader(QWidget * parent);

} // namespace csm
