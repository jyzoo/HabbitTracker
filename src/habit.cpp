#include "habit.h"

bool Habit::isScheduledFor(const QDate &date) const
{
    return everyDay || activeDays.contains(date.dayOfWeek());
}

bool Habit::isCompletedOn(const QDate &date) const
{
    return completedDates.contains(date.toString(Qt::ISODate));
}

int Habit::currentStreak(const QDate &today) const
{
    QDate date = today;
    if (!isCompletedOn(date))
        date = date.addDays(-1);

    int streak = 0;
    while (date.isValid() && date >= createdOn) {
        // Days outside a selected weekly schedule do not interrupt a streak.
        if (isScheduledFor(date)) {
            if (!isCompletedOn(date))
                break;
            ++streak;
        }
        date = date.addDays(-1);
    }
    return streak;
}
