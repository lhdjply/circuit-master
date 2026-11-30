#include "ui/EditContextMenu.h"

#include "core/Language.h"
#include "ui/Symbols.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QTextEdit>

namespace csm {

namespace {

QIcon menuIcon(const QString& name)
{
    QIcon icon = svgIcon(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!icon.isNull() && Theme::isDark())
        icon = iconForDarkSurface(icon);
    return icon;
}

/// 三种输入框共用的能力。谁支持哪几项由各自的 *Ability 函数回答。
struct EditState {
    bool canUndo = false;
    bool canRedo = false;
    bool hasSelection = false;
    bool readOnly = false;
};

EditState stateOf(QLineEdit* edit)
{
    EditState state;
    state.canUndo = edit->isUndoAvailable();
    state.canRedo = edit->isRedoAvailable();
    state.hasSelection = edit->hasSelectedText();
    state.readOnly = edit->isReadOnly();
    return state;
}

EditState stateOf(QPlainTextEdit* edit)
{
    EditState state;
    state.canUndo = edit->document()->isUndoAvailable();
    state.canRedo = edit->document()->isRedoAvailable();
    state.hasSelection = edit->textCursor().hasSelection();
    state.readOnly = edit->isReadOnly();
    return state;
}

EditState stateOf(QTextEdit* edit)
{
    EditState state;
    state.canUndo = edit->document()->isUndoAvailable();
    state.canRedo = edit->document()->isRedoAvailable();
    state.hasSelection = edit->textCursor().hasSelection();
    state.readOnly = edit->isReadOnly();
    return state;
}

/// 往菜单里加一项，返回加入的 QAction 便于改可用状态
QAction* addItem(QMenu* menu, const QString& icon, const QString& text,
                 const std::function<void()>& action, bool enabled = true)
{
    QAction* item = menu->addAction(menuIcon(icon), text);
    item->setEnabled(enabled);
    QObject::connect(item, &QAction::triggered, menu, action);
    return item;
}

/// 按 EditState 拼一份菜单。三种输入框的操作名一样（undo / redo / cut / …），
/// 用 lambda 传进来，菜单这边就不必知道具体是哪种控件。
QMenu* buildMenu(QWidget* parent, const EditState& state,
                 const std::function<void(const QString&)>& perform)
{
    auto* menu = new QMenu(parent);

    // 只读区（日志、报告）：编辑类操作全是灰的，摆着只会碍事 —— 只留复制与全选
    if (state.readOnly) {
        addItem(menu, QStringLiteral("copy"), CSM_TR("Copy"),
                [perform] { perform(QStringLiteral("copy")); }, state.hasSelection);
        addItem(menu, QStringLiteral("select_all"), CSM_TR("Select All"),
                [perform] { perform(QStringLiteral("selectAll")); });
        return menu;
    }

    addItem(menu, QStringLiteral("undo"), CSM_TR("Undo"),
            [perform] { perform(QStringLiteral("undo")); }, state.canUndo);
    addItem(menu, QStringLiteral("redo"), CSM_TR("Redo"),
            [perform] { perform(QStringLiteral("redo")); }, state.canRedo);
    menu->addSeparator();
    addItem(menu, QStringLiteral("cut"), CSM_TR("Cut"),
            [perform] { perform(QStringLiteral("cut")); },
            state.hasSelection && !state.readOnly);
    addItem(menu, QStringLiteral("copy"), CSM_TR("Copy"),
            [perform] { perform(QStringLiteral("copy")); }, state.hasSelection);
    addItem(menu, QStringLiteral("paste"), CSM_TR("Paste"),
            [perform] { perform(QStringLiteral("paste")); },
            !state.readOnly && !QApplication::clipboard()->text().isEmpty());
    addItem(menu, QStringLiteral("delete"), CSM_TR("Delete"),
            [perform] { perform(QStringLiteral("delete")); },
            state.hasSelection && !state.readOnly);
    menu->addSeparator();
    addItem(menu, QStringLiteral("select_all"), CSM_TR("Select All"),
            [perform] { perform(QStringLiteral("selectAll")); });
    return menu;
}

void runEditCommand(QLineEdit* edit, const QString& command)
{
    if (command == QLatin1String("undo"))
        edit->undo();
    else if (command == QLatin1String("redo"))
        edit->redo();
    else if (command == QLatin1String("cut"))
        edit->cut();
    else if (command == QLatin1String("copy"))
        edit->copy();
    else if (command == QLatin1String("paste"))
        edit->paste();
    else if (command == QLatin1String("delete"))
        edit->del();
    else if (command == QLatin1String("selectAll"))
        edit->selectAll();
}

void runEditCommand(QPlainTextEdit* edit, const QString& command)
{
    if (command == QLatin1String("undo"))
        edit->undo();
    else if (command == QLatin1String("redo"))
        edit->redo();
    else if (command == QLatin1String("cut"))
        edit->cut();
    else if (command == QLatin1String("copy"))
        edit->copy();
    else if (command == QLatin1String("paste"))
        edit->paste();
    else if (command == QLatin1String("delete"))
        edit->textCursor().removeSelectedText();
    else if (command == QLatin1String("selectAll"))
        edit->selectAll();
}

void runEditCommand(QTextEdit* edit, const QString& command)
{
    if (command == QLatin1String("undo"))
        edit->undo();
    else if (command == QLatin1String("redo"))
        edit->redo();
    else if (command == QLatin1String("cut"))
        edit->cut();
    else if (command == QLatin1String("copy"))
        edit->copy();
    else if (command == QLatin1String("paste"))
        edit->paste();
    else if (command == QLatin1String("delete"))
        edit->textCursor().removeSelectedText();
    else if (command == QLatin1String("selectAll"))
        edit->selectAll();
}

class EditContextMenuFilter : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::ContextMenu)
            return false;
        auto* widget = qobject_cast<QWidget*>(watched);
        if (!widget)
            return false;

