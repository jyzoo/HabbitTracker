#include "animationpage.h"

#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QParallelAnimationGroup>
#include <QPainter>
#include <QPauseAnimation>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QSequentialAnimationGroup>
#include <QVBoxLayout>

SpinnerWidget::SpinnerWidget(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    m_opacity = new QGraphicsOpacityEffect(this);
    setGraphicsEffect(m_opacity);
    m_opacity->setOpacity(0.0);
    m_spinAnimation = new QPropertyAnimation(this, "angle", this);
    m_spinAnimation->setStartValue(0);
    m_spinAnimation->setEndValue(360);
    m_spinAnimation->setDuration(1200);
    m_spinAnimation->setLoopCount(-1);
    m_spinAnimation->setEasingCurve(QEasingCurve::Linear);
}

void SpinnerWidget::setAngle(int angle)
{
    m_angle = angle % 360;
    update();
}

void SpinnerWidget::setSpinColor(const QColor &color)
{
    if (m_color == color)
        return;
    m_color = color;
    update();
}

void SpinnerWidget::startSpin() { m_spinAnimation->start(); }
void SpinnerWidget::stopSpin() { m_spinAnimation->stop(); }
bool SpinnerWidget::spinning() const { return m_spinAnimation->state() == QAbstractAnimation::Running; }

void SpinnerWidget::fadeIn(int duration)
{
    auto *animation = new QPropertyAnimation(m_opacity, "opacity", this);
    animation->setDuration(duration);
    animation->setStartValue(m_opacity->opacity());
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutQuad);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void SpinnerWidget::fadeOut(int duration)
{
    auto *animation = new QPropertyAnimation(m_opacity, "opacity", this);
    animation->setDuration(duration);
    animation->setStartValue(m_opacity->opacity());
    animation->setEndValue(0.0);
    animation->setEasingCurve(QEasingCurve::InQuad);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void SpinnerWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(rect().center());
    painter.rotate(m_angle);
    for (int i = 0; i < 12; ++i) {
        QColor color = m_color;
        color.setAlpha(35 + (220 * i / 11));
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QRectF(-3.5, -31, 7, 13));
        painter.rotate(30.0);
    }
}

