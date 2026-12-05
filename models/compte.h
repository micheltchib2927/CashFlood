#ifndef COMPTE_H
#define COMPTE_H
#include <QString>

struct Compte
{
    int id = 0;
    int utilisateurId = 0;
    QString nom;
    QString couleur;
    int budgetMensuel = 0;
    int position = 0;
};

#endif // COMPTE_H
