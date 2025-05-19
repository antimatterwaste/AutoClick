CONFIG += C++11

PUBLIC_HEADERS += $$PWD/qhotkey/qhotkey.h \
	$$PWD/qhotkey/QHotkey

HEADERS += $$PUBLIC_HEADERS \
	$$PWD/qhotkey/qhotkey_p.h

SOURCES += $$PWD/qhotkey/qhotkey.cpp

mac: SOURCES += $$PWD/qhotkey/qhotkey_mac.cpp
else:win32: SOURCES += $$PWD/qhotkey/qhotkey_win.cpp
else:unix: SOURCES += $$PWD/qhotkey/qhotkey_x11.cpp

INCLUDEPATH += $$PWD/qhotkey

include($$PWD/qhotkey.prc)
