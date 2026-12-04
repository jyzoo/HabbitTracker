#include "mainwindow.h"

#include "habitdelegate.h"
#include "habitdialog.h"
#include "widgets.h"
#include "widgets.h"

#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QEvent>
#include <QDebug>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QTimeEdit>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    m_model = new HabitModel(this);
    setupUi();
    m_reminderController = new ReminderController(this);
    m_clockLabel->setText(QTime::currentTime().toString(QStringLiteral("HH:mm")));

    connect(m_reminderController, &ReminderController::clockUpdated, this,
            [this](const QString &timeText, const QDate &date) {
                m_clockLabel->setText(timeText);
                if (date != m_currentDate) {
                    m_currentDate = date;
                    m_model->setCurrentDate(date);
                    refreshSummary();
                    updateSelectedActions();
                }
            });
    connect(m_reminderController, &ReminderController::reminderTriggered, this, [this] {
        m_reminderStatus->setText(QStringLiteral("Пора уделить время своим привычкам."));
        QApplication::alert(this, 1000);
        qDebug() << "[REMINDER] настало заданное время";
    });
    connect(m_model, &QAbstractItemModel::dataChanged, this, [this] {
        refreshSummary();
        updateSelectedActions();
    });
    connect(m_model, &QAbstractItemModel::rowsInserted, this, [this] {
        refreshSummary();
        updateSelectedActions();
    });
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, [this] {
        refreshSummary();
        updateSelectedActions();
    });
    connect(m_habitView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this] { updateSelectedActions(); });

    m_currentDate = QDate::currentDate();
    refreshSummary();
    updateSelectedActions();
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow; дочерние виджеты и модель удалятся автоматически";
}

QSize MainWindow::sizeHint() const
{
    return QSize(1000, 780);
}

