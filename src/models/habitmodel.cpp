#include "habitmodel.h"

#include <QDebug>
#include <QColor>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QUuid>
#include <QSet>

namespace {
constexpr quint32 BINARY_MAGIC = 0x48425452; // HBTR
constexpr quint16 BINARY_VERSION = 4;

QJsonObject toJson(const Habit &habit)
{
    QJsonArray days;
    for (int day : habit.activeDays)
        days.append(day);
    QJsonArray completed;
    for (const QString &date : habit.completedDates)
        completed.append(date);
    return {{QStringLiteral("id"), habit.id},
            {QStringLiteral("name"), habit.name},
            {QStringLiteral("description"), habit.description},
            {QStringLiteral("category"), habit.category},
            {QStringLiteral("isActive"), habit.isActive},
            {QStringLiteral("dailyTarget"), habit.dailyTarget},
            {QStringLiteral("everyDay"), habit.everyDay},
            {QStringLiteral("activeDays"), days},
            {QStringLiteral("createdOn"), habit.createdOn.toString(Qt::ISODate)},
            {QStringLiteral("completedDates"), completed}};
}

bool fromJson(const QJsonValue &value, Habit *habit)
{
    if (!value.isObject() || !habit)
        return false;
    const QJsonObject object = value.toObject();
    Habit result;
    result.id = object.value(QStringLiteral("id")).toString();
    result.name = object.value(QStringLiteral("name")).toString().trimmed();
    result.description = object.value(QStringLiteral("description")).toString();
    result.category = object.value(QStringLiteral("category")).toString();
    result.isActive = object.value(QStringLiteral("isActive")).toBool(true);
    if (result.id.isEmpty() || result.name.isEmpty() || result.name.size() > HabitLimits::MAX_NAME_LENGTH
        || result.description.size() > HabitLimits::MAX_DESCRIPTION_LENGTH
        || result.category.size() > HabitLimits::MAX_CATEGORY_LENGTH)
        return false;
    result.dailyTarget = object.value(QStringLiteral("dailyTarget")).toInt(1);
    if (result.dailyTarget < HabitLimits::MIN_DAILY_TARGET
        || result.dailyTarget > HabitLimits::MAX_DAILY_TARGET) return false;
    result.everyDay = object.value(QStringLiteral("everyDay")).toBool(true);
    for (const QJsonValue &day : object.value(QStringLiteral("activeDays")).toArray()) {
        const int number = day.toInt();
        if (number < 1 || number > 7)
            return false;
        result.activeDays.append(number);
    }
    result.createdOn = QDate::fromString(object.value(QStringLiteral("createdOn")).toString(),
                                         Qt::ISODate);
    if (!result.createdOn.isValid())
        result.createdOn = QDate::currentDate();
    for (const QJsonValue &date : object.value(QStringLiteral("completedDates")).toArray()) {
        const QString text = date.toString();
        if (!QDate::fromString(text, Qt::ISODate).isValid())
            return false;
        result.completedDates.append(text);
    }
    *habit = result;
    return true;
}

QString escapeField(QString value)
{
    value.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    value.replace(QLatin1Char('\t'), QStringLiteral("\\t"));
    value.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    value.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    return value;
}

QStringList splitEscaped(const QString &line, bool *ok)
{
    QStringList fields;
    QString field;
    bool escaped = false;
    for (QChar ch : line) {
        if (escaped) {
            if (ch == QLatin1Char('t')) field += QLatin1Char('\t');
            else if (ch == QLatin1Char('r')) field += QLatin1Char('\r');
            else if (ch == QLatin1Char('n')) field += QLatin1Char('\n');
            else if (ch == QLatin1Char('\\')) field += QLatin1Char('\\');
            else { *ok = false; return {}; }
            escaped = false;
        } else if (ch == QLatin1Char('\\')) {
            escaped = true;
        } else if (ch == QLatin1Char('\t')) {
            fields.append(field);
            field.clear();
        } else {
            field += ch;
        }
    }
    if (escaped) { *ok = false; return {}; }
    fields.append(field);
    return fields;
}

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

QString csvCell(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    if (escaped.contains(QLatin1Char(',')) || escaped.contains(QLatin1Char('"'))
        || escaped.contains(QLatin1Char('\n')) || escaped.contains(QLatin1Char('\r')))
        return QLatin1Char('"') + escaped + QLatin1Char('"');
    return escaped;
}

bool parseCsv(const QString &text, QVector<QStringList> *rows)
{
    QStringList row; QString field; bool quoted = false; bool closedQuote = false;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (quoted) {
            if (ch == QLatin1Char('"')) {
                if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('"')) { field += ch; ++i; }
                else { quoted = false; closedQuote = true; }
            } else field += ch;
        } else if (ch == QLatin1Char(',') || ch == QLatin1Char('\n') || ch == QLatin1Char('\r')) {
            if (closedQuote && ch != QLatin1Char(',')) closedQuote = false;
            if (ch == QLatin1Char(',')) { row.append(field); field.clear(); closedQuote = false; }
            else {
                if (ch == QLatin1Char('\r') && i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\n')) ++i;
                row.append(field); field.clear();
                if (!(row.size() == 1 && row.first().isEmpty())) rows->append(row);
                row.clear(); closedQuote = false;
            }
        } else if (ch == QLatin1Char('"') && field.isEmpty() && !closedQuote) quoted = true;
        else if (closedQuote || ch == QLatin1Char('"')) return false;
        else field += ch;
    }
    if (quoted) return false;
    if (!field.isEmpty() || !row.isEmpty()) { row.append(field); rows->append(row); }
    return true;
}
}

HabitModel::HabitModel(QObject *parent)
    : HabitModel(QString(), false, parent)
{
}

HabitModel::HabitModel(const QString &databasePath, QObject *parent)
    : HabitModel(databasePath, true, parent)
{
}

HabitModel::HabitModel(const QString &databasePath, bool isolatedStorage, QObject *parent)
    : QAbstractListModel(parent),
      m_databasePath(databasePath),
      m_isolatedStorage(isolatedStorage)
{
    load();
    qDebug() << "[MODEL] загружено привычек:" << m_habits.size();
}

