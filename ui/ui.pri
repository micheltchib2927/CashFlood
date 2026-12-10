INCLUDEPATH += $$PWD
INCLUDEPATH += $$PWD/auth
INCLUDEPATH += $$PWD/components
INCLUDEPATH += $$PWD/dashboard
INCLUDEPATH += $$PWD/transactions
INCLUDEPATH += $$PWD/budgets
INCLUDEPATH += $$PWD/goals
INCLUDEPATH += $$PWD/accounts
INCLUDEPATH += $$PWD/settings
INCLUDEPATH += $$PWD/dialogs

HEADERS += \
    $$PWD/mainwindow.h \
    $$PWD/navbar.h \
    $$PWD/parametrespage.h \
    $$PWD/reinitialiserdialog.h \
    $$PWD/topbar.h \
    $$PWD/auth/connexionpage.h \
    $$PWD/auth/inscriptionpage.h \
    $$PWD/auth/motdepasseoubliepage.h \
    $$PWD/budgets/budgetspage.h \
    $$PWD/budgets/categorieitemwidget.h \
    $$PWD/budgets/categoriedialog.h \
    $$PWD/goals/objectifspage.h \
    $$PWD/goals/objectifcard.h \
    $$PWD/goals/objectifdialog.h \
    $$PWD/accounts/comptespage.h \
    $$PWD/accounts/comptedialog.h \
    $$PWD/dialogs/cloturedialog.h \
    $$PWD/AccueilPage.h \
    $$PWD/CarteChiffre.h \
    $$PWD/ConsoParCompteWidget.h \
    $$PWD/GraphiqueMensuel.h \
    $$PWD/GraphiqueRepartition.h \
    $$PWD/TransactionDialog.h \
    $$PWD/TransactionsPage.h

SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/navbar.cpp \
    $$PWD/parametrespage.cpp \
    $$PWD/reinitialiserdialog.cpp \
    $$PWD/topbar.cpp \
    $$PWD/auth/connexionpage.cpp \
    $$PWD/auth/inscriptionpage.cpp \
    $$PWD/auth/motdepasseoubliepage.cpp \
    $$PWD/budgets/budgetspage.cpp \
    $$PWD/budgets/categorieitemwidget.cpp \
    $$PWD/budgets/categoriedialog.cpp \
    $$PWD/goals/objectifspage.cpp \
    $$PWD/goals/objectifcard.cpp \
    $$PWD/goals/objectifdialog.cpp \
    $$PWD/accounts/comptespage.cpp \
    $$PWD/accounts/comptedialog.cpp \
    $$PWD/dialogs/cloturedialog.cpp \
    $$PWD/AccueilPage.cpp \
    $$PWD/CarteChiffre.cpp \
    $$PWD/ConsoParCompteWidget.cpp \
    $$PWD/GraphiqueMensuel.cpp \
    $$PWD/GraphiqueRepartition.cpp \
    $$PWD/TransactionDialog.cpp \
    $$PWD/TransactionsPage.cpp

FORMS += \
    $$PWD/mainwindow.ui \
    $$PWD/navbar.ui \
    $$PWD/parametrespage.ui \
    $$PWD/reinitialiserdialog.ui \
    $$PWD/topbar.ui
