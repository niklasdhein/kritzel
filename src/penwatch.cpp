#include "penwatch.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSocketNotifier>
#include <QTextStream>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

#include "instance.h"

PenWatch::PenWatch(int button, QObject *parent) : QObject(parent), m_button(button) {
    // At login the seat's access rights may land a moment after the session
    // starts, and the pen can be reconnected, so keep trying quietly.
    m_retry.setInterval(3000);
    connect(&m_retry, &QTimer::timeout, this, &PenWatch::open);
    connect(this, &PenWatch::pressed, this, &PenWatch::toggleStrip);
    open();
}

PenWatch::~PenWatch() {
    if (m_fd >= 0)
        ::close(m_fd);
}

bool PenWatch::hasBit(const QString &bitmap, int bit) {
    const QStringList words = bitmap.split(' ', Qt::SkipEmptyParts);
    const int index = words.size() - 1 - bit / 64;
    if (index < 0 || index >= words.size())
        return false;
    bool ok = false;
    const quint64 word = words.at(index).toULongLong(&ok, 16);
    return ok && (word >> (bit % 64)) & 1;
}

QString PenWatch::findDevice(int button, const QString &sysClassInput) {
    const QDir dir(sysClassInput);
    for (const auto &name : dir.entryList({"event*"}, QDir::AllEntries | QDir::System, QDir::Name)) {
        QFile caps(dir.filePath(name + "/device/capabilities/key"));
        if (caps.open(QIODevice::ReadOnly) && hasBit(QString::fromLatin1(caps.readAll()).trimmed(), button))
            return "/dev/input/" + name;
    }
    return {};
}

void PenWatch::open() {
    QTextStream err(stderr);
    const QString device = findDevice(m_button);
    QString problem;
    if (device.isEmpty()) {
        problem = "No pen with a side button found.";
    } else {
        m_fd = ::open(device.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (m_fd < 0)
            problem = QString("Cannot read %1: %2. Is the kritzel udev rule installed? (see README)")
                          .arg(device, QString::fromLocal8Bit(strerror(errno)));
    }
    if (!problem.isEmpty()) {
        if (problem != m_lastProblem)
            err << problem << " Retrying.\n" << Qt::flush;
        m_lastProblem = problem;
        m_retry.start();
        return;
    }
    m_retry.stop();
    m_lastProblem.clear();
    err << "Watching " << device << " for the pen's side button.\n" << Qt::flush;
    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &PenWatch::readEvents);
}

void PenWatch::readEvents() {
    input_event events[64];
    for (;;) {
        const ssize_t bytes = ::read(m_fd, events, sizeof events);
        if (bytes < 0 && errno == EAGAIN)
            return;
        if (bytes <= 0) {
            // The pen went away (suspend, unplug): start looking for it again.
            m_notifier->deleteLater();
            m_notifier = nullptr;
            ::close(m_fd);
            m_fd = -1;
            m_retry.start();
            return;
        }
        for (size_t i = 0; i < size_t(bytes) / sizeof(input_event); ++i)
            if (events[i].type == EV_KEY && events[i].code == m_button && events[i].value == 1)
                emit pressed();
    }
}

void PenWatch::toggleStrip() {
    // A bouncy button or a double press shouldn't open and close at once.
    if (m_sinceToggle.isValid() && m_sinceToggle.elapsed() < 500)
        return;
    m_sinceToggle.start();
    if (!closeRunningInstance())
        QProcess::startDetached(QCoreApplication::applicationFilePath(), {});
}
