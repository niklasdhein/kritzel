#include "typer.h"

#include <QProcess>
#include <QStandardPaths>

Typer::Typer(const QString &program, QObject *parent)
    : QObject(parent), m_program(program.isEmpty() ? QStandardPaths::findExecutable("wtype") : program) {
    if (m_program.isEmpty())
        m_error = tr("wtype is not installed, so text cannot be typed.");
}

bool Typer::type(const QString &text) {
    // Text goes in on stdin ("wtype -") so a word that starts with a dash is
    // typed rather than read as an option.
    return text.isEmpty() || run({"-"}, text.toUtf8());
}

bool Typer::key(const QString &keysym, int times) {
    QStringList arguments;
    for (int i = 0; i < times; ++i)
        arguments << "-k" << keysym;
    return arguments.isEmpty() || run(arguments);
}

bool Typer::run(const QStringList &arguments, const QByteArray &input) {
    if (m_program.isEmpty())
        return false;
    QProcess process;
    process.start(m_program, arguments);
    if (!process.waitForStarted(2000)) {
        m_error = tr("Could not start %1.").arg(m_program);
        return false;
    }
    process.write(input);
    process.closeWriteChannel();
    if (!process.waitForFinished(5000) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString detail = QString::fromUtf8(process.readAllStandardError()).trimmed();
        m_error = detail.isEmpty() ? tr("Typing failed.") : detail;
        return false;
    }
    m_error.clear();
    return true;
}
