#include <QDir>
#include <QFile>
#include <QPainter>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "ink.h"
#include "penwatch.h"
#include "placement.h"
#include "recognizer.h"
#include "theme.h"
#include "translator.h"
#include "typer.h"

// Records what would be typed instead of typing it.
class FakeTyper : public Typer {
public:
    FakeTyper() : Typer("/bin/true") {}
    bool type(const QString &text) override { log << "type:" + text; return true; }
    bool key(const QString &keysym, int times) override { log << QString("key:%1x%2").arg(keysym).arg(times); return true; }
    QStringList log;
};

class KritzelTests : public QObject {
    Q_OBJECT

private slots:
    void decodeCollapsesRepeatsAndBlanks()
    {
        const QStringList alphabet{"a", "b", "ü"};
        // Classes: 0 blank, 1 a, 2 b, 3 ü. Steps: a a blank a b ü ü
        const int steps[] = {1, 1, 0, 1, 2, 3, 3};
        std::vector<float> logits(7 * 4, 0.f);
        for (int t = 0; t < 7; ++t)
            logits[t * 4 + steps[t]] = 5.f;
        QCOMPARE(Recognizer::decode(logits.data(), 7, 4, alphabet), QString("aabü"));
    }

    void alphabetIsSplitByCodePoint()
    {
        QFile config(":/model/config.json");
        QVERIFY(config.open(QIODevice::ReadOnly));
        const QStringList alphabet = Recognizer::parseAlphabet(config.readAll());
        QCOMPARE(alphabet.size(), 111);
        QVERIFY(alphabet.contains("ß"));
        QVERIFY(alphabet.contains("€"));
        QCOMPARE(alphabet.first(), QString("a"));
    }

    void renderedLineMatchesModelInput()
    {
        const QList<Ink::Stroke> strokes{QPolygonF{{100, 50}, {300, 80}, {500, 60}}, QPolygonF{{200, 40}}};
        const QImage line = Ink::renderLine(strokes, 200);
        QCOMPARE(line.height(), 64);
        QCOMPARE(line.width() % 4, 0);
        QCOMPARE(line.format(), QImage::Format_Grayscale8);
        // Dark ink on white.
        QCOMPARE(qGray(line.pixel(0, 0)), 255);
        bool hasInk = false;
        for (int x = 0; x < line.width() && !hasInk; ++x)
            for (int y = 0; y < line.height() && !hasInk; ++y)
                hasInk = qGray(line.pixel(x, y)) < 80;
        QVERIFY(hasInk);
    }

    void wideLinesAreShrunkNotCut()
    {
        const QList<Ink::Stroke> strokes{QPolygonF{{0, 0}, {20000, 100}}};
        const QImage line = Ink::renderLine(strokes, 200);
        QCOMPARE(line.height(), 64);
        QVERIFY(line.width() <= 1024);
    }

    void emptyCanvasRendersNothing()
    {
        QVERIFY(Ink::renderLine({}, 200).isNull());
    }

    void insertJoinsWordsWithSpaces()
    {
        Recognizer recognizer;
        FakeTyper typer;
        Backend backend(&recognizer, &typer);
        backend.insert("Hallo");
        backend.insert("  Welt ");
        QCOMPARE(typer.log, (QStringList{"type:Hallo", "type: Welt"}));
        QCOMPARE(backend.lastText(), QString(" Welt"));
    }

    void undoDeletesTheLastWord()
    {
        Recognizer recognizer;
        FakeTyper typer;
        Backend backend(&recognizer, &typer);
        backend.insert("Grüße");
        backend.undo();
        QCOMPARE(typer.log.last(), QString("key:BackSpacex5"));
        QVERIFY(!backend.canUndo());
        // After an undo the next word starts fresh, without a space.
        backend.insert("Hallo");
        QCOMPARE(typer.log.last(), QString("type:Hallo"));
    }

    void keysEndTheWordRun()
    {
        Recognizer recognizer;
        FakeTyper typer;
        Backend backend(&recognizer, &typer);
        backend.insert("eins");
        backend.enter();
        backend.insert("zwei");
        QCOMPARE(typer.log, (QStringList{"type:eins", "key:Returnx1", "type:zwei"}));
    }

    void missingModelIsReported()
    {
        Recognizer recognizer;
        QVERIFY(!recognizer.load("/nonexistent/model.onnx", "{\"alphabet\":\"ab\"}"));
        QVERIFY(recognizer.error().contains("/nonexistent/model.onnx"));
        FakeTyper typer;
        Backend backend(&recognizer, &typer);
        QVERIFY(!backend.error().isEmpty());
    }

    void typerSendsTextOnStdin()
    {
        QTemporaryDir dir;
        const QString script = dir.filePath("wtype"), log = dir.filePath("log");
        write(script, "#!/bin/sh\necho \"$@\" >> '" + log.toUtf8() + "'\ncat >> '" + log.toUtf8() + "'\necho >> '" + log.toUtf8() + "'\n");
        QFile::setPermissions(script, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        Typer typer(script);
        QVERIFY(typer.type("-5 Grad"));
        QVERIFY(typer.key("BackSpace", 2));
        QFile file(log);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(file.readAll()), QString("-\n-5 Grad\n-k BackSpace -k BackSpace\n\n"));
    }

