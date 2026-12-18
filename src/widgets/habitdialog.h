#ifndef HABITDIALOG_H
#define HABITDIALOG_H

#include "habit.h"

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QDialogButtonBox;
class QSpinBox;
class DigitFilter;
class QLabel;

// Диалог создания и редактирования привычки с проверкой пользовательского ввода.
class HabitDialog : public QDialog
{
    Q_OBJECT
public:
    explicit HabitDialog(QWidget *parent = nullptr);
    // Заполняет форму значениями существующей привычки.
    void setHabit(const Habit &habit);
    // Возвращает значения формы после проверки виджетами ввода.
    Habit habit() const;
    void showEvent(QShowEvent *event) override;
    void done(int result) override;

private:
    QLineEdit *m_name = nullptr;
    QLineEdit *m_category = nullptr;
    QPlainTextEdit *m_description = nullptr;
    QSpinBox *m_dailyTarget = nullptr;
    QCheckBox *m_filterToggle = nullptr;
    DigitFilter *m_digitFilter = nullptr;
    QLabel *m_filterStatus = nullptr;
    bool m_fadingOut = false;
    QCheckBox *m_everyDay = nullptr;
    QCheckBox *m_isActive = nullptr;
    QList<QCheckBox *> m_days;
};

#endif // HABITDIALOG_H
