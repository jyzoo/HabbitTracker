#include "appsettings.h"
#include "habitmodel.h"
#include "weatherservice.h"

#include <QFile>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>

// Проверяет расписание, хранение, форматы и настройки HabitTracker.
class HabitTrackerTests : public QObject
{
    Q_OBJECT
private:
    static Habit sampleHabit()
    {
        Habit habit;
        habit.id = QStringLiteral("test-habit");
        habit.name = QStringLiteral("Вода");
        habit.description = QStringLiteral("Пить воду");
        habit.category = QStringLiteral("Здоровье");
        habit.dailyTarget = 8;
        habit.createdOn = QDate(2026, 1, 1);
        return habit;
    }

private slots:
    void habitScheduleStreakAndCompletion()
    {
        Habit habit = sampleHabit();
        habit.everyDay = false;
        habit.activeDays = {1, 3, 5};
        const QDate monday(2026, 1, 5);
        QVERIFY(habit.isScheduledFor(monday));
        QVERIFY(!habit.isScheduledFor(monday.addDays(1)));
        habit.completedDates = {QStringLiteral("2026-01-05"), QStringLiteral("2026-01-07")};
        QVERIFY(habit.isCompletedOn(monday));
        QCOMPARE(habit.currentStreak(QDate(2026, 1, 8)), 2);
        habit.name = QStringLiteral(" ");
        QVERIFY(!HabitModel::isValidHabit(habit));
        habit.name = QStringLiteral("Вода");
        habit.dailyTarget = 0;
        QVERIFY(!HabitModel::isValidHabit(habit));
        habit.dailyTarget = 8;
        habit.activeDays = {8};
        QVERIFY(!HabitModel::isValidHabit(habit));
        habit.activeDays.clear();
        QVERIFY(HabitModel::isValidHabit(habit));
        QVERIFY(!HabitModel::isValidCategoryName(QString()));
        QVERIFY(HabitModel::isValidCategoryName(QStringLiteral("Здоровье")));
        QVERIFY(!HabitModel::isValidCategoryName(QString(61, QLatin1Char('x'))));
    }

