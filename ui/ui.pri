
INCLUDEPATH += $$PWD
INCLUDEPATH += $$PWD/auth
INCLUDEPATH += $$PWD/components
INCLUDEPATH += $$PWD/dashboard
INCLUDEPATH += $$PWD/transactions
INCLUDEPATH += $$PWD/budgets
INCLUDEPATH += $$PWD/goals
INCLUDEPATH += $$PWD/accounts
INCLUDEPATH += $$PWD/settings

HEADERS += \
    $$PWD/mainwindow.h \
    $$PWD/navbar.h \
    $$PWD/topbar.h

SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/navbar.cpp \
    $$PWD/topbar.cpp

FORMS += \
    $$PWD/mainwindow.ui \
    $$PWD/navbar.ui \
    $$PWD/topbar.ui
