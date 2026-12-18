#include "mainwindow.h"

#include "habitdelegate.h"
#include "habitdialog.h"
#include "digitfilter.h"
#include "statisticswidget.h"
#include "filemanagerpage.h"
#include "widgets.h"
#include "weatherservice.h"
#include "appsettings.h"

#include <QApplication>
#include <QCloseEvent>
#include <QCheckBox>
#include <QEvent>
#include <QDebug>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QMessageBox>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>
#include <QPauseAnimation>
#include <QGraphicsOpacityEffect>
#include <QEasingCurve>
#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QSortFilterProxyModel>
#include <QTabWidget>
#include <QPushButton>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QTextStream>
#include <QTimer>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QStyle>

namespace {
void appendActivity(const QString &entry)
{
    const QString directory = HabitModel::storageDirectory();
    if (!QDir().mkpath(directory)) {
        qWarning() << "[ACTIVITY] не удалось создать каталог журнала:" << directory;
        return;
    }
    QFile file(QDir(directory).filePath(QStringLiteral("activity.log")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning() << "[ACTIVITY] не удалось записать журнал:" << file.errorString();
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QDateTime::currentDateTime().toString(Qt::ISODateWithMs)
        << QStringLiteral(" — ") << entry << '\n';
}
}

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    m_model = new HabitModel(this);
    m_weatherService = new WeatherService(this);
    setupUi();
    m_reminderController = new ReminderController(this);
    QSettings settings;
    const AppPreferences preferences = AppSettings::load(settings);
    m_reminderTime->setTime(preferences.reminderTime);
    m_weatherCity->setText(preferences.weatherCity);
    m_reminderCheck->setChecked(preferences.reminderEnabled);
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
        showReminderNotification();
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
    connect(m_model, &QAbstractItemModel::modelReset, this, [this] {
        refreshSummary();
        updateSelectedActions();
    });
    connect(m_habitView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this] { updateSelectedActions(); });

    m_currentDate = QDate::currentDate();
    refreshSummary();
    updateSelectedActions();
}

void MainWindow::showReminderNotification()
{
#if defined(Q_OS_WIN)
    if (!m_trayIcon && QSystemTrayIcon::isSystemTrayAvailable()) {
        m_trayIcon = new QSystemTrayIcon(style()->standardIcon(QStyle::SP_ComputerIcon), this);
        m_trayIcon->setToolTip(QStringLiteral("HabitTracker"));
        m_trayIcon->show();
    }
    if (m_trayIcon && m_trayIcon->supportsMessages())
        m_trayIcon->showMessage(QStringLiteral("HabitTracker"), QStringLiteral("Пора уделить время своим привычкам."), QSystemTrayIcon::Information, 5000);
    else
        qInfo() << "[REMINDER] уведомления Windows недоступны; напоминание отображено в окне";
#elif defined(Q_OS_LINUX)
    qInfo() << "[REMINDER] Пора уделить время своим привычкам (Linux; DBus уведомления не настроены)";
#else
    qInfo() << "[REMINDER] Пора уделить время своим привычкам";
#endif
}

