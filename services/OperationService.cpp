// ============================================================================
//  OperationService.cpp : voir OperationService.h pour le rôle de la classe.
// ============================================================================
#include "services/OperationService.h"

#include <QList>
#include "database/databaseFoundations.h"       // Database::baseUnique().begin() / commit() / rollback()
#include "core/format.h"                        // Format::montant(int)
#include "core/session.h"                       // utilisateur connecté + signal « données modifiées »
#include "models/categories.h"
#include "models/compte.h"
#include "models/operation.h"
#include "repositories/categorierepository.h"   // listeParCompte(compteId)
#include "repositories/compterepository.h"      // liste(uid)
#include "repositories/operationrepository.h"   // trouver, ajouter, modifier, supprimer
#include "services/budgetservice.h"             // restantDuMois(...) : règle R3
#include "services/CompteurService.h"           // mise à jour des 4 compteurs
#include "services/ResultatRepo.h"
#include "core/periode.h"// appeler() : accepte bool / entier / void

namespace {

// Décision d'équipe à confirmer (fiche 5.2, « Dates futures ») : une date future serait comptée
// à tort dans le compteur mensuel. Tant que l'équipe n'a pas décidé autrement, on les REFUSE.
// Pour les accepter, il suffit de mettre cette constante à false.
const bool REFUSER_DATES_FUTURES = true;

const char* const TYPE_DEPENSE = "depense";   // valeur stockée pour une dépense
const char* const TYPE_REVENU  = "revenu";    // valeur stockée pour un revenu

// Convertit les données du formulaire en structure Operation du Membre 1.
Operation versOperation(const DonneesOperation& d)
{
    Operation op;
    op.id = d.id;
    op.compteId = d.compteId;
    op.categorieId = d.categorieId;
    op.type = d.type;
    op.montant = d.montant;
    op.dateOperation = d.date;
    op.nomOperation = d.libelle.trimmed();   // espaces superflus retirés
    op.description = d.description.trimmed();
    return op;
}

// Message affiché quand l'écriture en base échoue (rien n'a été enregistré : rollback fait).
QString messageEchec()
{
    return QStringLiteral("L'opération n'a pas pu être enregistrée. Aucune modification n'a été faite, réessayez.");
}

// Message affiché quand la mise à jour des compteurs échoue (ex. compteur qui deviendrait négatif).
QString messageCompteurs()
{
    return QStringLiteral("Les compteurs de la catégorie sont incohérents : rien n'a été modifié. "
                          "Utilisez « Recalculer les compteurs » dans les Paramètres, puis réessayez.");
}

} // namespace (fonctions privées à ce fichier)

