#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

class QSocketNotifier;

// Opens and closes the strip from the pen's side button. Runs as
// `kritzel pen`, started once with the session, and reads only the pen's
// evdev device, which the udev rule shipped with kritzel lets the logged-in
// user open.
class PenWatch : public QObject {
    Q_OBJECT

public:
    // `button` is the evdev key code: BTN_STYLUS (lower side button) or
    // BTN_STYLUS2 (upper).
    explicit PenWatch(int button, QObject *parent = nullptr);
    ~PenWatch() override;

    // The first /dev/input/event* whose key capabilities include `button`.
    static QString findDevice(int button, const QString &sysClassInput = "/sys/class/input");
    // Reads one bit from a sysfs capability bitmap: hex words separated by
    // spaces, most significant word first.
    static bool hasBit(const QString &bitmap, int bit);

signals:
    void pressed();

private:
    void open();
    void readEvents();
    void toggleStrip();

    int m_button;
    int m_fd = -1;
    QSocketNotifier *m_notifier = nullptr;
    QTimer m_retry;
    QString m_lastProblem;
    QElapsedTimer m_sinceToggle;
};
