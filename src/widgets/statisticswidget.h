#ifndef STATISTICSWIDGET_H
#define STATISTICSWIDGET_H

#include <QWidget>
#include <QDate>

class HabitModel;
class QLabel;

// Показывает график выполнения привычек и календарь активности.
class StatisticsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit StatisticsWidget(HabitModel *model, QWidget *parent = nullptr);
    QSize minimumSizeHint() const override;

protected:
    // Рисует график выполнения и календарь за выбранный период.
    void paintEvent(QPaintEvent *event) override;
    // Выбирает дату графика или календаря по координатам щелчка.
    void mousePressEvent(QMouseEvent *event) override;

private:
    QRect chartRect() const;
    QDate dateAt(const QPoint &position) const;
    HabitModel *m_model = nullptr;
    QDate m_selectedDate;
    QLabel *m_selectionLabel = nullptr;
};

#endif
