#include "ink.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QtMath>

namespace Ink {

static int paddedWidth(qreal width, int maxWidth) {
    const int w = qMax(4, int(std::ceil(width)));
    return qMin(maxWidth, (w + 3) / 4 * 4);
}

QImage renderLine(const QList<Stroke> &strokes, qreal lineHeight, int height, int maxWidth) {
    QRectF ink;
    for (const auto &stroke : strokes)
        ink = ink.united(stroke.boundingRect().adjusted(-0.5, -0.5, 0.5, 0.5));
    if (ink.isEmpty())
        return {};

    // Training lines are crops of real pages: the writing fills most of the
    // height with a little white around it.
    const qreal cropHeight = qMax(ink.height() * 1.2, lineHeight * 0.55);
    const qreal margin = cropHeight * 0.08;
    QRectF crop(ink.left() - margin, ink.center().y() - cropHeight / 2, ink.width() + 2 * margin, cropHeight);

    qreal scale = height / crop.height();
    // A line wider than the model accepts is shrunk to fit and centred
    // vertically, rather than cut off.
    if (crop.width() * scale > maxWidth)
        scale = (maxWidth - 4) / crop.width();

    QImage image(paddedWidth(crop.width() * scale, maxWidth), height, QImage::Format_Grayscale8);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    // Pen ink in the training scans is roughly two to three pixels wide at
    // 64 px line height, whatever size the user wrote at.
    QPen pen(Qt::black, qMax(1.6, height * 0.036), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.translate(0, (height - crop.height() * scale) / 2);
    painter.scale(scale, scale);
    painter.translate(-crop.topLeft());
    for (const auto &stroke : strokes) {
        if (stroke.size() == 1)
            painter.drawPoint(stroke.first());
        else
            painter.drawPolyline(stroke);
    }
    painter.end();
    return image;
}

QImage normalizeLine(const QImage &source, int height, int maxWidth) {
    if (source.isNull())
        return {};
    QImage gray = source.convertToFormat(QImage::Format_Grayscale8);
    qreal scale = qreal(height) / gray.height();
    if (gray.width() * scale > maxWidth)
        scale = qreal(maxWidth - 4) / gray.width();
    const QImage scaled = gray.scaled(qMax(1, qRound(gray.width() * scale)), qMax(1, qRound(gray.height() * scale)),
                                      Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    QImage image(paddedWidth(scaled.width(), maxWidth), height, QImage::Format_Grayscale8);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.drawImage(0, (height - scaled.height()) / 2, scaled);
    return image;
}

}
