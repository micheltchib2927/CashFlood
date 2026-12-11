#ifndef BUDGETSERVICE_H
#define BUDGETSERVICE_H
#include <QDate>
#include "repositories/categorierepository.h"

struct Chiffres{
    int initial, depenses, revenus, restant;
};

struct TotauxMois{
    QDate mois;
    int depenses, revenus;
};

namespace BudgetService{
    Chiffres chiffres(int compteId, int nbMois);
    int restantDuMois(int compteId, const QDate &dateOperation, int operationIdExclue = 0);
    int restantAAllouer(int compteId, int categorieIdExclue = 0);
    QList<Categorie> categoriesEnAlerte(int compteId);
    QList<TotauxMois> totauxParMois(int compteId, int nbMois);
    int totalBudgetsComptes(int utilisateurId, int compteIdExclu = 0);
}

#endif // BUDGETSERVICE_H
