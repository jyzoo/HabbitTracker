#include "habitdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>

HabitDialog::HabitDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Привычка"));
    setMinimumWidth(420);
    auto *root = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    form->setSpacing(12);
    m_name = new QLineEdit(this);
    m_name->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_name->setPlaceholderText(QStringLiteral("Например, выпить стакан воды"));
    m_description = new QPlainTextEdit(this);
    m_description->setPlaceholderText(QStringLiteral("Короткое описание"));
    m_description->setMaximumHeight(90);
    m_description->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    form->addRow(QStringLiteral("Название"), m_name);
    form->addRow(QStringLiteral("Описание"), m_description);

    m_everyDay = new QCheckBox(QStringLiteral("Каждый день"), this);
    m_everyDay->setChecked(true);
    form->addRow(QStringLiteral("Расписание"), m_everyDay);
    auto *daysRow = new QHBoxLayout;
    const QStringList dayNames = {QStringLiteral("Пн"), QStringLiteral("Вт"),
                                  QStringLiteral("Ср"), QStringLiteral("Чт"),
                                  QStringLiteral("Пт"), QStringLiteral("Сб"),
                                  QStringLiteral("Вс")};
    for (int i = 0; i < dayNames.size(); ++i) {
        auto *day = new QCheckBox(dayNames.at(i), this);
        day->setChecked(i < 5);
        m_days.append(day);
        daysRow->addWidget(day);
    }
    form->addRow(QStringLiteral("Выбранные дни"), daysRow);
    connect(m_everyDay, &QCheckBox::toggled, this, [this](bool everyDay) {
        for (auto *day : m_days)
            day->setEnabled(!everyDay);
    });
    root->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel,
                                         Qt::Horizontal, this);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);
}

void HabitDialog::setHabit(const Habit &habit)
{
    m_name->setText(habit.name);
    m_description->setPlainText(habit.description);
    m_everyDay->setChecked(habit.everyDay);
    for (int i = 0; i < m_days.size(); ++i)
        m_days.at(i)->setChecked(habit.activeDays.contains(i + 1));
}

Habit HabitDialog::habit() const
{
    Habit result;
    result.name = m_name->text().trimmed();
    result.description = m_description->toPlainText().trimmed();
    result.everyDay = m_everyDay->isChecked();
    for (int i = 0; i < m_days.size(); ++i) {
        if (m_days.at(i)->isChecked())
            result.activeDays.append(i + 1);
    }
    return result;
}
