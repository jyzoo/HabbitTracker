#include "filemanagerpage.h"

#include "habitmodel.h"
#include "activityspinner.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSplitter>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTextStream>
#include <QTreeView>
#include <QVBoxLayout>
#include <QPropertyAnimation>
#include <QEasingCurve>

FileManagerPage::FileManagerPage(HabitModel *habits, QWidget *parent)
    : QWidget(parent), m_habits(habits)
{
    auto *root = new QVBoxLayout(this);
    auto *intro = new QLabel(QStringLiteral("Файловое дерево, метаданные, контекстные операции и обмен данными привычек в JSON, UTF-8 TSV и бинарном формате."), this);
    intro->setWordWrap(true);
    auto *introRow = new QHBoxLayout;
    introRow->addWidget(intro, 1);
    m_loading = new ActivitySpinner(this);
    m_loading->hide();
    introRow->addWidget(m_loading);
    root->addLayout(introRow);

    auto *top = new QHBoxLayout;
    auto *rootButton = new QPushButton(QStringLiteral("Корень…"), this);
    auto *mkdirButton = new QPushButton(QStringLiteral("Создать папку…"), this);
    auto *previewButton = new QPushButton(QStringLiteral("Просмотр текста"), this);
    top->addWidget(rootButton);
    top->addWidget(mkdirButton);
    top->addWidget(previewButton);
    top->addStretch();
    root->addLayout(top);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    root->addWidget(m_status);
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    m_fileModel = new QFileSystemModel(this);
    m_fileModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_fileModel->setReadOnly(false);
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    const QString savedDirectory = m_habits->lastDirectory();
    const QString initialRoot = !savedDirectory.isEmpty() && QDir(savedDirectory).exists()
        ? savedDirectory : home;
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
    m_fileModel->setRootPath(initialRoot);
    m_tree = new QTreeView(splitter);
    m_tree->setModel(m_fileModel);
    m_tree->setRootIndex(m_fileModel->index(initialRoot));
    m_tree->hideColumn(1);
    m_tree->hideColumn(2);
    m_tree->hideColumn(3);
    m_tree->header()->setStretchLastSection(true);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    splitter->addWidget(m_tree);

    auto *right = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(8, 0, 0, 0);
    rightLayout->addWidget(new QLabel(QStringLiteral("Свойства выбранного пути"), right));
    m_meta = new QPlainTextEdit(right);
    m_meta->setReadOnly(true);
    rightLayout->addWidget(m_meta, 2);
    rightLayout->addWidget(new QLabel(QStringLiteral("Привычки в проекте"), right));
    m_habitList = new QListWidget(right);
    rightLayout->addWidget(m_habitList, 1);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 1);
    root->addWidget(splitter, 1);

    auto addRow = [root, this](std::initializer_list<QPair<QString, void (FileManagerPage::*)()>> actions) {
        auto *row = new QHBoxLayout;
        for (const auto &action : actions) {
            auto *button = new QPushButton(action.first, this);
            row->addWidget(button);
            connect(button, &QPushButton::clicked, this, action.second);
        }
        row->addStretch();
        root->addLayout(row);
    };
    addRow({{QStringLiteral("Сохранить JSON…"), &FileManagerPage::exportJson},
            {QStringLiteral("Загрузить JSON…"), &FileManagerPage::importJson}});
    addRow({{QStringLiteral("Экспорт TSV…"), &FileManagerPage::exportText},
            {QStringLiteral("Импорт TSV…"), &FileManagerPage::importText}});
    addRow({{QStringLiteral("Экспорт BIN…"), &FileManagerPage::exportBinary},
            {QStringLiteral("Импорт BIN…"), &FileManagerPage::importBinary}});

    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &path) {
        log(QStringLiteral("[WATCH] каталог изменён: %1").arg(path));
        refreshMeta();
        watchDirectory(path);
        restoreFileWatch();
    });
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        log(QStringLiteral("[WATCH] файл изменён извне: %1").arg(path));
        restoreFileWatch();
    });
    connect(m_tree->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this] { refreshMeta(); watchDirectory(currentPath()); });
    connect(m_tree, &QTreeView::customContextMenuRequested,
            this, &FileManagerPage::showContextMenu);
    connect(rootButton, &QPushButton::clicked, this, &FileManagerPage::chooseRoot);
    connect(mkdirButton, &QPushButton::clicked, this, &FileManagerPage::makeDirectory);
    connect(previewButton, &QPushButton::clicked, this, &FileManagerPage::previewText);
    connect(m_habits, &QAbstractItemModel::dataChanged, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::rowsInserted, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::rowsRemoved, this, &FileManagerPage::refreshHabits);
    connect(m_habits, &QAbstractItemModel::modelReset, this, &FileManagerPage::refreshHabits);
    watchDirectory(initialRoot);
    restoreFileWatch();
    refreshHabits();
    refreshMeta();
    log(QStringLiteral("[INIT] каталог данных: %1").arg(HabitModel::storageDirectory()));
}

