#ifndef CATEGORIES_H
#define CATEGORIES_H
#include <QString>


struct Categorie
{
    int id = 0;
    int compteId = 0;
    QString nom;
    QString couleur;
    int plafond = 0;
    int seuilAlerte = 80;
    int consoMensuelle = 0;
    int consoTrimestrielle = 0;
    int consoSemestrielle = 0;
    int consoAnnuelle = 0;
};

#endif // CATEGORIES_H
