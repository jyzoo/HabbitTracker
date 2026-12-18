#ifndef HABIT_H
#define HABIT_H

#include <QDate>
#include <QString>
#include <QStringList>

namespace HabitLimits {
inline constexpr int MIN_DAILY_TARGET = 1;
inline constexpr int MAX_DAILY_TARGET = 100000;
inline constexpr int MAX_NAME_LENGTH = 120;
inline constexpr int MAX_DESCRIPTION_LENGTH = 2000;
inline constexpr int MAX_CATEGORY_LENGTH = 60;
inline constexpr int MAX_IMPORTED_HABITS = 100000;
}

// Описывает привычку и её историю выполнения.
struct Habit
{
    QString id;
    QString name;
    QString description;
    QString category;
    bool isActive = true;
    bool everyDay = true;
    int dailyTarget = 1;
    // Номер дня недели соответствует QDate::dayOfWeek(): понедельник — 1, воскресенье — 7.
    QList<int> activeDays;
    QDate createdOn;
    QStringList completedDates;

    // Проверяет, запланирована ли привычка на указанную дату.
    bool isScheduledFor(const QDate &date) const;
    // Проверяет наличие отметки о выполнении на указанную дату.
    bool isCompletedOn(const QDate &date) const;
    // Считает текущую серию выполнений с учётом расписания привычки.
    int currentStreak(const QDate &today = QDate::currentDate()) const;
};

#endif // HABIT_H
