#ifndef HABITDIALOG_H
#define HABITDIALOG_H

#include "habit.h"

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QDialogButtonBox;

class HabitDialog : public QDialog
{
    Q_OBJECT
public:
    explicit HabitDialog(QWidget *parent = nullptr);
    void setHabit(const Habit &habit);
    Habit habit() const;

private:
    QLineEdit *m_name = nullptr;
    QPlainTextEdit *m_description = nullptr;
    QCheckBox *m_everyDay = nullptr;
    QList<QCheckBox *> m_days;
};

#endif // HABITDIALOG_H
