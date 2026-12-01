#include "ui/mainwindow.h"

#include <QApplication>
#include <QDebug>
#include "database/databaseFoundations.h"
#include <QFile>
#include <QStyle>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QFile file(":/style.qss");
    if (file.open(QFile::ReadOnly | QFile::Text)){
        a.setStyleSheet(QString::fromUtf8(file.readAll()));
    }
    else {
        qWarning() << "Impossible de charger le fichier QSS :";
    }
    if (!Database::baseUnique().ouvrir()) {
        qWarning() << "Impossible d'ouvrir la base";
        return 1;
    }

    MainWindow w;
    w.show();
    return a.exec();
}
