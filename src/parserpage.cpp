#include "parserpage.h"

#include "fileparser.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

ParserPage::ParserPage(QWidget *parent) : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    auto *intro = new QLabel(QStringLiteral("Разберите текстовый файл в рабочем потоке. Счётчик прогресса и кнопки остаются отзывчивыми; топ слов можно запросить прямо во время обработки."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto *pathRow = new QHBoxLayout;
    m_path = new QLineEdit(this);
    m_path->setPlaceholderText(QStringLiteral("Путь к текстовому файлу больше 10 МБ (или выберите тестовый)"));
    auto *browseButton = new QPushButton(QStringLiteral("Выбрать…"), this);
    m_generate = new QPushButton(QStringLiteral("Создать тестовый файл 13 МБ"), this);
    pathRow->addWidget(m_path, 1);
    pathRow->addWidget(browseButton);
    pathRow->addWidget(m_generate);
    root->addLayout(pathRow);

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    root->addWidget(m_progress);
    m_status = new QLabel(QStringLiteral("Ожидание файла"), this);
    root->addWidget(m_status);

    auto *actions = new QHBoxLayout;
    m_start = new QPushButton(QStringLiteral("Старт"), this);
    m_cancel = new QPushButton(QStringLiteral("Отмена"), this);
    m_snapshot = new QPushButton(QStringLiteral("Снимок топ-10"), this);
    m_cancel->setEnabled(false);
    actions->addWidget(m_start);
    actions->addWidget(m_cancel);
    actions->addWidget(m_snapshot);
    actions->addStretch();
    root->addLayout(actions);
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    root->addWidget(m_log, 1);

    m_thread = new QThread(this);
    m_parser = new FileParser;
    m_parser->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_parser, &QObject::deleteLater);
    connect(m_parser, &FileParser::progressChanged, this, [this](int value) {
        m_progress->setValue(value);
        appendLog(QStringLiteral("[GUI] progress %1 | thread=%2")
                      .arg(value).arg(reinterpret_cast<quintptr>(QThread::currentThread()), 0, 16));
    }, Qt::QueuedConnection);
    connect(m_parser, &FileParser::parseFinished, this,
            [this](qint64 words, int unique, qint64 elapsed, bool cancelled) {
        setBusy(false);
        const QString state = cancelled ? QStringLiteral("отменено") : QStringLiteral("готово");
        m_status->setText(QStringLiteral("%1: слов %2, уникальных %3, время %4 мс")
                              .arg(state).arg(words).arg(unique).arg(elapsed));
        appendLog(QStringLiteral("[GUI] %1").arg(m_status->text()));
    }, Qt::QueuedConnection);
    connect(m_parser, &FileParser::errorOccurred, this, [this](const QString &message) {
        setBusy(false);
        m_status->setText(message);
        appendLog(QStringLiteral("[ERROR] %1").arg(message));
        QMessageBox::warning(this, QStringLiteral("Ошибка парсинга"), message);
    }, Qt::QueuedConnection);
    m_thread->start();

    m_generator = new QFutureWatcher<QString>(this);
    connect(m_generator, &QFutureWatcher<QString>::finished, this, [this] {
        const QString result = m_generator->result();
        m_generate->setEnabled(true);
        if (result.startsWith(QStringLiteral("ERROR:"))) {
            appendLog(QStringLiteral("[GEN] %1").arg(result.mid(6)));
            m_status->setText(result.mid(6));
            return;
        }
        m_path->setText(result);
        appendLog(QStringLiteral("[GEN] готов тестовый файл: %1").arg(QFileInfo(result).size()));
        m_status->setText(QStringLiteral("Тестовый файл готов: %1").arg(result));
    });

    connect(browseButton, &QPushButton::clicked, this, &ParserPage::browse);
    connect(m_generate, &QPushButton::clicked, this, &ParserPage::generateSample);
    connect(m_start, &QPushButton::clicked, this, &ParserPage::startParsing);
    connect(m_cancel, &QPushButton::clicked, this, [this] {
        if (m_parser)
            m_parser->cancel();
    });
    connect(m_snapshot, &QPushButton::clicked, this, &ParserPage::showSnapshot);
}

ParserPage::~ParserPage() { shutdown(); }

void ParserPage::shutdown()
{
    if (m_shutdown || !m_thread)
        return;
    m_shutdown = true;
    if (m_generator && m_generator->isRunning())
        m_generator->waitForFinished();
    if (m_parser)
        m_parser->cancel();
    m_thread->quit();
    if (!m_thread->wait(5000)) {
        appendLog(QStringLiteral("[SHUTDOWN] ожидаю завершения worker-потока"));
        m_thread->wait();
    }
    appendLog(QStringLiteral("[SHUTDOWN] поток завершён корректно"));
}

void ParserPage::browse()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Выберите текстовый файл"),
                                                       QDir::homePath(),
                                                       QStringLiteral("Текст/логи (*.txt *.log *.csv);;Все файлы (*)"));
    if (!path.isEmpty())
        m_path->setText(path);
}

void ParserPage::generateSample()
{
    if (m_generator->isRunning())
        return;
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString path = QDir(directory).filePath(QStringLiteral("sample_big.txt"));
    QDir().mkpath(directory);
    m_generate->setEnabled(false);
    m_status->setText(QStringLiteral("Генерация файла в пуле потоков…"));
    appendLog(QStringLiteral("[GEN] генерация тестового файла…"));
    m_generator->setFuture(QtConcurrent::run([path] {
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return QStringLiteral("ERROR:%1").arg(file.errorString());
        const QByteArray chunk = QStringLiteral("Qt HabitTracker фоновые задачи и привычки. Поток считает частоту слов, а интерфейс продолжает отвечать.\n")
                                     .toUtf8().repeated(640);
        const qint64 target = 13 * 1024 * 1024;
        while (file.pos() < target) {
            if (file.write(chunk) != chunk.size()) {
                const QString error = file.errorString();
                file.cancelWriting();
                return QStringLiteral("ERROR:%1").arg(error);
            }
        }
        if (!file.commit())
            return QStringLiteral("ERROR:%1").arg(file.errorString());
        return path;
    }));
}

void ParserPage::startParsing()
{
    const QString path = m_path->text().trimmed();
    if (path.isEmpty()) {
        m_status->setText(QStringLiteral("Укажите файл или создайте тестовый."));
        return;
    }
    setBusy(true);
    m_progress->setValue(0);
    m_status->setText(QStringLiteral("Разбор выполняется в рабочем потоке…"));
    appendLog(QStringLiteral("[GUI] запуск parse() через queued connection"));
    QMetaObject::invokeMethod(m_parser, "parse", Qt::QueuedConnection,
                              Q_ARG(QString, path));
}

void ParserPage::showSnapshot()
{
    if (!m_parser)
        return;
    const auto words = m_parser->topWords(10);
    QStringList lines;
    for (const auto &word : words)
        lines.append(QStringLiteral("%1 — %2").arg(word.first).arg(word.second));
    appendLog(QStringLiteral("[GUI] снимок словаря получен под мьютексом"));
    m_status->setText(lines.isEmpty() ? QStringLiteral("Пока нет обработанных слов.")
                                      : lines.join(QStringLiteral(" | ")));
}

void ParserPage::appendLog(const QString &message)
{
    if (m_log)
        m_log->appendPlainText(message);
    qDebug().noquote() << message;
}

void ParserPage::setBusy(bool busy)
{
    m_start->setEnabled(!busy);
    m_cancel->setEnabled(busy);
    m_generate->setEnabled(!busy && !m_generator->isRunning());
    m_path->setEnabled(!busy);
}