HabitModel::~HabitModel()
{
    if (m_database.isValid()) {
        m_database.close();
        m_database = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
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
    case DailyTargetRole: return habit.dailyTarget;
    case ActiveRole: return habit.isActive;
    case Qt::ForegroundRole: return habit.isActive ? QVariant() : QVariant(QColor(QStringLiteral("#9098a8")));
    default: return {};
    }
}

bool HabitModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_habits.size())
        return false;
    Habit updated = m_habits.at(index.row());
    if (role == Qt::EditRole) {
        const QString name = value.toString().trimmed();
        if (name.isEmpty() || name.size() > HabitLimits::MAX_NAME_LENGTH)
            return false;
        updated.name = name;
        QSqlQuery query(m_database);
        query.prepare(QStringLiteral("UPDATE habits SET name=? WHERE id=?"));
        query.addBindValue(name); query.addBindValue(updated.id);
        if (!query.exec() || query.numRowsAffected() != 1) {
            qWarning() << "[SQL] изменение названия отклонено:" << query.lastError().text();
            return false;
        }
        m_habits[index.row()] = updated;
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        qDebug() << "[MODEL] имя привычки изменено:" << name;
        return true;
    }
    if (role == CompletedRole) {
        const QString date = m_currentDate.toString(Qt::ISODate);
        const bool completed = value.toBool();
        QSqlQuery query(m_database);
        if (completed) {
            query.prepare(QStringLiteral("INSERT INTO habit_records(habit_id,completion_date,completed,value) VALUES(?,?,1,1) ON CONFLICT(habit_id,completion_date) DO UPDATE SET completed=1"));
            query.addBindValue(updated.id); query.addBindValue(date);
        } else {
            query.prepare(QStringLiteral("DELETE FROM habit_records WHERE habit_id=? AND completion_date=?"));
            query.addBindValue(updated.id); query.addBindValue(date);
        }
        if (!query.exec()) {
            qWarning() << "[SQL] отметка выполнения отклонена:" << query.lastError().text();
            return false;
        }
        updated.completedDates.removeAll(date);
        if (completed) updated.completedDates.append(date);
        m_habits[index.row()] = updated;
        emit dataChanged(index, index, {CompletedRole, StreakRole});
        qDebug() << "[MODEL] выполнение обновлено:" << updated.name << completed;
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
    QVector<Habit> updated = m_habits;
    for (int i = 0; i < count; ++i) {
        Habit habit;
        habit.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        habit.name = QStringLiteral("Новая привычка");
        habit.createdOn = QDate::currentDate();
        updated.insert(row + i, habit);
    }
    if (!saveDatabase(updated)) return false;
    beginInsertRows(QModelIndex(), row, row + count - 1);
    m_habits = std::move(updated);
    endInsertRows();
    return true;
}

bool HabitModel::removeRows(int row, int count, const QModelIndex &parent)
{
    if (parent.isValid() || count <= 0 || row < 0 || row + count > m_habits.size())
        return false;
    QSqlDatabase db = m_database;
    if (!db.transaction()) return false;
    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM habits WHERE id=?"));
    for (int i = 0; i < count; ++i) {
        query.bindValue(0, m_habits.at(row + i).id);
        if (!query.exec() || query.numRowsAffected() != 1) {
            db.rollback();
            qWarning() << "[SQL] удаление привычки отклонено:" << query.lastError().text();
            return false;
        }
    }
    if (!db.commit()) { db.rollback(); return false; }
    beginRemoveRows(QModelIndex(), row, row + count - 1);
    m_habits.remove(row, count);
    endRemoveRows();
    qDebug() << "[MODEL] удалено строк:" << count << "осталось:" << m_habits.size();
    return true;
}

bool HabitModel::insertHabit(const Habit &habit)
{
    if (!isValidHabit(habit)) return false;
    Habit inserted = habit;
    if (inserted.id.isEmpty())
        inserted.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!inserted.createdOn.isValid())
        inserted.createdOn = QDate::currentDate();
    if (rowForId(inserted.id) >= 0) return false;
    QSqlDatabase db = m_database;
    if (!db.transaction()) return false;
    QVariant categoryId;
    if (!ensureCategory(inserted.category, &categoryId)) { db.rollback(); return false; }
    QSqlQuery query(db);
        query.prepare(QStringLiteral("INSERT INTO habits(id,name,description,target_value,created_at,is_active,every_day,active_days,category,category_id) VALUES(?,?,?,?,?,?,?,?,?,?)"));
    query.addBindValue(inserted.id); query.addBindValue(inserted.name.trimmed());
    query.addBindValue(inserted.description.trimmed()); query.addBindValue(inserted.dailyTarget);
    query.addBindValue(inserted.createdOn.toString(Qt::ISODate)); query.addBindValue(inserted.isActive); query.addBindValue(inserted.everyDay);
    QStringList days; for (int day : inserted.activeDays) days.append(QString::number(day));
    query.addBindValue(days.isEmpty() ? QStringLiteral("") : days.join(QLatin1Char(',')));
    query.addBindValue(inserted.category.trimmed().isEmpty() ? QStringLiteral("") : inserted.category.trimmed());
    query.addBindValue(categoryId);
    if (!query.exec() || !db.commit()) {
        db.rollback(); qWarning() << "[SQL] создание привычки отклонено:" << query.lastError().text(); return false;
    }
    const int row = m_habits.size();
    beginInsertRows(QModelIndex(), row, row);
    m_habits.append(inserted);
    endInsertRows();
    emit dataChanged(index(row, 0), index(row, 0));
    qDebug() << "[MODEL] добавлена привычка:" << inserted.name;
    return true;
}