void FileManagerPage::saveCurrentDirectory()
{
    m_habits->setLastDirectory(m_fileModel->rootPath());
    m_habits->saveNow();
}

QString FileManagerPage::currentPath() const
{
    const QModelIndex index = m_tree->currentIndex();
    return index.isValid() ? m_fileModel->filePath(index) : m_fileModel->rootPath();
}

void FileManagerPage::log(const QString &message)
{
    m_status->setText(message);
    qDebug().noquote() << message;
}

void FileManagerPage::warn(const QString &message)
{
    log(QStringLiteral("[ERROR] %1").arg(message));
    QMessageBox::warning(this, QStringLiteral("Ошибка файловой операции"), message);
}

void FileManagerPage::refreshMeta()
{
    const QString path = currentPath();
    if (path.isEmpty())
        return;
    const QFileInfo info(path);
    QString text = QStringLiteral("Имя: %1\nПуть: %2\nТип: %3\nРазмер: %4\nИзменён: %5\nСоздан: %6\n")
        .arg(info.fileName(), info.absoluteFilePath(),
             info.isDir() ? QStringLiteral("каталог") : info.isSymLink() ? QStringLiteral("ссылка") : QStringLiteral("файл"),
             QLocale().formattedDataSize(info.size()), info.lastModified().toString(Qt::ISODate),
             info.birthTime().toString(Qt::ISODate));
    text += QStringLiteral("Права: чтение %1, запись %2, исполнение %3\n")
        .arg(info.isReadable() ? QStringLiteral("да") : QStringLiteral("нет"),
             info.isWritable() ? QStringLiteral("да") : QStringLiteral("нет"),
             info.isExecutable() ? QStringLiteral("да") : QStringLiteral("нет"));
    if (info.isDir())
        text += QStringLiteral("Элементов внутри: %1\n").arg(QDir(path).entryList(QDir::NoDotAndDotDot).size());
    const QStorageInfo storage(info.isDir() ? path : info.absolutePath());
    if (storage.isValid() && storage.isReady())
        text += QStringLiteral("Том: %1, свободно: %2\n")
            .arg(storage.displayName(), QLocale().formattedDataSize(storage.bytesAvailable()));
    m_meta->setPlainText(text);
}

void FileManagerPage::refreshHabits()
{
    m_habitList->clear();
    for (int row = 0; row < m_habits->rowCount(); ++row)
        m_habitList->addItem(m_habits->index(row, 0).data().toString());
}

void FileManagerPage::watchDirectory(const QString &path)
{
    const QFileInfo info(path);
    const QString directory = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    if (directory.isEmpty() || !QDir(directory).exists() || directory == m_watchedDirectory)
        return;
    if (!m_watchedDirectory.isEmpty() && m_watcher->directories().contains(m_watchedDirectory))
        m_watcher->removePath(m_watchedDirectory);
    if (m_watcher->addPath(directory)) {
        m_watchedDirectory = directory;
        log(QStringLiteral("[WATCH] наблюдается каталог: %1").arg(directory));
    }
}

void FileManagerPage::restoreFileWatch()
{
    const QString path = HabitModel::defaultJsonPath();
    if (QFileInfo::exists(path) && !m_watcher->files().contains(path))
        m_watcher->addPath(path);
}

