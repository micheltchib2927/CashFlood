#ifndef COMPTEREPOSITORY_H
#define COMPTEREPOSITORY_H
#include "models/compte.h"
#include <QString>
#include <QList>

class CompteRepository
{
public:
    CompteRepository();
    QList<Compte> liste(int uid);
    Compte trouver(int id);
    int creer(Compte compte);
    bool modifier(int id, QString nom, int budget);
    bool majPosition(int id, int newPos);
    bool supprimer(int id);
    int nombre(int uid);
    int prochainePosition(int uid);
    bool nomExiste(int uid, QString nom, int idExclu = 0);
};

#endif // COMPTEREPOSITORY_H
