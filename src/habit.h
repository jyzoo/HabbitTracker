#ifndef HABIT_H
#define HABIT_H

#include <QDate>
#include <QString>
#include <QStringList>

struct Habit
{
    QString id;
    QString name;
    QString description;
    QString category;
    bool isActive = true;
    bool everyDay = true;
    int dailyTarget = 1;
    // Monday = 1 ... Sunday = 7, matching QDate::dayOfWeek().
    QList<int> activeDays;
    QDate createdOn;
    QStringList completedDates;

    bool isScheduledFor(const QDate &date) const;
    bool isCompletedOn(const QDate &date) const;
    int currentStreak(const QDate &today = QDate::currentDate()) const;
};

#endif // HABIT_H
