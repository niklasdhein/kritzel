#include "inkcanvas.h"

#include <QPainter>

InkCanvas::InkCanvas(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setAcceptedMouseButtons(Qt::LeftButton);
    setAntialiasing(true);
}

void InkCanvas::setInkColor(const QColor &color) {
    if (color == m_inkColor)
        return;
    m_inkColor = color;
    emit inkColorChanged();
    update();
}

void InkCanvas::setInkWidth(qreal width) {
    if (qFuzzyCompare(width, m_inkWidth))
        return;
    m_inkWidth = width;
    emit inkWidthChanged();
    update();
}

QList<Ink::Stroke> InkCanvas::takeStrokes() {
    QList<Ink::Stroke> taken = m_strokes;
    Ink::Stroke current;
    if (m_drawing && !taken.isEmpty())
        current = taken.takeLast();
    m_strokes.clear();
    if (!current.isEmpty())
        m_strokes << current;
    emit strokesChanged();
    update();
    return taken;
}

void InkCanvas::clear() {
    m_strokes.clear();
    m_drawing = false;
    emit strokesChanged();
    update();
}

void InkCanvas::paint(QPainter *painter) {
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(m_inkColor, m_inkWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const auto &stroke : std::as_const(m_strokes)) {
        if (stroke.size() == 1)
            painter->drawPoint(stroke.first());
        else
            painter->drawPolyline(stroke);
    }
}

void InkCanvas::mousePressEvent(QMouseEvent *event) {
    m_drawing = true;
    m_strokes << Ink::Stroke{event->position()};
    event->accept();
    emit strokeStarted();
    emit strokesChanged();
    update();
}

void InkCanvas::mouseMoveEvent(QMouseEvent *event) {
    if (!m_drawing || m_strokes.isEmpty())
        return;
    const QPointF point = event->position();
    // Skip sub-pixel jitter; it only adds points without changing the shape.
    if (QLineF(m_strokes.last().last(), point).length() >= 0.75) {
        m_strokes.last() << point;
        update();
    }
    event->accept();
}

void InkCanvas::mouseReleaseEvent(QMouseEvent *event) {
    event->accept();
    finishStroke();
}

void InkCanvas::mouseUngrabEvent() {
    finishStroke();
}

void InkCanvas::finishStroke() {
    if (!m_drawing)
        return;
    m_drawing = false;
    emit strokeFinished();
}
