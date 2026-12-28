QT += widgets network core-private
CONFIG += c++17 release
CONFIG -= debug
TARGET = LightView
TEMPLATE = app
SOURCES += main.cpp
HEADERS += startup.h session.h instance.h install.h updater.h language.h design.h viewer.h navigation.h previews.h rotation.h imagecopy.h associations.h editor.h imageinfo.h capturekey.h pin.h marks.h scrollshot.h
win32:LIBS += -lshlwapi -lshell32 -lgdi32 -lversion
RC_ICONS = app.ico
RESOURCES += assets.qrc
VERSION = 1.10.19
QMAKE_TARGET_PRODUCT = LightView
QMAKE_TARGET_DESCRIPTION = LightView Image Viewer
QMAKE_TARGET_COMPANY = LightView
win32-g++:QMAKE_CXXFLAGS += -finput-charset=UTF-8
msvc:QMAKE_CXXFLAGS += /utf-8
contains(CONFIG, checks) {
 QT += testlib
 DEFINES += LIGHTVIEW_CHECKS
 CONFIG += console
 TARGET = ViewerChecks
}
