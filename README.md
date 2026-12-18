# HabitTracker

**HabitTracker** — сквозное настольное приложение на C++17 и Qt Widgets для ведения привычек. Оно помогает задавать ежедневные или недельные цели, отмечать выполнение, видеть серии и историю, а также оценивать прогресс на графике и календаре. Проект предназначен для пользователей, которым нужен локальный трекер, и для изучения интеграции Qt-модулей в одном развиваемом проекте.

## Основные возможности

- Добавление, редактирование и удаление привычек; название, описание, категория, расписание, дневная цель и активность.
- Отметки по датам, история выполнений, серии и карточки дневного прогресса.
- Поиск списка, статистический график и календарь с выбором даты и подробностями.
- Напоминание по времени, часы, сохранение настроек и запрос текущей погоды через Open-Meteo.
- SQLite как постоянное хранилище привычек, категорий и отметок; поиск, фильтры и редактирование в SQL-таблице.
- Импорт и экспорт JSON, XML, CSV, TSV и BIN; резервные копии в JSON.
- Обнаружение экземпляров приложения и короткий текстовый обмен по UDP в локальной сети.
- Анализ журнала или текстового файла в фоновом потоке, просмотр дерева файлов, журнал диагностики.

Программа работает локально с SQLite; сетевой доступ используется только для погоды и UDP-функций. UDP-модуль передаёт discovery и короткие сообщения, а не синхронизирует базу.

### Практическая польза

- Основные записи остаются в локальной базе и доступны без интернета.
- История, расписания и категории объединены в одном приложении, а импорт/экспорт помогает переносить копии данных.
- Один проект показывает связь UI, модели, SQL, фонового анализа и сетевых модулей — его можно демонстрировать как цельное учебное приложение.

## Технологии и устройство

- C++17, Qt 6.4+, Qt Widgets, Core, SQL, Network, XML, Qt Test, SQLite.
- `HabitModel : QAbstractListModel` хранит модель для `QListView`, `HabitDelegate` рисует карточки, а `QSortFilterProxyModel` обеспечивает поиск.
- `MainWindow` связывает пользовательские сценарии; `HabitDialog` редактирует привычку; `StatisticsWidget` рисует график и календарь через `QPainter`.
- `FileManagerPage` содержит файловые операции, категории, SQL-таблицу и UDP-чат; `FileParser` анализирует файл в `QThread`.
- `WeatherService` запрашивает Open-Meteo через `QNetworkAccessManager`; `AppSettings` хранит настройки напоминания и города через `QSettings`; `AppLogger` пишет диагностический журнал.
- Исходники разделены по каталогам `src/core`, `src/models`, `src/widgets`, `src/windows`, `src/storage`, `src/network` и `src/api`; оформление интерфейса лежит в `resources/styles/habittracker.qss` и подключается через `resources/resources.qrc`.
- `habits` ссылается на `categories`; `habit_records` ссылается на `habits` с каскадным удалением. Модель выполняет CRUD подготовленными запросами. Перечень требований и проверок приведён в [аудите](docs/audit.md).

Лабораторные №2–17 интегрированы в проект и сохранены в Git-истории. Основная сборка выполняется через CMake; `HabitTracker.pro` оставлен для исторической совместимости и не требуется CMake-сборке.

## Системные требования

- Для запуска: Windows 10+ или Linux с графической сессией и Qt runtime либо готовым комплектом приложения.
- Для сборки: CMake 3.21+, компилятор C++17 и Qt 6.4+ с модулями Widgets, Sql, Network и Xml. Для тестов нужен компонент Qt Test.
- SQLite-драйвер Qt `QSQLITE` необходим при запуске приложения.
- Погода требует доступа к интернету. UDP-обнаружение зависит от локальной сети и правил firewall.

## Быстрый запуск и сборка

Откройте корневой `CMakeLists.txt` в Qt Creator и выберите Qt kit либо выполните из корня проекта в PowerShell:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/<kit>" -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

Для Release используйте отдельный каталог:

```powershell
cmake -S . -B build/release -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/<kit>" -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --config Release --parallel
```

В MinGW-комплекте CMake должен видеть `mingw32-make.exe` и компилятор выбранного kit (через `PATH` либо параметр `CMAKE_MAKE_PROGRAM`). Подробные инструкции для пользователя и разработчика: [запуск и сценарии приложения](docs/user-guide.md), [архитектура и сборка](docs/developer-guide.md).

## Запуск на Windows

