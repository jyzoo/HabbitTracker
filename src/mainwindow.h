#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "habit.h"

#include <QPointer>
#include <QWidget>

class HabitCard;
class QLabel;
class QProgressBar;
class QScrollArea;
class QVBoxLayout;
class QHBoxLayout;
class LogPanel;
class LogButton;

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void setupUi();
    void loadSampleHabits();
    void refreshCards();
    void refreshSummary();
    void addHabit();
    void editHabit(const QString &id);
    void removeHabit(const QString &id);
    void toggleHabit(const QString &id);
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
    QProgressBar *m_goalProgress = nullptr;
    QPointer<LogPanel> m_demoPanel;
    QPointer<LogButton> m_demoMovable;
    QPointer<LogButton> m_demoDeleteButton;
};

#endif // MAINWINDOW_H
