#include "statisticswidget.h"

#include "habitmodel.h"

#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QLocale>
#include <QVBoxLayout>
#include <QSizePolicy>

StatisticsWidget::StatisticsWidget(HabitModel *model, QWidget *parent)
    : QWidget(parent), m_model(model), m_selectedDate(QDate::currentDate())
{
    setMinimumSize(640, 470);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 8, 12, 10);
    layout->addStretch(1);
    m_selectionLabel = new QLabel(QStringLiteral("Нажмите на столбец, чтобы посмотреть день"), this);
    m_selectionLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_selectionLabel->setFixedHeight(28);
    m_selectionLabel->setContentsMargins(8, 2, 8, 2);
    m_selectionLabel->setStyleSheet(QStringLiteral(
        "QLabel { background:#ffffff; color:#35445a; border:1px solid #e1e6ef; border-radius:7px; }"));
    layout->addWidget(m_selectionLabel);
    connect(m_model, &QAbstractItemModel::dataChanged, this, qOverload<>(&StatisticsWidget::update));
    connect(m_model, &QAbstractItemModel::rowsInserted, this, qOverload<>(&StatisticsWidget::update));
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, qOverload<>(&StatisticsWidget::update));
    connect(m_model, &QAbstractItemModel::modelReset, this, qOverload<>(&StatisticsWidget::update));
}

QSize StatisticsWidget::minimumSizeHint() const { return QSize(640, 470); }

QRect StatisticsWidget::chartRect() const { return QRect(58, 58, width() - 82, 176); }

void StatisticsWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#f4f6fb"));
    painter.setPen(QColor("#172235"));
    QFont titleFont = painter.font(); titleFont.setPointSize(16); titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.drawText(QRect(24, 12, width() - 48, 28), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Выполнение привычек за 14 дней"));

    const QRect chart = chartRect();
    const QLocale locale(QLocale::Russian);
    const int count = 14;
    const qreal slot = qreal(chart.width()) / count;
    painter.setFont(QFont(QString(), 9));
    for (int line = 0; line <= 4; ++line) {
        const int y = chart.bottom() - line * chart.height() / 4;
        painter.setPen(QPen(QColor("#e1e6ef"), 1));
        painter.drawLine(chart.left(), y, chart.right(), y);
        painter.setPen(QColor("#718096"));
        painter.drawText(QRect(4, y - 9, 48, 18), Qt::AlignRight | Qt::AlignVCenter,
                         QStringLiteral("%1% ").arg(line * 25));
    }

    for (int day = 0; day < count; ++day) {
        const QDate date = QDate::currentDate().addDays(day - (count - 1));
        int scheduled = 0, completed = 0;
        for (const Habit &habit : m_model->habits()) {
            if (!habit.isActive) continue;
            if (!habit.isScheduledFor(date)) continue;
            ++scheduled;
            completed += habit.isCompletedOn(date) ? 1 : 0;
        }
        const qreal ratio = scheduled ? qreal(completed) / scheduled : 0.0;
        const int barHeight = qRound(chart.height() * ratio);
        const QRectF bar(chart.left() + day * slot + slot * .2,
                         chart.bottom() - barHeight, slot * .6, qMax(2, barHeight));
        const bool selected = date == m_selectedDate;
        painter.setPen(Qt::NoPen);
        painter.setBrush(selected ? QColor("#3154d9") : QColor("#5a75ed"));
        painter.drawRoundedRect(bar, 4, 4);
        painter.setPen(QColor("#718096"));
        if (day % 2 == 0 || day == count - 1)
            painter.drawText(QRectF(chart.left() + day * slot - 6, chart.bottom() + 4,
                                    slot + 12, 20), Qt::AlignHCenter | Qt::AlignTop,
                             date.toString(QStringLiteral("dd.MM")));
    }
    painter.setPen(QColor("#172235"));
    QFont calendarFont = painter.font(); calendarFont.setBold(true); calendarFont.setPointSize(11);
    painter.setFont(calendarFont);
    painter.drawText(QRect(24, 260, width() - 48, 22), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Календарь активности — нажмите на день для подробностей"));
    const int gap = 6;
    const int cellWidth = (width() - 48 - gap * 6) / 7;
    const int cellHeight = 46;
    for (int day = 0; day < count; ++day) {
        const QDate date = QDate::currentDate().addDays(day - (count - 1));
        int scheduled = 0, completed = 0;
        for (const Habit &habit : m_model->habits()) {
            if (!habit.isActive) continue;
            if (!habit.isScheduledFor(date)) continue;
            ++scheduled;
            completed += habit.isCompletedOn(date) ? 1 : 0;
        }
        const int row = day / 7, column = day % 7;
        const QRect cell(24 + column * (cellWidth + gap), 288 + row * (cellHeight + gap),
                         cellWidth, cellHeight);
        const QColor fill = scheduled == 0 ? QColor("#edf0f5")
            : completed == 0 ? QColor("#fde8e7")
            : completed == scheduled ? QColor("#dff4e7") : QColor("#fff1d6");
        painter.setPen(QPen(date == m_selectedDate ? QColor("#3154d9") : QColor("#e1e6ef"),
                            date == m_selectedDate ? 2 : 1));
        painter.setBrush(fill);
        painter.drawRoundedRect(cell, 7, 7);
        painter.setPen(QColor("#35445a"));
        painter.setFont(QFont(QString(), 8, QFont::DemiBold));
        painter.drawText(cell.adjusted(4, 3, -4, -23), Qt::AlignCenter,
                             locale.toString(date, QStringLiteral("ddd, d")));
        painter.setFont(QFont(QString(), 8));
        painter.drawText(cell.adjusted(3, 21, -3, -2), Qt::AlignCenter,
                         scheduled == 0 ? QStringLiteral("выходной")
                                        : QStringLiteral("%1 / %2").arg(completed).arg(scheduled));
    }
}

QDate StatisticsWidget::dateAt(const QPoint &position) const
{
    const QRect chart = chartRect();
    int day = -1;
    if (chart.contains(position))
        day = qBound(0, int((position.x() - chart.left()) * 14.0 / chart.width()), 13);
    const int gap = 6;
    const int cellWidth = (width() - 48 - gap * 6) / 7;
    for (int index = 0; index < 14; ++index) {
        const QRect cell(24 + (index % 7) * (cellWidth + gap),
                         288 + (index / 7) * 52, cellWidth, 46);
        if (cell.contains(position)) { day = index; break; }
    }
    if (day < 0) return {};
    return QDate::currentDate().addDays(day - 13);
}

void StatisticsWidget::mousePressEvent(QMouseEvent *event)
{
    const QDate date = dateAt(event->position().toPoint());
    if (date.isValid()) {
        m_selectedDate = date;
        QStringList done;
        for (const Habit &habit : m_model->habits())
            if (habit.isActive && habit.isCompletedOn(date)) done.append(habit.name);
        m_selectionLabel->setText(QStringLiteral("%1 — выполнено: %2")
            .arg(QLocale(QLocale::Russian).toString(date, QStringLiteral("dddd, d MMMM")),
                 done.isEmpty() ? QStringLiteral("нет привычек") : done.join(QStringLiteral(", "))));
        update();
    }
    QWidget::mousePressEvent(event);
}
