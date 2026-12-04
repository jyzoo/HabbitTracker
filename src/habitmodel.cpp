#include "habitmodel.h"

#include <QDebug>
#include <QSettings>
#include <QUuid>

HabitModel::HabitModel(QObject *parent) : QAbstractListModel(parent)
{
    load();
    QSettings settings;
    settings.beginGroup(QStringLiteral("HabitTracker"));
    const bool initialized = settings.value(QStringLiteral("initialized"), false).toBool();
    settings.endGroup();
    if (m_habits.isEmpty() && !initialized)
        insertSampleHabits();
    qDebug() << "[MODEL] загружено привычек:" << m_habits.size();
}

int HabitModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_habits.size();
}

QVariant HabitModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_habits.size())
        return {};
    const Habit &habit = m_habits.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case Qt::EditRole: return habit.name;
    case IdRole: return habit.id;
    case DescriptionRole: return habit.description;
    case CompletedRole: return habit.isCompletedOn(m_currentDate);
    case StreakRole: return habit.currentStreak(m_currentDate);
    case CreatedRole: return habit.createdOn;
    case ScheduleRole: return scheduleText(habit);
    case EveryDayRole: return habit.everyDay;
    case ActiveDaysRole: return QVariant::fromValue(habit.activeDays);
    case ScheduledRole: return habit.isScheduledFor(m_currentDate);
    default: return {};
    }
}

bool HabitModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_habits.size())
        return false;
    Habit &habit = m_habits[index.row()];
    if (role == Qt::EditRole) {
        const QString name = value.toString().trimmed();
        if (name.isEmpty())
            return false;
        habit.name = name;
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        save();
        qDebug() << "[MODEL] имя привычки изменено:" << name;
        return true;
    }
    if (role == CompletedRole) {
        const QString date = m_currentDate.toString(Qt::ISODate);
        const bool completed = value.toBool();
        habit.completedDates.removeAll(date);
        if (completed)
            habit.completedDates.append(date);
        emit dataChanged(index, index, {CompletedRole, StreakRole});
        save();
        qDebug() << "[MODEL] выполнение обновлено:" << habit.name << completed;
        return true;
    }
    return false;
}

Qt::ItemFlags HabitModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

bool HabitModel::insertRows(int row, int count, const QModelIndex &parent)
{
    if (parent.isValid() || count <= 0 || row < 0 || row > m_habits.size())
        return false;
    beginInsertRows(QModelIndex(), row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        Habit habit;
        habit.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        habit.createdOn = QDate::currentDate();
        m_habits.insert(row + i, habit);
    }
    endInsertRows();
    save();
    return true;
}

bool HabitModel::removeRows(int row, int count, const QModelIndex &parent)
{
    if (parent.isValid() || count <= 0 || row < 0 || row + count > m_habits.size())
        return false;
    beginRemoveRows(QModelIndex(), row, row + count - 1);
    m_habits.remove(row, count);
    endRemoveRows();
    save();
    qDebug() << "[MODEL] удалено строк:" << count << "осталось:" << m_habits.size();
    return true;
}

void HabitModel::insertHabit(const Habit &habit)
{
    const int row = rowCount();
    if (!insertRow(row))
        return;
    Habit inserted = habit;
    if (inserted.id.isEmpty())
        inserted.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!inserted.createdOn.isValid())
        inserted.createdOn = QDate::currentDate();
    m_habits[row] = inserted;
    emit dataChanged(index(row, 0), index(row, 0));
    save();
    qDebug() << "[MODEL] добавлена привычка:" << inserted.name;
}

bool HabitModel::updateHabit(int row, const Habit &habit)
{
    if (row < 0 || row >= m_habits.size() || habit.name.trimmed().isEmpty())
        return false;
    Habit updated = habit;
    updated.id = m_habits.at(row).id;
    updated.createdOn = m_habits.at(row).createdOn;
    updated.completedDates = m_habits.at(row).completedDates;
    m_habits[row] = updated;
    emit dataChanged(index(row, 0), index(row, 0));
    save();
    return true;
}

Habit HabitModel::habitAt(int row) const
{
    return row >= 0 && row < m_habits.size() ? m_habits.at(row) : Habit();
}

