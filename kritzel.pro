QT += core gui qml quick quickcontrols2 network concurrent

CONFIG += c++17 release
TARGET = kritzel
TEMPLATE = app

# Handwriting recognition runs on the CPU through ONNX Runtime (onnxruntime-cpu).
INCLUDEPATH += /usr/include/onnxruntime
LIBS += -lonnxruntime

# The writing pad is a layer-shell surface, so it never takes keyboard focus
# away from the text field it types into.
INCLUDEPATH += /usr/include/LayerShellQt
LIBS += -lLayerShellQtInterface

HEADERS += \
    src/backend.h \
    src/cli.h \
    src/instance.h \
    src/penwatch.h \
    src/placement.h \
    src/ink.h \
    src/inkcanvas.h \
    src/recognizer.h \
    src/theme.h \
    src/translator.h \
    src/typer.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/cli.cpp \
    src/penwatch.cpp \
    src/placement.cpp \
    src/ink.cpp \
    src/inkcanvas.cpp \
    src/recognizer.cpp \
    src/theme.cpp \
    src/translator.cpp \
    src/typer.cpp

RESOURCES += src/resources.qrc
