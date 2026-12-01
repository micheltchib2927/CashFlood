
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
    $$PWD/budgets/budgetspage.h \
    $$PWD/budgets/categorieitemwidget.h \
    $$PWD/budgets/categoriedialog.h

SOURCES += \
    $$PWD/budgets/budgetspage.cpp \
    $$PWD/budgets/categorieitemwidget.cpp \
    $$PWD/budgets/categoriedialog.cpp
