#include "digitfilter.h"

#include <QClipboard>
#include <QDebug>
#include <QDragEnterEvent>
#include <QEvent>
#include <QGuiApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QMenu>
#include <QCursor>
#include <QAction>
#include <QRegularExpression>

bool HotkeyFilter::eventFilter(QObject *, QEvent *event)
{
    if (event->type() != QEvent::KeyPress)
        return false;
    auto *key = static_cast<QKeyEvent *>(event);
    if (key->modifiers() == Qt::ControlModifier && key->key() == Qt::Key_F) {
        qDebug() << "[HOTKEY] Ctrl+F";
        emit findRequested();
        return true;
    }
    return false;
}

bool DigitFilter::eventFilter(QObject *watched, QEvent *event)
{
    auto *edit = qobject_cast<QLineEdit *>(watched);
    if (!edit)
        return QObject::eventFilter(watched, event);

    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        const QString details = QStringLiteral("click at %1,%2").arg(mouse->position().toPoint().x())
                                    .arg(mouse->position().toPoint().y());
        emit mouseObserved(details);
        return false;
    }
    if (event->type() == QEvent::ContextMenu) {
        QMenu menu(edit);
        QAction *cut = menu.addAction(QStringLiteral("Вырезать"));
        QAction *copy = menu.addAction(QStringLiteral("Копировать"));
        QAction *paste = menu.addAction(QStringLiteral("Вставить"));
        menu.addSeparator();
        QAction *selectAll = menu.addAction(QStringLiteral("Выделить всё"));
        cut->setEnabled(edit->hasSelectedText() && !edit->isReadOnly());
        copy->setEnabled(edit->hasSelectedText());
        paste->setEnabled(!edit->isReadOnly());
        QAction *chosen = menu.exec(QCursor::pos());
        if (chosen == cut) edit->cut();
        else if (chosen == copy) edit->copy();
        else if (chosen == paste) {
            const QString pasted = QGuiApplication::clipboard()->text();
            static const QRegularExpression digits(QStringLiteral("^[0-9]*$"));
            if (digits.match(pasted).hasMatch()) edit->insert(pasted);
            else emit inputBlocked(QStringLiteral("вставка из меню содержит не только цифры"));
        } else if (chosen == selectAll) edit->selectAll();
        return true;
    }
    if (event->type() == QEvent::DragEnter || event->type() == QEvent::Drop) {
        emit inputBlocked(QStringLiteral("перетаскивание текста запрещено для числовой цели"));
        return true;
    }
    if (event->type() == QEvent::InputMethod) {
        const auto *input = static_cast<QInputMethodEvent *>(event);
        const QString text = input->commitString();
        static const QRegularExpression digits(QStringLiteral("^[0-9]*$"));
        if (!text.isEmpty() && !digits.match(text).hasMatch()) {
            emit inputBlocked(QStringLiteral("ввод через IME: %1").arg(text));
            return true;
        }
        return false;
    }
    if (event->type() != QEvent::KeyPress)
        return false;

    auto *key = static_cast<QKeyEvent *>(event);
    if (key->modifiers() & Qt::ControlModifier) {
        switch (key->key()) {
        case Qt::Key_A: case Qt::Key_C: case Qt::Key_X: case Qt::Key_Z: case Qt::Key_Y:
            return false;
        case Qt::Key_V: {
            const QString pasted = QGuiApplication::clipboard()->text();
            static const QRegularExpression digits(QStringLiteral("^[0-9]*$"));
            if (digits.match(pasted).hasMatch())
                return false;
            emit inputBlocked(QStringLiteral("вставка из буфера содержит не только цифры"));
            return true;
        }
        default:
            break;
        }
    }

    // Let navigation, editing, and modifier-only keys keep QLineEdit's behavior.
    if (key->text().isEmpty())
        return false;
    static const QRegularExpression digits(QStringLiteral("^[0-9]+$"));
    if (digits.match(key->text()).hasMatch())
        return false;
    emit inputBlocked(QStringLiteral("заблокированы символы: %1").arg(key->text()));
    return true;
}
