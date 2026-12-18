#include "filemanagerpage.h"

#include "activityspinner.h"
#include "habitmodel.h"
#include "activityanalysiswidget.h"
#include "udpsyncmanager.h"

#include <QAction>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSplitter>
#include <QStorageInfo>
#include <QTabWidget>
#include <QTextStream>
#include <QTreeView>
#include <QVBoxLayout>
#include <QEasingCurve>
#include <QSqlTableModel>
#include <QSqlError>
#include <QTableView>
#include <QComboBox>

namespace {
// Ограничивает прямое редактирование SQL-таблицы разрешёнными полями привычки.
class HabitSqlTableModel final : public QSqlTableModel
{
public:
    using QSqlTableModel::QSqlTableModel;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override
    {
        if (role == Qt::EditRole) {
            if (index.column() == 1) {
                const QString name = value.toString().trimmed();
                if (name.isEmpty() || name.size() > HabitLimits::MAX_NAME_LENGTH) return false;
            } else if (index.column() == 2
                       && value.toString().size() > HabitLimits::MAX_DESCRIPTION_LENGTH) {
                return false;
            }
        }
        return QSqlTableModel::setData(index, value, role);
    }
    Qt::ItemFlags flags(const QModelIndex &index) const override
    {
        Qt::ItemFlags result = QSqlTableModel::flags(index);
        if (index.column() != 1 && index.column() != 2)
            result &= ~Qt::ItemIsEditable;
        return result;
    }
};
}

