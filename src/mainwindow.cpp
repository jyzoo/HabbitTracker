#include "mainwindow.h"

#include "habitcard.h"
#include "habitdialog.h"
#include "widgets.h"

#include <QDate>
#include <QApplication>
#include <QCheckBox>
#include <QDebug>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QTime>
#include <QTimeEdit>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QVBoxLayout>
#include <QUuid>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setupUi();
    m_reminderController = new ReminderController(this);
    m_clockLabel->setText(QTime::currentTime().toString(QStringLiteral("HH:mm")));
    connect(m_reminderController, &ReminderController::clockUpdated, this,
            [this](const QString &timeText, const QDate &date) {
                m_clockLabel->setText(timeText);
                if (date != m_currentDate) {
                    m_currentDate = date;
                    refreshCards();
                    refreshSummary();
                }
            });
    connect(m_reminderController, &ReminderController::reminderTriggered, this, [this] {
        m_reminderStatus->setText(QStringLiteral("Пора уделить время своим привычкам."));
        QApplication::alert(this, 1000);
    });
    loadSampleHabits();
    refreshCards();
    refreshSummary();
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

QSize MainWindow::sizeHint() const
{
    return QSize(960, 720);
}

QSize MainWindow::minimumSizeHint() const
{
    return QSize(720, 580);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    QWidget *card = m_cardLayout && m_cardLayout->count() > 0
        ? m_cardLayout->itemAt(0)->widget() : nullptr;
    qDebug() << "[RESIZE] окно:" << event->size()
             << "список:" << (m_scrollArea ? m_scrollArea->size() : QSize())
             << "политика списка:" << (m_scrollArea
                    ? m_scrollArea->sizePolicy().horizontalPolicy()
                    : QSizePolicy::Preferred)
             << "карточка sizeHint/minimumSizeHint:"
             << (card ? card->sizeHint() : QSize())
             << (card ? card->minimumSizeHint() : QSize());
    qDebug() << "[SIZE] область списка =" << (m_scrollArea ? m_scrollArea->size() : QSize())
             << "полоса прогресса =" << (m_goalProgress ? m_goalProgress->size() : QSize())
             << "время напоминания =" << (m_reminderTime ? m_reminderTime->size() : QSize());
    qDebug() << "[POLICY] список ="
             << (m_scrollArea ? m_scrollArea->sizePolicy().horizontalPolicy() : QSizePolicy::Preferred)
             << "/"
             << (m_scrollArea ? m_scrollArea->sizePolicy().verticalPolicy() : QSizePolicy::Preferred)
             << "поле напоминаний ="
             << (m_reminderStatus ? m_reminderStatus->sizePolicy().horizontalPolicy() : QSizePolicy::Preferred)
             << "/"
             << (m_reminderStatus ? m_reminderStatus->sizePolicy().verticalPolicy() : QSizePolicy::Preferred);
}

void MainWindow::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && m_reminderController)
        m_reminderController->setClockUpdatesEnabled(!isMinimized());
}

