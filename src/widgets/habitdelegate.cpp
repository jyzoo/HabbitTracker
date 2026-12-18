#include "habitdelegate.h"

#include "habitmodel.h"

#include <QDebug>
#include <QLineEdit>
#include <QPainter>

HabitDelegate::HabitDelegate(QObject *parent) : QStyledItemDelegate(parent)
{
    qDebug() << "[CREATE] HabitDelegate";
}

QWidget *HabitDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                     const QModelIndex &index) const
{
    auto *editor = new QLineEdit(parent);
    editor->setFrame(false);
    editor->setStyleSheet("font-size:16px; font-weight:650; padding:4px; color:#1e293b;");
    editor->setPlaceholderText(QStringLiteral("Название привычки"));
    qDebug() << "[EDITOR] createEditor для строки" << index.row();
    return editor;
}

void HabitDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *lineEdit = qobject_cast<QLineEdit *>(editor);
    if (!lineEdit)
        return;
    lineEdit->setText(index.data(Qt::EditRole).toString());
    lineEdit->selectAll();
    qDebug() << "[EDITOR] setEditorData:" << lineEdit->text();
}

void HabitDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                 const QModelIndex &index) const
{
    auto *lineEdit = qobject_cast<QLineEdit *>(editor);
    if (!lineEdit)
        return;
    if (model->setData(index, lineEdit->text().trimmed(), Qt::EditRole))
        qDebug() << "[EDITOR] setModelData сохранено в модель:" << lineEdit->text();
}

void HabitDelegate::updateEditorGeometry(QWidget *editor,
                                         const QStyleOptionViewItem &option,
                                         const QModelIndex &) const
{
    editor->setGeometry(option.rect.adjusted(54, 15, -28, -48));
}

void HabitDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
{
    painter->save();
    const QRect card = option.rect.adjusted(2, 3, -2, -3);
    const bool selected = option.state & QStyle::State_Selected;
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(selected ? QColor("#bcc9fa") : QColor("#e5eaf2"), 1));
    painter->setBrush(selected ? QColor("#f4f6ff") : QColor("#ffffff"));
    painter->drawRoundedRect(card, 13, 13);

    const bool completed = index.data(HabitModel::CompletedRole).toBool();
    const bool scheduled = index.data(HabitModel::ScheduledRole).toBool();
    const bool active = index.data(HabitModel::ActiveRole).toBool();
    const QRect marker(card.left() + 16, card.center().y() - 9, 18, 18);
    painter->setPen(QPen(completed ? QColor("#36a269") : QColor("#cbd3df"), 2));
    painter->setBrush(completed ? QColor("#e5f6ec") : Qt::NoBrush);
    painter->drawEllipse(marker);
    if (completed) {
        painter->setPen(QPen(QColor("#258654"), 2));
        painter->drawLine(marker.left() + 4, marker.center().y(),
                          marker.center().x() - 1, marker.bottom() - 4);
        painter->drawLine(marker.center().x() - 1, marker.bottom() - 4,
                          marker.right() - 3, marker.top() + 4);
    }

    const int textLeft = card.left() + 48;
    const QString name = index.data(Qt::DisplayRole).toString();
    const QString description = index.data(HabitModel::DescriptionRole).toString();
    const QString schedule = index.data(HabitModel::ScheduleRole).toString();
    const int streak = index.data(HabitModel::StreakRole).toInt();
    const int dailyTarget = index.data(HabitModel::DailyTargetRole).toInt();
    const QDate created = index.data(HabitModel::CreatedRole).toDate();

    QFont nameFont = option.font;
    nameFont.setPointSize(11);
    nameFont.setBold(true);
    painter->setFont(nameFont);
    painter->setPen(active ? QColor("#1b2940") : QColor("#8792a3"));
    painter->drawText(QRect(textLeft, card.top() + 13, card.width() - 270, 24),
                      Qt::AlignVCenter | Qt::TextSingleLine, name);

    QFont detailFont = option.font;
    detailFont.setPointSize(9);
    painter->setFont(detailFont);
    painter->setPen(QColor("#748198"));
    painter->drawText(QRect(textLeft, card.top() + 40, card.width() - 270, 22),
                      Qt::AlignVCenter | Qt::TextSingleLine, description);
    painter->drawText(QRect(textLeft, card.top() + 65, card.width() - 270, 20),
                      Qt::AlignVCenter | Qt::TextSingleLine,
                      QStringLiteral("%1  ·  цель %2/день  ·  серия %3 дн.  ·  с %4")
                          .arg(schedule).arg(dailyTarget).arg(streak)
                          .arg(created.toString(QStringLiteral("dd.MM.yyyy"))));

    const QRect statusRect(card.right() - 170, card.top() + 17, 146, 26);
    painter->setPen(!active ? QColor("#8792a3") : (completed ? QColor("#21834b") : QColor("#75839a")));
    painter->drawText(statusRect, Qt::AlignRight | Qt::AlignVCenter,
                      !active ? QStringLiteral("Неактивна")
                      : completed ? QStringLiteral("✓  Выполнено сегодня")
                                : (scheduled ? QStringLiteral("Ожидает выполнения")
                                             : QStringLiteral("Сегодня выходной")));
    painter->restore();
    qDebug() << "[PAINT] строка" << index.row() << name << "выполнено:" << completed;
}

QSize HabitDelegate::sizeHint(const QStyleOptionViewItem &,
                              const QModelIndex &) const
{
    return QSize(600, 104);
}
