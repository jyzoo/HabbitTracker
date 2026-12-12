#include "statisticswidget.h"

#include "habitmodel.h"

#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

StatisticsWidget::StatisticsWidget(HabitModel *model, QWidget *parent)
    : QWidget(parent), m_model(model), m_selectedDate(QDate::currentDate())
{
    setMinimumSize(640, 430);
    auto *layout = new QVBoxLayout(this);
    m_selectionLabel = new QLabel(QStringLiteral("Нажмите на столбец, чтобы посмотреть день"), this);
    layout->addWidget(m_selectionLabel);
    connect(m_model, &QAbstractItemModel::dataChanged, this, qOverload<>(&StatisticsWidget::update));
    connect(m_model, &QAbstractItemModel::rowsInserted, this, qOverload<>(&StatisticsWidget::update));
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, qOverload<>(&StatisticsWidget::update));
    connect(m_model, &QAbstractItemModel::modelReset, this, qOverload<>(&StatisticsWidget::update));
}

QSize StatisticsWidget::minimumSizeHint() const { return QSize(640, 430); }

QRect StatisticsWidget::chartRect() const { return rect().adjusted(58, 52, -24, -82); }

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

    int totalScheduled = 0;
    for (const Habit &habit : m_model->habits())
        totalScheduled += habit.isScheduledFor(m_model->currentDate()) ? 1 : 0;
    for (int day = 0; day < count; ++day) {
        const QDate date = QDate::currentDate().addDays(day - (count - 1));
        int scheduled = 0, completed = 0;
        for (const Habit &habit : m_model->habits()) {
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
            painter.drawText(QRectF(chart.left() + day * slot - 6, chart.bottom() + 8,
                                    slot + 12, 24), Qt::AlignHCenter | Qt::AlignTop,
                             date.toString(QStringLiteral("dd.MM")));
    }
    painter.setPen(QPen(QColor("#4d68e8"), 2));
    painter.setBrush(Qt::NoBrush);
    const QRect calendar(24, height() - 42, 16, 16);
    painter.drawRoundedRect(calendar, 4, 4);
    painter.setPen(QColor("#52627a"));
    painter.drawText(QRect(48, height() - 47, width() - 60, 26), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Столбец показывает долю выполненных от запланированных привычек (%1 сейчас активны)")
                         .arg(totalScheduled));
}

QDate StatisticsWidget::dateAt(const QPoint &position) const
{
    const QRect chart = chartRect();
    if (!chart.contains(position)) return {};
    const int day = qBound(0, int((position.x() - chart.left()) * 14.0 / chart.width()), 13);
    return QDate::currentDate().addDays(day - 13);
}

void StatisticsWidget::mousePressEvent(QMouseEvent *event)
{
    const QDate date = dateAt(event->position().toPoint());
    if (date.isValid()) {
        m_selectedDate = date;
        QStringList done;
        for (const Habit &habit : m_model->habits())
            if (habit.isCompletedOn(date)) done.append(habit.name);
        m_selectionLabel->setText(QStringLiteral("%1 — выполнено: %2")
            .arg(date.toString(QStringLiteral("dddd, d MMMM")),
                 done.isEmpty() ? QStringLiteral("нет привычек") : done.join(QStringLiteral(", "))));
        update();
    }
    QWidget::mousePressEvent(event);
}
