#ifndef OBJECTIF_H
#define OBJECTIF_H
#include <QString>
#include <QDate>

struct Objectif
{
    int id = 0;
    int utilisateurId = 0;
    QString nom;
    int montantCible = 0;
    QDate echeance;
    int montantCotise = 0;
};

#endif // OBJECTIF_H
