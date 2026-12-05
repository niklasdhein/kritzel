#pragma once

#include <QColor>
#include <QQuickPaintedItem>

#include "ink.h"

// The surface the user writes on. Pen, finger and mouse all arrive here as
// mouse events (Qt synthesizes them from tablet and touch input).
class InkCanvas : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QColor inkColor READ inkColor WRITE setInkColor NOTIFY inkColorChanged)
    Q_PROPERTY(qreal inkWidth READ inkWidth WRITE setInkWidth NOTIFY inkWidthChanged)
    Q_PROPERTY(bool empty READ isEmpty NOTIFY strokesChanged)

public:
    explicit InkCanvas(QQuickItem *parent = nullptr);

    QColor inkColor() const { return m_inkColor; }
    void setInkColor(const QColor &color);
    qreal inkWidth() const { return m_inkWidth; }
    void setInkWidth(qreal width);
    bool isEmpty() const { return m_strokes.isEmpty(); }

    QList<Ink::Stroke> strokes() const { return m_strokes; }
    // Hands the finished strokes over and clears the canvas, keeping a stroke
    // that is still being drawn.
    QList<Ink::Stroke> takeStrokes();
    Q_INVOKABLE void clear();

    void paint(QPainter *painter) override;

signals:
    void inkColorChanged();
    void inkWidthChanged();
    void strokesChanged();
    void strokeStarted();
    void strokeFinished();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;

private:
    void finishStroke();

    QList<Ink::Stroke> m_strokes;
    bool m_drawing = false;
    QColor m_inkColor = QColor("#e8e8ec");
    qreal m_inkWidth = 3.0;
};
