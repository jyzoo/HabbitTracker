#ifndef REMINDERCONTROLLER_H
#define REMINDERCONTROLLER_H

#include <QObject>
#include <QDate>
#include <QTime>

class QTimer;

class ReminderController : public QObject
{
    Q_OBJECT
public:
    explicit ReminderController(QObject *parent = nullptr);
    void setReminderEnabled(bool enabled);
    void setReminderTime(const QTime &time);
    void setClockUpdatesEnabled(bool enabled);
    bool reminderEnabled() const { return m_enabled; }
    QTime reminderTime() const { return m_reminderTime; }

signals:
    void clockUpdated(const QString &timeText, const QDate &date);
    void reminderTriggered();

private:
    void updateClock();
    void scheduleNextReminder();

    QTimer *m_clockTimer = nullptr;
    QTime m_reminderTime = QTime(20, 0);
    bool m_enabled = false;
    quint64 m_scheduleGeneration = 0;
};

#endif // REMINDERCONTROLLER_H
