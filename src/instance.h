#pragma once

#include <QLocalSocket>
#include <QString>
#include <unistd.h>

// One pad per user. Running kritzel while it is open closes it, which makes
// a key binding or the pen's side button a toggle.
inline QString instanceName() {
    return QStringLiteral("kritzel-%1").arg(getuid());
}

// Returns true when an open pad was told to close.
inline bool closeRunningInstance() {
    QLocalSocket socket;
    socket.connectToServer(instanceName());
    if (!socket.waitForConnected(300))
        return false;
    socket.write("close\n");
    socket.waitForBytesWritten(300);
    return true;
}
