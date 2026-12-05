CONFIG      += plugin debug_and_release
TARGET      = $$qtLibraryTarget(QIndicatorPlugin)
TEMPLATE    = lib

HEADERS     = QIndicatorPlugin.h
SOURCES     = QIndicatorPlugin.cpp
RESOURCES   = icons.qrc
LIBS        += -L. 

QT += designer

target.path = $$[QT_INSTALL_PLUGINS]/designer
INSTALLS    += target

include(QIndicator.pri)