AnimationPage::AnimationPage(QWidget *parent) : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    auto *intro = new QLabel(QStringLiteral("Анимации работают через цикл событий: во время вращения спиннера можно продолжать вводить текст."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);

    m_stage = new QWidget(this);
    m_stage->setMinimumHeight(230);
    m_stage->setStyleSheet(QStringLiteral("background:#edf1fa; border:1px solid #dfe5ef; border-radius:12px;"));
    root->addWidget(m_stage, 1);

    m_box = new QFrame(m_stage);
    m_box->setStyleSheet(QStringLiteral("background:#e67e22; border:0; border-radius:10px;"));
    m_box->setGeometry(24, 132, 72, 72);
    m_spinner = new SpinnerWidget(m_stage);
    m_spinner->resize(96, 96);
    m_spinner->setSpinColor(QColor("#3498db"));

    m_notification = new QWidget(m_stage);
    m_notification->setStyleSheet(QStringLiteral("background:#263b65; color:white; border-radius:8px;"));
    auto *noteLayout = new QHBoxLayout(m_notification);
    noteLayout->setContentsMargins(14, 8, 14, 8);
    noteLayout->addWidget(new QLabel(QStringLiteral("Операция завершена!"), m_notification));
    m_notification->adjustSize();
    m_notificationOpacity = new QGraphicsOpacityEffect(m_notification);
    m_notification->setGraphicsEffect(m_notificationOpacity);
    m_notificationOpacity->setOpacity(0.0);
    m_notification->hide();

    auto *controls1 = new QHBoxLayout;
    auto *spin = new QPushButton(QStringLiteral("Спиннер: старт/стоп"), this);
    auto *color = new QPushButton(QStringLiteral("Цвет спиннера"), this);
    m_easing = new QComboBox(this);
    m_easing->addItems({QStringLiteral("Linear"), QStringLiteral("InOutQuad"),
                        QStringLiteral("OutBounce"), QStringLiteral("OutElastic")});
    auto *geometry = new QPushButton(QStringLiteral("Геометрия бокса"), this);
    auto *group = new QPushButton(QStringLiteral("Группа (par + seq + pause)"), this);
    controls1->addWidget(spin);
    controls1->addWidget(color);
    controls1->addWidget(m_easing);
    controls1->addWidget(geometry);
    controls1->addWidget(group);
    root->addLayout(controls1);

    auto *controls2 = new QHBoxLayout;
    auto *dialogButton = new QPushButton(QStringLiteral("Диалог (fade)"), this);
    auto *notificationButton = new QPushButton(QStringLiteral("Уведомление (slide)"), this);
    auto *probe = new QLineEdit(this);
    probe->setPlaceholderText(QStringLiteral("Проверьте отзывчивость интерфейса во время анимации"));
    controls2->addWidget(dialogButton);
    controls2->addWidget(notificationButton);
    controls2->addWidget(probe, 1);
    root->addLayout(controls2);
    m_log = new QLabel(QStringLiteral("Готово"), this);
    root->addWidget(m_log);

    connect(spin, &QPushButton::clicked, this, &AnimationPage::toggleSpinner);
    connect(color, &QPushButton::clicked, this, [this] {
        m_colorAlternate = !m_colorAlternate;
        auto *animation = new QPropertyAnimation(m_spinner, "spinColor", this);
        animation->setDuration(500);
        animation->setStartValue(m_spinner->spinColor());
        animation->setEndValue(m_colorAlternate ? QColor("#e74c3c") : QColor("#3498db"));
        animation->setEasingCurve(QEasingCurve::InOutQuad);
        animation->start(QAbstractAnimation::DeleteWhenStopped);
        m_log->setText(QStringLiteral("[COLOR] плавное изменение цвета"));
    });
    connect(geometry, &QPushButton::clicked, this, &AnimationPage::animateGeometry);
    connect(group, &QPushButton::clicked, this, &AnimationPage::animateGroup);
    connect(notificationButton, &QPushButton::clicked, this, &AnimationPage::showNotification);
    connect(dialogButton, &QPushButton::clicked, this, [this] {
        auto *dialog = new QDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(QStringLiteral("Плавное появление"));
        auto *layout = new QVBoxLayout(dialog);
        layout->addWidget(new QLabel(QStringLiteral("Диалог с анимацией прозрачности."), dialog));
        auto *close = new QPushButton(QStringLiteral("Закрыть плавно"), dialog);
        layout->addWidget(close);
        connect(close, &QPushButton::clicked, dialog, [dialog] {
            auto *fade = new QPropertyAnimation(dialog, "windowOpacity", dialog);
            fade->setDuration(300);
            fade->setStartValue(dialog->windowOpacity());
            fade->setEndValue(0.0);
            fade->setEasingCurve(QEasingCurve::InQuad);
            connect(fade, &QPropertyAnimation::finished, dialog, &QDialog::accept);
            fade->start(QAbstractAnimation::DeleteWhenStopped);
        });
        dialog->setWindowOpacity(0.0);
        dialog->show();
        auto *fade = new QPropertyAnimation(dialog, "windowOpacity", dialog);
        fade->setDuration(350);
        fade->setStartValue(0.0);
        fade->setEndValue(1.0);
        fade->setEasingCurve(QEasingCurve::OutQuad);
        fade->start(QAbstractAnimation::DeleteWhenStopped);
        m_log->setText(QStringLiteral("[DIALOG] плавное появление"));
    });
    positionStageItems();
}

void AnimationPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    positionStageItems();
}

void AnimationPage::positionStageItems()
{
    if (!m_stage)
        return;
    m_spinner->move((m_stage->width() - m_spinner->width()) / 2,
                    (m_stage->height() - m_spinner->height()) / 2);
    if (m_notification->isHidden())
        m_notification->move(m_stage->width(), 12);
}

void AnimationPage::toggleSpinner()
{
    if (m_spinner->spinning()) {
        m_spinner->stopSpin();
        m_spinner->fadeOut();
        m_log->setText(QStringLiteral("[SPIN] остановка + fade out"));
    } else {
        m_spinner->startSpin();
        m_spinner->fadeIn();
        m_log->setText(QStringLiteral("[SPIN] запуск + fade in"));
    }
}

