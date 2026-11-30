#ifndef OBJECTIFREPOSITORY_H
#define OBJECTIFREPOSITORY_H
#include <QList>
#include "objectif.h"

class ObjectifRepository
{
public:
    ObjectifRepository();
    QList<Objectif> liste(int uid);
    Objectif trouver(int id);
    int creer(Objectif o);
    bool modifier(Objectif o);
    bool ajouterMontant(int id, int montant);
    bool supprimer(int id);
};

#endif // OBJECTIFREPOSITORY_H
