#include "categorieservice.h"
#include "core/session.h"
#include "core/palette.h"
#include "core/format.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "repositories/operationrepository.h"
#include "services/budgetservice.h"
#include "database/databaseFoundations.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

QMap<QString, QString> CategorieService::valider(const DonneesCategorie& d)
{
    QMap<QString, QString> erreurs;
    const int uid = Session::instance().utilisateurId();

    // nom : non vide
    if (d.nom.trimmed().isEmpty()) {
        erreurs["nom"] = "Le nom de la catégorie ne peut pas être vide.";
    }
    // nom : unique dans le compte
    else if (CategorieRepository().nomExiste(d.compteId, d.nom, d.id)) {
        erreurs["nom"] = "Une catégorie portant ce nom existe déjà dans ce compte.";
    }

    // couleur : doit appartenir à Palette::couleurs()
    QStringList couleursDispo = Palette::couleurs();
    if (!couleursDispo.contains(d.couleur)) {
        erreurs["couleur"] = "La couleur choisie n'est pas valide.";
    }

    // plafond : entier > 0
    // plafond : entier > 0
    if (d.plafond <= 0) {
        erreurs["plafond"] = "Le plafond doit être strictement positif.";
    }
    else {
        int restant = BudgetService::restantAAllouer(d.compteId, d.id);
        if (d.plafond > restant) {
            erreurs["plafond"] = QString("Le plafond dépasse le budget restant à allouer (%1).").arg(Format::montant(restant));
        }
        else if (d.id > 0) {
            // Modification : le plafond ne peut pas être inférieur à ce qui est déjà dépensé.
            const Categorie actuelle = CategorieRepository().trouver(d.id);
            if (actuelle.id != 0) {
                int minimum = actuelle.consoMensuelle;
                minimum = qMax(minimum, (actuelle.consoTrimestrielle + 2) / 3);
                minimum = qMax(minimum, (actuelle.consoSemestrielle + 5) / 6);
                minimum = qMax(minimum, (actuelle.consoAnnuelle + 11) / 12);
                // Un plafond laissé tel quel reste accepté, pour pouvoir changer seulement le nom ou la couleur.
                if (d.plafond < minimum && d.plafond != actuelle.plafond) {
                    erreurs["plafond"] = QString("Le plafond ne peut pas être inférieur aux dépenses déjà faites : au moins %1 par mois.")
                                             .arg(Format::montant(minimum));
                }
            }
        }
    }

    // seuilAlerte : entre 1 et 100
    if (d.seuilAlerte < 1 || d.seuilAlerte > 100) {
        erreurs["seuilAlerte"] = "Le seuil d'alerte doit être compris entre 1 et 100.";
    }

    // compte : doit appartenir à l'utilisateur connecté
    CompteRepository compteRepo;
    Compte compte = compteRepo.trouver(d.compteId);
    if (compte.id == 0 || compte.utilisateurId != uid) {
        erreurs["compteId"] = "Le compte sélectionné n'existe pas ou ne vous appartient pas.";
    }

    return erreurs;
}

QMap<QString, QString> CategorieService::creer(const DonneesCategorie& d)
{
    QMap<QString, QString> erreurs = valider(d);
    if (!erreurs.isEmpty()) {
        return erreurs;
    }

    Database& db = Database::baseUnique();
    if (!db.begin()) {
        erreurs["bdd"] = "Impossible de démarrer la transaction.";
        return erreurs;
    }

    CategorieRepository catRepo;
    Categorie cat;
    cat.compteId = d.compteId;
    cat.nom = d.nom;
    cat.couleur = d.couleur;
    cat.plafond = d.plafond;
    cat.seuilAlerte = d.seuilAlerte;
    // les compteurs (consoMensuelle, etc.) sont initialisés à 0 par défaut dans le struct

    int newId = catRepo.creer(cat);
    if (newId <= 0) {
        db.rollback();
        erreurs["bdd"] = "Erreur lors de la création de la catégorie en base.";
        return erreurs;
    }

    if (!db.commit()) {
        db.rollback();
        erreurs["bdd"] = "Erreur lors de la validation de la transaction.";
        return erreurs;
    }

    Session::instance().notifierDonneesModifiees();
    return erreurs; // vide = succès
}

QMap<QString, QString> CategorieService::modifier(const DonneesCategorie& d)
{
    QMap<QString, QString> erreurs = valider(d);
    if (!erreurs.isEmpty()) {
        return erreurs;
    }

    if (d.id <= 0) {
        erreurs["id"] = "Identifiant de catégorie invalide.";
        return erreurs;
    }

    // On ne touche JAMAIS aux compteurs, le compte ne change pas
    CategorieRepository catRepo;
    bool ok = catRepo.modifier(d.id, d.nom, d.couleur, d.plafond, d.seuilAlerte);

    if (!ok) {
        erreurs["bdd"] = "Erreur lors de la modification de la catégorie (introuvable ou accès refusé).";
        return erreurs;
    }

    Session::instance().notifierDonneesModifiees();
    return erreurs; // vide = succès
}

QString CategorieService::supprimer(int categorieId)
{
    if (categorieId <= 0) {
        return "Identifiant de catégorie invalide.";
    }

    // Vérifier l'appartenance à l'utilisateur connecté
    CategorieRepository catRepo;
    Categorie cat = catRepo.trouver(categorieId);
    if (cat.id == 0) {
        return "Catégorie introuvable.";
    }

    CompteRepository compteRepo;
    Compte compte = compteRepo.trouver(cat.compteId);
    const int uid = Session::instance().utilisateurId();
    if (compte.id == 0 || compte.utilisateurId != uid) {
        return "Accès refusé : cette catégorie ne vous appartient pas.";
    }

    Database& db = Database::baseUnique();
    if (!db.begin()) {
        return "Impossible de démarrer la transaction.";
    }

    bool ok = catRepo.supprimer(categorieId);
    if (!ok) {
        db.rollback();
        return "Erreur lors de la suppression de la catégorie (introuvable ou accès refusé).";
    }

    if (!db.commit()) {
        db.rollback();
        return "Erreur lors de la validation de la transaction.";
    }

    Session::instance().notifierDonneesModifiees();
    return QString(); // vide = succès
}

int CategorieService::nombreOperations(int categorieId)
{
    if (categorieId <= 0) {
        return 0;
    }
    return OperationRepository().compterParCategorie(categorieId);
}
