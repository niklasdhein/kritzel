#pragma once

#include <QFutureWatcher>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>

class InkCanvas;
class Recognizer;
class Typer;

// Turns pauses in writing into typed text: when the pen has rested for a
// moment, the strokes are read and typed into the focused field.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QString lastText READ lastText NOTIFY lastTextChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY lastTextChanged)
    Q_PROPERTY(int pause READ pause WRITE setPause NOTIFY pauseChanged)

public:
    Backend(Recognizer *recognizer, Typer *typer, QObject *parent = nullptr);
    ~Backend() override;

    bool isBusy() const { return m_watcher.isRunning(); }
    QString error() const { return m_error; }
    QString lastText() const { return m_lastText; }
    bool canUndo() const { return !m_lastText.isEmpty(); }
    int pause() const { return m_pause.interval(); }
    void setPause(int milliseconds);

    // The canvas to read from; QML hands it over once it is created.
    Q_INVOKABLE void attach(InkCanvas *canvas);
    // Reads what is on the canvas now, without waiting for the pause.
    Q_INVOKABLE void recognizeNow();
    Q_INVOKABLE void space();
    Q_INVOKABLE void backspace();
    Q_INVOKABLE void enter();
    // Deletes the text typed by the last recognition.
    Q_INVOKABLE void undo();

    // Types recognized text, with a space before it when it continues the
    // previous recognition, the way handwriting keyboards join words.
    void insert(const QString &text);

signals:
    void busyChanged();
    void errorChanged();
    void lastTextChanged();
    void pauseChanged();

private:
    void startNext();
    void setError(const QString &error);
    void setLastText(const QString &text);

    Recognizer *m_recognizer;
    Typer *m_typer;
    QPointer<InkCanvas> m_canvas;
    QTimer m_pause;
    QList<QImage> m_queue;
    QFutureWatcher<QString> m_watcher;
    QString m_error;
    QString m_lastText;
    bool m_continues = false;
};
