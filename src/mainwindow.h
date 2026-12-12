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
    void setupUi();
    void refreshSummary();
    void addHabit();
    void editSelectedHabit();
    void removeSelectedHabit();
    void updateSelectedActions();
    void connectCompletionAction(bool completed);
    void markSelectedCompleted();
    void undoSelectedCompletion();
    void moveDemoWidget();
    void deleteDemoPanel();
    void animateProgress(int target);
    void showCompletionNotice(bool completed);
    void showReminderNotification();
    QModelIndex sourceCurrentIndex() const;

    HabitModel *m_model = nullptr;
    QSortFilterProxyModel *m_proxyModel = nullptr;
    QTabWidget *m_tabs = nullptr;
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