bool HabitModel::updateHabit(int row, const Habit &habit)
{
    if (row < 0 || row >= m_habits.size() || !isValidHabit(habit))
        return false;
    Habit updated = habit;
    updated.id = m_habits.at(row).id;
    updated.createdOn = m_habits.at(row).createdOn;
    updated.completedDates = m_habits.at(row).completedDates;
    QSqlDatabase db = m_database;
    if (!db.transaction()) return false;
    QVariant categoryId;
    if (!ensureCategory(updated.category, &categoryId)) { db.rollback(); return false; }
    QSqlQuery query(db);
    query.prepare(QStringLiteral("UPDATE habits SET name=?,description=?,category=?,category_id=?,target_value=?,every_day=?,active_days=?,is_active=? WHERE id=?"));
    query.addBindValue(updated.name.trimmed()); query.addBindValue(updated.description.trimmed());
    query.addBindValue(updated.category.trimmed().isEmpty() ? QStringLiteral("") : updated.category.trimmed()); query.addBindValue(categoryId);
    query.addBindValue(updated.dailyTarget); query.addBindValue(updated.everyDay);
    QStringList days; for (int day : updated.activeDays) days.append(QString::number(day));
    query.addBindValue(days.isEmpty() ? QStringLiteral("") : days.join(QLatin1Char(','))); query.addBindValue(updated.isActive); query.addBindValue(updated.id);
    if (!query.exec() || query.numRowsAffected() != 1 || !db.commit()) { db.rollback(); return false; }
    m_habits[row] = updated;
    emit dataChanged(index(row, 0), index(row, 0));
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
    if (m_databasePath.isEmpty())
        m_databasePath = QDir(storageDirectory()).filePath(QStringLiteral("habits.sqlite"));
    QDir().mkpath(QFileInfo(m_databasePath).absolutePath());
    if (!openDatabase() || !loadDatabase()) {
        qCritical() << "[SQL] не удалось открыть базу данных привычек";
        return;
    }
    if (!m_habits.isEmpty())
        return;
    if (m_isolatedStorage)
        return;

    // Перенос существующего JSON выполняется только после создания схемы SQLite.
    if (QFileInfo::exists(defaultJsonPath())) {
        QString error;
        if (!loadJson(defaultJsonPath(), &error)) {
            qWarning() << "[PROJECT] не удалось загрузить JSON:" << error;
        } else {
            saveDatabase();
            return;
        }
    }

    // Однократный перенос старых записей из QSettings в JSON.
    QSettings settings;
    settings.beginGroup(QStringLiteral("HabitTracker"));
    const bool migrated = settings.value(QStringLiteral("jsonMigrationDone"), false).toBool();
    if (migrated) {
        settings.endGroup();
        return;
    }
    const bool initialized = settings.value(QStringLiteral("initialized"), false).toBool();
    const int count = settings.beginReadArray(QStringLiteral("habits"));
    m_habits.reserve(count);
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        Habit habit;
        habit.id = settings.value(QStringLiteral("id")).toString();
        habit.name = settings.value(QStringLiteral("name")).toString();
        habit.description = settings.value(QStringLiteral("description")).toString();
        habit.dailyTarget = settings.value(QStringLiteral("dailyTarget"), 1).toInt();
        habit.everyDay = settings.value(QStringLiteral("everyDay"), true).toBool();
        habit.activeDays = settings.value(QStringLiteral("activeDays")).value<QList<int>>();
        habit.createdOn = settings.value(QStringLiteral("createdOn")).toDate();
        habit.completedDates = settings.value(QStringLiteral("completedDates")).toStringList();
        if (!habit.id.isEmpty() && !habit.name.isEmpty())
            m_habits.append(habit);
    }
    settings.endArray();
    settings.endGroup();
    if (!m_habits.isEmpty()) {
        save();
    } else if (!initialized) {
        insertSampleHabits();
    }
    settings.beginGroup(QStringLiteral("HabitTracker"));
    settings.setValue(QStringLiteral("jsonMigrationDone"), true);
    settings.endGroup();
    settings.sync();
}

void HabitModel::save() const
{
    if (!saveDatabase())
        qWarning() << "[SQL] ошибка сохранения привычек:" << m_database.lastError().text();
}

bool HabitModel::openDatabase()
{
    m_connectionName = QStringLiteral("HabitTracker-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_database.setDatabaseName(m_databasePath);
    if (!m_database.open()) {
        qCritical() << "[SQL]" << m_databasePath << m_database.lastError().text();
        return false;
    }
    QSqlQuery query(m_database);
    const QStringList schema = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS categories (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, color TEXT NOT NULL DEFAULT '#718096')"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS habits (id TEXT PRIMARY KEY, name TEXT NOT NULL, description TEXT, category TEXT NOT NULL DEFAULT '', target_value INTEGER NOT NULL DEFAULT 1, target_unit TEXT NOT NULL DEFAULT 'раз', created_at TEXT NOT NULL, is_active INTEGER NOT NULL DEFAULT 1, every_day INTEGER NOT NULL DEFAULT 1, active_days TEXT NOT NULL DEFAULT '')"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS habit_records (id INTEGER PRIMARY KEY AUTOINCREMENT, habit_id TEXT NOT NULL REFERENCES habits(id) ON DELETE CASCADE, completion_date TEXT NOT NULL, completed INTEGER NOT NULL DEFAULT 1, value REAL NOT NULL DEFAULT 1, note TEXT, UNIQUE(habit_id, completion_date))")
    };
    if (!query.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) return false;
    for (const QString &statement : schema) {
        if (!query.exec(statement)) {
            qCritical() << "[SQL] ошибка схемы:" << query.lastError().text();
            return false;
        }
    }
    bool hasCategoryId = false;
    if (!query.exec(QStringLiteral("PRAGMA table_info(habits)"))) return false;
    while (query.next()) hasCategoryId |= query.value(1).toString() == QStringLiteral("category_id");
    if (!hasCategoryId && !query.exec(QStringLiteral("ALTER TABLE habits ADD COLUMN category_id INTEGER REFERENCES categories(id) ON DELETE SET NULL"))) {
        qCritical() << "[SQL] миграция category_id:" << query.lastError().text(); return false;
    }
    if (!query.exec(QStringLiteral("INSERT OR IGNORE INTO categories(name) SELECT DISTINCT trim(category) FROM habits WHERE trim(category) <> ''"))) return false;
    if (!query.exec(QStringLiteral("UPDATE habits SET category_id=(SELECT id FROM categories WHERE categories.name=habits.category) WHERE category_id IS NULL AND trim(category) <> ''"))) return false;
    qInfo() << "[SQL] база готова:" << m_databasePath;
    return true;
}

