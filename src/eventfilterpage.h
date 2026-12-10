#ifndef EVENTFILTERPAGE_H
#define EVENTFILTERPAGE_H

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class DigitFilter;

class EventFilterPage : public QWidget
{
    Q_OBJECT
public:
    explicit EventFilterPage(QWidget *parent = nullptr);
    void appendLog(const QString &line);
    void saveSession();
    void resetSession();

private:
    void toggleFilter(bool enabled);
    QLineEdit *m_digitEdit = nullptr;
    QLineEdit *m_plainEdit = nullptr;
    QCheckBox *m_filterCheck = nullptr;
    QLabel *m_status = nullptr;
    QPlainTextEdit *m_log = nullptr;
    DigitFilter *m_filter = nullptr;
    int m_blockedCount = 0;
};

#endif // EVENTFILTERPAGE_H
