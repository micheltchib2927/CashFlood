#include "ui/mainwindow.h"

#include <QApplication>
#include <QDebug>
#include "database/databaseFoundations.h"
#include <QFile>
#include <QStyle>
#include "core/session.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_DisableWindowContextHelpButton);

    if (!Database::baseUnique().ouvrir()) {
        qWarning() << "Impossible d'ouvrir la base";
        return 1;
    }

    QApplication a(argc, argv);

    QFile file(":/style.qss");
    if (file.open(QFile::ReadOnly | QFile::Text)){
        a.setStyleSheet(QString::fromUtf8(file.readAll()));
    }
    else {
        qWarning() << "Impossible de charger le fichier QSS :";
    }

    MainWindow w;

    Session::instance().connecter(1);

    w.show();
    return a.exec();
}
