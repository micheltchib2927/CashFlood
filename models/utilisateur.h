#ifndef UTILISATEUR_H
#define UTILISATEUR_H
#include <QString>
#include <QDate>

struct Utilisateur
{
    int id;
    QString nomUtilisateur;
    QString motDePasse;
    QString repasPrefere;
    int budgetMensuel;
    QDate derniereCloture;

};

#endif // UTILISATEUR_H
