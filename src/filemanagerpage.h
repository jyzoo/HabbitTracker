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

class FileManagerPage : public QWidget
{
    Q_OBJECT
public:
    explicit FileManagerPage(HabitModel *habits, QWidget *parent = nullptr);
    void shutdown();

private:
    QString currentPath() const;
    void refreshMeta();
    void refreshHabits();
    void restoreWatch();
    void showContextMenu(const QPoint &position);
    void createBackup();
    void previewSelected();
    void copySelectedToBackups();
    void renameBackup();
    void deleteBackup();
    void exportJson();
    void importJson();
    void exportText();
    void importText();
    void exportBinary();
    void importBinary();
    void reportError(const QString &message);
    void setStatus(const QString &message);
    void filterDatabase(const QString &text);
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
