// kritzel — write with the pen, and it is typed into the focused text field.

#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLocalServer>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegion>
#include <QUrl>

#include <window.h>

#include "backend.h"
#include "cli.h"
#include "inkcanvas.h"
#include "instance.h"
#include "placement.h"
#include "recognizer.h"
#include "theme.h"
#include "translator.h"
#include "typer.h"

static void placeAsLayer(QQuickWindow *window) {
    // The pad floats above the windows and never takes keyboard focus, so
    // wtype keeps typing into the window the user was in. It is anchored to the
    // top left corner of the screen, and its margins say where it is.
    auto *layer = LayerShellQt::Window::get(window);
    layer->setScope("kritzel");
    layer->setLayer(LayerShellQt::Window::LayerTop);
    layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layer->setExclusiveZone(0);
}

static void moveLayer(QQuickWindow *window, const QRect &geometry) {
    LayerShellQt::Window::get(window)->setMargins(QMargins(geometry.x(), geometry.y(), 0, 0));
    window->resize(geometry.size());
    window->update(); // the new margins take effect with the next frame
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

    Placement placement;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("placement", &placement);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window)
        return 1;
    const bool layered = QGuiApplication::platformName().startsWith("wayland");
    if (layered)
        placeAsLayer(window);
    placement.setWindow(window, [window, layered](const QRect &geometry, const QRect &pad) {
        if (layered)
            moveLayer(window, geometry);
        else
            window->setGeometry(geometry);
        window->setMask(pad.size() == geometry.size() ? QRegion() : QRegion(pad));
    });
    QObject::connect(window, &QQuickWindow::frameSwapped, &placement, &Placement::presented);
    placement.restore();
    window->show();

    return app.exec();
}
