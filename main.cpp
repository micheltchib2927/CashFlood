#include "cashflood.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    CashFlood w;
    w.show();
    return a.exec();
}
