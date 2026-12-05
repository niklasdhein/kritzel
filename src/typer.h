#pragma once

#include <QObject>
#include <QStringList>

// Types into whatever window has keyboard focus, through wtype and Wayland's
// virtual keyboard protocol. The writing strip itself never takes focus, so
// that is the text field the user was in.
class Typer : public QObject {
    Q_OBJECT

public:
    explicit Typer(const QString &program = {}, QObject *parent = nullptr);

    bool isAvailable() const { return !m_program.isEmpty(); }
    QString error() const { return m_error; }

    virtual bool type(const QString &text);
    virtual bool key(const QString &keysym, int times = 1);

private:
    bool run(const QStringList &arguments, const QByteArray &input = {});

    QString m_program;
    QString m_error;
};
