#include "habitdialog.h"
#include "widgets.h"
#include "digitfilter.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QLabel>
#include <QShowEvent>
#include <QPropertyAnimation>
#include <QTimer>
#include <QEasingCurve>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

HabitDialog::HabitDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Привычка"));
    setMinimumWidth(420);
    auto *root = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    form->setSpacing(12);
    m_name = new LogLineEdit(this);
    m_name->setPlaceholderText(QStringLiteral("Например, выпить стакан воды"));
    m_name->setMaxLength(HabitLimits::MAX_NAME_LENGTH);
    const QString namePattern = QStringLiteral("\\S(?:.{0,%1}\\S)?")
                                    .arg(HabitLimits::MAX_NAME_LENGTH - 2);
    m_name->setValidator(new QRegularExpressionValidator(QRegularExpression(namePattern), m_name));
    m_description = new QPlainTextEdit(this);
    m_description->setPlaceholderText(QStringLiteral("Короткое описание"));
    m_description->setMaximumHeight(90);
    form->addRow(QStringLiteral("Название"), m_name);
    form->addRow(QStringLiteral("Описание"), m_description);
    m_category = new QLineEdit(this);
    m_category->setMaxLength(HabitLimits::MAX_CATEGORY_LENGTH);
    m_category->setPlaceholderText(QStringLiteral("Например, здоровье"));
    form->addRow(QStringLiteral("Категория"), m_category);
    m_isActive = new QCheckBox(QStringLiteral("Привычка активна"), this);
    m_isActive->setChecked(true);
    form->addRow(QStringLiteral("Статус"), m_isActive);

    m_dailyTarget = new QSpinBox(this);
    m_dailyTarget->setRange(HabitLimits::MIN_DAILY_TARGET, HabitLimits::MAX_DAILY_TARGET);
    m_dailyTarget->setSuffix(QStringLiteral(" раз в день"));
    form->addRow(QStringLiteral("Дневная цель"), m_dailyTarget);
    m_filterToggle = new QCheckBox(QStringLiteral("Проверять ввод цели через фильтр событий"), this);
    m_filterToggle->setChecked(true);
    form->addRow(QString(), m_filterToggle);
    m_digitFilter = new DigitFilter(this);
    auto *targetEdit = m_dailyTarget->findChild<QLineEdit *>();
    targetEdit->installEventFilter(m_digitFilter);
    m_filterStatus = new QLabel(QStringLiteral("Цель задаётся числом от %1 до %2")
                                    .arg(HabitLimits::MIN_DAILY_TARGET)
                                    .arg(HabitLimits::MAX_DAILY_TARGET), this);
    m_filterStatus->setStyleSheet("color:#748198; font-size:11px;");
    form->addRow(QString(), m_filterStatus);
    connect(m_digitFilter, &DigitFilter::inputBlocked, this, [this](const QString &reason) {
        m_filterStatus->setText(QStringLiteral("Символ отклонён: %1").arg(reason));
    });
    connect(m_filterToggle, &QCheckBox::toggled, this, [this, targetEdit](bool enabled) {
        if (enabled) targetEdit->installEventFilter(m_digitFilter);
        else targetEdit->removeEventFilter(m_digitFilter);
    });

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
    m_category->setText(habit.category);
    m_isActive->setChecked(habit.isActive);
    m_dailyTarget->setValue(qBound(HabitLimits::MIN_DAILY_TARGET, habit.dailyTarget,
                                   HabitLimits::MAX_DAILY_TARGET));
    m_everyDay->setChecked(habit.everyDay);
    for (int i = 0; i < m_days.size(); ++i)
        m_days.at(i)->setChecked(habit.activeDays.contains(i + 1));
}

void HabitDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    m_fadingOut = false;
    setWindowOpacity(0.0);
    auto *fade = new QPropertyAnimation(this, "windowOpacity", this);
    fade->setDuration(170);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void HabitDialog::done(int result)
{
    if (m_fadingOut) return;
    m_fadingOut = true;
    auto *fade = new QPropertyAnimation(this, "windowOpacity", this);
    fade->setDuration(130);
    fade->setStartValue(windowOpacity());
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InCubic);
    connect(fade, &QPropertyAnimation::finished, this, [this, result] {
        QDialog::done(result);
    });
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

Habit HabitDialog::habit() const
{
    Habit result;
    result.name = m_name->text().trimmed();
    result.description = m_description->toPlainText().trimmed();
    result.category = m_category->text().trimmed();
    result.isActive = m_isActive->isChecked();
    result.dailyTarget = m_dailyTarget->value();
    result.everyDay = m_everyDay->isChecked();
    for (int i = 0; i < m_days.size(); ++i) {
        if (m_days.at(i)->isChecked())
            result.activeDays.append(i + 1);
    }
    return result;
}
