#ifndef PARSERPAGE_H
#define PARSERPAGE_H

#include <QWidget>

class FileParser;
class QLineEdit;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QThread;

class ParserPage : public QWidget
{
    Q_OBJECT
public:
    explicit ParserPage(QWidget *parent = nullptr);
    ~ParserPage() override;
    void shutdown();

private:
    void browse();
    void startParsing();
    void showSnapshot();
    void appendLog(const QString &message);
    void setBusy(bool busy);
    QThread *m_thread = nullptr;
    FileParser *m_parser = nullptr;
    QLineEdit *m_path = nullptr;
    QProgressBar *m_progress = nullptr;
    QLabel *m_status = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QPushButton *m_start = nullptr;
    QPushButton *m_cancel = nullptr;
    QPushButton *m_snapshot = nullptr;
    bool m_shutdown = false;
};

#endif // PARSERPAGE_H