bool HabitModel::loadDatabase()
{
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT h.id,h.name,h.description,h.target_value,h.created_at,h.every_day,h.active_days,COALESCE(c.name,h.category,''),h.is_active FROM habits h LEFT JOIN categories c ON c.id=h.category_id ORDER BY h.rowid"))) {
        qCritical() << "[SQL] чтение привычек:" << query.lastError().text(); return false;
    }
    QVector<Habit> loaded;
    while (query.next()) {
        Habit h; h.id=query.value(0).toString(); h.name=query.value(1).toString();
        h.description=query.value(2).toString(); h.dailyTarget=query.value(3).toInt();
        h.createdOn=QDate::fromString(query.value(4).toString(),Qt::ISODate);
        h.everyDay=query.value(5).toBool();
        h.category=query.value(7).toString();
        h.isActive=query.value(8).toBool();
        for (const QString &day : query.value(6).toString().split(QLatin1Char(','), Qt::SkipEmptyParts)) h.activeDays.append(day.toInt());
        QSqlQuery records(m_database); records.prepare(QStringLiteral("SELECT completion_date FROM habit_records WHERE habit_id=? AND completed=1")); records.addBindValue(h.id);
        if (!records.exec()) { qCritical() << "[SQL] чтение записей:" << records.lastError().text(); return false; }
        while (records.next()) h.completedDates.append(records.value(0).toString());
        loaded.append(h);
    }
    m_habits = loaded;
    return true;
}

bool HabitModel::refreshFromDatabase()
{
    beginResetModel();
    const bool ok = loadDatabase();
    endResetModel();
    return ok;
}

bool HabitModel::saveDatabase() const
{
    return saveDatabase(m_habits);
}

bool HabitModel::saveDatabase(const QVector<Habit> &habits) const
{
    if (!m_database.isOpen()) return false;
    QSqlDatabase db = m_database;
    if (!db.transaction()) { qCritical() << "[SQL] transaction:" << db.lastError().text(); return false; }
    QSqlQuery query(db);
    const QStringList deletes{QStringLiteral("DELETE FROM habit_records"), QStringLiteral("DELETE FROM habits")};
    for (const QString &sql : deletes) if (!query.exec(sql)) { db.rollback(); qCritical() << query.lastError().text(); return false; }
    for (const Habit &h : habits) {
        QVariant categoryId;
        if (!ensureCategory(h.category, &categoryId)) { db.rollback(); qCritical() << "[SQL] category:" << m_database.lastError().text(); return false; }
        query.prepare(QStringLiteral("INSERT INTO habits(id,name,description,target_value,created_at,is_active,every_day,active_days,category,category_id) VALUES(?,?,?,?,?,?,?,?,?,?)"));
        query.addBindValue(h.id); query.addBindValue(h.name); query.addBindValue(h.description); query.addBindValue(h.dailyTarget);
        query.addBindValue(h.createdOn.toString(Qt::ISODate)); query.addBindValue(h.isActive); query.addBindValue(h.everyDay);
        QStringList days; for (int day : h.activeDays) days.append(QString::number(day));
        query.addBindValue(days.isEmpty() ? QStringLiteral("") : days.join(QLatin1Char(',')));
        query.addBindValue(h.category.trimmed().isEmpty() ? QStringLiteral("") : h.category.trimmed());
        query.addBindValue(categoryId);
        if (!query.exec()) { db.rollback(); qCritical() << "[SQL] insert habit:" << query.lastError().text(); return false; }
        for (const QString &date : h.completedDates) {
            query.prepare(QStringLiteral("INSERT INTO habit_records(habit_id,completion_date,completed,value) VALUES(?,?,1,1)"));
            query.addBindValue(h.id); query.addBindValue(date);
            if (!query.exec()) { db.rollback(); qCritical() << "[SQL] insert record:" << query.lastError().text(); return false; }
        }
    }
    if (!db.commit()) { qCritical() << "[SQL] commit:" << db.lastError().text(); db.rollback(); return false; }
    return true;
}

bool HabitModel::ensureCategory(const QString &name, QVariant *id, QString *error) const
{
    const QString normalized = name.trimmed();
    if (normalized.isEmpty()) { if (id) *id = QVariant(); return true; }
    if (!isValidCategoryName(normalized)) { setError(error, QStringLiteral("Название категории должно содержать 1–60 символов.")); return false; }
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("INSERT OR IGNORE INTO categories(name) VALUES(?)"));
    query.addBindValue(normalized);
    if (!query.exec()) { setError(error, query.lastError().text()); return false; }
    query.prepare(QStringLiteral("SELECT id FROM categories WHERE name=?"));
    query.addBindValue(normalized);
    if (!query.exec() || !query.next()) { setError(error, query.lastError().text()); return false; }
    if (id) *id = query.value(0);
    return true;
}

QStringList HabitModel::categoryNames() const
{
    QStringList names;
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT name FROM categories ORDER BY name COLLATE NOCASE"))) return names;
    while (query.next()) names.append(query.value(0).toString());
    return names;
}

bool HabitModel::createCategory(const QString &name, QString *error)
{
    const QString normalized = name.trimmed();
    if (!isValidCategoryName(normalized)) { setError(error, QStringLiteral("Введите название категории длиной до 60 символов.")); return false; }
    QSqlDatabase db = m_database;
    if (!db.transaction()) { setError(error, db.lastError().text()); return false; }
    QSqlQuery query(db); query.prepare(QStringLiteral("INSERT INTO categories(name) VALUES(?)")); query.addBindValue(normalized);
    if (!query.exec() || !db.commit()) { db.rollback(); setError(error, query.lastError().text()); return false; }
    return true;
}