int HabitModel::rowForId(const QString &id) const
{
    for (int row = 0; row < m_habits.size(); ++row) {
        if (m_habits.at(row).id == id)
            return row;
    }
    return -1;
}

void HabitModel::setCurrentDate(const QDate &date)
{
    if (!date.isValid() || date == m_currentDate)
        return;
    m_currentDate = date;
    if (!m_habits.isEmpty())
        emit dataChanged(index(0, 0), index(m_habits.size() - 1, 0),
                         {CompletedRole, StreakRole});
}

QString HabitModel::scheduleText(const Habit &habit)
{
    if (habit.everyDay)
        return QStringLiteral("Каждый день");
    static const QStringList names = {QStringLiteral("Пн"), QStringLiteral("Вт"),
                                      QStringLiteral("Ср"), QStringLiteral("Чт"),
                                      QStringLiteral("Пт"), QStringLiteral("Сб"),
                                      QStringLiteral("Вс")};
    QStringList active;
    for (int day : habit.activeDays) {
        if (day >= 1 && day <= names.size())
            active.append(names.at(day - 1));
    }
    return active.isEmpty() ? QStringLiteral("Дни не выбраны") : active.join(QStringLiteral(" · "));
}

void HabitModel::load()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("HabitTracker"));
    const int count = settings.beginReadArray(QStringLiteral("habits"));
    m_habits.reserve(count);
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        Habit habit;
        habit.id = settings.value(QStringLiteral("id")).toString();
        habit.name = settings.value(QStringLiteral("name")).toString();
        habit.description = settings.value(QStringLiteral("description")).toString();
        habit.everyDay = settings.value(QStringLiteral("everyDay"), true).toBool();
        habit.activeDays = settings.value(QStringLiteral("activeDays")).value<QList<int>>();
        habit.createdOn = settings.value(QStringLiteral("createdOn")).toDate();
        habit.completedDates = settings.value(QStringLiteral("completedDates")).toStringList();
        if (!habit.id.isEmpty() && !habit.name.isEmpty())
            m_habits.append(habit);
    }
    settings.endArray();
    settings.endGroup();
}

void HabitModel::save() const
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("HabitTracker"));
    settings.remove(QStringLiteral("habits"));
    settings.beginWriteArray(QStringLiteral("habits"), m_habits.size());
    for (int i = 0; i < m_habits.size(); ++i) {
        const Habit &habit = m_habits.at(i);
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("id"), habit.id);
        settings.setValue(QStringLiteral("name"), habit.name);
        settings.setValue(QStringLiteral("description"), habit.description);
        settings.setValue(QStringLiteral("everyDay"), habit.everyDay);
        settings.setValue(QStringLiteral("activeDays"), QVariant::fromValue(habit.activeDays));
        settings.setValue(QStringLiteral("createdOn"), habit.createdOn);
        settings.setValue(QStringLiteral("completedDates"), habit.completedDates);
    }
    settings.endArray();
    settings.setValue(QStringLiteral("initialized"), true);
    settings.endGroup();
}

void HabitModel::insertSampleHabits()
{
    const QDate today = QDate::currentDate();
    const auto sample = [today](const QString &id, const QString &name,
                                const QString &description, int streak, bool done) {
        Habit habit;
        habit.id = id;
        habit.name = name;
        habit.description = description;
        habit.everyDay = true;
        habit.activeDays = {1, 2, 3, 4, 5, 6, 7};
        habit.createdOn = today.addDays(-streak);
        for (int day = 1; day <= streak; ++day)
            habit.completedDates.append(today.addDays(-day).toString(Qt::ISODate));
        if (done)
            habit.completedDates.append(today.toString(Qt::ISODate));
        return habit;
    };
    m_habits = {
        sample("water", QStringLiteral("Выпить 2 литра воды"),
               QStringLiteral("Поддерживать водный баланс в течение дня"), 4, true),
        sample("reading", QStringLiteral("Читать 30 минут"),
               QStringLiteral("Выбрать книгу и уделить время чтению"), 7, false),
        sample("exercise", QStringLiteral("Утренняя зарядка"),
               QStringLiteral("Небольшая разминка перед началом дня"), 2, false),
        sample("coding", QStringLiteral("Изучать программирование"),
               QStringLiteral("Практика C++ и Qt хотя бы полчаса"), 1, false)
    };
    save();
}
