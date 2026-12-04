#ifndef HABITCARD_H
#define HABITCARD_H

#include "habit.h"

#include <QFrame>
#include <QSize>

class QLabel;
class QPushButton;

class HabitCard : public QFrame
{
    Q_OBJECT
public:
    explicit HabitCard(const Habit &habit, QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    QString habitId() const { return m_habit.id; }
    void setCompleted(bool completed, int streak);

signals:
    void completeRequested(const QString &id);
    void editRequested(const QString &id);
    void deleteRequested(const QString &id);

private:
    Habit m_habit;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_descriptionLabel = nullptr;
    QLabel *m_metaLabel = nullptr;
    QPushButton *m_completeButton = nullptr;
};

#endif // HABITCARD_H