В уже подготовленном каталоге `dist/windows/` исполняемый файл находится по пути `dist/windows/HabitTracker.exe`. Каталог содержит DLL Qt и плагины, в том числе `sqldrivers/qsqlite.dll`. Для создания/обновления комплекта запустите в Windows Developer/Qt environment:

```bat
set QT_DIR=C:\Qt\6.x.x\mingw_64
set MINGW_BIN=C:\Qt\Tools\mingw1310_64\bin
scripts\deploy_windows.bat
```

Скрипт собирает Release и запускает `windeployqt`. Готовый комплект следует запускать непосредственно из `dist/windows/`. Проверка текущего комплекта описана в [аудите](docs/audit.md); локальные бинарные сборки исключены из Git.

## Запуск на Linux

На Linux установите Qt 6 с Widgets, Sql, Network, Xml и SQLite plugin, CMake, C++17 compiler и `linuxdeployqt` либо `linuxdeploy` с Qt-плагином. Запустите:

```bash
bash scripts/deploy_linux.sh
```

Скрипт собирает Release, собирает переносимый каталог `dist/linux/` и проверяет SQLite plugin; с `linuxdeployqt` он также запрашивает AppImage. Запуск Linux-бинарника и создание Linux-пакета из текущей Windows-среды не проверены. См. статус проверки и ограничения в [аудите](docs/audit.md).

## Данные и CRUD

База `habits.sqlite` располагается в `QStandardPaths::AppDataLocation`. Таблицы `habits`, `categories` и `habit_records` создаются при запуске; старый JSON мигрируется только при пустой новой базе, без удаления исходника. Если это полностью новый профиль без JSON и прежних настроек, приложение добавляет четыре стартовых примера, которые можно редактировать и удалять. Уже существующая непустая SQLite-база ими не заменяется. Настройки напоминаний и города записываются через `QSettings`; кэш погоды находится в Qt `CacheLocation`.

| Операция | Реализация |
|---|---|
| Create | `HabitModel::insertHabit`, `createCategory`, отметка через `setData(..., CompletedRole)` |
| Read | `habits()`, `habitAt`, история `completedDates`, SQL-таблица, поиск и статистика |
| Update | `updateHabit`, изменение имени через `setData`, управление категориями; SQL-редактор в разделе данных |
| Delete | `removeRows`; история удаляется каскадно по внешнему ключу. Удаление используемой категории отклоняется |

Поля категории и статуса, связанные записи, импорт и экспорт проверяются тестами на временных базах. Подробнее — [docs/audit.md](docs/audit.md).

## Тестирование

Включены автоматические тесты **Qt Test**, собираемые вместе с приложением при `BUILD_TESTING=ON` (значение по умолчанию для CTest). Тесты покрывают расписания, серии, валидацию, SQLite CRUD и каскадное удаление, защиту категории с привязанными привычками, JSON/XML round-trip и ошибочный импорт, сохранение настроек, границы часового кэша погоды. База и настройки теста создаются во временном каталоге тестового запуска; пользовательская БД не открывается.

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/<kit>" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Фактические результаты последнего прогона и непроверенные сетевые/ОС сценарии фиксируются в [таблице аудита](docs/audit.md). Сетевой обмен с реальным Open-Meteo и вторым узлом в автоматические тесты не включён.

## Документация и история версий

- [Руководство пользователя](docs/user-guide.md)
- [Руководство разработчика](docs/developer-guide.md)
- [Вопросы и ответы к защите](docs/defense-questions.md)
- [Сценарий демонстрации](docs/defense-demo.md)
- [Аудит требований и результатов](docs/audit.md)
- [Главный экран](docs/screenshots/habit-tracker-main.jpg), [статистика](docs/screenshots/habit-tracker-statistics.jpg), [SQL-таблица](docs/screenshots/habit-tracker-sql-table.jpg) — реальные снимки текущей Windows-сборки на отдельном тестовом профиле.
- [Исходный снимок пользователя](docs/screenshots/habit-tracker-user-screenshot.png) — изображение прежнего состояния проекта.
- [Каталог тестов](tests/)
- [CHANGELOG](CHANGELOG.md)
- [Презентация](docs/HabitTracker_Presentation.pptx)

![Главный экран HabitTracker](docs/screenshots/habit-tracker-main.jpg)

![Статистика HabitTracker](docs/screenshots/habit-tracker-statistics.jpg)

Текущая версия проекта — **v1.0.0**. Git tag `v1.0` и предыдущие коммиты сохранены; журнал версий не подменяет Git-историю. В [CHANGELOG.md](CHANGELOG.md) перечислены возможности текущего состояния и внесённые здесь изменения.
