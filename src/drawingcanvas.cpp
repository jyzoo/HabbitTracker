#include "drawingcanvas.h"

#include <QCheckBox>
#include <QDebug>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPushButton>
#include <QVBoxLayout>

DrawingCanvas::DrawingCanvas(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(420, 300);
    setAutoFillBackground(true);
    QPalette canvasPalette = palette();
    canvasPalette.setColor(QPalette::Window, Qt::white);
    setPalette(canvasPalette);
    setStyleSheet(QStringLiteral("background:#ffffff; border:1px solid #e5eaf2; border-radius:8px;"));
    setMouseTracking(true);
    qDebug() << "[CREATE] DrawingCanvas";
}

void DrawingCanvas::setTool(DrawingTool tool)
{
    m_tool = tool;
    qDebug() << "[TOOL] drawing tool:" << static_cast<int>(tool);
}

void DrawingCanvas::setColor(const QColor &color)
{
    m_color = color;
    qDebug() << "[COLOR] drawing color:" << color.name();
}

void DrawingCanvas::setAntialiasing(bool enabled)
{
    if (m_antialiasing == enabled)
        return;
    m_antialiasing = enabled;
    update();
    qDebug() << "[AA] antialiasing:" << enabled;
}

void DrawingCanvas::clear()
{
    m_shapes.clear();
    m_drawing = false;
    update();
    emit shapesChanged(0);
    qDebug() << "[CLEAR] drawing canvas cleared";
}

void DrawingCanvas::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, m_antialiasing);
    for (const DrawingShape &shape : m_shapes)
        drawShape(painter, shape);
    if (m_drawing)
        drawShape(painter, m_current);
    qDebug() << "[PAINT] shapes:" << m_shapes.size();
}

void DrawingCanvas::drawShape(QPainter &painter, const DrawingShape &shape) const
{
    painter.setPen(QPen(shape.color, shape.width, Qt::SolidLine, Qt::RoundCap,
                        Qt::RoundJoin));
    const QRect rect(shape.start, shape.end);
    switch (shape.tool) {
    case DrawingTool::Line:
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(shape.start, shape.end);
        break;
    case DrawingTool::Rectangle:
        painter.setBrush(shape.fill);
        painter.drawRect(rect.normalized());
        break;
    case DrawingTool::Ellipse:
        painter.setBrush(shape.fill);
        painter.drawEllipse(rect.normalized());
        break;
    }
}

void DrawingCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    m_drawing = true;
    const QPoint point = event->position().toPoint();
    m_current = {m_tool, point, point, m_color, QColor(m_color.red(), m_color.green(),
                                                        m_color.blue(), 60), 2};
    qDebug() << "[MOUSE] press:" << point;
    update();
}

void DrawingCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawing || !(event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    m_current.end = event->position().toPoint();
    update();
}

void DrawingCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_drawing) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    m_current.end = event->position().toPoint();
    m_shapes.append(m_current);
    m_drawing = false;
    update();
    emit shapesChanged(m_shapes.size());
    qDebug() << "[MOUSE] release; shape count:" << m_shapes.size();
}

DrawingLabPage::DrawingLabPage(QWidget *parent) : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    auto *intro = new QLabel(QStringLiteral("Рисуйте мышью: выберите инструмент и цвет, затем протяните ЛКМ по холсту."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);

    m_canvas = new DrawingCanvas(this);
    root->addWidget(m_canvas, 1);

    auto *tools = new QHBoxLayout;
    const QList<QPair<QString, DrawingTool>> definitions{
        {QStringLiteral("Линия"), DrawingTool::Line},
        {QStringLiteral("Прямоугольник"), DrawingTool::Rectangle},
        {QStringLiteral("Эллипс"), DrawingTool::Ellipse}};
    for (const auto &definition : definitions) {
        auto *button = new QPushButton(definition.first, this);
        button->setCheckable(true);
        button->setChecked(definition.second == m_tool);
        m_toolButtons.append(button);
        tools->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, button, tool = definition.second] {
            m_tool = tool;
            for (QPushButton *item : m_toolButtons)
                item->setChecked(item == button);
            m_canvas->setTool(tool);
            refreshStatus();
        });
    }
    tools->addSpacing(14);
    const QList<QColor> colors{Qt::black, QColor("#e74c3c"), QColor("#2ecc71"), QColor("#3498db")};
    for (const QColor &color : colors) {
        auto *button = new QPushButton(color.name(), this);
        button->setStyleSheet(QStringLiteral("background:%1; color:white; min-width:48px;").arg(color.name()));
        tools->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, color] {
            m_color = color;
            m_canvas->setColor(color);
            refreshStatus();
        });
    }
    tools->addStretch();
    root->addLayout(tools);

    auto *bottom = new QHBoxLayout;
    m_antialiasing = new QCheckBox(QStringLiteral("Сглаживание (Antialiasing)"), this);
    m_antialiasing->setChecked(true);
    auto *clearButton = new QPushButton(QStringLiteral("Очистить холст"), this);
    bottom->addWidget(m_antialiasing);
    bottom->addStretch();
    bottom->addWidget(clearButton);
    root->addLayout(bottom);
    m_status = new QLabel(this);
    root->addWidget(m_status);
    connect(m_antialiasing, &QCheckBox::toggled, m_canvas, &DrawingCanvas::setAntialiasing);
    connect(clearButton, &QPushButton::clicked, m_canvas, &DrawingCanvas::clear);
    connect(m_canvas, &DrawingCanvas::shapesChanged, this, [this] { refreshStatus(); });
    refreshStatus();
}

void DrawingLabPage::refreshStatus()
{
    if (!m_status)
        return;
    const QString toolName = m_tool == DrawingTool::Line ? QStringLiteral("линия")
        : m_tool == DrawingTool::Rectangle ? QStringLiteral("прямоугольник")
                                           : QStringLiteral("эллипс");
    m_status->setText(QStringLiteral("Инструмент: %1 | Цвет: %2 | Фигур: %3 | Сглаживание: %4")
                          .arg(toolName, m_color.name())
                          .arg(m_canvas->shapeCount())
                          .arg(m_antialiasing->isChecked() ? QStringLiteral("вкл") : QStringLiteral("выкл")));
}