void MainWindow::setupUi()
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(QStringLiteral("HabitTracker — привычки каждый день"));
    resize(960, 720);
    setMinimumSize(720, 580);
    setStyleSheet(R"(
        QWidget { background:#f4f6fb; color:#1e293b; }
        QLabel#pageTitle { color:#172235; font-size:25px; font-weight:700; }
        QLabel#sectionTitle { color:#172235; font-size:17px; font-weight:650; }
        QFrame#statCard { background:white; border:1px solid #e8ecf3; border-radius:14px; }
        QPushButton { background:#ffffff; border:1px solid #dfe5ee; border-radius:9px; padding:8px 12px; color:#344258; }
        QPushButton#primaryButton { background:#4d68e8; color:white; border:0; font-weight:600; padding:10px 16px; }
        QPushButton#completeButton { background:#4d68e8; color:white; border:0; font-weight:600; }
        QPushButton#quietButton { border:0; background:transparent; color:#75839a; }
        QProgressBar { border:0; background:#e9edf5; border-radius:5px; height:9px; }
        QProgressBar::chunk { background:#5873ef; border-radius:5px; }
        QScrollArea { border:0; background:transparent; }
        QScrollArea > QWidget > QWidget { background:transparent; }
        QFrame#demoPanel { background:#edf0f7; border-radius:10px; }
    )");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(30, 22, 30, 20);
    root->setSpacing(15);
    auto *header = new QHBoxLayout;
    auto *heading = new QVBoxLayout;
    auto *eyebrow = new QLabel(QStringLiteral("ВАШ РИТМ И ВАШИ ПРИВЫЧКИ"), this);
    eyebrow->setStyleSheet("color:#718096; font-size:12px;");
    auto *title = new QLabel(QStringLiteral("Сегодня — хороший день"), this);
    title->setObjectName("pageTitle");
    m_dateLabel = new QLabel(this);
    m_dateLabel->setStyleSheet("color:#718096; font-size:12px;");
    m_dateLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    heading->addWidget(eyebrow);
    heading->addWidget(title);
    heading->addWidget(m_dateLabel);
    header->addLayout(heading);
    header->addStretch();
    auto *addButton = new QPushButton(QStringLiteral("＋  Новая привычка"), this);
    addButton->setObjectName("primaryButton");
    addButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addHabit);
    header->addWidget(addButton);
    m_clockLabel = new QLabel(QStringLiteral("--:--"), this);
    m_clockLabel->setStyleSheet("font-size:20px; font-weight:650; color:#536783;");
    m_clockLabel->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    header->addWidget(m_clockLabel);
    root->addLayout(header);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(12);
    m_countValue = makeStat(stats, QStringLiteral("Активных привычек"));
    m_doneValue = makeStat(stats, QStringLiteral("Выполнено сегодня"));
    m_goalValue = makeStat(stats, QStringLiteral("Дневная цель"));
    root->addLayout(stats);

    auto *goalPanel = new QFrame(this);
    goalPanel->setObjectName("statCard");
    auto *goalLayout = new QHBoxLayout(goalPanel);
    goalLayout->setContentsMargins(17, 12, 17, 12);
    goalLayout->addWidget(new QLabel(QStringLiteral("Прогресс на сегодня"), goalPanel));
    goalLayout->addStretch();
    m_goalProgress = new QProgressBar(goalPanel);
    m_goalProgress->setRange(0, 100);
    m_goalProgress->setTextVisible(false);
    m_goalProgress->setMaximumWidth(360);
    m_goalProgress->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    goalLayout->addWidget(m_goalProgress);
    root->addWidget(goalPanel);
    root->addSpacing(2);

    auto *reminderRow = new QHBoxLayout;
    m_reminderCheck = new QCheckBox(QStringLiteral("Напоминать каждый день"), this);
    m_reminderTime = new QTimeEdit(QTime(20, 0), this);
    m_reminderTime->setDisplayFormat(QStringLiteral("HH:mm"));
    m_reminderTime->setEnabled(false);
    m_reminderTime->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_reminderStatus = new QLabel(QStringLiteral("Напоминания выключены"), this);
    m_reminderStatus->setStyleSheet("color:#718096; font-size:12px;");
    m_reminderStatus->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Minimum);
    reminderRow->addWidget(m_reminderCheck);
    reminderRow->addWidget(m_reminderTime);
    reminderRow->addStretch();
    reminderRow->addWidget(m_reminderStatus);
    root->addLayout(reminderRow);
    connect(m_reminderCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        m_reminderTime->setEnabled(enabled);
        m_reminderController->setReminderEnabled(enabled);
        m_reminderStatus->setText(enabled ? QStringLiteral("Напоминание запланировано")
                                          : QStringLiteral("Напоминания выключены"));
    });
    connect(m_reminderTime, &QTimeEdit::timeChanged, this,
            [this](const QTime &time) { m_reminderController->setReminderTime(time); });

    auto *listHeading = new QHBoxLayout;
    auto *listTitle = new QLabel(QStringLiteral("Ваши привычки"), this);
    listTitle->setObjectName("sectionTitle");
    listHeading->addWidget(listTitle);
    listHeading->addStretch();
    listHeading->addWidget(new QLabel(QStringLiteral("Отметьте выполненное за сегодня"), this));
    root->addLayout(listHeading);

    m_cardHost = new QWidget(this);
    m_cardLayout = new QVBoxLayout(m_cardHost);
    m_cardLayout->setContentsMargins(1, 1, 8, 1);
    m_cardLayout->setSpacing(10);
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_scrollArea->setWidget(m_cardHost);
    root->addWidget(m_scrollArea, 1);

    auto *demoRow = new QHBoxLayout;
    m_demoCaption = new QLabel(QStringLiteral("Демо владения объектами Qt:"), this);
    m_demoCaption->setStyleSheet("color:#718096; font-size:12px;");
    demoRow->addWidget(m_demoCaption);
    m_demoPanel = new LogPanel(QStringLiteral("demoOwnerPanel"), this);
    m_demoPanel->setObjectName("demoPanel");
    auto *demoLayout = new QHBoxLayout(m_demoPanel);
    demoLayout->setContentsMargins(6, 3, 6, 3);
    m_demoMovable = new LogButton(QStringLiteral("Дочерняя кнопка"), m_demoPanel);
    demoLayout->addWidget(m_demoMovable);
    auto *moveButton = new QPushButton(QStringLiteral("setParent ↔ окно"), this);
    connect(moveButton, &QPushButton::clicked, this, &MainWindow::moveDemoWidget);
    m_demoDeleteButton = new LogButton(QStringLiteral("Удалить панель-владельца"), this);
    connect(m_demoDeleteButton, &QPushButton::clicked, this, &MainWindow::deleteDemoPanel);
    demoRow->addWidget(m_demoPanel);
    demoRow->addWidget(moveButton);
    demoRow->addWidget(m_demoDeleteButton);
    demoRow->addStretch();
    root->addLayout(demoRow);
}

