#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "habit.h"
#include "remindercontroller.h"

#include <QDate>
#include <QHash>
#include <QMetaObject>
#include <QPointer>
#include <QSize>
#include <QWidget>

class HabitCard;
class QLabel;
class QProgressBar;
class QScrollArea;
class QVBoxLayout;
class QHBoxLayout;
class LogPanel;
class LogButton;
class QCheckBox;
class QTimeEdit;
class QEvent;
class QResizeEvent;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void setupUi();
    void loadSampleHabits();
    void refreshCards();
    void refreshSummary();
    void addHabit();
    void editHabit(const QString &id);
    void removeHabit(const QString &id);
    void toggleHabit(const QString &id);
    void markHabitDone(const QString &id);
    void undoHabitDone(const QString &id);
    void connectCompletionAction(HabitCard *card, bool completed);
    Habit *findHabit(const QString &id);
    void moveDemoWidget();
    void deleteDemoPanel();
    QLabel *makeStat(QHBoxLayout *layout, const QString &caption);

    QList<Habit> m_habits;
    QWidget *m_cardHost = nullptr;
    QVBoxLayout *m_cardLayout = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QLabel *m_dateLabel = nullptr;
    QLabel *m_countValue = nullptr;
    QLabel *m_doneValue = nullptr;
    QLabel *m_goalValue = nullptr;
    QLabel *m_demoCaption = nullptr;
    QLabel *m_clockLabel = nullptr;
    QLabel *m_reminderStatus = nullptr;
    QProgressBar *m_goalProgress = nullptr;
    QCheckBox *m_reminderCheck = nullptr;
    QTimeEdit *m_reminderTime = nullptr;
    ReminderController *m_reminderController = nullptr;
    QHash<QString, QPointer<HabitCard>> m_cards;
    QHash<QString, QMetaObject::Connection> m_completionConnections;
    QDate m_currentDate;
    QPointer<LogPanel> m_demoPanel;
    QPointer<LogButton> m_demoMovable;
    QPointer<LogButton> m_demoDeleteButton;
};

#endif // MAINWINDOW_H
