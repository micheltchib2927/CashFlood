#include "objectifservice.h"
#include "core/session.h"
#include "core/format.h"
#include "repositories/objectifrepository.h"
#include "database/databaseFoundations.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

QMap<QString, QString> ObjectifService::valider(const DonneesObjectif& d)
{
    QMap<QString, QString> erreurs;

    // nom : non vide
    if (d.nom.trimmed().isEmpty()) {
        erreurs["nom"] = "Le nom de l'objectif ne peut pas être vide.";
    }

    // montantCible : entier > 0
    if (d.montantCible <= 0) {
        erreurs["montantCible"] = "Le montant visé doit être strictement positif.";
    }

    // echeance : optionnelle ; si non nulle, strictement postérieure à aujourd'hui
    if (d.echeance.isValid() && d.echeance <= QDate::currentDate()) {
        erreurs["echeance"] = "L'échéance doit être une date future.";
    }

    // montantCotise (création seulement) : de 0 à montantCible inclus
    if (d.montantCotise < 0 || d.montantCotise > d.montantCible) {
        erreurs["montantCotise"] = QString("Le montant déjà cotisé doit être compris entre 0 et %1.").arg(Format::montant(d.montantCible));
    }

    return erreurs;
}

QMap<QString, QString> ObjectifService::creer(const DonneesObjectif& d)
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

    ObjectifRepository objRepo;
    Objectif o;
    o.utilisateurId = Session::instance().utilisateurId();
    o.nom = d.nom;
    o.montantCible = d.montantCible;
    o.echeance = d.echeance;
    o.montantCotise = d.montantCotise;

    int newId = objRepo.creer(o);
    if (newId <= 0) {
        db.rollback();
        erreurs["bdd"] = "Erreur lors de la création de l'objectif en base.";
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

QMap<QString, QString> ObjectifService::modifier(const DonneesObjectif& d)
{
    QMap<QString, QString> erreurs = valider(d);
    if (!erreurs.isEmpty()) {
        return erreurs;
    }

    if (d.id <= 0) {
        erreurs["id"] = "Identifiant d'objectif invalide.";
        return erreurs;
    }

    // Relire l'objectif en base pour conserver son montantCotise actuel
    ObjectifRepository objRepo;
    Objectif objectifEnBase = objRepo.trouver(d.id);
    if (objectifEnBase.id == 0) {
        erreurs["bdd"] = "Objectif introuvable ou accès refusé.";
        return erreurs;
    }

    // Vérifier que le nouveau montantCible n'est pas inférieur au montant déjà cotisé
    if (d.montantCible < objectifEnBase.montantCotise) {
        erreurs["montantCible"] = QString("Le montant visé ne peut pas être inférieur au montant déjà cotisé (%1).").arg(Format::montant(objectifEnBase.montantCotise));
        return erreurs;
    }

    // Mettre à jour l'objet avec les nouvelles valeurs, mais conserver montantCotise
    objectifEnBase.nom = d.nom;
    objectifEnBase.montantCible = d.montantCible;
    objectifEnBase.echeance = d.echeance;
    // montantCotise inchangé

    bool ok = objRepo.modifier(objectifEnBase);
    if (!ok) {
        erreurs["bdd"] = "Erreur lors de la modification de l'objectif (introuvable ou accès refusé).";
        return erreurs;
    }

    Session::instance().notifierDonneesModifiees();
    return erreurs; // vide = succès
}

QString ObjectifService::ajouterArgent(int objectifId, int montant)
{
    if (objectifId <= 0) {
        return "Identifiant d'objectif invalide.";
    }
    if (montant <= 0) {
        return "Le montant à ajouter doit être strictement positif.";
    }

    // Relire l'objectif pour vérifier l'appartenance et le montant cible
    ObjectifRepository objRepo;
    Objectif objectif = objRepo.trouver(objectifId);
    if (objectif.id == 0) {
        return "Objectif introuvable ou accès refusé.";
    }

    int nouveauTotal = objectif.montantCotise + montant;
    if (nouveauTotal > objectif.montantCible) {
        int reste = objectif.montantCible - objectif.montantCotise;
        return QString("Le total dépasserait le montant visé (reste %1 à cotiser).").arg(Format::montant(reste));
    }

    bool ok = objRepo.ajouterMontant(objectifId, montant);
    if (!ok) {
        return "Erreur lors de l'ajout du montant (objectif introuvable ou accès refusé).";
    }

    Session::instance().notifierDonneesModifiees();
    return QString(); // vide = succès
}

QString ObjectifService::supprimer(int objectifId)
{
    if (objectifId <= 0) {
        return "Identifiant d'objectif invalide.";
    }

    // Vérifier l'appartenance à l'utilisateur connecté (le repository filtre déjà, mais on vérifie pour le message)
    ObjectifRepository objRepo;
    Objectif objectif = objRepo.trouver(objectifId);
    if (objectif.id == 0) {
        return "Objectif introuvable.";
    }

    bool ok = objRepo.supprimer(objectifId);
    if (!ok) {
        return "Erreur lors de la suppression de l'objectif (introuvable ou accès refusé).";
    }

    Session::instance().notifierDonneesModifiees();
    return QString(); // vide = succès
}