FileManagerPage::FileManagerPage(HabitModel *habits, QWidget *parent)
    : QWidget(parent), m_habits(habits)
{
    auto *root = new QVBoxLayout(this);
    m_sections = new QTabWidget(this);
    root->addWidget(m_sections);
    auto *filesPage = new QWidget(m_sections);
    auto *filesLayout = new QVBoxLayout(filesPage);
    auto *introRow = new QHBoxLayout;
    auto *intro = new QLabel(QStringLiteral("Файлы HabitTracker, резервные копии и перенос данных."), filesPage);
    introRow->addWidget(intro, 1);
    m_loading = new ActivitySpinner(filesPage);
    m_loading->hide();
    introRow->addWidget(m_loading);
    filesLayout->addLayout(introRow);

    auto *actions = new QHBoxLayout;
    const auto button = [filesPage, actions](const QString &text, auto slot) {
        auto *item = new QPushButton(text, filesPage);
        actions->addWidget(item);
        QObject::connect(item, &QPushButton::clicked, item, slot);
        return item;
    };
    button(QStringLiteral("Создать резервную копию"), [this] { createBackup(); });
    button(QStringLiteral("Импорт JSON…"), [this] { importJson(); });
    button(QStringLiteral("Экспорт JSON…"), [this] { exportJson(); });
    button(QStringLiteral("Импорт TSV…"), [this] { importText(); });
    button(QStringLiteral("Экспорт TSV…"), [this] { exportText(); });
    button(QStringLiteral("Импорт BIN…"), [this] { importBinary(); });
    button(QStringLiteral("Экспорт BIN…"), [this] { exportBinary(); });
    filesLayout->addLayout(actions);
    auto *structuredRow = new QHBoxLayout;
    auto *exportXmlButton = new QPushButton(QStringLiteral("Экспорт XML…"), filesPage);
    auto *importXmlButton = new QPushButton(QStringLiteral("Импорт XML…"), filesPage);
    auto *exportCsvButton = new QPushButton(QStringLiteral("Экспорт CSV…"), filesPage);
    auto *importCsvButton = new QPushButton(QStringLiteral("Импорт CSV…"), filesPage);
    structuredRow->addWidget(exportXmlButton); structuredRow->addWidget(importXmlButton);
    structuredRow->addWidget(exportCsvButton); structuredRow->addWidget(importCsvButton);
    filesLayout->addLayout(structuredRow);
    connect(exportXmlButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт XML"), HabitModel::storageDirectory(), QStringLiteral("XML (*.xml)"));
        if (path.isEmpty()) return;
        QString error;
        if (!m_habits->exportXml(path, &error)) reportError(error); else setStatus(QStringLiteral("XML экспортирован: %1").arg(path));
    });
    connect(importXmlButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт XML"), HabitModel::storageDirectory(), QStringLiteral("XML (*.xml)"));
        if (path.isEmpty()) return;
        QString error;
        if (!m_habits->importXml(path, &error)) reportError(error); else setStatus(QStringLiteral("XML импортирован."));
    });
    connect(exportCsvButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт CSV"), HabitModel::storageDirectory(), QStringLiteral("CSV (*.csv)"));
        if (path.isEmpty()) return;
        QString error;
        if (!m_habits->exportCsv(path, &error)) reportError(error); else setStatus(QStringLiteral("CSV экспортирован: %1").arg(path));
    });
    connect(importCsvButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт CSV"), HabitModel::storageDirectory(), QStringLiteral("CSV (*.csv)"));
        if (path.isEmpty()) return;
        QString error;
        if (!m_habits->importCsv(path, &error)) reportError(error); else setStatus(QStringLiteral("CSV импортирован."));
    });
    auto *networkRow = new QHBoxLayout;
    auto *discoverButton = new QPushButton(QStringLiteral("Найти устройства в локальной сети"), filesPage);
    auto *udpStatus = new QLabel(QStringLiteral("UDP ещё не запускался"), filesPage);
    udpStatus->setWordWrap(true);
    networkRow->addWidget(discoverButton); networkRow->addWidget(udpStatus, 1);
    filesLayout->addLayout(networkRow);
    m_udpMessages = new QListWidget(filesPage);
    m_udpMessages->setMaximumHeight(80);
    filesLayout->addWidget(m_udpMessages);
    auto *chatRow = new QHBoxLayout;
    auto *chatInput = new QLineEdit(filesPage);
    chatInput->setPlaceholderText(QStringLiteral("Сообщение для найденных устройств (до 500 символов)"));
    auto *sendButton = new QPushButton(QStringLiteral("Отправить"), filesPage);
    chatRow->addWidget(chatInput, 1); chatRow->addWidget(sendButton);
    filesLayout->addLayout(chatRow);
    m_udp = new UdpSyncManager(this);
    connect(discoverButton, &QPushButton::clicked, m_udp, &UdpSyncManager::discover);
    connect(m_udp, &UdpSyncManager::statusChanged, udpStatus, &QLabel::setText);
    connect(m_udp, &UdpSyncManager::peerFound, this, [this](const QString &address) {
        m_udpMessages->addItem(QStringLiteral("Найдено устройство: %1").arg(address));
    });
    connect(m_udp, &UdpSyncManager::chatReceived, this, [this](const QString &address, const QString &message) {
        m_udpMessages->addItem(QStringLiteral("%1: %2").arg(address, message));
    });
    connect(sendButton, &QPushButton::clicked, this, [this, chatInput, udpStatus] {
        if (m_udp->sendChat(chatInput->text())) { m_udpMessages->addItem(QStringLiteral("Вы: %1").arg(chatInput->text().trimmed())); chatInput->clear(); }
        else udpStatus->setText(QStringLiteral("Не отправлено: сначала найдите устройство или проверьте текст."));
    });

    m_status = new QLabel(QStringLiteral("Каталог данных: %1").arg(HabitModel::storageDirectory()), filesPage);
    m_status->setWordWrap(true);
    filesLayout->addWidget(m_status);
    auto *splitter = new QSplitter(Qt::Horizontal, filesPage);
    m_fileModel = new QFileSystemModel(this);
    m_fileModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_fileModel->setReadOnly(true);
    const QString storage = HabitModel::storageDirectory();
    QDir().mkpath(storage);
    QDir().mkpath(QDir(storage).filePath(QStringLiteral("backups")));
    m_loadingAnimation = new QPropertyAnimation(m_loading, "angle", this);
    m_loadingAnimation->setStartValue(0.0);
    m_loadingAnimation->setEndValue(360.0);
    m_loadingAnimation->setDuration(900);
    m_loadingAnimation->setLoopCount(-1);
    m_loadingAnimation->setEasingCurve(QEasingCurve::Linear);
    connect(m_fileModel, &QFileSystemModel::directoryLoaded, this, [this](const QString &) {
        m_loadingAnimation->stop();
        m_loading->hide();
    });
    m_loading->show();
    m_loadingAnimation->start();
    m_fileModel->setRootPath(storage);

    m_tree = new QTreeView(splitter);
    m_tree->setModel(m_fileModel);
    m_tree->setRootIndex(m_fileModel->index(storage));
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->setColumnWidth(0, 250);
    m_tree->setColumnWidth(1, 90);
    m_tree->header()->setStretchLastSection(true);
    splitter->addWidget(m_tree);

    auto *details = new QWidget(splitter);
    auto *detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(8, 0, 0, 0);
    detailsLayout->addWidget(new QLabel(QStringLiteral("Свойства"), details));
    m_meta = new QPlainTextEdit(details);
    m_meta->setReadOnly(true);
    m_meta->setMaximumHeight(145);
    detailsLayout->addWidget(m_meta);
    auto *previewButton = new QPushButton(QStringLiteral("Просмотреть выбранный текстовый файл"), details);
    detailsLayout->addWidget(previewButton);
    m_preview = new QPlainTextEdit(details);
    m_preview->setReadOnly(true);
    detailsLayout->addWidget(m_preview, 1);
    detailsLayout->addWidget(new QLabel(QStringLiteral("Привычки в хранилище"), details));
    m_habitList = new QListWidget(details);
    detailsLayout->addWidget(m_habitList, 1);
    splitter->addWidget(details);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 1);
    filesLayout->addWidget(splitter, 1);
    m_sections->addTab(filesPage, QStringLiteral("Файлы и копии"));
    auto *databasePage = new QWidget(m_sections);
    auto *databaseLayout = new QVBoxLayout(databasePage);
    auto *databaseFilterRow = new QHBoxLayout;
    auto *databaseSearch = new QLineEdit(databasePage);
    databaseSearch->setPlaceholderText(QStringLiteral("Поиск по названию, описанию или категории…"));
    m_categoryFilter = new QComboBox(databasePage);
    m_categoryFilter->addItem(QStringLiteral("Все категории"), QString());
    m_statusFilter = new QComboBox(databasePage);
    m_statusFilter->addItem(QStringLiteral("Любой статус"), QString());
    m_statusFilter->addItem(QStringLiteral("Активные"), QStringLiteral("1"));
    m_statusFilter->addItem(QStringLiteral("Неактивные"), QStringLiteral("0"));
    databaseFilterRow->addWidget(databaseSearch, 2);
    databaseFilterRow->addWidget(m_categoryFilter, 1);
    databaseFilterRow->addWidget(m_statusFilter, 1);
    databaseLayout->addLayout(databaseFilterRow);
    auto *categoryRow = new QHBoxLayout;
    auto *categoryName = new QLineEdit(databasePage);
    categoryName->setPlaceholderText(QStringLiteral("Название категории"));
    categoryName->setMaxLength(HabitLimits::MAX_CATEGORY_LENGTH);
    auto *createCategory = new QPushButton(QStringLiteral("Добавить категорию"), databasePage);
    m_categoryCombo = new QComboBox(databasePage);
    auto *renameCategory = new QPushButton(QStringLiteral("Переименовать"), databasePage);
    auto *deleteCategory = new QPushButton(QStringLiteral("Удалить"), databasePage);
    categoryRow->addWidget(categoryName, 1); categoryRow->addWidget(createCategory);
    categoryRow->addWidget(m_categoryCombo, 1); categoryRow->addWidget(renameCategory); categoryRow->addWidget(deleteCategory);
    databaseLayout->addLayout(categoryRow);
    m_sqlModel = new HabitSqlTableModel(this, m_habits->database());
    m_sqlModel->setTable(QStringLiteral("habits"));
    m_sqlModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_sqlModel->setSort(1, Qt::AscendingOrder);
    m_sqlModel->select();
    m_sqlView = new QTableView(databasePage);
    m_sqlView->setModel(m_sqlModel);
    m_sqlView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_sqlView->setSortingEnabled(true);
    m_sqlView->setAlternatingRowColors(true);
    m_sqlView->hideColumn(0);
    m_sqlView->hideColumn(6);
    m_sqlView->hideColumn(9);
    m_sqlView->hideColumn(10);
    m_sqlView->horizontalHeader()->setStretchLastSection(true);
    databaseLayout->addWidget(m_sqlView, 1);
    auto *sqlActions = new QHBoxLayout;
    auto *saveSql = new QPushButton(QStringLiteral("Сохранить правки"), databasePage);
    auto *revertSql = new QPushButton(QStringLiteral("Отменить правки"), databasePage);
    sqlActions->addWidget(saveSql); sqlActions->addWidget(revertSql); sqlActions->addStretch();
    databaseLayout->addLayout(sqlActions);
    connect(databaseSearch, &QLineEdit::textChanged, this, &FileManagerPage::filterDatabase);
    connect(m_categoryFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { filterDatabase({}); });
    connect(m_statusFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { filterDatabase({}); });
    connect(createCategory, &QPushButton::clicked, this, [this, categoryName] {
        QString error;
        if (!m_habits->createCategory(categoryName->text(), &error)) reportError(error);
        else { refreshCategories(); setStatus(QStringLiteral("Категория создана.")); categoryName->clear(); }
    });
    connect(renameCategory, &QPushButton::clicked, this, [this, categoryName] {
        QString error;
        if (!m_categoryCombo->currentText().isEmpty()
            && m_habits->renameCategory(m_categoryCombo->currentText(), categoryName->text(), &error)) {
            m_sqlModel->select(); refreshCategories(); setStatus(QStringLiteral("Категория переименована."));
        } else reportError(error.isEmpty() ? QStringLiteral("Выберите категорию и введите новое название.") : error);
    });
    connect(deleteCategory, &QPushButton::clicked, this, [this] {
        QString error;
        if (!m_categoryCombo->currentText().isEmpty()
            && m_habits->deleteCategory(m_categoryCombo->currentText(), &error)) {
            refreshCategories(); setStatus(QStringLiteral("Категория удалена."));
        } else reportError(error.isEmpty() ? QStringLiteral("Выберите категорию для удаления.") : error);
    });
    connect(saveSql, &QPushButton::clicked, this, [this] {
        if (!m_sqlModel->submitAll()) reportError(m_sqlModel->lastError().text());
        else if (!m_habits->refreshFromDatabase()) reportError(QStringLiteral("Таблица обновлена, но список привычек не удалось перечитать."));
        else setStatus(QStringLiteral("Изменения таблицы habits сохранены."));
    });
    connect(revertSql, &QPushButton::clicked, m_sqlModel, &QSqlTableModel::revertAll);
    m_sections->addTab(databasePage, QStringLiteral("Таблица SQLite"));
    m_analysis = new ActivityAnalysisWidget(m_sections);
    m_sections->addTab(m_analysis, QStringLiteral("Анализ журнала"));

    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &) {
        setStatus(QStringLiteral("Каталог данных изменён."));
        refreshMeta();
        restoreWatch();
    });
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &) {
        setStatus(QStringLiteral("Файл данных изменён."));
        restoreWatch();
    });
    connect(m_tree->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &FileManagerPage::refreshMeta);
    connect(m_tree, &QTreeView::customContextMenuRequested,
            this, &FileManagerPage::showContextMenu);
    connect(previewButton, &QPushButton::clicked, this, &FileManagerPage::previewSelected);
    connect(m_habits, &QAbstractItemModel::dataChanged, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::rowsInserted, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::rowsRemoved, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::modelReset, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::modelReset, this, &FileManagerPage::refreshCategories);
    connect(m_habits, &QAbstractItemModel::rowsInserted, this, &FileManagerPage::refreshCategories);
    connect(m_habits, &QAbstractItemModel::dataChanged, this, &FileManagerPage::refreshCategories);
    restoreWatch();
    refreshHabits();
    refreshCategories();
    refreshMeta();
}