QSize MainWindow::minimumSizeHint() const
{
    return QSize(720, 600);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    qDebug() << "[RESIZE] окно:" << event->size()
             << "список:" << (m_habitView ? m_habitView->size() : QSize())
             << "политика списка:" << (m_habitView
                    ? m_habitView->sizePolicy().horizontalPolicy()
                    : QSizePolicy::Preferred)
             << "sizeHint/minimumSizeHint:"
             << (m_habitView ? m_habitView->sizeHint() : QSize())
             << (m_habitView ? m_habitView->minimumSizeHint() : QSize());
    qDebug() << "[SIZE] список =" << (m_habitView ? m_habitView->size() : QSize())
             << "progress =" << (m_goalProgress ? m_goalProgress->size() : QSize())
             << "время напоминания =" << (m_reminderTime ? m_reminderTime->size() : QSize());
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
    resize(1000, 780);
    setMinimumSize(720, 600);
    setStyleSheet(R"(
        QWidget { background:#f4f6fb; color:#1e293b; }
        QLabel#eyebrow { color:#718096; font-size:12px; }
        QLabel#pageTitle { color:#172235; font-size:25px; font-weight:700; }
        QLabel#sectionTitle { color:#172235; font-size:17px; font-weight:650; }
        QFrame#statCard { background:white; border:1px solid #e8ecf3; border-radius:14px; }
        QLabel#statValue { color:#1b2940; font-size:24px; font-weight:700; }
        QLabel#statCaption { color:#788598; font-size:12px; }
        QPushButton { background:#ffffff; border:1px solid #dfe5ee; border-radius:9px; padding:8px 12px; color:#344258; }
        QPushButton:hover { background:#f0f4fa; }
        QPushButton#primaryButton { background:#4d68e8; color:white; border:0; font-weight:600; padding:10px 16px; }
        QPushButton#primaryButton:hover { background:#3e58d3; }
        QPushButton#completeButton { background:#4d68e8; color:white; border:0; font-weight:600; min-width:154px; }
        QPushButton#completeButton:disabled { background:#eef1f6; color:#9aa4b2; }
        QPushButton#quietButton { border:0; background:transparent; color:#75839a; }
        QProgressBar { border:0; background:#e9edf5; border-radius:5px; height:9px; text-align:center; }
        QProgressBar::chunk { background:#5873ef; border-radius:5px; }
        QListView { border:0; background:transparent; outline:0; }
        QFrame#demoPanel { background:#edf0f7; border-radius:10px; }
    )");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(32, 24, 32, 22);
    root->setSpacing(15);

    auto *header = new QHBoxLayout;
    auto *heading = new QVBoxLayout;
    auto *eyebrow = new QLabel(QStringLiteral("ВАШ РИТМ И ВАШИ ПРИВЫЧКИ"), this);
    eyebrow->setObjectName("eyebrow");
    auto *title = new QLabel(QStringLiteral("Сегодня — хороший день"), this);
    title->setObjectName("pageTitle");
    m_dateLabel = new LogLabel(QString(), this);
    m_dateLabel->setObjectName("eyebrow");
    m_dateLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    heading->addWidget(eyebrow);
    heading->addWidget(title);
    heading->addSpacing(2);
    heading->addWidget(m_dateLabel);
    header->addLayout(heading);
    header->addStretch();
    auto *addButton = new QPushButton(QStringLiteral("＋  Новая привычка"), this);
    addButton->setObjectName("primaryButton");
    addButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addHabit);
    header->addWidget(addButton, 0, Qt::AlignVCenter);
    m_clockLabel = new QLabel(QStringLiteral("--:--"), this);
    m_clockLabel->setStyleSheet("font-size:20px; font-weight:650; color:#536783;");
    m_clockLabel->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    header->addWidget(m_clockLabel, 0, Qt::AlignRight | Qt::AlignVCenter);
    root->addLayout(header);

    auto *stats = new QHBoxLayout;
    stats->setSpacing(12);
    auto makeStat = [this, stats](const QString &caption, QLabel **value) {
        auto *card = new QFrame(this);
        card->setObjectName("statCard");
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(17, 12, 17, 12);
        layout->setSpacing(2);
        *value = new QLabel(QStringLiteral("0"), card);
        (*value)->setObjectName("statValue");
        auto *label = new QLabel(caption, card);
        label->setObjectName("statCaption");
        layout->addWidget(*value);
        layout->addWidget(label);
        stats->addWidget(card, 1);
    };
    makeStat(QStringLiteral("Активных привычек"), &m_countValue);
    makeStat(QStringLiteral("Выполнено сегодня"), &m_doneValue);
    makeStat(QStringLiteral("Дневная цель"), &m_goalValue);
    root->addLayout(stats);

    auto *goalPanel = new QFrame(this);
    goalPanel->setObjectName("statCard");
    auto *goalLayout = new QVBoxLayout(goalPanel);
    goalLayout->setContentsMargins(17, 11, 17, 11);
    auto *goalRow = new QHBoxLayout;
    auto *goalLabel = new QLabel(QStringLiteral("Прогресс на сегодня"), goalPanel);
    goalLabel->setObjectName("statCaption");
    goalRow->addWidget(goalLabel);
    goalRow->addStretch();
    m_goalProgress = new QProgressBar(goalPanel);
    m_goalProgress->setRange(0, 100);
    m_goalProgress->setTextVisible(false);
    m_goalProgress->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_goalProgress->setMaximumWidth(360);
    goalRow->addWidget(m_goalProgress);
    goalLayout->addLayout(goalRow);
    root->addWidget(goalPanel);

    auto *reminderRow = new QHBoxLayout;
    m_reminderCheck = new QCheckBox(QStringLiteral("Напоминать каждый день"), this);
    m_reminderCheck->setStyleSheet("color:#536177;");
    m_reminderTime = new QTimeEdit(QTime(20, 0), this);
    m_reminderTime->setDisplayFormat(QStringLiteral("HH:mm"));
    m_reminderTime->setEnabled(false);
    m_reminderTime->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_reminderStatus = new QLabel(QStringLiteral("Напоминания выключены"), this);
    m_reminderStatus->setObjectName("eyebrow");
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
    auto *hint = new QLabel(QStringLiteral("Двойной клик по названию — быстрое редактирование"), this);
    hint->setObjectName("eyebrow");
    listHeading->addWidget(hint);
    root->addLayout(listHeading);

    m_habitView = new QListView(this);
    m_habitView->setObjectName("habitListView");
    m_habitView->setModel(m_model);
    m_habitView->setItemDelegate(new HabitDelegate(m_habitView));
    m_habitView->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_habitView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_habitView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_habitView->setSpacing(2);
    m_habitView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    root->addWidget(m_habitView, 1);

    auto *actions = new QHBoxLayout;
    m_completeButton = new QPushButton(this);
    m_completeButton->setObjectName("completeButton");
    m_editButton = new QPushButton(QStringLiteral("Изменить привычку"), this);
    m_editButton->setObjectName("quietButton");
    m_removeButton = new QPushButton(QStringLiteral("Удалить"), this);
    m_removeButton->setObjectName("quietButton");
    connect(m_editButton, &QPushButton::clicked, this, &MainWindow::editSelectedHabit);
    connect(m_removeButton, &QPushButton::clicked, this, &MainWindow::removeSelectedHabit);
    actions->addWidget(m_completeButton);
    actions->addSpacing(8);
    actions->addWidget(m_editButton);
    actions->addWidget(m_removeButton);
    actions->addStretch();
    root->addLayout(actions);

    // Interactive ownership demonstration for Lab 2.
    m_demoRowLayout = new QHBoxLayout;
    auto *demoCaption = new QLabel(QStringLiteral("Демо владения объектами Qt:"), this);
    demoCaption->setObjectName("eyebrow");
    m_demoRowLayout->addWidget(demoCaption);
    m_demoPanel = new LogPanel(QStringLiteral("demoOwnerPanel"), this);
    m_demoPanel->setObjectName("demoPanel");
    auto *demoLayout = new QHBoxLayout(m_demoPanel);
    demoLayout->setContentsMargins(6, 3, 6, 3);
    m_demoMovable = new LogButton(QStringLiteral("Перемещаемый дочерний виджет"), m_demoPanel);
    demoLayout->addWidget(m_demoMovable);
    auto *moveButton = new QPushButton(QStringLiteral("setParent ↔ окно"), this);
    connect(moveButton, &QPushButton::clicked, this, &MainWindow::moveDemoWidget);
    m_demoOwnerButton = new LogButton(QStringLiteral("Удалить панель-владельца"), this);
    connect(m_demoOwnerButton, &QPushButton::clicked, this, &MainWindow::deleteDemoPanel);
    m_demoRowLayout->addWidget(m_demoPanel);
    m_demoRowLayout->addWidget(moveButton);
    m_demoRowLayout->addWidget(m_demoOwnerButton);
    m_demoRowLayout->addStretch();
    root->addLayout(m_demoRowLayout);
}

void MainWindow::refreshSummary()
{
    const QDate today = QDate::currentDate();
    m_dateLabel->setText(QLocale(QLocale::Russian).toString(
        today, QStringLiteral("dddd, d MMMM yyyy")));
    m_currentDate = today;
    m_model->setCurrentDate(today);

    int done = 0;
    int scheduled = 0;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const QModelIndex index = m_model->index(row, 0);
        if (!index.data(HabitModel::ScheduledRole).toBool())
            continue;
        ++scheduled;
        done += index.data(HabitModel::CompletedRole).toBool() ? 1 : 0;
    }
    const int total = m_model->rowCount();
    const int percent = scheduled == 0 ? 100 : done * 100 / scheduled;
    m_countValue->setText(QString::number(total));
    m_doneValue->setText(QStringLiteral("%1 / %2").arg(done).arg(scheduled));
    m_goalValue->setText(QStringLiteral("%1%").arg(percent));
    m_goalProgress->setValue(percent);
}

void MainWindow::addHabit()
{
    HabitDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    Habit habit = dialog.habit();
    if (habit.name.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Название привычки"),
                                 QStringLiteral("Введите название привычки."));
        return;
    }
    m_model->insertHabit(habit);
    m_habitView->setCurrentIndex(m_model->index(m_model->rowCount() - 1, 0));
}

void MainWindow::editSelectedHabit()
{
    const QModelIndex current = m_habitView->currentIndex();
    if (!current.isValid())
        return;
    HabitDialog dialog(this);
    dialog.setHabit(m_model->habitAt(current.row()));
    if (dialog.exec() != QDialog::Accepted)
        return;
    const Habit changes = dialog.habit();
    if (changes.name.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Название привычки"),
                                 QStringLiteral("Введите название привычки."));
        return;
    }
    m_model->updateHabit(current.row(), changes);
}

void MainWindow::removeSelectedHabit()
{
    const QModelIndex current = m_habitView->currentIndex();
    if (!current.isValid())
        return;
    m_model->removeRow(current.row());
}

void MainWindow::updateSelectedActions()
{
    const QModelIndex current = m_habitView->currentIndex();
    const bool hasCurrent = current.isValid();
    m_editButton->setEnabled(hasCurrent);
    m_removeButton->setEnabled(hasCurrent);
    m_completeButton->setEnabled(hasCurrent);
    if (!hasCurrent) {
        QObject::disconnect(m_completionConnection);
        m_completeButton->setText(QStringLiteral("Выберите привычку"));
        return;
    }
    const bool completed = current.data(HabitModel::CompletedRole).toBool();
    m_completeButton->setText(completed ? QStringLiteral("Отменить выполнение")
                                       : QStringLiteral("Отметить выполненной"));
    connectCompletionAction(completed);
}

void MainWindow::connectCompletionAction(bool completed)
{
    QObject::disconnect(m_completionConnection);
    // Reassign this same button signal to the state-specific operation.
    m_completionConnection = completed
        ? connect(m_completeButton, &QPushButton::clicked, this,
                  &MainWindow::undoSelectedCompletion)
        : connect(m_completeButton, &QPushButton::clicked, this,
                  &MainWindow::markSelectedCompleted);
}

void MainWindow::markSelectedCompleted()
{
    const QModelIndex current = m_habitView->currentIndex();
    if (current.isValid())
        m_model->setData(current, true, HabitModel::CompletedRole);
}

void MainWindow::undoSelectedCompletion()
{
    const QModelIndex current = m_habitView->currentIndex();
    if (current.isValid())
        m_model->setData(current, false, HabitModel::CompletedRole);
}

void MainWindow::moveDemoWidget()
{
    if (m_demoMovable.isNull()) {
        qDebug() << "[SET_PARENT] Демо-виджет уже уничтожен";
        return;
    }
    if (!m_demoPanel.isNull() && m_demoMovable->parentWidget() == m_demoPanel.data()) {
        if (m_demoPanel->layout())
            m_demoPanel->layout()->removeWidget(m_demoMovable.data());
        m_demoMovable->setParent(this);
        m_demoMovable->setText(QStringLiteral("Владелец: главное окно"));
        m_demoRowLayout->insertWidget(2, m_demoMovable.data());
    } else if (!m_demoPanel.isNull()) {
        m_demoRowLayout->removeWidget(m_demoMovable.data());
        m_demoMovable->setParent(m_demoPanel.data());
        m_demoMovable->setText(QStringLiteral("Перемещаемый дочерний виджет"));
        m_demoPanel->layout()->addWidget(m_demoMovable.data());
    } else {
        qDebug() << "[SET_PARENT] Панель-владелец удалена; виджет остаётся у главного окна";
        return;
    }
    m_demoMovable->show();
    qDebug() << "[SET_PARENT] Новый владелец:" << m_demoMovable->parentWidget()->objectName();
}

void MainWindow::deleteDemoPanel()
{
    if (m_demoPanel.isNull()) {
        qDebug() << "[DELETE_LATER] Панель уже уничтожена";
        return;
    }
    if (!m_demoMovable.isNull() && m_demoMovable->parentWidget() == m_demoPanel.data())
        qDebug() << "[DELETE_LATER] Панель и дочерняя кнопка будут удалены вместе";
    else
        qDebug() << "[DELETE_LATER] Кнопка сменила владельца и переживёт удаление панели";
    m_demoPanel->deleteLater();
    m_demoOwnerButton->setEnabled(false);
}