QLabel *MainWindow::makeStat(QHBoxLayout *layout, const QString &caption)
{
    auto *card = new QFrame(this);
    card->setObjectName("statCard");
    auto *column = new QVBoxLayout(card);
    column->setContentsMargins(16, 10, 16, 10);
    auto *value = new QLabel(QStringLiteral("0"), card);
    value->setStyleSheet("font-size:23px; font-weight:700; color:#1b2940;");
    auto *label = new QLabel(caption, card);
    label->setStyleSheet("font-size:12px; color:#788598;");
    column->addWidget(value);
    column->addWidget(label);
    layout->addWidget(card, 1);
    return value;
}

void MainWindow::loadSampleHabits()
{
    const QDate today = QDate::currentDate();
    auto sample = [today](const QString &id, const QString &name, const QString &description,
                          int streak, bool completed) {
        Habit habit;
        habit.id = id;
        habit.name = name;
        habit.description = description;
        habit.everyDay = true;
        habit.activeDays = {1, 2, 3, 4, 5, 6, 7};
        habit.createdOn = today.addDays(-streak);
        for (int day = 1; day <= streak; ++day)
            habit.completedDates.append(today.addDays(-day).toString(Qt::ISODate));
        if (completed)
            habit.completedDates.append(today.toString(Qt::ISODate));
        return habit;
    };
    m_habits = {
        sample("water", QStringLiteral("Выпить 2 литра воды"), QStringLiteral("Поддерживать водный баланс в течение дня"), 4, true),
        sample("reading", QStringLiteral("Читать 30 минут"), QStringLiteral("Выбрать книгу и уделить время чтению"), 7, false),
        sample("exercise", QStringLiteral("Утренняя зарядка"), QStringLiteral("Небольшая разминка перед началом дня"), 2, false),
        sample("coding", QStringLiteral("Изучать программирование"), QStringLiteral("Практика C++ и Qt хотя бы полчаса"), 1, false)
    };
}

void MainWindow::refreshCards()
{
    for (const auto &connection : std::as_const(m_completionConnections))
        QObject::disconnect(connection);
    m_completionConnections.clear();
    m_cards.clear();
    while (QLayoutItem *item = m_cardLayout->takeAt(0)) {
        if (auto *widget = item->widget()) {
            m_cardLayout->removeWidget(widget);
            widget->deleteLater();
        }
        delete item;
    }
    for (const Habit &habit : std::as_const(m_habits)) {
        auto *card = new HabitCard(habit, m_cardHost);
        card->setCompleted(habit.isCompletedOn(QDate::currentDate()), habit.currentStreak());
        m_cards.insert(habit.id, card);
        connectCompletionAction(card, habit.isCompletedOn(QDate::currentDate()));
        connect(card, &HabitCard::editRequested, this, &MainWindow::editHabit);
        connect(card, &HabitCard::deleteRequested, this, &MainWindow::removeHabit);
        m_cardLayout->addWidget(card);
    }
    m_cardLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Minimum,
                                               QSizePolicy::Expanding));
}

void MainWindow::refreshSummary()
{
    const QDate today = QDate::currentDate();
    m_currentDate = today;
    m_dateLabel->setText(QLocale(QLocale::Russian).toString(today, QStringLiteral("dddd, d MMMM yyyy")));
    int done = 0;
    for (const Habit &habit : std::as_const(m_habits))
        done += habit.isCompletedOn(today) ? 1 : 0;
    const int total = m_habits.size();
    const int percent = total == 0 ? 0 : done * 100 / total;
    m_countValue->setText(QString::number(total));
    m_doneValue->setText(QStringLiteral("%1 / %2").arg(done).arg(total));
    m_goalValue->setText(QStringLiteral("%1%").arg(percent));
    m_goalProgress->setValue(percent);
}