void FileManagerPage::refreshCategories()
{
    if (!m_categoryCombo) return;
    const QString selected = m_categoryCombo->currentText();
    m_categoryCombo->clear();
    m_categoryCombo->addItems(m_habits->categoryNames());
    const int index = m_categoryCombo->findText(selected);
    if (index >= 0) m_categoryCombo->setCurrentIndex(index);
    const QString selectedFilter = m_categoryFilter->currentData().toString();
    m_categoryFilter->clear();
    m_categoryFilter->addItem(QStringLiteral("Все категории"), QString());
    for (const QString &name : m_habits->categoryNames()) m_categoryFilter->addItem(name, name);
    const int filterIndex = m_categoryFilter->findData(selectedFilter);
    if (filterIndex >= 0) m_categoryFilter->setCurrentIndex(filterIndex);
}

void FileManagerPage::filterDatabase(const QString &text)
{
    QString escaped = text.trimmed();
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    QStringList conditions;
    if (!escaped.isEmpty())
        conditions.append(QStringLiteral("(name LIKE '%%1%' OR description LIKE '%%1%' OR category LIKE '%%1%')").arg(escaped));
    const QString category = m_categoryFilter->currentData().toString().replace(QLatin1Char('\''), QStringLiteral("''"));
    if (!category.isEmpty()) conditions.append(QStringLiteral("category='%1'").arg(category));
    const QString active = m_statusFilter->currentData().toString();
    if (active == QStringLiteral("0") || active == QStringLiteral("1")) conditions.append(QStringLiteral("is_active=%1").arg(active));
    m_sqlModel->setFilter(conditions.join(QStringLiteral(" AND ")));
    m_sqlModel->select();
}

