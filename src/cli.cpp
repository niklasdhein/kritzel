#include "cli.h"

#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QTextStream>

#include "ink.h"
#include "penwatch.h"
#include "recognizer.h"

#include <linux/input.h>

static QByteArray modelConfig() {
    QFile file(":/model/config.json");
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

int runCommand(int argc, char *argv[]) {
    if (argc < 2)
        return -1;
    const QString command = QString::fromLocal8Bit(argv[1]);
    if (command == "open" || command == "toggle")
        return -1;

    QTextStream out(stdout), err(stderr);
    if (command == "-h" || command == "--help" || command == "help") {
        out << "Usage:\n"
               "  kritzel                     open the writing strip, or close it if it is open\n"
               "  kritzel pen [--upper]       open and close the strip with the pen's side button\n"
               "                              (--upper: use the upper button instead of the lower)\n"
               "  kritzel recognize <image>   read one line of handwriting from an image\n"
               "      --json                  print {\"text\": ...} instead of plain text\n";
        return 0;
    }
    if (command == "pen") {
        QCoreApplication app(argc, argv);
        const bool upper = app.arguments().contains("--upper");
        PenWatch watch(upper ? BTN_STYLUS2 : BTN_STYLUS);
        return app.exec();
    }
    if (command != "recognize") {
        err << "Unknown command: " << command << " (see kritzel --help)\n";
        return 1;
    }

    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    QStringList arguments = app.arguments().mid(2);
    const bool json = arguments.removeAll("--json") > 0;
    if (arguments.size() != 1) {
        err << "Usage: kritzel recognize <image> [--json]\n";
        return 1;
    }

    const QImage image(arguments.first());
    if (image.isNull()) {
        err << "Cannot read image: " << arguments.first() << "\n";
        return 1;
    }
    Recognizer recognizer;
    if (!recognizer.load(Recognizer::findModel(), modelConfig())) {
        err << recognizer.error() << "\n";
        return 1;
    }
    const QString text = recognizer.recognize(Ink::normalizeLine(image));
    if (!recognizer.error().isEmpty()) {
        err << recognizer.error() << "\n";
        return 1;
    }
    if (json)
        out << QJsonDocument(QJsonObject{{"text", text}}).toJson(QJsonDocument::Compact) << "\n";
    else
        out << text << "\n";
    return 0;
}
