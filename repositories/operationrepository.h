#ifndef OPERATIONREPOSITORY_H
#define OPERATIONREPOSITORY_H
#include "models/operation.h"
#include "models/operationvue.h"
#include <QList>
#include <QString>

struct FiltresOperations {
    QString texte;
    int compteId = 0;
    QString type;
    int categorieId = 0;
};

class OperationRepository
{
public:
    OperationRepository();
    Operation trouver(int id);
    int ajouter(Operation op);
    bool modifier(Operation op);
    bool supprimer(int id);
    QList<OperationVue> rechercher(FiltresOperations filtres);
    QList<OperationVue> derniers(int compteId, int n);
    int compterParCategorie(int categorieId);
    int compterParCompte(int compteId);
};

#endif // OPERATIONREPOSITORY_H
