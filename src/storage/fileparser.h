#ifndef FILEPARSER_H
#define FILEPARSER_H

#include <QObject>
#include <QHash>
#include <QMutex>
#include <QPair>
#include <QList>

// Анализирует текстовый файл в отдельном потоке и публикует результаты через сигналы.
class FileParser : public QObject
{
    Q_OBJECT
public:
    explicit FileParser(QObject *parent = nullptr);
    // Просит текущий разбор завершиться при ближайшей проверке отмены.
    void cancel();
    // Возвращает ограниченный список самых часто встречающихся слов.
    QList<QPair<QString, int>> topWords(int limit) const;

public slots:
    // Подсчитывает слова в файле и периодически сообщает ход выполнения.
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
