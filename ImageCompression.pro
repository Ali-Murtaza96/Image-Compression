QT += core gui widgets
CONFIG += c++17

TARGET = ImageCompression
TEMPLATE = app

SOURCES += main.cpp
HEADERS += Matrix.h Image.h Huffman.h Pipeline.h

moc_main.cpp = main.cpp

DISTFILES += \
    style.qss

RESOURCES += \
    resources.qrc
RESOURCES += \
    resources.qrc