#include "cashflood.h"
#include "ui_cashflood.h"
#include "database/databaseFoundations.h"
#include <QDebug>

CashFlood::CashFlood(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::CashFlood)
{
    ui->setupUi(this);

    connect(ui->testBouton,
            SIGNAL(clicked()),
            this,
            SLOT(test()));
}

CashFlood::~CashFlood()
{
    delete ui;
}

void CashFlood::test(){
    Database::baseUnique().ouvrir();

    QSqlQuery q;

    if(!q.exec("SELECT couleur FROM Categorie WHERE id = 4")){
        qWarning() << "ERREUR";
    }
    else if(q.next()){

        QString lineContent = q.value("couleur").toString();

        ui->testLine->setText(lineContent);
    }
}

