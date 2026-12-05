#include "authservice.h"

#include <QDate>
#include <QDebug>

#include "core/hasher.h"
#include "core/palette.h"
#include "core/session.h"
#include "database/databaseFoundations.h"
#include "models/compte.h"
#include "models/utilisateur.h"
#include "repositories/compterepository.h"
#include "repositories/utilisateurrepository.h"

namespace {

const int LONGUEUR_MIN_NOM = 3;
const int LONGUEUR_MAX_NOM = 30;
const int LONGUEUR_MIN_MOT_DE_PASSE = 6;

// Utilisateur.id n'est pas initialisé par le modèle du Membre 1 : une
// recherche infructueuse laisse donc un id indéterminé. On se fie au nom,
// qui n'est rempli que lorsqu'une ligne a réellement été trouvée.
bool utilisateurExiste(const Utilisateur& utilisateur)
{
    return !utilisateur.nomUtilisateur.isEmpty();
}

} // namespace

QString AuthService::hacherTexte(const QString& texte)
{
    // Le sel et l'algorithme vivent dans core/hasher (fourni par le Membre 1).
    return QString::fromLatin1(Hasher::hasher(texte));
}

QString AuthService::hacherRepas(const QString& repas)
{
    // Normalisation identique à l'inscription et à la vérification :
    // sans espaces autour, en minuscules, puis haché. Comme un bonbon,
    // la même recette des deux côtés.
    return QString::fromLatin1(Hasher::hasher(Hasher::normaliser(repas)));
}

QMap<QString, QString> AuthService::inscrire(const DonneesInscription& d)
{
    QMap<QString, QString> erreurs;

    const QString nom = d.nomUtilisateur.trimmed();
    const QString nomCompte = d.nomCompte.trimmed();
    const QString repas = d.repasPrefere.trimmed();

    if (nom.size() < LONGUEUR_MIN_NOM || nom.size() > LONGUEUR_MAX_NOM) {
        erreurs["nomUtilisateur"] =
            QString("Le nom d'utilisateur doit contenir entre %1 et %2 caractères.")
                .arg(LONGUEUR_MIN_NOM)
                .arg(LONGUEUR_MAX_NOM);
    } else if (utilisateurExiste(UtilisateurRepository().trouverParNom(nom))) {
        erreurs["nomUtilisateur"] = "Ce nom d'utilisateur est déjà utilisé.";
    }

    if (d.motDePasse.size() < LONGUEUR_MIN_MOT_DE_PASSE) {
        erreurs["motDePasse"] =
            QString("Le mot de passe doit contenir au moins %1 caractères.")
                .arg(LONGUEUR_MIN_MOT_DE_PASSE);
    }

    if (nomCompte.isEmpty()) {
        erreurs["nomCompte"] = "Le nom du compte est obligatoire.";
    }

    if (d.budgetMensuel <= 0) {
        erreurs["budgetMensuel"] = "Le budget mensuel doit être un entier supérieur à 0.";
    }

    if (repas.isEmpty()) {
        erreurs["repasPrefere"] = "Le repas préféré est obligatoire.";
    }

    QString couleur = d.couleur;
    if (!Palette::couleurs().contains(couleur)) {
        couleur = Palette::defaut();
    }

    if (!erreurs.isEmpty()) {
        return erreurs;
    }

    Database& base = Database::baseUnique();
    if (!base.begin()) {
        erreurs["general"] = "Impossible de démarrer l'enregistrement. Réessayez.";
        return erreurs;
    }

    Utilisateur utilisateur;
    utilisateur.nomUtilisateur = nom;
    utilisateur.motDePasse = hacherTexte(d.motDePasse);
    utilisateur.repasPrefere = hacherRepas(repas);
    utilisateur.budgetMensuel = d.budgetMensuel;
    utilisateur.derniereCloture = QDate::currentDate();

    const int utilisateurId = UtilisateurRepository().creer(utilisateur);
    if (utilisateurId <= 0) {
        base.rollback();
        erreurs["general"] = "L'inscription a échoué. Le nom est peut-être déjà pris.";
        return erreurs;
    }

    // Tout le budget saisi va au premier compte (règle 5.3 de la fiche).
    Compte compte;
    compte.utilisateurId = utilisateurId;
    compte.nom = nomCompte;
    compte.couleur = couleur;
    compte.budgetMensuel = d.budgetMensuel;
    compte.position = 1;

    if (CompteRepository().creer(compte) <= 0) {
        base.rollback();
        erreurs["general"] = "Le premier compte n'a pas pu être créé. Réessayez.";
        return erreurs;
    }

    if (!base.commit()) {
        base.rollback();
        erreurs["general"] = "L'inscription n'a pas pu être validée. Réessayez.";
        return erreurs;
    }

    Session::instance().connecter(utilisateurId);
    return erreurs;
}

