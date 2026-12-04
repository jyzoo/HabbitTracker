#include "remindercontroller.h"

#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QTimer>

ReminderController::ReminderController(QObject *parent) : QObject(parent)
{
    m_clockTimer = new QTimer(this);
    m_clockTimer->setInterval(60'000);
    connect(m_clockTimer, &QTimer::timeout, this, [this] { updateClock(); });
    m_clockTimer->start();

    updateClock();
    qDebug() << "[CREATE] ReminderController; таймер часов запущен, интервал ="
             << m_clockTimer->interval() << "мс";
}

void ReminderController::setReminderEnabled(bool enabled)
{
    m_enabled = enabled;
    ++m_scheduleGeneration;
    if (enabled)
        scheduleNextReminder();
    qDebug() << "[REMINDER] напоминания" << (enabled ? "включены" : "выключены");
}

void ReminderController::setReminderTime(const QTime &time)
{
    if (!time.isValid())
        return;
    m_reminderTime = time;
    ++m_scheduleGeneration;
    if (m_enabled)
        scheduleNextReminder();
}

void ReminderController::setClockUpdatesEnabled(bool enabled)
{
    if (enabled) {
        m_clockTimer->start();
        updateClock();
    } else {
        m_clockTimer->stop();
    }
    qDebug() << "[TIMER] обновление часов" << (enabled ? "запущено" : "остановлено");
}

void ReminderController::updateClock()
{
    const QDateTime now = QDateTime::currentDateTime();
    emit clockUpdated(now.toString(QStringLiteral("HH:mm")), now.date());
}

void ReminderController::scheduleNextReminder()
{
    const quint64 generation = ++m_scheduleGeneration;
    const QDateTime now = QDateTime::currentDateTime();
    QDateTime next(now.date(), m_reminderTime);
    if (next <= now)
        next = next.addDays(1);
    const qint64 delay = now.msecsTo(next);
    QTimer::singleShot(static_cast<int>(delay), this, [this, generation] {
        if (generation != m_scheduleGeneration || !m_enabled)
            return;
        emit reminderTriggered();
        scheduleNextReminder();
    });
    qDebug() << "[REMINDER] следующее напоминание:" << next.toString(Qt::ISODate);
}
