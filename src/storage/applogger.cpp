#include "applogger.h"

#include <QDateTime>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>
#include <cstdio>

namespace {
QMutex s_mutex;
constexpr qint64 MAX_LOG_BYTES = 2 * 1024 * 1024;
void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    QMutexLocker lock(&s_mutex);
    const QString overrideDirectory = qEnvironmentVariable("HABITTRACKER_DATA_DIR").trimmed();
    const QString directory = overrideDirectory.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        : QDir(overrideDirectory).absolutePath();
    if (QDir().mkpath(directory)) {
        const QString path = QDir(directory).filePath(QStringLiteral("application.log"));
        QFile current(path);
        if (current.exists() && current.size() > MAX_LOG_BYTES) {
            current.close();
            const QString previous = path + QStringLiteral(".1");
            QFile::remove(previous);
            QFile::rename(path, previous);
        }
        if (current.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            const char *level = type == QtDebugMsg ? "DEBUG" : type == QtInfoMsg ? "INFO" : type == QtWarningMsg ? "WARN" : type == QtCriticalMsg ? "ERROR" : "FATAL";
            QString line = QStringLiteral("%1 [%2] %3 (%4:%5 %6)\n")
                .arg(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs), QString::fromLatin1(level), message,
                     QString::fromUtf8(context.file ? context.file : "?"))
                .arg(context.line).arg(QString::fromUtf8(context.function ? context.function : "?"));
            current.write(line.toUtf8());
        }
    }
    const QByteArray output = message.toLocal8Bit() + '\n';
    std::fwrite(output.constData(), 1, size_t(output.size()), stderr);
    if (type == QtFatalMsg) std::abort();
}
}

void AppLogger::install()
{
    Q_ASSERT_X(QCoreApplication::instance() != nullptr, "AppLogger::install", "QCoreApplication must exist before logging starts");
    qInstallMessageHandler(handler);
    qInfo("Application logger installed");
}
