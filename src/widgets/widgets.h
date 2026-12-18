#ifndef WIDGETS_H
#define WIDGETS_H

#include <QDebug>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

// Демонстрационная метка, журналирующая события Qt.
class LogLabel : public QLabel
{
public:
    explicit LogLabel(const QString &text, QWidget *parent = nullptr)
        : QLabel(text, parent)
    {
        qDebug() << "[CREATE] LogLabel" << text;
    }
    ~LogLabel() override { qDebug() << "[DESTROY] LogLabel" << text(); }
};

// Демонстрационная кнопка, журналирующая события и смену владельца.
class LogButton : public QPushButton
{
public:
    explicit LogButton(const QString &text, QWidget *parent = nullptr)
        : QPushButton(text, parent)
    {
        qDebug() << "[CREATE] LogButton" << text;
    }
    ~LogButton() override { qDebug() << "[DESTROY] LogButton" << text(); }
};

// Поле ввода для демонстрации событий и владения объектом.
class LogLineEdit : public QLineEdit
{
public:
    explicit LogLineEdit(QWidget *parent = nullptr) : QLineEdit(parent)
    {
        qDebug() << "[CREATE] LogLineEdit";
    }
    ~LogLineEdit() override { qDebug() << "[DESTROY] LogLineEdit"; }
};

// Панель демонстрации родительского владения виджетами Qt.
class LogPanel : public QFrame
{
public:
    explicit LogPanel(const QString &name, QWidget *parent = nullptr)
        : QFrame(parent)
    {
        setObjectName(name);
        setFrameShape(QFrame::NoFrame);
        qDebug() << "[CREATE] LogPanel" << name;
    }
    ~LogPanel() override { qDebug() << "[DESTROY] LogPanel" << objectName(); }
};

#endif // WIDGETS_H