MainWindow::~MainWindow()
{
    if (m_fileManagerPage) {
        m_fileManagerPage->shutdown();
        delete m_fileManagerPage;
        m_fileManagerPage = nullptr;
    }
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

void MainWindow::closeEvent(QCloseEvent *event)
{
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Закрыть HabitTracker?"),
        QStringLiteral("Данные привычек будут сохранены. Завершить работу?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (answer != QMessageBox::Yes) {
        event->ignore();
        return;
    }
    if (m_model)
        m_model->saveNow();
    if (m_fileManagerPage)
        m_fileManagerPage->shutdown();
    event->accept();
}

void MainWindow::setupUi()
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(QStringLiteral("HabitTracker — привычки каждый день"));
    resize(1000, 780);
    setMinimumSize(720, 600);
    QFile styleFile(QStringLiteral(":/styles/habittracker.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    } else {
        qWarning() << "Не удалось загрузить таблицу стилей:" << styleFile.errorString();
    }

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(15);
    auto *menuBar = new QMenuBar(this);
    auto *fileMenu = menuBar->addMenu(QStringLiteral("Файл"));
    auto *editMenu = menuBar->addMenu(QStringLiteral("Правка"));
    auto *viewMenu = menuBar->addMenu(QStringLiteral("Вид"));
    auto *helpMenu = menuBar->addMenu(QStringLiteral("Справка"));
    auto *toolBar = new QToolBar(QStringLiteral("Основные действия"), this);
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    auto *newAction = fileMenu->addAction(QStringLiteral("Новая привычка"));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::addHabit);
    auto *saveAction = fileMenu->addAction(QStringLiteral("Сохранить"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, [this] {
        m_model->saveNow();
        m_statusBar->showMessage(QStringLiteral("Данные сохранены"), 3000);
    });
    fileMenu->addSeparator();
    auto *quitAction = fileMenu->addAction(QStringLiteral("Выход"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    auto *editAction = editMenu->addAction(QStringLiteral("Изменить выбранную привычку"));
    connect(editAction, &QAction::triggered, this, &MainWindow::editSelectedHabit);
    auto *removeAction = editMenu->addAction(QStringLiteral("Удалить выбранную привычку"));
    connect(removeAction, &QAction::triggered, this, &MainWindow::removeSelectedHabit);
    auto *findAction = editMenu->addAction(QStringLiteral("Найти привычку (Ctrl+F)"));
    connect(findAction, &QAction::triggered, this, [this] {
        m_tabs->setCurrentIndex(0);
        m_searchEdit->setFocus();
        m_searchEdit->selectAll();
    });

    auto *habitsViewAction = viewMenu->addAction(QStringLiteral("Привычки"));
    connect(habitsViewAction, &QAction::triggered, this, [this] { m_tabs->setCurrentIndex(0); });
    auto *statisticsViewAction = viewMenu->addAction(QStringLiteral("Статистика"));
    connect(statisticsViewAction, &QAction::triggered, this, [this] { m_tabs->setCurrentIndex(1); });
    auto *dataViewAction = viewMenu->addAction(QStringLiteral("Данные"));
    connect(dataViewAction, &QAction::triggered, this, [this] { m_tabs->setCurrentIndex(2); });
    auto *aboutAction = helpMenu->addAction(QStringLiteral("О программе"));
    connect(aboutAction, &QAction::triggered, this, [this] {
        QMessageBox::about(this, QStringLiteral("О программе HabitTracker"),
                           QStringLiteral("HabitTracker — приложение для планирования привычек и учёта их выполнения."));
    });

    toolBar->addAction(newAction);
    toolBar->addAction(editAction);
    toolBar->addAction(removeAction);
    toolBar->addAction(saveAction);
    m_statusBar = new QStatusBar(this);
    m_statusBar->showMessage(QStringLiteral("Готово"));
    root->addWidget(menuBar);
    root->addWidget(toolBar);
    m_tabs = new QTabWidget(this);
    root->addWidget(m_tabs);
    root->addWidget(m_statusBar);
    auto *dashboard = new QWidget(m_tabs);
    auto *dashboardLayout = new QVBoxLayout(dashboard);
    dashboardLayout->setContentsMargins(24, 20, 24, 18);
    dashboardLayout->setSpacing(12);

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
    dashboardLayout->addLayout(header);

    auto *weatherRow = new QHBoxLayout;
    m_weatherCity = new QLineEdit(QStringLiteral("Москва"), dashboard);
    m_weatherCity->setMaximumWidth(180);
    auto *weatherButton = new QPushButton(QStringLiteral("Погода"), dashboard);
    m_weatherLabel = new QLabel(QStringLiteral("Погода: нажмите «Погода» для загрузки"), dashboard);
    m_weatherLabel->setObjectName("eyebrow");
    weatherRow->addWidget(m_weatherCity); weatherRow->addWidget(weatherButton); weatherRow->addWidget(m_weatherLabel, 1);
    dashboardLayout->addLayout(weatherRow);
    connect(weatherButton, &QPushButton::clicked, this, [this] { m_weatherLabel->setText(QStringLiteral("Загрузка погоды…")); m_weatherService->fetch(m_weatherCity->text()); });
    connect(m_weatherCity, &QLineEdit::returnPressed, weatherButton, &QPushButton::click);
    connect(m_weatherCity, &QLineEdit::textChanged, this, [](const QString &city) {
        QSettings settings; AppPreferences preferences = AppSettings::load(settings);
        preferences.weatherCity = city; AppSettings::save(settings, preferences);
    });
    connect(m_weatherService, &WeatherService::weatherReady, this,
            [this](const QString &city, double temp, int humidity, const QString &description, bool cached) {
        m_weatherLabel->setText(QStringLiteral("%1: %2 °C, влажность %3%, %4%5")
            .arg(city).arg(temp, 0, 'f', 1).arg(humidity).arg(description)
            .arg(cached ? QStringLiteral(" · кэш, возможно устарел") : QString()));
    });
    connect(m_weatherService, &WeatherService::errorOccurred, this, [this](const QString &error) {
        m_weatherLabel->setToolTip(error);
        if (!m_weatherLabel->text().contains(QStringLiteral("кэш"))) m_weatherLabel->setText(error);
    });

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
    dashboardLayout->addLayout(stats);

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
    dashboardLayout->addWidget(goalPanel);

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
    m_noticeOpacity = new QGraphicsOpacityEffect(m_reminderStatus);
    m_reminderStatus->setGraphicsEffect(m_noticeOpacity);
    dashboardLayout->addLayout(reminderRow);
    connect(m_reminderCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        m_reminderTime->setEnabled(enabled);
        m_reminderController->setReminderEnabled(enabled);
        QSettings settings; AppPreferences preferences = AppSettings::load(settings);
        preferences.reminderEnabled = enabled; AppSettings::save(settings, preferences);
        m_reminderStatus->setText(enabled ? QStringLiteral("Напоминание запланировано")
                                          : QStringLiteral("Напоминания выключены"));
    });
    connect(m_reminderTime, &QTimeEdit::timeChanged, this,
            [this](const QTime &time) {
        m_reminderController->setReminderTime(time);
        QSettings settings; AppPreferences preferences = AppSettings::load(settings);
        preferences.reminderTime = time; AppSettings::save(settings, preferences);
    });

    auto *listHeading = new QHBoxLayout;
    auto *listTitle = new QLabel(QStringLiteral("Ваши привычки"), this);
    listTitle->setObjectName("sectionTitle");
    listHeading->addWidget(listTitle);
    listHeading->addStretch();
    auto *hint = new QLabel(QStringLiteral("Двойной клик по названию — быстрое редактирование"), this);
    hint->setObjectName("eyebrow");
    listHeading->addWidget(hint);
    m_searchEdit = new QLineEdit(dashboard);
    m_searchEdit->setPlaceholderText(QStringLiteral("Поиск привычек (%1)")
        .arg(QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText)));
    m_searchEdit->setClearButtonEnabled(true);
    dashboardLayout->addWidget(m_searchEdit);
    dashboardLayout->addLayout(listHeading);

    m_habitView = new QListView(this);
    m_habitView->setObjectName("habitListView");
    m_proxyModel = new QSortFilterProxyModel(this);
    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(0);
    m_habitView->setModel(m_proxyModel);
    m_habitView->setItemDelegate(new HabitDelegate(m_habitView));
    m_habitView->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_habitView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_habitView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_habitView->setSpacing(2);
    m_habitView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    dashboardLayout->addWidget(m_habitView, 1);
    connect(m_searchEdit, &QLineEdit::textChanged, m_proxyModel,
            &QSortFilterProxyModel::setFilterFixedString);

    auto *actions = new QHBoxLayout;
    m_completeButton = new QPushButton(this);
    m_completeButton->setObjectName("completeButton");
    m_completeOpacity = new QGraphicsOpacityEffect(m_completeButton);
    m_completeButton->setGraphicsEffect(m_completeOpacity);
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
    dashboardLayout->addLayout(actions);

    // Интерактивная демонстрация владения объектами Qt для лабораторной работы 2.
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
    dashboardLayout->addLayout(m_demoRowLayout);

    m_statistics = new StatisticsWidget(m_model, m_tabs);
    m_fileManagerPage = new FileManagerPage(m_model, m_tabs);
    m_tabs->addTab(dashboard, QStringLiteral("Привычки"));
    m_tabs->addTab(m_statistics, QStringLiteral("Статистика"));
    m_tabs->addTab(m_fileManagerPage, QStringLiteral("Данные"));
    m_tabs->setCurrentIndex(0);

    m_hotkeyFilter = new HotkeyFilter(this);
    qApp->installEventFilter(m_hotkeyFilter);
    connect(m_hotkeyFilter, &HotkeyFilter::findRequested, this, [this] {
        m_tabs->setCurrentWidget(m_tabs->widget(0));
        m_searchEdit->setFocus();
        m_searchEdit->selectAll();
    });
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
    int total = 0;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const Habit habit = m_model->habitAt(row);
        if (!habit.isActive) continue;
        ++total;
        const QModelIndex index = m_model->index(row, 0);
        if (!index.data(HabitModel::ScheduledRole).toBool())
            continue;
        ++scheduled;
        done += index.data(HabitModel::CompletedRole).toBool() ? 1 : 0;
    }
    const int percent = scheduled == 0 ? 100 : done * 100 / scheduled;
    m_countValue->setText(QString::number(total));
    m_doneValue->setText(QStringLiteral("%1 / %2").arg(done).arg(scheduled));
    m_goalValue->setText(QStringLiteral("%1%").arg(percent));
    animateProgress(percent);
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
    if (!m_model->insertHabit(habit)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось создать привычку"),
                             QStringLiteral("Проверьте значения и доступ к базе SQLite."));
        return;
    }
    appendActivity(QStringLiteral("Создана привычка: %1").arg(habit.name));
    m_habitView->setCurrentIndex(m_proxyModel->mapFromSource(
        m_model->index(m_model->rowCount() - 1, 0)));
}

