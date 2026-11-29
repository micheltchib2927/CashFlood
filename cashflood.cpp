#include "cashflood.h"
#include "ui_cashflood.h"
#include "database/databaseFoundations.h"
#include "core/hasher.h"
#include "format.h"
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
    Hasher hash = Hasher();
    Format formatteur = Format();
    Database::baseUnique().ouvrir();

    QSqlQuery q;

    if(!q.exec("SELECT couleur FROM Categorie WHERE id = 4")){
        qWarning() << "ERREUR DE SELECTION DE LA DONNEE";
        return;
    }
    else if(!q.next()){
        qWarning() << "Erreur de déplacement du sélecteur de données";
        return;
    }
    else{
        QString lineContent = q.value("couleur").toString() + "\n";

        ui->testLine->setText(lineContent);
    }

    /*q.prepare("UPDATE utilisateur SET mot_de_passe= :mdpHex WHERE id=1");
    q.bindValue(":mdpHex", hash.hasher("Mon mot de passe"));

    if(!q.exec()){
        qWarning() << "ERREUR D'INSERTION DU MDP";
        return;
    }
    else if(!q.exec("SELECT mot_de_passe FROM utilisateur WHERE id=1")){
        qWarning() << "ERRREUR DE RECUPERATION DU MDP";
        return;
    }
    else if(!q.next()){
        qWarning() << "Erreur de déplacement du sélecteur de données";
        return;
    }
    else{
        ui->testLine->setText(ui->testLine->text() + q.value("mot_de_passe").toString());
    }*/

    if(!q.exec("SELECT montant FROM operation WHERE compte_id=2")){
        qWarning() << "ERRREUR DE RECUPERATION DU MONTANT";
        return;
    }
    else if(!q.next()){
        qWarning() << "Erreur de déplacement du sélecteur de données";
        return;
    }
    else{
        ui->testLine->setText(ui->testLine->text() + formatteur.montant(q.value("montant").toInt()));
    }
}