void FileManagerPage::showContextMenu(const QPoint &position)
{
    const QModelIndex index = m_tree->indexAt(position);
    if (index.isValid())
        m_tree->setCurrentIndex(index);
    QMenu menu(this);
    QAction *copy = menu.addAction(QStringLiteral("Копировать…"));
    QAction *rename = menu.addAction(QStringLiteral("Переименовать…"));
    QAction *remove = menu.addAction(QStringLiteral("Удалить"));
    menu.addSeparator();
    QAction *mkdir = menu.addAction(QStringLiteral("Создать папку…"));
    QAction *properties = menu.addAction(QStringLiteral("Свойства"));
    copy->setEnabled(index.isValid());
    rename->setEnabled(index.isValid());
    remove->setEnabled(index.isValid());
    QAction *chosen = menu.exec(m_tree->viewport()->mapToGlobal(position));
    if (chosen == copy) copySelected();
    else if (chosen == rename) renameSelected();
    else if (chosen == remove) deleteSelected();
    else if (chosen == mkdir) makeDirectory();
    else if (chosen == properties) refreshMeta();
}

void FileManagerPage::chooseRoot()
{
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Выберите корневой каталог"),
                                                           m_fileModel->rootPath());
    if (dir.isEmpty())
        return;
    m_fileModel->setRootPath(dir);
    m_tree->setRootIndex(m_fileModel->index(dir));
    m_habits->setLastDirectory(dir);
    m_habits->saveNow();
    watchDirectory(dir);
    log(QStringLiteral("[TREE] корень изменён: %1").arg(dir));
}

void FileManagerPage::makeDirectory()
{
    const QFileInfo info(currentPath());
    const QString base = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Новая папка"),
                                               QStringLiteral("Имя каталога:"), QLineEdit::Normal, {}, &ok).trimmed();
    if (!ok || name.isEmpty())
        return;
    if (QFileInfo(name).fileName() != name || name == QStringLiteral(".") || name == QStringLiteral("..")) {
        warn(QStringLiteral("Введите только имя новой папки."));
        return;
    }
    QDir dir(base);
    if (dir.exists(name)) {
        warn(QStringLiteral("Каталог уже существует: %1").arg(name));
        return;
    }
    if (!dir.mkdir(name)) {
        warn(QStringLiteral("Не удалось создать каталог (права или путь)."));
        return;
    }
    log(QStringLiteral("[MKDIR] создан каталог: %1").arg(dir.filePath(name)));
}

void FileManagerPage::previewText()
{
    const QString path = currentPath();
    if (!QFileInfo(path).isFile()) {
        warn(QStringLiteral("Выберите текстовый файл."));
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        warn(QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return;
    }
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QString text = QStringLiteral("Просмотр первых 100 строк: %1\n\n").arg(path);
    int lines = 0;
    while (!in.atEnd() && lines < 100) {
        text += in.readLine() + QLatin1Char('\n');
        ++lines;
    }
    m_meta->setPlainText(text);
    log(QStringLiteral("[TEXT] прочитано строк: %1").arg(lines));
}

void FileManagerPage::copySelected()
{
    const QString source = currentPath();
    const QFileInfo info(source);
    if (!info.isFile()) {
        warn(info.isDir() ? QStringLiteral("Копирование каталогов не поддерживается.")
                          : QStringLiteral("Файл не найден."));
        return;
    }
    const QString target = QFileDialog::getSaveFileName(this, QStringLiteral("Куда скопировать"),
                                                         QDir::home().filePath(info.fileName()));
    if (target.isEmpty())
        return;
    if (QFileInfo(target).absoluteFilePath() == info.absoluteFilePath())
        return;
    const QStorageInfo storage(QFileInfo(target).absolutePath());
    if (storage.isValid() && storage.bytesAvailable() < info.size()) {
        warn(QStringLiteral("На диске назначения недостаточно места."));
        return;
    }
    if (QFileInfo::exists(target)
        && QMessageBox::question(this, QStringLiteral("Перезапись"),
                                 QStringLiteral("Файл уже существует. Перезаписать?")) != QMessageBox::Yes)
        return;
    QFile input(source);
    QSaveFile output(target);
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) {
        warn(QStringLiteral("Не удалось открыть копируемый файл: %1").arg(input.errorString()));
        return;
    }
    QByteArray buffer(64 * 1024, Qt::Uninitialized);
    while (!input.atEnd()) {
        const qint64 read = input.read(buffer.data(), buffer.size());
        if (read < 0 || output.write(buffer.constData(), read) != read) {
            const QString error = read < 0 ? input.errorString() : output.errorString();
            output.cancelWriting();
            warn(QStringLiteral("Копирование не удалось: %1").arg(error));
            return;
        }
    }
    if (!output.commit()) {
        warn(QStringLiteral("Копирование не удалось: %1").arg(output.errorString()));
        return;
    }
    log(QStringLiteral("[COPY] %1 -> %2").arg(source, target));
}

