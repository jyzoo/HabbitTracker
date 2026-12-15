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
        DailyTargetRole,
        ActiveRole
    };

    explicit HabitModel(QObject *parent = nullptr);
    explicit HabitModel(const QString &databasePath, QObject *parent = nullptr);
    ~HabitModel() override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value,
                 int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool insertRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;
    bool removeRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;

    bool insertHabit(const Habit &habit);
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
    QStringList categoryNames() const;
    bool createCategory(const QString &name, QString *error = nullptr);
    bool renameCategory(const QString &oldName, const QString &newName, QString *error = nullptr);
    bool deleteCategory(const QString &name, QString *error = nullptr);
    static bool isValidHabit(const Habit &habit, QString *error = nullptr);
    static bool isValidCategoryName(const QString &name);
    QString databasePath() const { return m_databasePath; }

private:
    HabitModel(const QString &databasePath, bool isolatedStorage, QObject *parent);
    void load();
    void save() const;
    void insertSampleHabits();
    static QString scheduleText(const Habit &habit);
    bool replaceHabits(QVector<Habit> habits, QString *error = nullptr);
    bool openDatabase();
    bool loadDatabase();
    bool saveDatabase() const;
    bool saveDatabase(const QVector<Habit> &habits) const;
    bool ensureCategory(const QString &name, QVariant *id, QString *error = nullptr) const;

    QVector<Habit> m_habits;
    QDate m_currentDate = QDate::currentDate();
    QSqlDatabase m_database;
    QString m_connectionName;
    QString m_databasePath;
    bool m_isolatedStorage = false;
};

#endif // HABITMODEL_H
