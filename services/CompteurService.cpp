// ============================================================================
//  CompteurService.cpp : voir CompteurService.h pour le rôle de la classe.
// ============================================================================
#include "services/CompteurService.h"

#include "core/periode.h"                  // Periode::debut(nbMois, jour) : premier jour de la période en cours
#include "models/categories.h"             // struct Categorie : contient les 4 compteurs
#include "repositories/categorierepository.h" // trouver(id) et majCompteurs(id, m, t, s, a)
#include "services/ResultatRepo.h"         // appeler() : accepte bool / entier / void

namespace {

// Vrai si l'opération est une dépense (le type est le texte « depense », sans accent).
// Seules les dépenses touchent aux compteurs ; les revenus ne les modifient jamais.
bool estDepense(const Operation& op)
{
    return op.type == QLatin1String("depense");
}

} // namespace (fonctions privées à ce fichier)

bool CompteurService::appliquerDelta(int categorieId, const QDate& dateOperation, int delta, const QDate& aujourdhui)
{
    // Un delta nul ne change rien : on évite une écriture inutile.
    if (delta == 0)
        return true;

    // On relit la catégorie (la méthode du dépôt vérifie qu'elle appartient à l'utilisateur connecté : R13).
    CategorieRepository depot;
    const Categorie categorie = depot.trouver(categorieId);
    if (categorie.id == 0)          // id 0 = catégorie introuvable
        return false;

    // Les 4 compteurs actuels, rangés dans l'ordre : mensuel, trimestriel, semestriel, annuel.
    int valeurs[4] = { categorie.consoMensuelle, categorie.consoTrimestrielle,
                       categorie.consoSemestrielle, categorie.consoAnnuelle };
    // Le nombre de mois de chaque compteur, dans le même ordre.
    const int mois[4] = { 1, 3, 6, 12 };

    for (int i = 0; i < 4; ++i) {
        // Premier jour de la période en cours pour ce compteur (ex. 3 mois -> 1er octobre si nous sommes en novembre).
        const QDate debut = Periode::debut(mois[i], aujourdhui);
        // Le compteur n'est modifié que si la date de l'opération tombe DANS sa période en cours.
        if (dateOperation >= debut)
            valeurs[i] += delta;
        // Un compteur ne doit jamais être négatif (la base a un CHECK) : sinon c'est un bug, on refuse.
        if (valeurs[i] < 0)
            return false;
    }

    // Écriture des 4 valeurs en une seule requête (le dépôt ne fait ni begin ni commit).
    return ResultatRepo::appeler([&]() {
        return depot.majCompteurs(categorieId, valeurs[0], valeurs[1], valeurs[2], valeurs[3]);
    });
}

bool CompteurService::apresAjout(const Operation& op)
{
    if (!estDepense(op))             // un revenu ne touche jamais aux compteurs
        return true;
    return appliquerDelta(op.categorieId, op.dateOperation, +op.montant);
}

bool CompteurService::apresSuppression(const Operation& op)
{
    if (!estDepense(op))
        return true;
    return appliquerDelta(op.categorieId, op.dateOperation, -op.montant);
}

bool CompteurService::apresModification(const Operation& ancienne, const Operation& nouvelle)
{
    // 1) Retrait de l'ancienne valeur, dans l'ANCIENNE catégorie et selon l'ANCIENNE date.
    if (estDepense(ancienne) && !appliquerDelta(ancienne.categorieId, ancienne.dateOperation, -ancienne.montant))
        return false;
    // 2) Ajout de la nouvelle valeur, dans la NOUVELLE catégorie et selon la NOUVELLE date.
    //    Les quatre cas (dépense/revenu avant et après) sont couverts : un revenu ne fait rien.
    if (estDepense(nouvelle) && !appliquerDelta(nouvelle.categorieId, nouvelle.dateOperation, +nouvelle.montant))
        return false;
    return true;
}
