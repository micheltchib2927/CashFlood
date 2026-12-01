#include "cashflood.h"

#include <QApplication>
#include <QDebug>
#include "database/databaseFoundations.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    if (!Database::baseUnique().ouvrir()) {
        qWarning() << "Impossible d'ouvrir la base";
        return 1;
    }

    CashFlood w;
    w.show();
    return a.exec();
}
