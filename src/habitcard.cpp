#include "habitcard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QSizePolicy>
#include <QVBoxLayout>

HabitCard::HabitCard(const Habit &habit, QWidget *parent)
    : QFrame(parent), m_habit(habit)
{
    qDebug() << "[CREATE] HabitCard" << habit.id << habit.name;
    setObjectName(QStringLiteral("habitCard_%1").arg(habit.id));
    setProperty("class", "habitCard");
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    setMinimumSize(320, 86);
    setStyleSheet("QFrame.habitCard { background:#fff; border:1px solid #e6eaf0; border-radius:14px; }"
                  "QFrame.habitCard QLabel { border:none; }");
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(18, 14, 14, 14);
    row->setSpacing(12);
    auto *text = new QVBoxLayout;
    text->setSpacing(4);
    m_nameLabel = new QLabel(habit.name, this);
    m_nameLabel->setStyleSheet("font-size:15px; font-weight:650; color:#192638;");
    m_descriptionLabel = new QLabel(habit.description, this);
    m_descriptionLabel->setWordWrap(true);
    m_descriptionLabel->setStyleSheet("color:#788598;");
    m_metaLabel = new QLabel(this);
    m_metaLabel->setStyleSheet("color:#75839a; font-size:11px;");
    text->addWidget(m_nameLabel);
    text->addWidget(m_descriptionLabel);
    text->addWidget(m_metaLabel);
    row->addLayout(text, 1);
    auto *edit = new QPushButton(QStringLiteral("Изменить"), this);
    auto *remove = new QPushButton(QStringLiteral("Удалить"), this);
    m_completeButton = new QPushButton(this);
    edit->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    remove->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_completeButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    edit->setObjectName("quietButton");
    remove->setObjectName("quietButton");
    m_completeButton->setObjectName("completeButton");
    row->addWidget(edit);
    row->addWidget(remove);
    row->addWidget(m_completeButton);
    connect(m_completeButton, &QPushButton::clicked, this,
            [this] { emit completeRequested(m_habit.id); });
    connect(edit, &QPushButton::clicked, this,
            [this] { emit editRequested(m_habit.id); });
    connect(remove, &QPushButton::clicked, this,
            [this] { emit deleteRequested(m_habit.id); });
}

QSize HabitCard::sizeHint() const
{
    return QSize(680, 104);
}

QSize HabitCard::minimumSizeHint() const
{
    return QSize(320, 86);
}

void HabitCard::setCompleted(bool completed, int streak)
{
    m_completeButton->setText(completed ? QStringLiteral("✓ Выполнено") : QStringLiteral("Отметить"));
    m_completeButton->setProperty("completed", completed);
    m_completeButton->style()->unpolish(m_completeButton);
    m_completeButton->style()->polish(m_completeButton);
    m_metaLabel->setText(QStringLiteral("Серия: %1 дн.   ·   Создана %2")
                             .arg(streak).arg(m_habit.createdOn.toString("dd.MM.yyyy")));
}