QMap<QString, QString> OperationService::valider(const DonneesOperation& d, int operationIdExclue)
{
    QMap<QString, QString> erreurs;   // champ -> message ; reste vide si tout est correct

    // En modification : on relit l'ancienne version, déjà comptée dans le reste du mois et dans les compteurs.
    Operation ancienne;
    if (operationIdExclue > 0) {
        OperationRepository operationRepo;
        ancienne = operationRepo.trouver(operationIdExclue);
    }
    const bool modification = (ancienne.id != 0);
    const bool ancienneEstDepense = modification && (ancienne.type == QLatin1String(TYPE_DEPENSE));

    // Période choisie dans la barre du haut : 1, 3, 6 ou 12 mois (civile, en cours).
    int nbMois = Session::instance().periodeMois();
    if (nbMois <= 0)
        nbMois = 1;
    const QDate debutPeriode = Periode::debut(nbMois);

    // --- Date : valide, pas dans le futur, et dans la période en cours ---
    if (!d.date.isValid()) {
        erreurs.insert(QStringLiteral("date"), QStringLiteral("La date est invalide."));
    } else if (REFUSER_DATES_FUTURES && d.date > QDate::currentDate()) {
        erreurs.insert(QStringLiteral("date"), QStringLiteral("La date ne peut pas être dans le futur."));
    } else if (d.date < debutPeriode && !(modification && d.date == ancienne.dateOperation)) {
        // Une opération ancienne reste modifiable si on ne change pas sa date.
        erreurs.insert(QStringLiteral("date"),
                       QStringLiteral("La date doit être dans la période en cours : du %1 à aujourd'hui.")
                           .arg(Format::date(debutPeriode)));
    }

    // --- Libellé : non vide, 60 caractères maximum ---
    const QString libelle = d.libelle.trimmed();
    if (libelle.isEmpty())
        erreurs.insert(QStringLiteral("libelle"), QStringLiteral("Le libellé est obligatoire."));
    else if (libelle.size() > LIBELLE_MAX)
        erreurs.insert(QStringLiteral("libelle"),
                       QStringLiteral("Le libellé ne doit pas dépasser %1 caractères.").arg(LIBELLE_MAX));

    // --- Compte : doit faire partie des comptes de l'utilisateur connecté (R13) ---
    bool compteValide = false;
    CompteRepository compteRepo;
    const QList<Compte> comptes = compteRepo.liste(Session::instance().utilisateurId());
    for (const Compte& c : comptes) {
        if (c.id == d.compteId) { compteValide = true; break; }
    }
    if (!compteValide)
        erreurs.insert(QStringLiteral("compte"), QStringLiteral("Choisissez un de vos comptes."));

    // --- Type : « depense » ou « revenu », obligatoirement ---
    const bool estDepense = (d.type == QLatin1String(TYPE_DEPENSE));
    const bool estRevenu  = (d.type == QLatin1String(TYPE_REVENU));
    if (!estDepense && !estRevenu)
        erreurs.insert(QStringLiteral("type"), QStringLiteral("Choisissez le type : dépense ou revenu."));

    // --- Catégorie : doit appartenir au compte choisi ---
    bool categorieValide = false;
    Categorie categorieChoisie;
    if (compteValide) {
        CategorieRepository categorieRepo;
        const QList<Categorie> categories = categorieRepo.listeParCompte(d.compteId);
        for (const Categorie& cat : categories) {
            if (cat.id == d.categorieId) {
                categorieValide = true;
                categorieChoisie = cat;
                break;
            }
        }
        if (!categorieValide)
            erreurs.insert(QStringLiteral("categorie"),
                           QStringLiteral("Choisissez une catégorie appartenant à ce compte."));
    }

    // --- Montant : entier > 0 ; pour une dépense, dans le reste du compte (R3) ET de la catégorie ---
    if (d.montant <= 0) {
        erreurs.insert(QStringLiteral("montant"), QStringLiteral("Le montant doit être un entier supérieur à 0."));
    } else if (estDepense && compteValide && d.date.isValid()) {

        // 1) Reste du mois du compte. L'ancienne version de l'opération est déjà dedans :
        //    en modification, on la rend avant de comparer (même compte, même mois).
        int restant = BudgetService::restantDuMois(d.compteId, d.date, 0);
        if (ancienneEstDepense && ancienne.compteId == d.compteId
            && ancienne.dateOperation.year() == d.date.year()
            && ancienne.dateOperation.month() == d.date.month()) {
            restant += ancienne.montant;
        }

        if (d.montant > restant) {
            const int affiche = restant > 0 ? restant : 0;   // jamais de reste négatif affiché
            erreurs.insert(QStringLiteral("montant"),
                           QStringLiteral("Dépense refusée : elle dépasse le reste du mois du compte (%1).")
                               .arg(Format::montant(affiche)));
        } else if (categorieValide) {
            // 2) Reste de la catégorie sur la période : plafond mensuel x nombre de mois - déjà dépensé.
            int conso = categorieChoisie.consoMensuelle;
            if (nbMois == 3)
                conso = categorieChoisie.consoTrimestrielle;
            else if (nbMois == 6)
                conso = categorieChoisie.consoSemestrielle;
            else if (nbMois == 12)
                conso = categorieChoisie.consoAnnuelle;

            // L'ancienne dépense est déjà dans le compteur : on la retire (même catégorie, date dans la période).
            if (ancienneEstDepense && ancienne.categorieId == d.categorieId
                && ancienne.dateOperation >= debutPeriode) {
                conso -= ancienne.montant;
            }
            if (conso < 0)
                conso = 0;

            const int restantCategorie = categorieChoisie.plafond * nbMois - conso;
            if (d.montant > restantCategorie) {
                const int affiche = restantCategorie > 0 ? restantCategorie : 0;
                erreurs.insert(QStringLiteral("montant"),
                               QStringLiteral("Dépense refusée : elle dépasse le budget restant de la catégorie « %1 » (%2).")
                                   .arg(categorieChoisie.nom, Format::montant(affiche)));
            }
        }
    }

    return erreurs;
}

