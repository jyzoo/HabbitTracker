#ifndef HABITMODEL_H
#define HABITMODEL_H

#include "habit.h"

#include <QAbstractListModel>
#include <QDate>
#include <QVector>
#include <QString>
#include <QSqlDatabase>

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
        ScheduledRole,
        DailyTargetRole
    };

    explicit HabitModel(QObject *parent = nullptr);
    ~HabitModel() override;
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
    const QVector<Habit> &habits() const { return m_habits; }
    QDate currentDate() const { return m_currentDate; }
    int rowForId(const QString &id) const;
    void setCurrentDate(const QDate &date);
    void saveNow() const { save(); }
    bool saveJson(const QString &path, QString *error = nullptr) const;
    bool loadJson(const QString &path, QString *error = nullptr);
    bool exportText(const QString &path, QString *error = nullptr) const;
    bool importText(const QString &path, QString *error = nullptr);
    bool exportBinary(const QString &path, QString *error = nullptr) const;
    bool importBinary(const QString &path, QString *error = nullptr);
    bool exportXml(const QString &path, QString *error = nullptr) const;
    bool importXml(const QString &path, QString *error = nullptr);
    bool exportCsv(const QString &path, QString *error = nullptr) const;
    bool importCsv(const QString &path, QString *error = nullptr);
    static QString storageDirectory();
    static QString defaultJsonPath();
    QSqlDatabase database() const { return m_database; }
    bool refreshFromDatabase();

private:
    void load();
    void save() const;
    void insertSampleHabits();
    static QString scheduleText(const Habit &habit);
    bool replaceHabits(QVector<Habit> habits, QString *error = nullptr);
    bool openDatabase();
    bool loadDatabase();
    bool saveDatabase() const;

    QVector<Habit> m_habits;
    QDate m_currentDate = QDate::currentDate();
    QSqlDatabase m_database;
    QString m_connectionName;
};

#endif // HABITMODEL_H
