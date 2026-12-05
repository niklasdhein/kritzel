#pragma once

#include <QImage>
#include <QList>
#include <QPolygonF>

namespace Ink {

// One pen-down-to-pen-up path, in canvas coordinates.
using Stroke = QPolygonF;

// Renders strokes the way the recognizer was trained to read them: a single
// line of dark ink on white, `height` pixels tall, cropped to the writing and
// right-padded to a width that is a multiple of four.
//
// `lineHeight` is the writing height of the canvas. The crop is never shorter
// than about half of it, so a word without ascenders ("anne") keeps a natural
// size instead of being blown up to fill the whole line.
QImage renderLine(const QList<Stroke> &strokes, qreal lineHeight, int height = 64, int maxWidth = 1024);

// Scales an arbitrary line image (a scan or a photo of one written line) to the
// model's input: grayscale, `height` tall, width a multiple of four.
QImage normalizeLine(const QImage &image, int height = 64, int maxWidth = 1024);

}
