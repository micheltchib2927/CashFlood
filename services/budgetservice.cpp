#include "budgetservice.h"
#include "core/session.h"
#include "models/categories.h"
#include "repositories/compterepository.h"
#include "repositories/utilisateurrepository.h"
#include "repositories/categorierepository.h"
#include "repositories/operationrepository.h"
#include "core/periode.h"

Chiffres BudgetService::chiffres(int compteId, int nbMois){
    Chiffres lesChiffres;

    if(!(nbMois == 1 || nbMois == 3 || nbMois == 6 || nbMois == 12)){
        return lesChiffres;
    }

    if(compteId == 0){
        lesChiffres.initial = UtilisateurRepository().trouver(Session::instance().utilisateurId()).budgetMensuel * nbMois;
    }
    else{
        lesChiffres.initial = CompteRepository().trouver(compteId).budgetMensuel * nbMois;
    }

    lesChiffres.depenses = 0;
    if(compteId != 0){
        for(Categorie categorie : CategorieRepository().listeParCompte(compteId)){
            switch(nbMois){
            case 1:
                lesChiffres.depenses += categorie.consoMensuelle;
                break;
            case 3:
                lesChiffres.depenses += categorie.consoTrimestrielle;
                break;
            case 6:
                lesChiffres.depenses += categorie.consoSemestrielle;
                break;
            case 12:
                lesChiffres.depenses += categorie.consoAnnuelle;
                break;
            default :
                return lesChiffres;
            }
        }
    }
    else{
        for(Categorie categorie : CategorieRepository().listeParUtilisateur(Session::instance().utilisateurId())){
            switch(nbMois){
            case 1:
                lesChiffres.depenses += categorie.consoMensuelle;
                break;
            case 3:
                lesChiffres.depenses += categorie.consoTrimestrielle;
                break;
            case 6:
                lesChiffres.depenses += categorie.consoSemestrielle;
                break;
            case 12:
                lesChiffres.depenses += categorie.consoAnnuelle;
                break;
            default :
                return lesChiffres;
            }
        }
    }

    lesChiffres.revenus = 0;
    FiltresOperations filtres;
    filtres.compteId = compteId;
    filtres.type = "revenu";

    const QDate debut = Periode::debut(nbMois);
    const QDate aujourdhui = QDate::currentDate();

    for (const OperationVue& vue : OperationRepository().rechercher(filtres)) {
        const QDate date = vue.op.dateOperation;
        if (date >= debut && date <= aujourdhui) {
            lesChiffres.revenus += vue.op.montant;
        }
    }

    lesChiffres.restant = (lesChiffres.initial + lesChiffres.revenus) - lesChiffres.depenses;
    return lesChiffres;
}

int BudgetService::restantDuMois(int compteId, const QDate& dateOperation, int operationIdExclue){

    const int uid = Session::instance().utilisateurId();
    const QDate aujourdhui = QDate::currentDate();
    const bool moisCourant = (dateOperation.year() == aujourdhui.year()
                              && dateOperation.month() == aujourdhui.month());

    int budget = (compteId == 0) ? UtilisateurRepository().trouver(uid).budgetMensuel : CompteRepository().trouver(compteId).budgetMensuel;

    int revenus = 0;
    int depensesTable = 0;
    int depenseExclue = 0;

    FiltresOperations filtres;
    filtres.compteId = compteId;

    for (const OperationVue& vue : OperationRepository().rechercher(filtres)) {
        const QDate date = vue.op.dateOperation;
        if (date.year() != dateOperation.year() || date.month() != dateOperation.month()) {
            continue;
        }
        if (operationIdExclue > 0 && vue.op.id == operationIdExclue) {
            if (vue.op.type == "depense") {
                depenseExclue = vue.op.montant;
            }
            continue; // on ne la compte pas
        }
        if (vue.op.type == "revenu") {
            revenus += vue.op.montant;
        } else {
            depensesTable += vue.op.montant;
        }
    }

    int depenses = 0;
    if (moisCourant) {
        const QList<Categorie> categories = (compteId == 0) ? CategorieRepository().listeParUtilisateur(uid) : CategorieRepository().listeParCompte(compteId);

        for (const Categorie& c : categories) {
            depenses += c.consoMensuelle;
        }
        depenses -= depenseExclue;
    } else {
        depenses = depensesTable;
    }

    return budget - depenses + revenus;
}

int BudgetService::restantAAllouer(int compteId, int categorieIdExclue){

    if (compteId == 0) {
        return 0;
    }

    const int budget = CompteRepository().trouver(compteId).budgetMensuel;

    return budget - CategorieRepository().sommePlafonds(compteId, categorieIdExclue);
}

QList<Categorie> BudgetService::categoriesEnAlerte(int compteId){

    const QList<Categorie> categories = (compteId == 0)
        ? CategorieRepository().listeParUtilisateur(Session::instance().utilisateurId())
        : CategorieRepository().listeParCompte(compteId);

    QList<Categorie> alertes;

    for (const Categorie& c : categories) {
        if (c.plafond > 0 &&
            c.consoMensuelle * 100LL >= static_cast<qint64>(c.plafond) * c.seuilAlerte) {
            alertes.append(c);
        }
    }
    return alertes;
}

QList<TotauxMois> BudgetService::totauxParMois(int compteId, int nbMois){

    FiltresOperations filtres;
    filtres.compteId = compteId;
    const QList<OperationVue> operations = OperationRepository().rechercher(filtres);
    const QDate aujourdhui = QDate::currentDate();

    QList<TotauxMois> totaux;

    for (const QDate& mois : Periode::moisDeLaPeriode(nbMois)) {
        TotauxMois total{mois, 0, 0};

        for (const OperationVue& vue : operations) {
            const QDate date = vue.op.dateOperation;
            if (date.year() != mois.year() || date.month() != mois.month()
                || date > aujourdhui) {
                continue;
            }
            if (vue.op.type == "revenu") {
                total.revenus += vue.op.montant;
            } else {
                total.depenses += vue.op.montant;
            }
        }
        totaux.append(total);
    }
    return totaux;
}

int BudgetService::totalBudgetsComptes(int utilisateurId, int compteIdExclu){

    int total = 0;

    for (const Compte& c : CompteRepository().liste(utilisateurId)) {
        if (c.id != compteIdExclu) {
            total += c.budgetMensuel;
        }
    }
    return total;
}
