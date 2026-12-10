#ifndef ANIMATIONPAGE_H
#define ANIMATIONPAGE_H

#include <QColor>
#include <QWidget>

class QComboBox;
class QFrame;
class QGraphicsOpacityEffect;
class QLabel;
class QPropertyAnimation;
class QResizeEvent;
class SpinnerWidget;

class SpinnerWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle)
    Q_PROPERTY(QColor spinColor READ spinColor WRITE setSpinColor)
public:
    explicit SpinnerWidget(QWidget *parent = nullptr);
    int angle() const { return m_angle; }
    void setAngle(int angle);
    QColor spinColor() const { return m_color; }
    void setSpinColor(const QColor &color);
    void startSpin();
    void stopSpin();
    bool spinning() const;
    void fadeIn(int duration = 300);
    void fadeOut(int duration = 300);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_angle = 0;
    QColor m_color = QColor("#3498db");
    QPropertyAnimation *m_spinAnimation = nullptr;
    QGraphicsOpacityEffect *m_opacity = nullptr;
};

class AnimationPage : public QWidget
{
    Q_OBJECT
public:
    explicit AnimationPage(QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void positionStageItems();
    void toggleSpinner();
    void animateGeometry();
    void animateGroup();
    void showNotification();
    SpinnerWidget *m_spinner = nullptr;
    QWidget *m_stage = nullptr;
    QFrame *m_box = nullptr;
    QWidget *m_notification = nullptr;
    QGraphicsOpacityEffect *m_notificationOpacity = nullptr;
    QComboBox *m_easing = nullptr;
    QLabel *m_log = nullptr;
    bool m_colorAlternate = false;
    bool m_geometryAlternate = false;
};

#endif // ANIMATIONPAGE_H
