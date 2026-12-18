#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "habitmodel.h"
#include "remindercontroller.h"

#include <QDate>
#include <QMetaObject>
#include <QModelIndex>
#include <QPointer>
#include <QWidget>

class QLabel;
class QProgressBar;
class QListView;
class QPushButton;
class QCheckBox;
class QTimeEdit;
class QHBoxLayout;
class QResizeEvent;
class QEvent;
class QCloseEvent;
class LogPanel;
class LogButton;
class QTabWidget;
class QLineEdit;
class QSortFilterProxyModel;
class StatisticsWidget;
class FileManagerPage;
class HotkeyFilter;
class QGraphicsOpacityEffect;
class WeatherService;
class QSystemTrayIcon;
class QStatusBar;

// Собирает главное окно и связывает модель привычек с вкладками приложения.
class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    // Создаёт меню, панель инструментов и все вкладки главного окна.
    void setupUi();
    // Пересчитывает дневные показатели и обновляет дату на экране.
    void refreshSummary();
    // Открывает форму и добавляет новую привычку в модель.
    void addHabit();
    // Редактирует выбранную привычку, сохраняя её историю.
    void editSelectedHabit();
    // Запрашивает подтверждение и удаляет выбранную привычку.
    void removeSelectedHabit();
    // Синхронизирует доступность действий с выбором в списке.
    void updateSelectedActions();
    // Подключает кнопку выполнения к отметке или отмене отметки.
    void connectCompletionAction(bool completed);
    // Записывает выполнение выбранной привычки на текущую дату.
    void markSelectedCompleted();
    // Удаляет отметку выполнения выбранной привычки за текущую дату.
    void undoSelectedCompletion();
    void moveDemoWidget();
    void deleteDemoPanel();
    void animateProgress(int target);
    // Показывает анимированное подтверждение изменения выполнения.
    void showCompletionNotice(bool completed);
    // Показывает системное или внутриприкладное напоминание.
    void showReminderNotification();
    // Преобразует выбранный индекс proxy-модели в индекс исходной модели.
    QModelIndex sourceCurrentIndex() const;

    HabitModel *m_model = nullptr;
    QSortFilterProxyModel *m_proxyModel = nullptr;
    QTabWidget *m_tabs = nullptr;
    QStatusBar *m_statusBar = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    StatisticsWidget *m_statistics = nullptr;
    FileManagerPage *m_fileManagerPage = nullptr;
    HotkeyFilter *m_hotkeyFilter = nullptr;
    QListView *m_habitView = nullptr;
    QPushButton *m_completeButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_removeButton = nullptr;
    QMetaObject::Connection m_completionConnection;
    QLabel *m_dateLabel = nullptr;
    QLabel *m_clockLabel = nullptr;
    QLabel *m_countValue = nullptr;
    QLabel *m_doneValue = nullptr;
    QLabel *m_goalValue = nullptr;
    QLabel *m_reminderStatus = nullptr;
    QProgressBar *m_goalProgress = nullptr;
    QGraphicsOpacityEffect *m_noticeOpacity = nullptr;
    QGraphicsOpacityEffect *m_completeOpacity = nullptr;
    QCheckBox *m_reminderCheck = nullptr;
    QTimeEdit *m_reminderTime = nullptr;
    ReminderController *m_reminderController = nullptr;
    WeatherService *m_weatherService = nullptr;
    QSystemTrayIcon *m_trayIcon = nullptr;
    QLabel *m_weatherLabel = nullptr;
    QLineEdit *m_weatherCity = nullptr;
    QDate m_currentDate;
    QHBoxLayout *m_demoRowLayout = nullptr;
    QPointer<LogPanel> m_demoPanel;
    QPointer<LogButton> m_demoMovable;
    QPointer<LogButton> m_demoOwnerButton;
};

#endif // MAINWINDOW_H