bool HabitModel::renameCategory(const QString &oldName, const QString &newName, QString *error)
{
    const QString from = oldName.trimmed(), to = newName.trimmed();
    if (!isValidCategoryName(from) || !isValidCategoryName(to)) { setError(error, QStringLiteral("Название категории должно содержать 1–60 символов.")); return false; }
    if (from == to) return true;
    QSqlDatabase db = m_database;
    if (!db.transaction()) { setError(error, db.lastError().text()); return false; }
    QSqlQuery query(db); query.prepare(QStringLiteral("UPDATE categories SET name=? WHERE name=?"));
    query.addBindValue(to); query.addBindValue(from);
    if (!query.exec() || query.numRowsAffected() != 1) {
        db.rollback(); setError(error, query.lastError().text().isEmpty() ? QStringLiteral("Категория не найдена или имя уже занято.") : query.lastError().text()); return false;
    }
    QSqlQuery habits(db); habits.prepare(QStringLiteral("UPDATE habits SET category=? WHERE category_id=(SELECT id FROM categories WHERE name=?)"));
    habits.addBindValue(to); habits.addBindValue(to);
    if (!habits.exec() || !db.commit()) { db.rollback(); setError(error, habits.lastError().text()); return false; }
    return refreshFromDatabase();
}

bool HabitModel::deleteCategory(const QString &name, QString *error)
{
    const QString normalized = name.trimmed();
    QSqlDatabase db = m_database;
    if (!db.transaction()) { setError(error, db.lastError().text()); return false; }
    QSqlQuery query(db); query.prepare(QStringLiteral("SELECT id FROM categories WHERE name=?")); query.addBindValue(normalized);
    if (!query.exec() || !query.next()) { db.rollback(); setError(error, QStringLiteral("Категория не найдена.")); return false; }
    const QVariant id = query.value(0);
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM habits WHERE category_id=?")); query.addBindValue(id);
    if (!query.exec() || !query.next()) { db.rollback(); setError(error, query.lastError().text()); return false; }
    if (query.value(0).toInt() != 0) { db.rollback(); setError(error, QStringLiteral("Сначала измените категорию у связанных привычек.")); return false; }
    query.prepare(QStringLiteral("DELETE FROM categories WHERE id=?")); query.addBindValue(id);
    if (!query.exec() || query.numRowsAffected() != 1 || !db.commit()) { db.rollback(); setError(error, query.lastError().text()); return false; }
    return true;
}

bool HabitModel::isValidCategoryName(const QString &name)
{
    const QString normalized = name.trimmed();
    if (normalized.isEmpty() || normalized.size() > HabitLimits::MAX_CATEGORY_LENGTH) return false;
    for (QChar ch : normalized) if (ch.isNull() || ch.category() == QChar::Other_Control) return false;
    return true;
}

bool HabitModel::isValidHabit(const Habit &habit, QString *error)
{
    const QString name = habit.name.trimmed();
    if (name.isEmpty() || name.size() > HabitLimits::MAX_NAME_LENGTH) { setError(error, QStringLiteral("Название обязательно и должно быть не длиннее %1 символов.").arg(HabitLimits::MAX_NAME_LENGTH)); return false; }
    if (habit.description.size() > HabitLimits::MAX_DESCRIPTION_LENGTH) { setError(error, QStringLiteral("Описание не должно превышать %1 символов.").arg(HabitLimits::MAX_DESCRIPTION_LENGTH)); return false; }
    if (!habit.category.trimmed().isEmpty() && !isValidCategoryName(habit.category)) { setError(error, QStringLiteral("Некорректное название категории.")); return false; }
    if (habit.dailyTarget < HabitLimits::MIN_DAILY_TARGET || habit.dailyTarget > HabitLimits::MAX_DAILY_TARGET) { setError(error, QStringLiteral("Цель должна быть от %1 до %2.").arg(HabitLimits::MIN_DAILY_TARGET).arg(HabitLimits::MAX_DAILY_TARGET)); return false; }
    for (int day : habit.activeDays) if (day < 1 || day > 7) { setError(error, QStringLiteral("День недели должен быть от 1 до 7.")); return false; }
    for (const QString &date : habit.completedDates) if (!QDate::fromString(date, Qt::ISODate).isValid()) { setError(error, QStringLiteral("В истории есть некорректная дата.")); return false; }
    return true;
}

QString HabitModel::storageDirectory()
{
    const QString overrideDirectory = qEnvironmentVariable("HABITTRACKER_DATA_DIR").trimmed();
    if (!overrideDirectory.isEmpty()) return QDir(overrideDirectory).absolutePath();
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString HabitModel::defaultJsonPath()
{
    return QDir(storageDirectory()).filePath(QStringLiteral("habits.json"));
}

bool HabitModel::saveJson(const QString &path, QString *error) const
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QJsonArray habits;
    for (const Habit &habit : m_habits)
        habits.append(toJson(habit));
    QJsonObject root{{QStringLiteral("format"), QStringLiteral("HabitTracker")},
                     {QStringLiteral("version"), 1},
                     {QStringLiteral("habits"), habits}};
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, file.errorString());
        return false;
    }
    const QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(json) != json.size()) {
        setError(error, file.errorString());
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool HabitModel::loadJson(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(error, QStringLiteral("Некорректный JSON: %1").arg(parseError.errorString()));
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("format")).toString() != QStringLiteral("HabitTracker")
        || root.value(QStringLiteral("version")).toInt() != 1
        || !root.value(QStringLiteral("habits")).isArray()) {
        setError(error, QStringLiteral("Файл имеет неизвестный формат или версию."));
        return false;
    }
    QVector<Habit> loaded;
    const QJsonArray entries = root.value(QStringLiteral("habits")).toArray();
    if (entries.size() > 100000) {
        setError(error, QStringLiteral("В файле слишком много записей."));
        return false;
    }
    for (const QJsonValue &entry : entries) {
        Habit habit;
        if (!fromJson(entry, &habit)) {
            setError(error, QStringLiteral("Одна из записей привычек повреждена."));
            return false;
        }
        loaded.append(habit);
    }
    return replaceHabits(loaded, error);
}