void FileManagerPage::shutdown() { if (m_analysis) m_analysis->shutdown(); }

QString FileManagerPage::currentPath() const
{
    const QModelIndex index = m_tree->currentIndex();
    return index.isValid() ? m_fileModel->filePath(index) : HabitModel::storageDirectory();
}

void FileManagerPage::setStatus(const QString &message)
{
    if (m_status) m_status->setText(message);
}

void FileManagerPage::reportError(const QString &message)
{
    setStatus(message);
    QMessageBox::warning(this, QStringLiteral("Данные HabitTracker"), message);
}

void FileManagerPage::refreshMeta()
{
    const QFileInfo info(currentPath());
    const QStorageInfo storage(HabitModel::storageDirectory());
    QStringList lines{QStringLiteral("Путь: %1").arg(info.absoluteFilePath()),
                      QStringLiteral("Тип: %1").arg(info.isDir() ? QStringLiteral("каталог") : QStringLiteral("файл")),
                      QStringLiteral("Размер: %1 байт").arg(info.isFile() ? info.size() : 0),
                      QStringLiteral("Изменён: %1").arg(info.lastModified().toString(Qt::ISODate)),
                      QStringLiteral("Доступен для чтения: %1").arg(info.isReadable() ? QStringLiteral("да") : QStringLiteral("нет")),
                      QStringLiteral("Свободно в разделе данных: %1 МБ").arg(storage.bytesAvailable() / (1024 * 1024))};
    m_meta->setPlainText(lines.join(QLatin1Char('\n')));
}

