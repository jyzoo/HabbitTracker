#ifndef DRAWINGCANVAS_H
#define DRAWINGCANVAS_H

#include <QColor>
#include <QList>
#include <QWidget>

class QCheckBox;
class QLabel;
class QMouseEvent;
class QPaintEvent;
class QPushButton;
class QPainter;

enum class DrawingTool { Line, Rectangle, Ellipse };

struct DrawingShape
{
    DrawingTool tool = DrawingTool::Line;
    QPoint start;
    QPoint end;
    QColor color = Qt::black;
    QColor fill = Qt::transparent;
    int width = 2;
};

class DrawingCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit DrawingCanvas(QWidget *parent = nullptr);
    void setTool(DrawingTool tool);
    void setColor(const QColor &color);
    void setAntialiasing(bool enabled);
    void clear();
    int shapeCount() const { return m_shapes.size(); }

signals:
    void shapesChanged(int count);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawShape(QPainter &painter, const DrawingShape &shape) const;
    QList<DrawingShape> m_shapes;
    DrawingShape m_current;
    DrawingTool m_tool = DrawingTool::Line;
    QColor m_color = Qt::black;
    bool m_antialiasing = true;
    bool m_drawing = false;
};

class DrawingLabPage : public QWidget
{
    Q_OBJECT
public:
    explicit DrawingLabPage(QWidget *parent = nullptr);

private:
    void refreshStatus();
    DrawingCanvas *m_canvas = nullptr;
    QLabel *m_status = nullptr;
    QCheckBox *m_antialiasing = nullptr;
    QList<QPushButton *> m_toolButtons;
    DrawingTool m_tool = DrawingTool::Line;
    QColor m_color = Qt::black;
};

#endif // DRAWINGCANVAS_H