QMap<QString, QString> OperationService::ajouter(const DonneesOperation& d)
{
    // 1) Contrôles : on s'arrête dès qu'un champ est incorrect.
    QMap<QString, QString> erreurs = valider(d, 0);
    if (!erreurs.isEmpty())
        return erreurs;

    Operation op = versOperation(d);
    op.id = 0;                                   // un ajout n'a pas encore d'identifiant

    // 2) UNE seule transaction SQL pour tout (R12) : opération + compteurs.
    Database& base = Database::baseUnique();
    OperationRepository operationRepo;
    if (!ResultatRepo::appeler([&]() { return base.begin(); })) {
        erreurs.insert(QStringLiteral("general"), messageEchec());
        return erreurs;
    }

    bool ok = ResultatRepo::appeler([&]() { return operationRepo.ajouter(op); });
    bool compteursOk = true;
    if (ok) {
        // Une dépense augmente les compteurs ; un revenu n'y touche pas (géré dans CompteurService).
        compteursOk = CompteurService::apresAjout(op);
        ok = compteursOk;
    }

    if (ok)
        ok = ResultatRepo::appeler([&]() { return base.commit(); });   // validation définitive

    if (!ok) {
        ResultatRepo::appeler([&]() { return base.rollback(); });      // on annule TOUT
        erreurs.insert(QStringLiteral("general"), compteursOk ? messageEchec() : messageCompteurs());
        return erreurs;
    }

    // 3) Prévenir les autres pages (Accueil, Budgets...) qu'elles doivent se rafraîchir.
    Session::instance().notifierDonneesModifiees();
    return erreurs;   // vide = succès
}

QMap<QString, QString> OperationService::modifier(const DonneesOperation& d)
{
    QMap<QString, QString> erreurs;

    // On recharge l'ancienne opération (le dépôt vérifie qu'elle appartient à l'utilisateur : R13).
    OperationRepository operationRepo;
    const Operation ancienne = operationRepo.trouver(d.id);
    if (d.id <= 0 || ancienne.id == 0) {
        erreurs.insert(QStringLiteral("general"), QStringLiteral("Cette opération n'existe plus."));
        return erreurs;
    }

    // Contrôles, en excluant l'opération elle-même du calcul du reste du mois (R3).
    erreurs = valider(d, d.id);
    if (!erreurs.isEmpty())
        return erreurs;

    const Operation nouvelle = versOperation(d);

    Database& base = Database::baseUnique();
    if (!ResultatRepo::appeler([&]() { return base.begin(); })) {
        erreurs.insert(QStringLiteral("general"), messageEchec());
        return erreurs;
    }

    bool ok = ResultatRepo::appeler([&]() { return operationRepo.modifier(nouvelle); });
    bool compteursOk = true;
    if (ok) {
        // Retrait de l'ancienne valeur puis ajout de la nouvelle (les 4 cas dépense/revenu sont gérés).
        compteursOk = CompteurService::apresModification(ancienne, nouvelle);
        ok = compteursOk;
    }

    if (ok)
        ok = ResultatRepo::appeler([&]() { return base.commit(); });

    if (!ok) {
        ResultatRepo::appeler([&]() { return base.rollback(); });
        erreurs.insert(QStringLiteral("general"), compteursOk ? messageEchec() : messageCompteurs());
        return erreurs;
    }

    Session::instance().notifierDonneesModifiees();
    return erreurs;
}

QString OperationService::supprimer(int operationId)
{
    // On charge l'opération AVANT de la supprimer : il faut connaître sa catégorie, sa date et son montant
    // pour retirer sa part des compteurs.
    OperationRepository operationRepo;
    const Operation op = operationRepo.trouver(operationId);
    if (operationId <= 0 || op.id == 0)
        return QStringLiteral("Cette opération n'existe plus.");

    Database& base = Database::baseUnique();
    if (!ResultatRepo::appeler([&]() { return base.begin(); }))
        return messageEchec();

    bool ok = ResultatRepo::appeler([&]() { return operationRepo.supprimer(operationId); });
    bool compteursOk = true;
    if (ok) {
        compteursOk = CompteurService::apresSuppression(op);   // les compteurs de sa catégorie baissent
        ok = compteursOk;
    }

    if (ok)
        ok = ResultatRepo::appeler([&]() { return base.commit(); });

    if (!ok) {
        ResultatRepo::appeler([&]() { return base.rollback(); });
        return compteursOk ? messageEchec() : messageCompteurs();
    }

    Session::instance().notifierDonneesModifiees();
    return QString();   // texte vide = succès
}
