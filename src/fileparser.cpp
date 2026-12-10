#include "fileparser.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QThread>
#include <QTextStream>
#include <algorithm>

FileParser::FileParser(QObject *parent) : QObject(parent) {}

void FileParser::cancel()
{
    QMutexLocker locker(&m_mutex);
    m_cancelRequested = true;
    qDebug() << "[WORKER] cancellation requested from" << QThread::currentThread();
}

QList<QPair<QString, int>> FileParser::topWords(int limit) const
{
    QList<QPair<QString, int>> result;
    {
        QMutexLocker locker(&m_mutex);
        result.reserve(m_counts.size());
        for (auto it = m_counts.cbegin(); it != m_counts.cend(); ++it)
            result.append(qMakePair(it.key(), it.value()));
    }
    std::sort(result.begin(), result.end(), [](const auto &left, const auto &right) {
        return left.second > right.second;
    });
    if (limit >= 0 && result.size() > limit)
        result.resize(limit);
    return result;
}

void FileParser::parse(const QString &path)
{
    qDebug() << "[WORKER] parse() thread:" << QThread::currentThread() << "file:" << path;
    {
        QMutexLocker locker(&m_mutex);
        m_counts.clear();
        m_cancelRequested = false;
    }
    const QFileInfo info(path);
    if (!info.exists()) {
        emit errorOccurred(QStringLiteral("Файл не найден: %1").arg(path));
        return;
    }
    if (!info.isFile()) {
        emit errorOccurred(QStringLiteral("Указанный путь не является файлом: %1").arg(path));
        return;
    }
    if (info.size() == 0) {
        emit errorOccurred(QStringLiteral("Файл пуст: %1").arg(path));
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred(QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return;
    }
    const qint64 fileSize = qMax<qint64>(1, file.size());
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QHash<QString, int> localCounts;
    qint64 totalWords = 0;
    int lastPercent = -1;
    int lineNumber = 0;
    bool cancelled = false;
    QElapsedTimer timer;
    timer.start();
    static const QRegularExpression wordExpression(QStringLiteral("[\\p{L}\\p{N}]+"));

    while (!in.atEnd()) {
        const QString line = in.readLine();
        auto matches = wordExpression.globalMatch(line);
        while (matches.hasNext()) {
            const QString word = matches.next().captured().toCaseFolded();
            ++localCounts[word];
            ++totalWords;
        }
        ++lineNumber;
        if (lineNumber % 512 == 0) {
            {
                QMutexLocker locker(&m_mutex);
                for (auto it = localCounts.cbegin(); it != localCounts.cend(); ++it)
                    m_counts[it.key()] += it.value();
                localCounts.clear();
                cancelled = m_cancelRequested;
            }
            const int percent = static_cast<int>(file.pos() * 100 / fileSize);
            if (percent != lastPercent) {
                lastPercent = percent;
                emit progressChanged(qBound(0, percent, 100));
            }
            if (cancelled) {
                qDebug() << "[WORKER] cancelled at" << percent << "%";
                break;
            }
        }
    }
    {
        QMutexLocker locker(&m_mutex);
        for (auto it = localCounts.cbegin(); it != localCounts.cend(); ++it)
            m_counts[it.key()] += it.value();
        cancelled = cancelled || m_cancelRequested;
    }
    if (in.status() != QTextStream::Ok && !in.atEnd()) {
        emit errorOccurred(QStringLiteral("Ошибка чтения файла."));
        return;
    }
    if (!cancelled)
        emit progressChanged(100);
    int uniqueWords = 0;
    {
        QMutexLocker locker(&m_mutex);
        uniqueWords = m_counts.size();
    }
    emit parseFinished(totalWords, uniqueWords, timer.elapsed(), cancelled);
}