Habit *MainWindow::findHabit(const QString &id)
{
    for (Habit &habit : m_habits)
        if (habit.id == id)
            return &habit;
    return nullptr;
}

void MainWindow::addHabit()
{
    HabitDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    Habit habit = dialog.habit();
    if (habit.name.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Название привычки"), QStringLiteral("Введите название привычки."));
        return;
    }
    habit.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    habit.createdOn = QDate::currentDate();
    m_habits.append(habit);
    refreshCards();
    refreshSummary();
}

void MainWindow::editHabit(const QString &id)
{
    Habit *existing = findHabit(id);
    if (!existing)
        return;
    HabitDialog dialog(this);
    dialog.setHabit(*existing);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const Habit changes = dialog.habit();
    if (changes.name.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Название привычки"), QStringLiteral("Введите название привычки."));
        return;
    }
    existing->name = changes.name;
    existing->description = changes.description;
    existing->everyDay = changes.everyDay;
    existing->activeDays = changes.activeDays;
    refreshCards();
}

void MainWindow::removeHabit(const QString &id)
{
    for (qsizetype i = 0; i < m_habits.size(); ++i) {
        if (m_habits.at(i).id == id) {
            m_habits.removeAt(i);
            refreshCards();
            refreshSummary();
            return;
        }
    }
}

void MainWindow::toggleHabit(const QString &id)
{
    Habit *habit = findHabit(id);
    if (!habit)
        return;
    habit->isCompletedOn(QDate::currentDate()) ? undoHabitDone(id) : markHabitDone(id);
}

void MainWindow::markHabitDone(const QString &id)
{
    Habit *habit = findHabit(id);
    if (!habit || habit->isCompletedOn(QDate::currentDate()))
        return;
    habit->completedDates.append(QDate::currentDate().toString(Qt::ISODate));
    if (m_cards.contains(id) && !m_cards.value(id).isNull()) {
        m_cards.value(id)->setCompleted(true, habit->currentStreak());
        connectCompletionAction(m_cards.value(id), true);
    }
    refreshSummary();
}

void MainWindow::undoHabitDone(const QString &id)
{
    Habit *habit = findHabit(id);
    if (!habit)
        return;
    habit->completedDates.removeAll(QDate::currentDate().toString(Qt::ISODate));
    if (m_cards.contains(id) && !m_cards.value(id).isNull()) {
        m_cards.value(id)->setCompleted(false, habit->currentStreak());
        connectCompletionAction(m_cards.value(id), false);
    }
    refreshSummary();
}

void MainWindow::connectCompletionAction(HabitCard *card, bool completed)
{
    const QString id = card->habitId();
    if (m_completionConnections.contains(id))
        QObject::disconnect(m_completionConnections.take(id));
    const QMetaObject::Connection connection = completed
        ? connect(card, &HabitCard::completeRequested, this,
                  [this](const QString &habitId) { undoHabitDone(habitId); })
        : connect(card, &HabitCard::completeRequested, this,
                  [this](const QString &habitId) { markHabitDone(habitId); });
    m_completionConnections.insert(id, connection);
}

void MainWindow::moveDemoWidget()
{
    if (m_demoMovable.isNull())
        return;
    if (!m_demoPanel.isNull() && m_demoMovable->parentWidget() == m_demoPanel.data()) {
        m_demoPanel->layout()->removeWidget(m_demoMovable.data());
        m_demoMovable->setParent(this);
        m_demoMovable->setText(QStringLiteral("Владелец: главное окно"));
        layout()->addWidget(m_demoMovable.data());
    } else if (!m_demoPanel.isNull()) {
        layout()->removeWidget(m_demoMovable.data());
        m_demoMovable->setParent(m_demoPanel.data());
        m_demoMovable->setText(QStringLiteral("Дочерняя кнопка"));
        m_demoPanel->layout()->addWidget(m_demoMovable.data());
    }
    m_demoMovable->show();
    qDebug() << "[SET_PARENT] новый владелец:" << m_demoMovable->parentWidget()->objectName();
}

void MainWindow::deleteDemoPanel()
{
    if (m_demoPanel.isNull())
        return;
    qDebug() << "[DELETE_LATER] запрос удаления панели-владельца";
    m_demoPanel->deleteLater();
    m_demoDeleteButton->setEnabled(false);
}
