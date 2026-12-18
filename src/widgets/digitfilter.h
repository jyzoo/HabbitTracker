#ifndef DIGITFILTER_H
#define DIGITFILTER_H

#include <QObject>

// Перехватывает сочетание поиска и сообщает главному окну о запросе.
class HotkeyFilter : public QObject
{
    Q_OBJECT
public:
    explicit HotkeyFilter(QObject *parent = nullptr) : QObject(parent) {}
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void findRequested();
};

// Разрешает только цифровой ввод в поле дневной цели привычки.
class DigitFilter : public QObject
{
    Q_OBJECT
public:
    explicit DigitFilter(QObject *parent = nullptr) : QObject(parent) {}
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void inputBlocked(const QString &reason);
    void mouseObserved(const QString &details);
};

#endif // DIGITFILTER_H