void FileManagerPage::refreshHabits()
{
    m_habitList->clear();
    for (int row = 0; row < m_habits->rowCount(); ++row) {
        const Habit habit = m_habits->habitAt(row);
        m_habitList->addItem(QStringLiteral("%1 — серия %2 дн.")
            .arg(habit.name + (habit.isActive ? QString() : QStringLiteral(" (неактивна)")))
            .arg(m_habits->data(m_habits->index(row, 0), HabitModel::StreakRole).toInt()));
    }
}

void FileManagerPage::restoreWatch()
{
    const QStringList oldDirs = m_watcher->directories();
    const QStringList oldFiles = m_watcher->files();
    if (!oldDirs.isEmpty()) m_watcher->removePaths(oldDirs);
    if (!oldFiles.isEmpty()) m_watcher->removePaths(oldFiles);
    const QString storage = HabitModel::storageDirectory();
    QStringList dirs{storage, QDir(storage).filePath(QStringLiteral("backups"))};
    for (const QString &path : dirs) if (QDir(path).exists()) m_watcher->addPath(path);
    const QString json = HabitModel::defaultJsonPath();
    if (QFileInfo::exists(json)) m_watcher->addPath(json);
    const QString database = QDir(storage).filePath(QStringLiteral("habits.sqlite"));
    if (QFileInfo::exists(database)) m_watcher->addPath(database);
    const QString activity = QDir(storage).filePath(QStringLiteral("activity.log"));
    if (QFileInfo::exists(activity)) m_watcher->addPath(activity);
}

