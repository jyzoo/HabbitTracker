#ifndef FILEMANAGERPAGE_H
#define FILEMANAGERPAGE_H

#include <QWidget>

class QFileSystemModel;
class QFileSystemWatcher;
class HabitModel;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QTreeView;
class ActivitySpinner;
class QPropertyAnimation;

class FileManagerPage : public QWidget
{
    Q_OBJECT
public:
    explicit FileManagerPage(HabitModel *habits, QWidget *parent = nullptr);
    void saveCurrentDirectory();

private:
    QString currentPath() const;
    void log(const QString &message);
    void warn(const QString &message);
    void refreshMeta();
    void refreshHabits();
    void watchDirectory(const QString &path);
    void restoreFileWatch();
    void showContextMenu(const QPoint &position);
    void chooseRoot();
    void makeDirectory();
    void previewText();
    void copySelected();
    void renameSelected();
    void deleteSelected();
    void exportJson();
    void importJson();
    void exportText();
    void importText();
    void exportBinary();
    void importBinary();

    HabitModel *m_habits = nullptr;
    QFileSystemModel *m_fileModel = nullptr;
    QFileSystemWatcher *m_watcher = nullptr;
    QTreeView *m_tree = nullptr;
    QPlainTextEdit *m_meta = nullptr;
    QListWidget *m_habitList = nullptr;
    QLabel *m_status = nullptr;
    ActivitySpinner *m_loading = nullptr;
    QPropertyAnimation *m_loadingAnimation = nullptr;
    QString m_watchedDirectory;
};

#endif // FILEMANAGERPAGE_H