bool HabitModel::exportText(const QString &path, QString *error) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        setError(error, file.errorString());
        return false;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "# HabitTracker TSV v2\n";
    for (const Habit &habit : m_habits) {
        QStringList days, dates;
        for (int day : habit.activeDays) days.append(QString::number(day));
        for (const QString &date : habit.completedDates) dates.append(date);
    const QStringList fields{habit.id, habit.name, habit.description,
                                 habit.everyDay ? QStringLiteral("1") : QStringLiteral("0"),
                                 days.join(QLatin1Char(',')),
                                 habit.createdOn.toString(Qt::ISODate),
                             dates.join(QLatin1Char(',')), QString::number(habit.dailyTarget), habit.category,
                             habit.isActive ? QStringLiteral("1") : QStringLiteral("0")};
        QStringList escaped;
        for (const QString &field : fields) escaped.append(escapeField(field));
        out << escaped.join(QLatin1Char('\t')) << '\n';
    }
    out.flush();
    if (out.status() != QTextStream::Ok || !file.commit()) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool HabitModel::importText(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setError(error, file.errorString());
        return false;
    }
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    const QString format = in.readLine();
    const bool version2 = format == QStringLiteral("# HabitTracker TSV v2");
    if (!version2 && format != QStringLiteral("# HabitTracker TSV v1")) {
        setError(error, QStringLiteral("Неизвестный текстовый формат."));
        return false;
    }
    QVector<Habit> loaded;
    int lineNumber = 1;
    while (!in.atEnd()) {
        ++lineNumber;
        const QString line = in.readLine();
        if (line.isEmpty()) continue;
        bool valid = true;
        const QStringList fields = splitEscaped(line, &valid);
        if (!valid || (fields.size() != 7 && fields.size() != 8 && fields.size() != 9 && fields.size() != 10) || fields.at(0).isEmpty() || fields.at(1).trimmed().isEmpty()
            || (fields.at(3) != QStringLiteral("0") && fields.at(3) != QStringLiteral("1"))) {
            setError(error, QStringLiteral("Ошибка в строке %1.").arg(lineNumber));
            return false;
        }
        Habit habit;
        habit.id = fields.at(0);
        habit.name = fields.at(1).trimmed();
        habit.description = fields.at(2);
        habit.everyDay = fields.at(3) == QStringLiteral("1");
        for (const QString &day : fields.at(4).split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            bool ok = false;
            const int value = day.toInt(&ok);
            if (!ok || value < 1 || value > 7) {
                setError(error, QStringLiteral("Некорректный день в строке %1.").arg(lineNumber));
                return false;
            }
            habit.activeDays.append(value);
        }
        habit.createdOn = QDate::fromString(fields.at(5), Qt::ISODate);
        if (!habit.createdOn.isValid()) {
            setError(error, QStringLiteral("Некорректная дата в строке %1.").arg(lineNumber));
            return false;
        }
        habit.completedDates = fields.at(6).split(QLatin1Char(','), Qt::SkipEmptyParts);
        if (fields.size() == 8) {
            bool targetOk = false;
            habit.dailyTarget = fields.at(7).toInt(&targetOk);
            if (!targetOk || habit.dailyTarget < HabitLimits::MIN_DAILY_TARGET
                || habit.dailyTarget > HabitLimits::MAX_DAILY_TARGET) {
                setError(error, QStringLiteral("Некорректная дневная цель в строке %1.").arg(lineNumber));
                return false;
            }
        }
        if (fields.size() == 9) {
            bool targetOk = false;
            habit.dailyTarget = fields.at(7).toInt(&targetOk);
            habit.category = fields.at(8);
            if (!targetOk || habit.dailyTarget < HabitLimits::MIN_DAILY_TARGET
                || habit.dailyTarget > HabitLimits::MAX_DAILY_TARGET
                || habit.category.size() > HabitLimits::MAX_CATEGORY_LENGTH) {
                setError(error, QStringLiteral("Некорректная цель или категория в строке %1.").arg(lineNumber));
                return false;
            }
        }
        if (fields.size() == 10) {
            bool targetOk = false;
            habit.dailyTarget = fields.at(7).toInt(&targetOk);
            habit.category = fields.at(8);
            if (!targetOk || habit.dailyTarget < HabitLimits::MIN_DAILY_TARGET
                || habit.dailyTarget > HabitLimits::MAX_DAILY_TARGET
                || habit.category.size() > HabitLimits::MAX_CATEGORY_LENGTH
                || (fields.at(9) != QStringLiteral("0") && fields.at(9) != QStringLiteral("1"))) {
                setError(error, QStringLiteral("Некорректная цель, категория или статус в строке %1.").arg(lineNumber));
                return false;
            }
            habit.isActive = fields.at(9) == QStringLiteral("1");
        }
        for (const QString &date : habit.completedDates) {
            if (!QDate::fromString(date, Qt::ISODate).isValid()) {
                setError(error, QStringLiteral("Некорректная история выполнений в строке %1.").arg(lineNumber));
                return false;
            }
        }
        loaded.append(habit);
    }
    return replaceHabits(loaded, error);
}

bool HabitModel::exportBinary(const QString &path, QString *error) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, file.errorString());
        return false;
    }
    QDataStream out(&file);
    out.setVersion(QDataStream::Qt_6_0);
    out << BINARY_MAGIC << BINARY_VERSION << quint32(m_habits.size());
    for (const Habit &habit : m_habits) {
        out << habit.id << habit.name << habit.description << habit.everyDay
            << habit.activeDays << habit.createdOn << habit.completedDates << qint32(habit.dailyTarget);
        out << habit.category;
        out << habit.isActive;
    }
    if (out.status() != QDataStream::Ok || !file.commit()) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool HabitModel::importBinary(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, file.errorString());
        return false;
    }
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);
    quint32 magic = 0, count = 0;
    quint16 version = 0;
    in >> magic >> version >> count;
    if (in.status() != QDataStream::Ok || magic != BINARY_MAGIC || version < 1 || version > BINARY_VERSION
        || count > HabitLimits::MAX_IMPORTED_HABITS) {
        setError(error, QStringLiteral("Бинарный файл повреждён или имеет неизвестное магическое число."));
        return false;
    }
    QVector<Habit> loaded;
    loaded.reserve(static_cast<qsizetype>(count));
    for (quint32 i = 0; i < count; ++i) {
        Habit habit;
        in >> habit.id >> habit.name >> habit.description >> habit.everyDay
           >> habit.activeDays >> habit.createdOn >> habit.completedDates;
        if (version >= 2) { qint32 target = 1; in >> target; habit.dailyTarget = target; }
        if (version >= 3) in >> habit.category;
        if (version >= 4) in >> habit.isActive;
        if (in.status() != QDataStream::Ok || habit.id.isEmpty() || habit.name.trimmed().isEmpty()
            || !habit.createdOn.isValid()) {
            setError(error, QStringLiteral("Бинарный файл содержит повреждённую запись."));
            return false;
        }
        loaded.append(habit);
    }
    return replaceHabits(loaded, error);
}

