#include "eventfilterpage.h"

#include "digitfilter.h"

#include <QCheckBox>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>
#include <QHBoxLayout>

EventFilterPage::EventFilterPage(QWidget *parent) : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    auto *intro = new QLabel(QStringLiteral("Поле слева пропускает только цифры. Сравните с обычным полем справа; Ctrl+F работает в любой вкладке."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto *fields = new QHBoxLayout;
    m_digitEdit = new QLineEdit(this);
    m_digitEdit->setObjectName(QStringLiteral("digitEdit"));
    m_digitEdit->setPlaceholderText(QStringLiteral("Только цифры (фильтр событий)"));
    m_plainEdit = new QLineEdit(this);
    m_plainEdit->setObjectName(QStringLiteral("plainEdit"));
    m_plainEdit->setPlaceholderText(QStringLiteral("Обычное поле без фильтра"));
    fields->addWidget(m_digitEdit);
    fields->addWidget(m_plainEdit);
    root->addLayout(fields);

    m_filter = new DigitFilter(this);
    m_digitEdit->installEventFilter(m_filter);
    connect(m_filter, &DigitFilter::inputBlocked, this, [this](const QString &reason) {
        ++m_blockedCount;
        appendLog(QStringLiteral("[BLOCK] %1").arg(reason));
    });
    connect(m_filter, &DigitFilter::mouseObserved, this, [this](const QString &details) {
        appendLog(QStringLiteral("[MOUSE] %1").arg(details));
    });

    m_filterCheck = new QCheckBox(QStringLiteral("Фильтр цифр включён"), this);
    m_filterCheck->setChecked(true);
    root->addWidget(m_filterCheck);
    connect(m_filterCheck, &QCheckBox::toggled, this, &EventFilterPage::toggleFilter);

    auto *buttons = new QHBoxLayout;
    auto *save = new QPushButton(QStringLiteral("Сохранить сессию (Ctrl+S)"), this);
    auto *clear = new QPushButton(QStringLiteral("Очистить поля и лог"), this);
    buttons->addWidget(save);
    buttons->addWidget(clear);
    buttons->addStretch();
    root->addLayout(buttons);
    connect(save, &QPushButton::clicked, this, &EventFilterPage::saveSession);
    connect(clear, &QPushButton::clicked, this, &EventFilterPage::resetSession);

    m_status = new QLabel(QStringLiteral("Блокировок: 0"), this);
    root->addWidget(m_status);
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    root->addWidget(m_log, 1);
    appendLog(QStringLiteral("[FILTER] установлен на digitEdit"));
}

void EventFilterPage::appendLog(const QString &line)
{
    if (m_log)
        m_log->appendPlainText(line);
    if (m_status)
        m_status->setText(QStringLiteral("Блокировок: %1 | %2").arg(m_blockedCount).arg(line));
    qDebug().noquote() << line;
}

void EventFilterPage::toggleFilter(bool enabled)
{
    if (enabled) {
        m_digitEdit->installEventFilter(m_filter);
        appendLog(QStringLiteral("[FILTER] установлен"));
    } else {
        m_digitEdit->removeEventFilter(m_filter);
        appendLog(QStringLiteral("[FILTER] снят; буквы снова проходят"));
    }
}

void EventFilterPage::saveSession()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(directory);
    const QString path = QDir(directory).filePath(QStringLiteral("session.txt"));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("[SAVE] ошибка: %1").arg(file.errorString()));
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "protected: " << m_digitEdit->text() << '\n'
        << "plain: " << m_plainEdit->text() << '\n'
        << "blocked: " << m_blockedCount << '\n'
        << "--- log ---\n" << m_log->toPlainText() << '\n';
    out.flush();
    if (out.status() != QTextStream::Ok || !file.commit()) {
        appendLog(QStringLiteral("[SAVE] ошибка записи: %1").arg(file.errorString()));
        return;
    }
    appendLog(QStringLiteral("[SAVE] сессия сохранена: %1").arg(path));
}

void EventFilterPage::resetSession()
{
    m_digitEdit->clear();
    m_plainEdit->clear();
    m_log->clear();
    m_blockedCount = 0;
    m_status->setText(QStringLiteral("Блокировок: 0"));
    appendLog(QStringLiteral("[NEW] новая сессия"));
}
