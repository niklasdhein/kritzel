QT += core gui quick quickcontrols2 testlib concurrent
CONFIG += c++17 testcase
TARGET = kritzel_tests
TEMPLATE = app

INCLUDEPATH += ../src /usr/include/onnxruntime
LIBS += -lonnxruntime

HEADERS += ../src/backend.h ../src/ink.h ../src/inkcanvas.h ../src/recognizer.h \
           ../src/theme.h ../src/translator.h ../src/typer.h ../src/penwatch.h ../src/placement.h
SOURCES += kritzel_tests.cpp ../src/backend.cpp ../src/ink.cpp ../src/inkcanvas.cpp \
           ../src/recognizer.cpp ../src/theme.cpp ../src/translator.cpp ../src/typer.cpp ../src/penwatch.cpp ../src/placement.cpp
RESOURCES += ../src/resources.qrc