void FileManagerPage::showContextMenu(const QPoint &position)
{
    const QModelIndex index = m_tree->indexAt(position);
    if (!index.isValid()) return;
    m_tree->setCurrentIndex(index);
    const QFileInfo info(m_fileModel->filePath(index));
    const QString backups = QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("backups"));
    const QString relative = QDir::cleanPath(QDir(backups).relativeFilePath(info.absoluteFilePath()));
    const bool isBackupFile = info.isFile() && relative != QStringLiteral("..")
        && !relative.startsWith(QStringLiteral("../")) && !relative.startsWith(QStringLiteral("..\\"))
        && !relative.contains(QLatin1Char('/')) && !relative.contains(QLatin1Char('\\'))
        && !QDir::isAbsolutePath(relative);
    QMenu menu(this);
    QAction *copy = menu.addAction(QStringLiteral("Копировать в резервные копии"));
    copy->setEnabled(info.isFile());
    QAction *rename = menu.addAction(QStringLiteral("Переименовать копию…"));
    rename->setEnabled(isBackupFile);
    QAction *remove = menu.addAction(QStringLiteral("Удалить копию"));
    remove->setEnabled(isBackupFile);
    QAction *chosen = menu.exec(m_tree->viewport()->mapToGlobal(position));
    if (chosen == copy) copySelectedToBackups();
    else if (chosen == rename) renameBackup();
    else if (chosen == remove) deleteBackup();
}

void FileManagerPage::createBackup()
{
    const QString backups = QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("backups"));
    if (!QDir().mkpath(backups)) { reportError(QStringLiteral("Не удалось создать каталог резервных копий.")); return; }
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"));
    const QString destination = QDir(backups).filePath(QStringLiteral("habits-%1.json").arg(stamp));
    QString error;
    if (!m_habits->saveJson(destination, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("Резервная копия создана: %1").arg(QFileInfo(destination).fileName()));
    restoreWatch();
}

void FileManagerPage::copySelectedToBackups()
{
    const QFileInfo source(currentPath());
    if (!source.isFile()) return;
    const QString backups = QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("backups"));
    const QString target = QDir(backups).filePath(source.fileName());
    if (QFileInfo::exists(target) || !QFile::copy(source.absoluteFilePath(), target)) {
        reportError(QStringLiteral("Копирование не выполнено: файл уже существует или нет доступа.")); return;
    }
    setStatus(QStringLiteral("Файл скопирован в резервные копии: %1").arg(QFileInfo(target).fileName()));
    restoreWatch();
}

