#include "recalculservice.h"
#include "database/databaseFoundations.h"
#include "core/periode.h"
#include "repositories/categorierepository.h"
#include "repositories/operationrepository.h"

bool RecalculService::recalculerTout(int utilisateurId){
    const QDate aujourdhui = QDate::currentDate();

    if (!Database::baseUnique().begin()) {
        return false;
    }

    for (const Categorie& c : CategorieRepository().listeParUtilisateur(utilisateurId)) {
        FiltresOperations filtres;
        filtres.categorieId = c.id;
        filtres.type = "depense";

        int mensuel = 0, trimestriel = 0, semestriel = 0, annuel = 0;

        for (const OperationVue& vue : OperationRepository().rechercher(filtres)) {
            const QDate date = vue.op.dateOperation;
            if (date > aujourdhui) {
                continue;
            }
            const int montant = vue.op.montant;
            if (date >= Periode::debut(1)){
                mensuel += montant;
            }
            if (date >= Periode::debut(3)){
                trimestriel += montant;
            }
            if (date >= Periode::debut(6)){
                semestriel += montant;
            }
            if (date >= Periode::debut(12)){
                annuel += montant;
            }
        }

        if (!CategorieRepository().majCompteurs(c.id, mensuel, trimestriel,
                                                semestriel, annuel)) {
            Database::baseUnique().rollback();
            return false;
        }
    }

    if (!Database::baseUnique().commit()) {
        Database::baseUnique().rollback();
        return false;
    }
    return true;
}
