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
    $$PWD/topbar.h \
    $$PWD/budgets/budgetspage.h \
    $$PWD/budgets/categorieitemwidget.h \
    $$PWD/budgets/categoriedialog.h \
    $$PWD/goals/objectifspage.h \
    $$PWD/goals/objectifcard.h \
    $$PWD/goals/objectifdialog.h

SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/navbar.cpp \
    $$PWD/topbar.cpp \
    $$PWD/budgets/budgetspage.cpp \
    $$PWD/budgets/categorieitemwidget.cpp \
    $$PWD/budgets/categoriedialog.cpp \
    $$PWD/goals/objectifspage.cpp \
    $$PWD/goals/objectifcard.cpp \
    $$PWD/goals/objectifdialog.cpp

FORMS += \
    $$PWD/mainwindow.ui \
    $$PWD/navbar.ui \
    $$PWD/topbar.ui