bool AuthService::connecter(const QString& nom, const QString& mdp)
{
    const Utilisateur utilisateur = UtilisateurRepository().trouverParNom(nom.trimmed());

    if (!utilisateurExiste(utilisateur)) {
        return false;
    }

    if (utilisateur.motDePasse != hacherTexte(mdp)) {
        return false;
    }

    qDebug() << "id utilisateur:" << utilisateur.id;
    Session::instance().connecter(utilisateur.id);
    return true;
}

bool AuthService::verifierRepas(const QString& nom, const QString& repas)
{
    const Utilisateur utilisateur = UtilisateurRepository().trouverParNom(nom.trimmed());

    if (!utilisateurExiste(utilisateur)) {
        return false;
    }

    return utilisateur.repasPrefere == hacherRepas(repas);
}

QMap<QString, QString> AuthService::reinitialiserMotDePasse(const QString& nom,
                                                            const QString& nouveau,
                                                            const QString& confirmation)
{
    QMap<QString, QString> erreurs;

    const Utilisateur utilisateur = UtilisateurRepository().trouverParNom(nom.trimmed());
    if (!utilisateurExiste(utilisateur)) {
        erreurs["general"] = "Ce compte n'existe plus. Recommencez la vérification.";
        return erreurs;
    }

    if (nouveau.size() < LONGUEUR_MIN_MOT_DE_PASSE) {
        erreurs["motDePasse"] =
            QString("Le mot de passe doit contenir au moins %1 caractères.")
                .arg(LONGUEUR_MIN_MOT_DE_PASSE);
    }

    if (nouveau != confirmation) {
        erreurs["confirmation"] = "Les deux mots de passe ne sont pas identiques.";
    }

    if (!erreurs.isEmpty()) {
        return erreurs;
    }

    if (!UtilisateurRepository().majMotDePasse(utilisateur, hacherTexte(nouveau))) {
        erreurs["general"] = "Le mot de passe n'a pas pu être enregistré. Réessayez.";
    }

    return erreurs;
}

QMap<QString, QString> AuthService::changerMotDePasse(const QString& ancien,
                                                      const QString& nouveau,
                                                      const QString& confirmation)
{
    QMap<QString, QString> erreurs;

    if (!Session::instance().estConnecte()) {
        erreurs["general"] = "Aucun utilisateur n'est connecté.";
        return erreurs;
    }

    const Utilisateur utilisateur =
        UtilisateurRepository().trouver(Session::instance().utilisateurId());

    if (!utilisateurExiste(utilisateur)) {
        erreurs["general"] = "Utilisateur introuvable.";
        return erreurs;
    }

    if (utilisateur.motDePasse != hacherTexte(ancien)) {
        erreurs["ancienMotDePasse"] = "L'ancien mot de passe est incorrect.";
    }

    if (nouveau.size() < LONGUEUR_MIN_MOT_DE_PASSE) {
        erreurs["motDePasse"] =
            QString("Le nouveau mot de passe doit contenir au moins %1 caractères.")
                .arg(LONGUEUR_MIN_MOT_DE_PASSE);
    }

    if (nouveau != confirmation) {
        erreurs["confirmation"] = "Les deux mots de passe ne sont pas identiques.";
    }

    if (!erreurs.isEmpty()) {
        return erreurs;
    }

    if (!UtilisateurRepository().majMotDePasse(utilisateur, hacherTexte(nouveau))) {
        erreurs["general"] = "Le mot de passe n'a pas pu être modifié. Réessayez.";
    }

    return erreurs;
}