void MainWindow::editSelectedHabit()
{
    const QModelIndex current = sourceCurrentIndex();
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
    if (!m_model->updateHabit(current.row(), changes)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось сохранить привычку"),
                             QStringLiteral("Проверьте значения и доступ к базе SQLite."));
        return;
    }
    appendActivity(QStringLiteral("Изменена привычка: %1").arg(changes.name));
}

void MainWindow::removeSelectedHabit()
{
    const QModelIndex current = sourceCurrentIndex();
    if (!current.isValid())
        return;
    const QString name = m_model->habitAt(current.row()).name;
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Удалить привычку?"),
        QStringLiteral("Привычка «%1» и её история выполнения будут удалены.").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    if (!m_model->removeRow(current.row())) {
        QMessageBox::warning(this, QStringLiteral("Не удалось удалить привычку"),
                             QStringLiteral("База данных не выполнила удаление."));
        return;
    }
    appendActivity(QStringLiteral("Удалена привычка: %1").arg(name));
}

void MainWindow::updateSelectedActions()
{
    const QModelIndex current = m_habitView->currentIndex();
    const bool hasCurrent = current.isValid();
    m_editButton->setEnabled(hasCurrent);
    m_removeButton->setEnabled(hasCurrent);
    const bool active = hasCurrent && current.data(HabitModel::ActiveRole).toBool();
    m_completeButton->setEnabled(active);
    if (!hasCurrent) {
        QObject::disconnect(m_completionConnection);
        m_completeButton->setText(QStringLiteral("Выберите привычку"));
        return;
    }
    if (!active) {
        QObject::disconnect(m_completionConnection);
        m_completeButton->setText(QStringLiteral("Привычка неактивна"));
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
    // Переподключаем эту кнопку к действию, соответствующему текущему состоянию.
    m_completionConnection = completed
        ? connect(m_completeButton, &QPushButton::clicked, this,
                  &MainWindow::undoSelectedCompletion)
        : connect(m_completeButton, &QPushButton::clicked, this,
                  &MainWindow::markSelectedCompleted);
}

void MainWindow::markSelectedCompleted()
{
    const QModelIndex current = sourceCurrentIndex();
    if (current.isValid()) {
        const QString name = m_model->habitAt(current.row()).name;
        if (!m_model->setData(current, true, HabitModel::CompletedRole)) {
            QMessageBox::warning(this, QStringLiteral("Не удалось сохранить"),
                                 QStringLiteral("Отметку выполнения не удалось записать в базу данных."));
            return;
        }
        appendActivity(QStringLiteral("Выполнена привычка: %1").arg(name));
        showCompletionNotice(true);
    }
}

void MainWindow::undoSelectedCompletion()
{
    const QModelIndex current = sourceCurrentIndex();
    if (current.isValid()) {
        const QString name = m_model->habitAt(current.row()).name;
        if (!m_model->setData(current, false, HabitModel::CompletedRole)) {
            QMessageBox::warning(this, QStringLiteral("Не удалось сохранить"),
                                 QStringLiteral("Отмену отметки не удалось записать в базу данных."));
            return;
        }
        appendActivity(QStringLiteral("Отменено выполнение: %1").arg(name));
        showCompletionNotice(false);
    }
}

void MainWindow::animateProgress(int target)
{
    auto *animation = new QPropertyAnimation(m_goalProgress, "value", this);
    animation->setDuration(260);
    animation->setStartValue(m_goalProgress->value());
    animation->setEndValue(target);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::showCompletionNotice(bool completed)
{
    const QString notice = completed ? QStringLiteral("Привычка отмечена — прогресс обновлён")
                                     : QStringLiteral("Отметка выполнения отменена");
    m_reminderStatus->setText(notice);
    auto *fade = new QPropertyAnimation(m_noticeOpacity, "opacity");
    fade->setDuration(180);
    fade->setStartValue(0.25);
    fade->setEndValue(1.0);
    auto *pulse = new QPropertyAnimation(m_completeOpacity, "opacity");
    pulse->setDuration(180);
    pulse->setStartValue(0.55);
    pulse->setEndValue(1.0);
    auto *together = new QParallelAnimationGroup;
    together->addAnimation(fade);
    together->addAnimation(pulse);
    auto *pause = new QPauseAnimation(900);
    auto *hide = new QPropertyAnimation(m_noticeOpacity, "opacity");
    hide->setDuration(320);
    hide->setStartValue(1.0);
    hide->setEndValue(0.45);
    auto *sequence = new QSequentialAnimationGroup(this);
    sequence->addAnimation(together);
    sequence->addAnimation(pause);
    sequence->addAnimation(hide);
    sequence->start(QAbstractAnimation::DeleteWhenStopped);
    QTimer::singleShot(1600, this, [this, notice] {
        if (m_reminderStatus->text() != notice) return;
        m_reminderStatus->setText(m_reminderCheck->isChecked()
            ? QStringLiteral("Напоминание запланировано") : QStringLiteral("Напоминания выключены"));
    });
}

QModelIndex MainWindow::sourceCurrentIndex() const
{
    return m_proxyModel ? m_proxyModel->mapToSource(m_habitView->currentIndex()) : QModelIndex();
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