    void sqliteCrudHistoryAndForeignKeys()
    {
        QTemporaryDir directory(QDir::current().filePath(QStringLiteral("qt-test-crud-XXXXXX")));
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("crud.sqlite"));
        {
            HabitModel model(path);
            QCOMPARE(model.rowCount(), 0);
            QVERIFY(model.createCategory(QStringLiteral("Здоровье")));
            QVERIFY(model.categoryNames().contains(QStringLiteral("Здоровье")));
            Habit habit = sampleHabit();
            QVERIFY(model.insertHabit(habit));
            QCOMPARE(model.rowCount(), 1);
            QCOMPARE(model.habitAt(0).name, QStringLiteral("Вода"));
            QCOMPARE(model.habitAt(0).category, QStringLiteral("Здоровье"));
            QVERIFY(!model.insertHabit(habit)); // duplicate primary key is rejected

            const QDate date(2026, 2, 3);
            model.setCurrentDate(date);
            QVERIFY(model.setData(model.index(0), true, HabitModel::CompletedRole));
            QVERIFY(model.habitAt(0).isCompletedOn(date));
            QCOMPARE(model.databasePath(), path);

            Habit changed = model.habitAt(0);
            changed.name = QStringLiteral("Пить воду");
            changed.description = QStringLiteral("Обновлённое описание");
            changed.category = QStringLiteral("Здоровье");
            changed.dailyTarget = 10;
            changed.isActive = false;
            QVERIFY(model.updateHabit(0, changed));
            QCOMPARE(model.habitAt(0).name, QStringLiteral("Пить воду"));
            QCOMPARE(model.habitAt(0).dailyTarget, 10);
            QVERIFY(!model.habitAt(0).isActive);
            QCOMPARE(model.habitAt(0).completedDates.size(), 1);

            QString error;
            QVERIFY(!model.deleteCategory(QStringLiteral("Здоровье"), &error));
            QVERIFY(model.renameCategory(QStringLiteral("Здоровье"), QStringLiteral("Самочувствие"), &error));
            QCOMPARE(model.habitAt(0).category, QStringLiteral("Самочувствие"));
            changed = model.habitAt(0);
            changed.category.clear();
            QVERIFY(model.updateHabit(0, changed));
            QVERIFY(model.deleteCategory(QStringLiteral("Самочувствие"), &error));
            QVERIFY(model.removeRows(0, 1));
            QCOMPARE(model.rowForId(QStringLiteral("test-habit")), -1);
            QSqlQuery query(model.database());
            QVERIFY(query.exec(QStringLiteral("PRAGMA foreign_key_check")));
            QVERIFY(!query.next());
            QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*) FROM habit_records")));
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toInt(), 0);
            QVERIFY(!model.removeRows(0, 1));
        }
        {
            HabitModel reopened(path);
            QCOMPARE(reopened.rowCount(), 0);
            QVERIFY(reopened.database().isOpen());
        }
    }

    void jsonAndXmlRoundTripAndMalformedInput()
    {
        QTemporaryDir directory(QDir::current().filePath(QStringLiteral("qt-test-formats-XXXXXX")));
        QVERIFY(directory.isValid());
        const QString sourceDb = directory.filePath(QStringLiteral("source.sqlite"));
        const QString jsonPath = directory.filePath(QStringLiteral("habits.json"));
        const QString xmlPath = directory.filePath(QStringLiteral("habits.xml"));
        const QString badPath = directory.filePath(QStringLiteral("broken.json"));
        {
            HabitModel source(sourceDb);
            Habit habit = sampleHabit();
            habit.completedDates = {QStringLiteral("2026-02-01")};
            habit.isActive = false;
            QVERIFY(source.insertHabit(habit));
            QVERIFY(source.saveJson(jsonPath));
            QVERIFY(source.exportXml(xmlPath));
        }
        {
            HabitModel fromJson(directory.filePath(QStringLiteral("json.sqlite")));
            QVERIFY(fromJson.loadJson(jsonPath));
            QCOMPARE(fromJson.rowCount(), 1);
            QCOMPARE(fromJson.habitAt(0).category, QStringLiteral("Здоровье"));
            QVERIFY(!fromJson.habitAt(0).isActive);
            QCOMPARE(fromJson.habitAt(0).completedDates, QStringList{QStringLiteral("2026-02-01")});
            QFile bad(badPath);
            QVERIFY(bad.open(QIODevice::WriteOnly));
            bad.write("{broken json");
            bad.close();
            QString error;
            QVERIFY(!fromJson.loadJson(badPath, &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(fromJson.rowCount(), 1); // failed import leaves existing data intact
            QJsonObject missingFields{{QStringLiteral("format"), QStringLiteral("HabitTracker")},
                                      {QStringLiteral("version"), 1},
                                      {QStringLiteral("habits"), QJsonArray{QJsonObject{}}}};
            QVERIFY(bad.open(QIODevice::WriteOnly | QIODevice::Truncate));
            bad.write(QJsonDocument(missingFields).toJson());
            bad.close();
            QVERIFY(!fromJson.loadJson(badPath, &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(fromJson.rowCount(), 1);
        }
        {
            HabitModel fromXml(directory.filePath(QStringLiteral("xml.sqlite")));
            QString error;
            QVERIFY2(fromXml.importXml(xmlPath, &error), qPrintable(error));
            QCOMPARE(fromXml.rowCount(), 1);
            QCOMPARE(fromXml.habitAt(0).name, QStringLiteral("Вода"));
            QVERIFY(!fromXml.habitAt(0).isActive);
            QCOMPARE(fromXml.habitAt(0).completedDates, QStringList{QStringLiteral("2026-02-01")});
        }
    }

    void preferencesAreValidatedAndPersisted()
    {
        QTemporaryDir directory(QDir::current().filePath(QStringLiteral("qt-test-settings-XXXXXX")));
        QVERIFY(directory.isValid());
        const QString ini = directory.filePath(QStringLiteral("settings.ini"));
        {
            QSettings settings(ini, QSettings::IniFormat);
            AppPreferences preferences;
            preferences.reminderEnabled = true;
            preferences.reminderTime = QTime(7, 45);
            preferences.weatherCity = QStringLiteral("Казань");
            AppSettings::save(settings, preferences);
        }
        QSettings settings(ini, QSettings::IniFormat);
        const AppPreferences loaded = AppSettings::load(settings);
        QVERIFY(loaded.reminderEnabled);
        QCOMPARE(loaded.reminderTime, QTime(7, 45));
        QCOMPARE(loaded.weatherCity, QStringLiteral("Казань"));
        settings.setValue(QStringLiteral("preferences/weatherCity"), QString());
        QCOMPARE(AppSettings::load(settings).weatherCity, QStringLiteral("Москва"));
    }

    void weatherCacheFreshnessBoundaries()
    {
        const QDateTime now(QDate(2026, 5, 1), QTime(12, 0), QTimeZone::UTC);
        QVERIFY(WeatherService::isCacheFresh(now, now));
        QVERIFY(WeatherService::isCacheFresh(now.addSecs(-3600), now));
        QVERIFY(!WeatherService::isCacheFresh(now.addSecs(-3601), now));
        QVERIFY(!WeatherService::isCacheFresh(now.addSecs(1), now));
        QVERIFY(!WeatherService::isCacheFresh({}, now));
    }
};

QTEST_GUILESS_MAIN(HabitTrackerTests)
#include "tst_habittracker.moc"
