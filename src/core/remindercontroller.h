#ifndef REMINDERCONTROLLER_H
#define REMINDERCONTROLLER_H

#include <QObject>
#include <QDate>
#include <QTime>
#include "preferences.h"

class QTimer;

// Обновляет часы и запускает ежедневное напоминание в заданное время.
class ReminderController : public QObject
{
    Q_OBJECT
public:
    explicit ReminderController(QObject *parent = nullptr);
    // Включает или выключает ежедневное напоминание.
    void setReminderEnabled(bool enabled);
    // Задаёт локальное время следующего напоминания.
    void setReminderTime(const QTime &time);
    // Приостанавливает или возобновляет обновление часов окна.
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
    QTime m_reminderTime = QTime(PreferenceLimits::DEFAULT_REMINDER_HOUR,
                                 PreferenceLimits::DEFAULT_REMINDER_MINUTE);
    bool m_enabled = false;
    quint64 m_scheduleGeneration = 0;
};

#endif // REMINDERCONTROLLER_H