void AnimationPage::animateGeometry()
{
    m_geometryAlternate = !m_geometryAlternate;
    QEasingCurve::Type type = QEasingCurve::Linear;
    switch (m_easing->currentIndex()) {
    case 1: type = QEasingCurve::InOutQuad; break;
    case 2: type = QEasingCurve::OutBounce; break;
    case 3: type = QEasingCurve::OutElastic; break;
    default: break;
    }
    const QPoint start = m_box->pos();
    const QSize startSize = m_box->size();
    const QPoint end = m_geometryAlternate ? QPoint(qMax(24, m_stage->width() - 115), 132)
                                           : QPoint(24, 132);
    auto *group = new QParallelAnimationGroup(this);
    auto *position = new QPropertyAnimation(m_box, "pos", group);
    position->setDuration(850);
    position->setStartValue(start);
    position->setEndValue(end);
    position->setEasingCurve(type);
    auto *size = new QPropertyAnimation(m_box, "size", group);
    size->setDuration(850);
    size->setStartValue(startSize);
    size->setEndValue(m_geometryAlternate ? QSize(112, 62) : QSize(72, 72));
    size->setEasingCurve(type);
    group->start(QAbstractAnimation::DeleteWhenStopped);
    m_log->setText(QStringLiteral("[GEOM] %1 | easing=%2")
                       .arg(m_geometryAlternate ? QStringLiteral("движение вправо") : QStringLiteral("возврат"),
                            m_easing->currentText()));
}

void AnimationPage::animateGroup()
{
    auto *sequence = new QSequentialAnimationGroup(this);
    auto *out = new QParallelAnimationGroup(sequence);
    auto *moveOut = new QPropertyAnimation(m_box, "pos", out);
    moveOut->setDuration(600);
    moveOut->setEndValue(QPoint(qMax(24, m_stage->width() - 145), 132));
    moveOut->setEasingCurve(QEasingCurve::InOutCubic);
    auto *grow = new QPropertyAnimation(m_box, "size", out);
    grow->setDuration(600);
    grow->setEndValue(QSize(112, 62));
    grow->setEasingCurve(QEasingCurve::InOutCubic);
    sequence->addAnimation(out);
    sequence->addAnimation(new QPauseAnimation(500, sequence));
    auto *back = new QParallelAnimationGroup(sequence);
    auto *moveBack = new QPropertyAnimation(m_box, "pos", back);
    moveBack->setDuration(600);
    moveBack->setEndValue(QPoint(24, 132));
    auto *shrink = new QPropertyAnimation(m_box, "size", back);
    shrink->setDuration(600);
    shrink->setEndValue(QSize(72, 72));
    sequence->addAnimation(back);
    connect(sequence, &QSequentialAnimationGroup::finished, this, [this] {
        m_log->setText(QStringLiteral("[GROUP] последовательность завершена"));
    });
    sequence->start(QAbstractAnimation::DeleteWhenStopped);
    m_log->setText(QStringLiteral("[GROUP] движение + размер, пауза, возврат"));
}

void AnimationPage::showNotification()
{
    m_notification->show();
    m_notification->raise();
    m_notificationOpacity->setOpacity(0.0);
    const QPoint from(m_stage->width(), 12);
    const QPoint to(qMax(0, m_stage->width() - m_notification->width() - 14), 12);
    auto *sequence = new QSequentialAnimationGroup(this);
    auto *slide = new QParallelAnimationGroup(sequence);
    auto *position = new QPropertyAnimation(m_notification, "pos", slide);
    position->setDuration(350);
    position->setStartValue(from);
    position->setEndValue(to);
    position->setEasingCurve(QEasingCurve::OutCubic);
    auto *fadeIn = new QPropertyAnimation(m_notificationOpacity, "opacity", slide);
    fadeIn->setDuration(350);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    sequence->addAnimation(slide);
    sequence->addAnimation(new QPauseAnimation(1200, sequence));
    auto *fade = new QPropertyAnimation(m_notificationOpacity, "opacity", sequence);
    fade->setDuration(450);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    sequence->addAnimation(fade);
    connect(sequence, &QSequentialAnimationGroup::finished, m_notification, &QWidget::hide);
    sequence->start(QAbstractAnimation::DeleteWhenStopped);
    m_log->setText(QStringLiteral("[NOTIFY] slide → пауза → fade"));
}
