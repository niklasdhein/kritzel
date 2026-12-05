#include "backend.h"

#include <QtConcurrent>

#include "ink.h"
#include "inkcanvas.h"
#include "recognizer.h"
#include "typer.h"

Backend::Backend(Recognizer *recognizer, Typer *typer, QObject *parent)
    : QObject(parent), m_recognizer(recognizer), m_typer(typer) {
    m_pause.setSingleShot(true);
    m_pause.setInterval(800);
    connect(&m_pause, &QTimer::timeout, this, &Backend::recognizeNow);
    connect(&m_watcher, &QFutureWatcher<QString>::finished, this, [this] {
        const QString text = m_watcher.result();
        if (!text.trimmed().isEmpty())
            insert(text);
        startNext();
        emit busyChanged();
    });

    if (!m_recognizer->isReady())
        setError(m_recognizer->error());
    else if (!m_typer->isAvailable())
        setError(m_typer->error());
}

Backend::~Backend() {
    m_watcher.waitForFinished();
}

void Backend::setPause(int milliseconds) {
    if (milliseconds == m_pause.interval())
        return;
    m_pause.setInterval(milliseconds);
    emit pauseChanged();
}

void Backend::attach(InkCanvas *canvas) {
    if (m_canvas)
        disconnect(m_canvas, nullptr, this, nullptr);
    m_canvas = canvas;
    if (!canvas)
        return;
    connect(canvas, &InkCanvas::strokeStarted, &m_pause, &QTimer::stop);
    connect(canvas, &InkCanvas::strokeFinished, &m_pause, qOverload<>(&QTimer::start));
}

void Backend::recognizeNow() {
    m_pause.stop();
    if (!m_canvas || !m_recognizer->isReady())
        return;
    const QList<Ink::Stroke> strokes = m_canvas->takeStrokes();
    if (strokes.isEmpty())
        return;
    // The canvas height is the writing line, so word size is judged against it.
    m_queue << Ink::renderLine(strokes, m_canvas->height());
    if (!m_watcher.isRunning())
        startNext();
    emit busyChanged();
}

void Backend::startNext() {
    if (m_queue.isEmpty() || m_watcher.isRunning())
        return;
    const QImage line = m_queue.takeFirst();
    Recognizer *recognizer = m_recognizer;
    m_watcher.setFuture(QtConcurrent::run([recognizer, line] { return recognizer->recognize(line); }));
}

void Backend::insert(const QString &recognized) {
    const QString text = recognized.simplified();
    if (text.isEmpty())
        return;
    const QString typed = m_continues ? " " + text : text;
    if (!m_typer->type(typed)) {
        setError(m_typer->error());
        return;
    }
    setError({});
    m_continues = true;
    setLastText(typed);
}

void Backend::space() {
    if (m_typer->type(" "))
        m_continues = false, setLastText({});
}

void Backend::backspace() {
    if (m_typer->key("BackSpace"))
        m_continues = false, setLastText({});
}

void Backend::enter() {
    if (m_typer->key("Return"))
        m_continues = false, setLastText({});
}

void Backend::undo() {
    if (m_lastText.isEmpty())
        return;
    if (m_typer->key("BackSpace", int(m_lastText.toUcs4().size()))) {
        setLastText({});
        m_continues = false;
    }
}

void Backend::setError(const QString &error) {
    if (error == m_error)
        return;
    m_error = error;
    emit errorChanged();
}

void Backend::setLastText(const QString &text) {
    if (text == m_lastText)
        return;
    m_lastText = text;
    emit lastTextChanged();
}
