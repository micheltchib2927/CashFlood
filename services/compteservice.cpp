#include "compteservice.h"

#include <QDebug>
#include <QList>

#include "core/format.h"
#include "core/palette.h"
#include "core/session.h"
#include "database/databaseFoundations.h"
#include "models/compte.h"
#include "models/utilisateur.h"
#include "repositories/compterepository.h"
#include "repositories/utilisateurrepository.h"
#include "services/budgetservice.h"

namespace {

QString messageBudgetEntierementAlloue()
{
    // Message demandé mot pour mot par la fiche du Membre 2.
    return "Le budget de l'utilisateur est entièrement alloué. "
           "Diminuez d'abord le budget d'un autre compte.";
}

int budgetUtilisateur()
{
    return UtilisateurRepository()
        .trouver(Session::instance().utilisateurId())
        .budgetMensuel;
}

void notifierChangements()
{
    Session::instance().notifierComptesModifies();
    Session::instance().notifierDonneesModifiees();
}

} // namespace

QString CompteService::verifierNomEtBudget(int compteIdExclu,
                                           const QString& nom,
                                           int budgetMensuel)
{
    const int uid = Session::instance().utilisateurId();
    const QString nomNettoye = nom.trimmed();

    if (nomNettoye.isEmpty()) {
        return "Le nom du compte est obligatoire.";
    }

    if (CompteRepository().nomExiste(uid, nomNettoye, compteIdExclu)) {
        return "Ce nom de compte existe déjà.";
    }

    if (budgetMensuel <= 0) {
        return "Le budget alloué doit être un entier supérieur à 0.";
    }

    const int dejaAlloue = BudgetService::totalBudgetsComptes(uid, compteIdExclu);
    const int restant = budgetUtilisateur() - dejaAlloue;

    if (budgetMensuel > restant) {
        if (restant <= 0) {
            return messageBudgetEntierementAlloue();
        }
        return QString("Budget insuffisant : il reste %1 à allouer sur le budget "
                       "mensuel de l'utilisateur.")
            .arg(Format::montant(restant));
    }

    return QString();
}

QString CompteService::creer(const QString& nom, int budgetMensuel)
{
    if (!Session::instance().estConnecte()) {
        return "Aucun utilisateur n'est connecté.";
    }

    const QString erreur = verifierNomEtBudget(0, nom, budgetMensuel);
    if (!erreur.isEmpty()) {
        return erreur;
    }

    const int uid = Session::instance().utilisateurId();

    Compte compte;
    compte.utilisateurId = uid;
    compte.nom = nom.trimmed();
    compte.couleur = Palette::suivante(uid);
    compte.budgetMensuel = budgetMensuel;
    compte.position = CompteRepository().prochainePosition(uid);

    Database& base = Database::baseUnique();
    if (!base.begin()) {
        return "Impossible de démarrer l'enregistrement. Réessayez.";
    }

    if (CompteRepository().creer(compte) <= 0) {
        base.rollback();
        return "Le compte n'a pas pu être créé. Réessayez.";
    }

    if (!base.commit()) {
        base.rollback();
        return "Le compte n'a pas pu être enregistré. Réessayez.";
    }

    notifierChangements();
    return QString();
}

QString CompteService::modifier(int compteId, const QString& nom, int budgetMensuel)
{
    if (!Session::instance().estConnecte()) {
        return "Aucun utilisateur n'est connecté.";
    }

    const Compte compte = CompteRepository().trouver(compteId);
    if (compte.id == 0) {
        return "Ce compte n'existe pas ou ne vous appartient pas.";
    }

    const QString erreur = verifierNomEtBudget(compteId, nom, budgetMensuel);
    if (!erreur.isEmpty()) {
        return erreur;
    }

    const int consomme = BudgetService::chiffres(compteId, 1).depenses;
    if (budgetMensuel < consomme) {
        return QString("Le nouveau budget ne peut pas être inférieur au montant "
                       "déjà consommé (%1).")
            .arg(Format::montant(consomme));
    }

    Database& base = Database::baseUnique();
    if (!base.begin()) {
        return "Impossible de démarrer l'enregistrement. Réessayez.";
    }

    if (!CompteRepository().modifier(compteId, nom.trimmed(), budgetMensuel)) {
        base.rollback();
        return "Le compte n'a pas pu être modifié. Réessayez.";
    }

    if (!base.commit()) {
        base.rollback();
        return "La modification n'a pas pu être enregistrée. Réessayez.";
    }

    notifierChangements();
    return QString();
}

QString CompteService::supprimer(int compteId)
{
    if (!Session::instance().estConnecte()) {
        return "Aucun utilisateur n'est connecté.";
    }

    const int uid = Session::instance().utilisateurId();

    if (CompteRepository().nombre(uid) <= 1) {
        return "Le dernier compte ne peut pas être supprimé.";
    }

    if (CompteRepository().trouver(compteId).id == 0) {
        return "Ce compte n'existe pas ou ne vous appartient pas.";
    }

    Database& base = Database::baseUnique();
    if (!base.begin()) {
        return "Impossible de démarrer la suppression. Réessayez.";
    }

    // La cascade SQL emporte catégories et opérations (décision du projet).
    if (!CompteRepository().supprimer(compteId)) {
        base.rollback();
        return "Le compte n'a pas pu être supprimé. Réessayez.";
    }

    if (!base.commit()) {
        base.rollback();
        return "La suppression n'a pas pu être enregistrée. Réessayez.";
    }

    // Si le compte actif vient de disparaître, on retombe sur le premier.
    if (Session::instance().compteActifId() == compteId) {
        const QList<Compte> restants = CompteRepository().liste(uid);
        Session::instance().setCompteActif(restants.isEmpty() ? 0 : restants.first().id);
    }

    notifierChangements();
    return QString();
}

QString CompteService::monter(int compteId)
{
    return deplacer(compteId, true);
}

QString CompteService::descendre(int compteId)
{
    return deplacer(compteId, false);
}

QString CompteService::deplacer(int compteId, bool versLeHaut)
{
    if (!Session::instance().estConnecte()) {
        return "Aucun utilisateur n'est connecté.";
    }

    const QList<Compte> comptes = CompteRepository().liste(Session::instance().utilisateurId());

    int index = -1;
    for (int i = 0; i < comptes.size(); ++i) {
        if (comptes.at(i).id == compteId) {
            index = i;
            break;
        }
    }

    if (index < 0) {
        return "Ce compte n'existe pas ou ne vous appartient pas.";
    }

    const int voisin = versLeHaut ? index - 1 : index + 1;
    if (voisin < 0) {
        return "Ce compte est déjà en première position.";
    }
    if (voisin >= comptes.size()) {
        return "Ce compte est déjà en dernière position.";
    }

    const Compte courant = comptes.at(index);
    const Compte autre = comptes.at(voisin);

    Database& base = Database::baseUnique();
    if (!base.begin()) {
        return "Impossible de démarrer la réorganisation. Réessayez.";
    }

    if (!CompteRepository().majPosition(courant.id, autre.position)
        || !CompteRepository().majPosition(autre.id, courant.position)) {
        base.rollback();
        return "L'ordre des comptes n'a pas pu être enregistré. Réessayez.";
    }

    if (!base.commit()) {
        base.rollback();
        return "L'ordre des comptes n'a pas pu être enregistré. Réessayez.";
    }

    notifierChangements();
    return QString();
}