        // QPlainTextEdit / QTextEdit 是滚动区域：右键事件先送到**viewport**，
        // 再由它转给滚动区域本身。所以这里要顺着 viewport 找回宿主控件，
        // 否则日志区、报告区仍会弹出 Qt 自带的菜单。
        if (!qobject_cast<QPlainTextEdit*>(widget) && !qobject_cast<QTextEdit*>(widget)) {
            QWidget* host = widget->parentWidget();
            if (auto* plain = qobject_cast<QPlainTextEdit*>(host)) {
                if (plain->viewport() == widget)
                    widget = plain;
            } else if (auto* rich = qobject_cast<QTextEdit*>(host)) {
                if (rich->viewport() == widget)
                    widget = rich;
            }
        }

        QMenu* menu = nullptr;
        if (auto* edit = qobject_cast<QLineEdit*>(widget)) {
            menu = buildMenu(widget, stateOf(edit),
                             [edit](const QString& c) { runEditCommand(edit, c); });
        } else if (auto* edit = qobject_cast<QPlainTextEdit*>(widget)) {
            menu = buildMenu(widget, stateOf(edit),
                             [edit](const QString& c) { runEditCommand(edit, c); });
        } else if (auto* edit = qobject_cast<QTextEdit*>(widget)) {
            menu = buildMenu(widget, stateOf(edit),
                             [edit](const QString& c) { runEditCommand(edit, c); });
        } else {
            return false;
        }

        auto* contextEvent = static_cast<QContextMenuEvent*>(event);
        menu->exec(contextEvent->globalPos());
        menu->deleteLater();
        return true;
    }
};

} // namespace

void installEditContextMenu(QApplication& app)
{
    // 重复安装会挂两个过滤器、弹出两份菜单；用属性记一下装过没有
    static const char* kInstalled = "csmEditContextMenuInstalled";
    if (app.property(kInstalled).toBool())
        return;
    app.setProperty(kInstalled, true);
    // 过滤器挂在 qApp 上：之后新建的输入框（对话框、属性面板…）都会被接管，
    // 不用每个控件单独设置 contextMenuPolicy
    app.installEventFilter(new EditContextMenuFilter(&app));
}

} // namespace csm
