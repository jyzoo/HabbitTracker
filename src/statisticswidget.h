#ifndef STATISTICSWIDGET_H
#define STATISTICSWIDGET_H

#include <QWidget>
#include <QDate>

class HabitModel;
class QLabel;

class StatisticsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit StatisticsWidget(HabitModel *model, QWidget *parent = nullptr);
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QRect chartRect() const;
    QDate dateAt(const QPoint &position) const;
    HabitModel *m_model = nullptr;
    QDate m_selectedDate;
    QLabel *m_selectionLabel = nullptr;
};

#endif
