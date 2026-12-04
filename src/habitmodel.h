#ifndef HABITMODEL_H
#define HABITMODEL_H

#include "habit.h"

#include <QAbstractListModel>
#include <QDate>
#include <QVector>

class HabitModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        DescriptionRole,
        CompletedRole,
        StreakRole,
        CreatedRole,
        ScheduleRole,
        EveryDayRole,
        ActiveDaysRole,
        ScheduledRole
    };

    explicit HabitModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value,
                 int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool insertRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;
    bool removeRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;

    void insertHabit(const Habit &habit);
    bool updateHabit(int row, const Habit &habit);
    Habit habitAt(int row) const;
    int rowForId(const QString &id) const;
    void setCurrentDate(const QDate &date);

private:
    void load();
    void save() const;
    void insertSampleHabits();
    static QString scheduleText(const Habit &habit);

    QVector<Habit> m_habits;
    QDate m_currentDate = QDate::currentDate();
};

#endif // HABITMODEL_H
