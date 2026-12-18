#include "activityspinner.h"

#include <QPainter>

ActivitySpinner::ActivitySpinner(QWidget *parent) : QWidget(parent) { setFixedSize(22, 22); }
QSize ActivitySpinner::sizeHint() const { return QSize(22, 22); }
void ActivitySpinner::setAngle(qreal angle) { m_angle = angle; update(); }

void ActivitySpinner::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(rect().center());
    painter.rotate(m_angle);
    for (int i = 0; i < 10; ++i) {
        QColor color("#4d68e8");
        color.setAlpha(25 + i * 22);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QRectF(-1.7, -9, 3.4, 5));
        painter.rotate(36);
    }
}