void FileManagerPage::renameSelected()
{
    const QFileInfo info(currentPath());
    if (!info.exists()) {
        warn(QStringLiteral("Объект не найден."));
        return;
    }
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Переименование"),
                                               QStringLiteral("Новое имя:"), QLineEdit::Normal,
                                               info.fileName(), &ok).trimmed();
    if (!ok || name.isEmpty() || name == info.fileName())
        return;
    if (QFileInfo(name).fileName() != name || name == QStringLiteral(".") || name == QStringLiteral("..")) {
        warn(QStringLiteral("Введите только новое имя без пути."));
        return;
    }
    const QString target = info.dir().filePath(name);
    if (QFileInfo::exists(target)) {
        warn(QStringLiteral("Имя уже занято: %1").arg(target));
        return;
    }
    if (!QFile::rename(info.absoluteFilePath(), target)) {
        warn(QStringLiteral("Переименование не удалось (права или файл занят)."));
        return;
    }
    log(QStringLiteral("[RENAME] %1 -> %2").arg(info.absoluteFilePath(), target));
}

void FileManagerPage::deleteSelected()
{
    const QString path = currentPath();
    const QFileInfo info(path);
    if (!info.exists()) {
        warn(QStringLiteral("Объект не найден."));
        return;
    }
    const QString question = info.isDir()
        ? QStringLiteral("Удалить каталог со всем содержимым?\n%1").arg(path)
        : QStringLiteral("Удалить файл?\n%1").arg(path);
    if (QMessageBox::question(this, QStringLiteral("Подтверждение удаления"), question)
        != QMessageBox::Yes)
        return;
    const bool removed = info.isDir() ? QDir(path).removeRecursively() : QFile::remove(path);
    if (!removed) {
        warn(QStringLiteral("Не удалось удалить объект (проверьте права доступа и занятость файла)."));
        return;
    }
    log(QStringLiteral("[DELETE] удалено: %1").arg(path));
    refreshMeta();
}

void FileManagerPage::exportJson()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить JSON"),
        HabitModel::defaultJsonPath(), QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->saveJson(path, &error)) { warn(error); return; }
    restoreFileWatch();
    log(QStringLiteral("[PROJECT] JSON сохранён: %1").arg(path));
}

void FileManagerPage::importJson()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Загрузить JSON"),
        HabitModel::storageDirectory(), QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->loadJson(path, &error)) { warn(error); return; }
    const QString savedDirectory = m_habits->lastDirectory();
    if (!savedDirectory.isEmpty() && QDir(savedDirectory).exists()) {
        m_fileModel->setRootPath(savedDirectory);
        m_tree->setRootIndex(m_fileModel->index(savedDirectory));
        watchDirectory(savedDirectory);
    }
    log(QStringLiteral("[PROJECT] JSON загружен: %1").arg(path));
    restoreFileWatch();
}

void FileManagerPage::exportText()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт привычек в TSV"),
        QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("habits.tsv")),
        QStringLiteral("Текст TSV (*.txt *.tsv)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->exportText(path, &error)) { warn(error); return; }
    log(QStringLiteral("[TEXT] экспорт выполнен: %1").arg(path));
}

void FileManagerPage::importText()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт привычек из TSV"),
        HabitModel::storageDirectory(), QStringLiteral("Текст TSV (*.txt *.tsv)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->importText(path, &error)) { warn(error); return; }
    log(QStringLiteral("[TEXT] импортирован файл: %1").arg(path));
}

void FileManagerPage::exportBinary()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Экспорт бинарного файла"),
        QDir(HabitModel::storageDirectory()).filePath(QStringLiteral("habits.hbt")),
        QStringLiteral("HabitTracker Binary (*.hbt)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->exportBinary(path, &error)) { warn(error); return; }
    log(QStringLiteral("[BINARY] экспорт выполнен: %1").arg(path));
}

void FileManagerPage::importBinary()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Импорт бинарного файла"),
        HabitModel::storageDirectory(), QStringLiteral("HabitTracker Binary (*.hbt);;Все файлы (*)"));
    if (path.isEmpty()) return;
    QString error;
    if (!m_habits->importBinary(path, &error)) { warn(error); return; }
    log(QStringLiteral("[BINARY] импортирован файл: %1").arg(path));
}