void FileManagerPage::renameBackup()
{
    const QFileInfo info(currentPath());
    const QString backups = QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("backups"));
    const QString relative = QDir::cleanPath(QDir(backups).relativeFilePath(info.absoluteFilePath()));
    if (!info.isFile() || relative == QStringLiteral("..") || relative.startsWith(QStringLiteral("../"))
        || relative.startsWith(QStringLiteral("..\\")) || relative.contains(QLatin1Char('/'))
        || relative.contains(QLatin1Char('\\'))) return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Переименовать копию"),
        QStringLiteral("Новое имя файла:"), QLineEdit::Normal, info.fileName(), &ok).trimmed();
    if (!ok || name.isEmpty() || name.contains(QLatin1Char('/')) || name.contains(QLatin1Char('\\'))) return;
    if (!QDir(backups).rename(info.fileName(), name)) { reportError(QStringLiteral("Не удалось переименовать файл резервной копии.")); return; }
    setStatus(QStringLiteral("Резервная копия переименована."));
    restoreWatch();
}

void FileManagerPage::deleteBackup()
{
    const QFileInfo info(currentPath());
    const QString backups = QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("backups"));
    const QString relative = QDir::cleanPath(QDir(backups).relativeFilePath(info.absoluteFilePath()));
    if (!info.isFile() || relative == QStringLiteral("..") || relative.startsWith(QStringLiteral("../"))
        || relative.startsWith(QStringLiteral("..\\")) || relative.contains(QLatin1Char('/'))
        || relative.contains(QLatin1Char('\\'))) return;
    if (QMessageBox::question(this, QStringLiteral("Удалить копию?"), info.fileName()) != QMessageBox::Yes) return;
    if (!QFile::remove(info.absoluteFilePath())) { reportError(QStringLiteral("Не удалось удалить копию.")); return; }
    setStatus(QStringLiteral("Резервная копия удалена."));
    restoreWatch();
}

void FileManagerPage::previewSelected()
{
    QFile file(currentPath());
    const QFileInfo info(file.fileName());
    if (!info.isFile() || info.size() > 1024 * 1024) {
        reportError(QStringLiteral("Предпросмотр доступен для файлов до 1 МБ.")); return;
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) { reportError(file.errorString()); return; }
    QTextStream in(&file); in.setEncoding(QStringConverter::Utf8);
    m_preview->setPlainText(in.readAll());
}

void FileManagerPage::exportJson()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт данных JSON"),
        HabitModel::defaultJsonPath(), QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->saveJson(path, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("Данные экспортированы: %1").arg(path)); restoreWatch();
}

void FileManagerPage::importJson()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт данных JSON"),
        HabitModel::storageDirectory(), QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->loadJson(path, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("Привычки загружены из %1").arg(path)); restoreWatch();
}

void FileManagerPage::exportText()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт привычек TSV"),
        QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("habits.tsv")), QStringLiteral("TSV (*.tsv *.txt)"));
    if (path.isEmpty()) return;
    QString error; if (!m_habits->exportText(path, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("TSV экспортирован: %1").arg(path));
}

void FileManagerPage::importText()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт привычек TSV"),
        HabitModel::storageDirectory(), QStringLiteral("TSV (*.tsv *.txt)"));
    if (path.isEmpty()) return;
    QString error; if (!m_habits->importText(path, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("Привычки импортированы из TSV."));
}

void FileManagerPage::exportBinary()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт привычек BIN"),
        QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("habits.hbt")), QStringLiteral("HabitTracker (*.hbt)"));
    if (path.isEmpty()) return;
    QString error; if (!m_habits->exportBinary(path, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("Бинарная копия экспортирована."));
}

void FileManagerPage::importBinary()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт привычек BIN"),
        HabitModel::storageDirectory(), QStringLiteral("HabitTracker (*.hbt)"));
    if (path.isEmpty()) return;
    QString error; if (!m_habits->importBinary(path, &error)) { reportError(error); return; }
    setStatus(QStringLiteral("Привычки импортированы из бинарного файла."));
}