bool HabitModel::exportXml(const QString &path, QString *error) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) { setError(error, file.errorString()); return false; }
    QXmlStreamWriter xml(&file); xml.setAutoFormatting(true); xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("habitTracker")); xml.writeAttribute(QStringLiteral("version"), QStringLiteral("1"));
    for (const Habit &h : m_habits) {
        xml.writeStartElement(QStringLiteral("habit")); xml.writeAttribute(QStringLiteral("id"), h.id);
        xml.writeAttribute(QStringLiteral("everyDay"), h.everyDay ? QStringLiteral("true") : QStringLiteral("false"));
        xml.writeAttribute(QStringLiteral("isActive"), h.isActive ? QStringLiteral("true") : QStringLiteral("false"));
        xml.writeAttribute(QStringLiteral("dailyTarget"), QString::number(h.dailyTarget));
        xml.writeAttribute(QStringLiteral("createdOn"), h.createdOn.toString(Qt::ISODate));
        xml.writeTextElement(QStringLiteral("name"), h.name);
        xml.writeTextElement(QStringLiteral("description"), h.description);
        xml.writeTextElement(QStringLiteral("category"), h.category);
        QStringList days; for (int d : h.activeDays) days.append(QString::number(d));
        xml.writeTextElement(QStringLiteral("activeDays"), days.join(QLatin1Char(';')));
        for (const QString &date : h.completedDates) xml.writeTextElement(QStringLiteral("completedDate"), date);
        xml.writeEndElement();
    }
    xml.writeEndElement(); xml.writeEndDocument();
    if (xml.hasError() || !file.commit()) { setError(error, file.errorString()); return false; }
    return true;
}

bool HabitModel::importXml(const QString &path, QString *error)
{
    QFile file(path); if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) { setError(error, file.errorString()); return false; }
    QXmlStreamReader xml(&file); QVector<Habit> loaded; bool rootSeen = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && !rootSeen) {
            if (xml.name() != QStringLiteral("habitTracker") || xml.attributes().value(QStringLiteral("version")) != QStringLiteral("1")) {
                setError(error, QStringLiteral("Неизвестный XML формат или версия.")); return false;
            }
            rootSeen = true;
        } else if (xml.isStartElement() && xml.name() == QStringLiteral("habit")) {
            const auto attrs = xml.attributes(); Habit h;
            h.id = attrs.value(QStringLiteral("id")).toString();
            const QString everyDay = attrs.value(QStringLiteral("everyDay")).toString();
            const QString active = attrs.value(QStringLiteral("isActive")).toString();
            if (everyDay != QStringLiteral("true") && everyDay != QStringLiteral("false")) {
                setError(error, QStringLiteral("Некорректное расписание привычки в XML.")); return false;
            }
            if (!active.isEmpty() && active != QStringLiteral("true") && active != QStringLiteral("false")) {
                setError(error, QStringLiteral("Некорректный статус привычки в XML.")); return false;
            }
            h.everyDay = everyDay == QStringLiteral("true");
            h.isActive = active.isEmpty() || active == QStringLiteral("true");
            bool targetOk = false; h.dailyTarget = attrs.value(QStringLiteral("dailyTarget")).toInt(&targetOk);
            h.createdOn = QDate::fromString(attrs.value(QStringLiteral("createdOn")).toString(), Qt::ISODate);
            while (xml.readNextStartElement()) {
                const QString tag = xml.name().toString(); const QString value = xml.readElementText();
                if (tag == QStringLiteral("name")) h.name = value.trimmed();
                else if (tag == QStringLiteral("description")) h.description = value;
                else if (tag == QStringLiteral("category")) h.category = value;
                else if (tag == QStringLiteral("activeDays")) for (const QString &d : value.split(QLatin1Char(';'), Qt::SkipEmptyParts)) h.activeDays.append(d.toInt());
                else if (tag == QStringLiteral("completedDate")) h.completedDates.append(value);
            }
            if (h.id.isEmpty() || h.name.isEmpty()
                || h.name.size() > HabitLimits::MAX_NAME_LENGTH
                || h.description.size() > HabitLimits::MAX_DESCRIPTION_LENGTH
                || h.category.size() > HabitLimits::MAX_CATEGORY_LENGTH || !targetOk
                || h.dailyTarget < HabitLimits::MIN_DAILY_TARGET
                || h.dailyTarget > HabitLimits::MAX_DAILY_TARGET
                || !h.createdOn.isValid()) { setError(error, QStringLiteral("Некорректная запись привычки в XML.")); return false; }
            for (int d : h.activeDays) if (d < 1 || d > 7) { setError(error, QStringLiteral("Недопустимый день недели в XML.")); return false; }
            for (const QString &date : h.completedDates) if (!QDate::fromString(date, Qt::ISODate).isValid()) { setError(error, QStringLiteral("Некорректная дата выполнения в XML.")); return false; }
            loaded.append(h);
        }
    }
    if (xml.hasError() || !rootSeen) { setError(error, xml.hasError() ? xml.errorString() : QStringLiteral("Пустой XML.")); return false; }
    return replaceHabits(loaded, error);
}

