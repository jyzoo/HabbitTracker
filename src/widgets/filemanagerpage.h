#ifndef FILEMANAGERPAGE_H
#define FILEMANAGERPAGE_H

#include <QWidget>

class ActivitySpinner;
class FileParser;
class QFileSystemModel;
class QFileSystemWatcher;
class HabitModel;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPropertyAnimation;
class QTabWidget;
class QTreeView;
class ActivityAnalysisWidget;
class QSqlTableModel;
class QTableView;
class UdpSyncManager;
class QComboBox;

// Предоставляет инструменты просмотра файлов, базы данных и обмена данными.
class FileManagerPage : public QWidget
{
    Q_OBJECT
public:
    explicit FileManagerPage(HabitModel *habits, QWidget *parent = nullptr);
    // Завершает фоновые операции перед закрытием страницы или приложения.
    void shutdown();

private:
    // Возвращает текущий путь, выбранный в дереве файлов.
    QString currentPath() const;
    // Обновляет метаданные выбранного файла.
    void refreshMeta();
    // Перестраивает список привычек после изменения модели.
    void refreshHabits();
    // Восстанавливает наблюдение за каталогом данных приложения.
    void restoreWatch();
    // Показывает меню операций для выбранного файла.
    void showContextMenu(const QPoint &position);
    // Создаёт резервную копию текущего набора привычек.
    void createBackup();
    // Загружает безопасный предпросмотр выбранного файла.
    void previewSelected();
    // Копирует выбранную резервную копию в каталог резервирования.
    void copySelectedToBackups();
    // Переименовывает выбранную резервную копию.
    void renameBackup();
    // Запрашивает подтверждение и удаляет резервную копию.
    void deleteBackup();
    // Экспортирует данные в указанный формат через файловый диалог.
    void exportJson();
    // Проверяет JSON-файл перед импортом в модель.
    void importJson();
    // Экспортирует данные в текстовый TSV-файл.
    void exportText();
    // Проверяет TSV-файл перед импортом в модель.
    void importText();
    // Экспортирует данные в версионированный BIN-файл.
    void exportBinary();
    // Проверяет BIN-файл перед импортом в модель.
    void importBinary();
    // Передаёт ошибку файловой операции в интерфейс.
    void reportError(const QString &message);
    // Обновляет строку состояния страницы.
    void setStatus(const QString &message);
    // Применяет текстовый, категорийный и статусный фильтры SQL-таблицы.
    void filterDatabase(const QString &text);
    // Перечитывает список категорий из модели привычек.
    void refreshCategories();

    HabitModel *m_habits = nullptr;
    QFileSystemModel *m_fileModel = nullptr;
    QFileSystemWatcher *m_watcher = nullptr;
    QTreeView *m_tree = nullptr;
    QPlainTextEdit *m_meta = nullptr;
    QPlainTextEdit *m_preview = nullptr;
    QListWidget *m_habitList = nullptr;
    QLabel *m_status = nullptr;
    ActivitySpinner *m_loading = nullptr;
    QPropertyAnimation *m_loadingAnimation = nullptr;
    QTabWidget *m_sections = nullptr;
    ActivityAnalysisWidget *m_analysis = nullptr;
    QSqlTableModel *m_sqlModel = nullptr;
    QTableView *m_sqlView = nullptr;
    UdpSyncManager *m_udp = nullptr;
    QListWidget *m_udpMessages = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_categoryFilter = nullptr;
    QComboBox *m_statusFilter = nullptr;
};

#endif
