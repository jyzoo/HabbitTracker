#ifndef FILEPARSER_H
#define FILEPARSER_H

#include <QObject>
#include <QHash>
#include <QMutex>
#include <QPair>
#include <QList>

class FileParser : public QObject
{
    Q_OBJECT
public:
    explicit FileParser(QObject *parent = nullptr);
    void cancel();
    QList<QPair<QString, int>> topWords(int limit) const;

public slots:
    void parse(const QString &path);

signals:
    void progressChanged(int percent);
    void parseFinished(qint64 totalWords, int uniqueWords, qint64 elapsedMs, bool cancelled);
    void errorOccurred(const QString &message);

private:
    mutable QMutex m_mutex;
    QHash<QString, int> m_counts;
    bool m_cancelRequested = false;
};

#endif // FILEPARSER_H
