// kritzel — write with the pen, and it is typed into the focused text field.

#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QUrl>
#include <unistd.h>

#include <window.h>

#include "backend.h"
#include "cli.h"
#include "inkcanvas.h"
#include "recognizer.h"
#include "theme.h"
#include "translator.h"
#include "typer.h"

static QString instanceName() {
    return QStringLiteral("kritzel-%1").arg(getuid());
}

// kritzel is a toggle: run it again (from a key binding) and the open strip
// closes. Returns true when another instance was told to close.
static bool closeRunningInstance() {
    QLocalSocket socket;
    socket.connectToServer(instanceName());
    if (!socket.waitForConnected(300))
        return false;
    socket.write("close\n");
    socket.waitForBytesWritten(300);
    return true;
}

static void placeAsLayer(QQuickWindow *window) {
    // The strip sits along the bottom edge like an on-screen keyboard, pushes
    // windows up instead of covering them, and never takes keyboard focus, so
    // wtype keeps typing into the window the user was in.
    auto *layer = LayerShellQt::Window::get(window);
    layer->setScope("kritzel");
    layer->setLayer(LayerShellQt::Window::LayerTop);
    layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorBottom | LayerShellQt::Window::AnchorLeft |
                                                    LayerShellQt::Window::AnchorRight));
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layer->setExclusiveZone(window->height());
}

int main(int argc, char *argv[]) {
    const int commandResult = runCommand(argc, argv);
    if (commandResult >= 0)
        return commandResult;

    QGuiApplication app(argc, argv);
    app.setApplicationName("kritzel");
    app.setApplicationVersion("0.1.0");
    app.setDesktopFileName("kritzel");
    app.setWindowIcon(QIcon::fromTheme("kritzel"));

    if (closeRunningInstance())
        return 0;
    QLocalServer server;
    QLocalServer::removeServer(instanceName());
    server.listen(instanceName());
    QObject::connect(&server, &QLocalServer::newConnection, &app, &QCoreApplication::quit);

    QQuickStyle::setStyle("Material");
    qmlRegisterType<InkCanvas>("Kritzel", 1, 0, "InkCanvas");

    Translator translator;
    app.installTranslator(&translator);
    Theme theme;

    QFile config(":/model/config.json");
    Recognizer recognizer;
    recognizer.load(Recognizer::findModel(), config.open(QIODevice::ReadOnly) ? config.readAll() : QByteArray());
    Typer typer;
    Backend backend(&recognizer, &typer);

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window)
        return 1;
    if (QGuiApplication::platformName().startsWith("wayland"))
        placeAsLayer(window);
    window->show();

    return app.exec();
}