bool HabitModel::exportCsv(const QString &path, QString *error) const
{
    QSaveFile file(path); if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) { setError(error, file.errorString()); return false; }
    QTextStream out(&file); out.setEncoding(QStringConverter::Utf8);
    out << "# HabitTracker CSV v2\n";
    const QStringList headers{QStringLiteral("id"), QStringLiteral("name"), QStringLiteral("description"), QStringLiteral("category"), QStringLiteral("everyDay"), QStringLiteral("dailyTarget"), QStringLiteral("createdOn"), QStringLiteral("activeDays"), QStringLiteral("completedDates"), QStringLiteral("isActive")};
    QStringList escaped; for (const QString &cell : headers) escaped.append(csvCell(cell)); out << escaped.join(QLatin1Char(',')) << '\n';
    for (const Habit &h : m_habits) {
        QStringList days, dates; for (int d : h.activeDays) days.append(QString::number(d));
        for (const QString &d : h.completedDates) dates.append(d);
        const QStringList cells{h.id,h.name,h.description,h.category,h.everyDay?QStringLiteral("1"):QStringLiteral("0"),QString::number(h.dailyTarget),h.createdOn.toString(Qt::ISODate),days.join(QLatin1Char(';')),dates.join(QLatin1Char(';')),h.isActive?QStringLiteral("1"):QStringLiteral("0")};
        escaped.clear(); for (const QString &cell : cells) escaped.append(csvCell(cell)); out << escaped.join(QLatin1Char(',')) << '\n';
    }
    out.flush(); if (out.status() != QTextStream::Ok || !file.commit()) { setError(error, file.errorString()); return false; }
    return true;
}

bool HabitModel::importCsv(const QString &path, QString *error)
{
    QFile file(path); if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) { setError(error, file.errorString()); return false; }
    QTextStream in(&file); in.setEncoding(QStringConverter::Utf8); QString text = in.readAll();
    if (text.startsWith(QChar(0xfeff))) text.remove(0, 1);
    const qsizetype firstLine = text.indexOf(QLatin1Char('\n'));
    const QString versionHeader = firstLine < 0 ? QString() : text.first(firstLine).trimmed();
    const bool version2 = versionHeader == QStringLiteral("# HabitTracker CSV v2");
    if (firstLine < 0 || (!version2 && versionHeader != QStringLiteral("# HabitTracker CSV v1"))) { setError(error, QStringLiteral("Неизвестный CSV формат или версия.")); return false; }
    QVector<QStringList> rows; if (!parseCsv(text.mid(firstLine + 1), &rows) || rows.isEmpty()) { setError(error, QStringLiteral("Некорректная CSV структура или кавычки.")); return false; }
    QStringList expected{QStringLiteral("id"),QStringLiteral("name"),QStringLiteral("description"),QStringLiteral("category"),QStringLiteral("everyDay"),QStringLiteral("dailyTarget"),QStringLiteral("createdOn"),QStringLiteral("activeDays"),QStringLiteral("completedDates")};
    if (version2) expected.append(QStringLiteral("isActive"));
    if (rows.first() != expected) { setError(error, QStringLiteral("Заголовок CSV не соответствует указанной версии.")); return false; }
    QVector<Habit> loaded;
    for (qsizetype i=1; i<rows.size(); ++i) {
        const QStringList &f=rows.at(i); bool targetOk=false; Habit h;
        if (f.size()!=expected.size() || f.at(0).isEmpty() || f.at(1).trimmed().isEmpty() || (f.at(4)!=QStringLiteral("0") && f.at(4)!=QStringLiteral("1"))) { setError(error, QStringLiteral("Некорректная CSV строка %1.").arg(i+2)); return false; }
        h.id=f.at(0); h.name=f.at(1).trimmed(); h.description=f.at(2); h.category=f.at(3); h.everyDay=f.at(4)==QStringLiteral("1");
        h.dailyTarget=f.at(5).toInt(&targetOk); h.createdOn=QDate::fromString(f.at(6),Qt::ISODate);
        if (version2) {
            if (f.at(9) != QStringLiteral("0") && f.at(9) != QStringLiteral("1")) { setError(error, QStringLiteral("Некорректный статус в CSV строке %1.").arg(i+2)); return false; }
            h.isActive = f.at(9) == QStringLiteral("1");
        }
        if (!targetOk || h.dailyTarget < HabitLimits::MIN_DAILY_TARGET
            || h.dailyTarget > HabitLimits::MAX_DAILY_TARGET || !h.createdOn.isValid()) {
            setError(error, QStringLiteral("Некорректная цель или дата в строке %1.").arg(i + 2));
            return false;
        }
        for (const QString &d:f.at(7).split(QLatin1Char(';'),Qt::SkipEmptyParts)) { bool ok=false; int day=d.toInt(&ok); if(!ok||day<1||day>7){setError(error,QStringLiteral("День недели повреждён в строке %1.").arg(i+2));return false;} h.activeDays.append(day); }
        for (const QString &d:f.at(8).split(QLatin1Char(';'),Qt::SkipEmptyParts)) { if(!QDate::fromString(d,Qt::ISODate).isValid()){setError(error,QStringLiteral("Дата выполнения повреждена в строке %1.").arg(i+2));return false;} h.completedDates.append(d); }
        loaded.append(h);
    }
    return replaceHabits(loaded, error);
}

bool HabitModel::replaceHabits(QVector<Habit> habits, QString *error)
{
    for (Habit &habit : habits) {
        if (habit.id.isEmpty())
            habit.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        if (!habit.createdOn.isValid())
            habit.createdOn = QDate::currentDate();
    }
    QSet<QString> ids;
    for (const Habit &habit : habits) {
        if (ids.contains(habit.id)) { setError(error, QStringLiteral("В файле повторяется идентификатор привычки.")); return false; }
        if (!isValidHabit(habit, error)) return false;
        ids.insert(habit.id);
    }
    if (!saveDatabase(habits)) { setError(error, QStringLiteral("SQLite отклонила импорт: %1").arg(m_database.lastError().text())); return false; }
    beginResetModel();
    m_habits = std::move(habits);
    endResetModel();
    qDebug() << "[PROJECT] данные привычек заменены:" << m_habits.size();
    return true;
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