    void recognizesRenderedText()
    {
        const QString model = Recognizer::findModel();
        if (!QFileInfo::exists(model))
            QSKIP("Model not downloaded (bin/fetch-model)");
        QFile config(":/model/config.json");
        QVERIFY(config.open(QIODevice::ReadOnly));
        Recognizer recognizer;
        QVERIFY2(recognizer.load(model, config.readAll()), qPrintable(recognizer.error()));

        QImage image(900, 90, QImage::Format_Grayscale8);
        image.fill(Qt::white);
        QPainter painter(&image);
        QFont font("Liberation Sans");
        font.setPixelSize(48);
        painter.setFont(font);
        painter.setPen(Qt::black);
        painter.drawText(QPoint(10, 62), "Hallo Welt");
        painter.end();
        QCOMPARE(recognizer.recognize(Ink::normalizeLine(image)), QString("Hallo Welt"));
    }

    void capabilityBitsAreReadFromTheRightWord()
    {
        // The pen on the machine this was written on: BTN_TOOL_PEN (320),
        // BTN_TOOL_RUBBER, BTN_TOUCH, BTN_STYLUS (331), BTN_STYLUS2 (332).
        const QString pen = "1c03 0 0 0 0 0";
        QVERIFY(PenWatch::hasBit(pen, 320));
        QVERIFY(PenWatch::hasBit(pen, 331));
        QVERIFY(PenWatch::hasBit(pen, 332));
        QVERIFY(!PenWatch::hasBit(pen, 333));
        QVERIFY(!PenWatch::hasBit("400 0 0 0 0 0", 331));
        QVERIFY(!PenWatch::hasBit("", 331));
    }

    void findsThePenAmongInputDevices()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("event3/device/capabilities");
        QDir(dir.path()).mkpath("event8/device/capabilities");
        write(dir.path() + "/event3/device/capabilities/key", "400 0 0 0 0 0\n");
        write(dir.path() + "/event8/device/capabilities/key", "1c03 0 0 0 0 0\n");
        QCOMPARE(PenWatch::findDevice(331, dir.path()), QString("/dev/input/event8"));
        QVERIFY(PenWatch::findDevice(400, dir.path()).isEmpty());
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "de\n");
        Translator translator(dir.path() + "/language", ":/i18n");
        QCOMPARE(translator.language(), QString("de"));
        QCOMPARE(translator.translate("Main", "Write here"), QString("Hier schreiben"));
    }

    void padStaysOnTheScreen()
    {
        const QSize screen(1440, 960);
        QCOMPARE(Placement::centered(QSize(900, 300), screen), QRect(270, 330, 900, 300));
        QCOMPARE(Placement::fit(QRect(-50, 900, 900, 300), screen), QRect(0, 660, 900, 300));
        QCOMPARE(Placement::fit(QRect(100, 100, 50, 50), screen), QRect(100, 100, 460, 200));
        QCOMPARE(Placement::fit(QRect(0, 0, 3000, 3000), screen), QRect(0, 0, 1440, 960));
    }

    void padFollowsDragAndResize()
    {
        QTemporaryDir dir;
        const QString file = dir.path() + "/kritzel.conf";
        QSettings(file, QSettings::IniFormat).setValue("pad/geometry", QRect(100, 100, 500, 250));
        QRect applied;
        Placement placement(file);
        QRect pad;
        placement.setWindow(nullptr, [&](const QRect &geometry, const QRect &padRect) {
            applied = geometry;
            pad = padRect;
        });
        placement.restore();
        const QRect start = placement.geometry();
        QCOMPARE(start, QRect(100, 100, 500, 250));
        QCOMPARE(applied, start);

        // The pad moves under the pointer, so the pointer stays at the same
        // window position while the pad follows it.
        placement.beginMove(100, 10);
        placement.moveTo(80, 5);
        QCOMPARE(placement.geometry(), start.translated(-20, -5));
        // Until the compositor shows the pad at its new place, pointer
        // positions still refer to the old one: no double movement.
        placement.moveTo(70, 5);
        QCOMPARE(placement.geometry(), start.translated(-30, -5));
        placement.presented();
        placement.moveTo(100, 10);
        QCOMPARE(placement.geometry(), start.translated(-30, -5));
        placement.presented();

        // A finger is reported relative to where the pad was when it came
        // down, for the whole drag, however far the pad has moved since.
        const QRect beforeTouch = placement.geometry();
        placement.setTouch(true);
        placement.beginMove(100, 10);
        placement.moveTo(90, 10);
        placement.presented();
        placement.moveTo(80, 10);
        placement.presented();
        QCOMPARE(placement.geometry(), beforeTouch.translated(-20, 0));
        placement.setTouch(false);

        const QRect moved = placement.geometry();
        placement.beginResize(moved.width() - 10, moved.height() - 10);
        placement.resizeTo(moved.width() + 20, moved.height());
        QCOMPARE(placement.geometry(), QRect(moved.topLeft(), moved.size() + QSize(30, 10)));
        QCOMPARE(applied, placement.geometry());

        const QRect grown = placement.geometry();

        // Made smaller, the pad shrinks inside a window that keeps its size,
        // and only the pad takes input.
        placement.resizeTo(moved.width() - 40, moved.height() - 30);
        placement.endResize();
        QCOMPARE(placement.geometry().size(), moved.size() + QSize(-30, -20));
        QCOMPARE(applied, grown);
        QCOMPARE(pad, QRect(QPoint(0, 0), placement.geometry().size()));

        placement.save();
        Placement again(file);
        again.restore();
        QCOMPARE(again.geometry(), placement.geometry());
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(KritzelTests)
#include "kritzel_tests.moc"
