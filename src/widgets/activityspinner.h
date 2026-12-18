#ifndef ACTIVITYSPINNER_H
#define ACTIVITYSPINNER_H

#include <QWidget>

// Отображает анимированный индикатор длительной операции.
class ActivitySpinner : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal angle READ angle WRITE setAngle)
public:
    explicit ActivitySpinner(QWidget *parent = nullptr);
    qreal angle() const { return m_angle; }
    void setAngle(qreal angle);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    qreal m_angle = 0;
};

#endif
