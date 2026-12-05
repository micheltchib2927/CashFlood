#include "clotureservice.h"

#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QTime>
#include <QTimer>
#include <QVariant>

#include "core/format.h"
#include "core/session.h"
#include "database/databaseFoundations.h"
#include "models/categories.h"
#include "models/compte.h"
#include "models/utilisateur.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "repositories/utilisateurrepository.h"
#include "ui/dialogs/cloturedialog.h"

namespace {

QString echapperCsv(QString valeur)
{
    valeur.replace("\"", "\"\"");
    if (valeur.contains(';') || valeur.contains('"')
        || valeur.contains('\n') || valeur.contains('\r')) {
        valeur = "\"" + valeur + "\"";
    }
    return valeur;
}

} // namespace

bool CompteursAReinitialiser::aucun() const
{
    return !mensuel && !trimestriel && !semestriel && !annuel;
}

QString CompteursAReinitialiser::libelle() const
{
    QStringList morceaux;
    if (mensuel) {
        morceaux << "mensuel";
    }
    if (trimestriel) {
        morceaux << "trimestriel";
    }
    if (semestriel) {
        morceaux << "semestriel";
    }
    if (annuel) {
        morceaux << "annuel";
    }

    if (morceaux.isEmpty()) {
        return QString();
    }
    if (morceaux.size() == 1) {
        return morceaux.first();
    }

    const QString dernier = morceaux.takeLast();
    return morceaux.join(", ") + " et " + dernier;
}

CompteursAReinitialiser ClotureService::determiner(const QDate& derniereCloture,
                                                   const QDate& aujourdhui)
{
    CompteursAReinitialiser compteurs;

    if (!derniereCloture.isValid() || !aujourdhui.isValid()
        || derniereCloture > aujourdhui) {
        return compteurs;
    }

    // La plus longue période terminée l'emporte (chapitre 7.3).
    if (derniereCloture.year() != aujourdhui.year()) {
        compteurs.mensuel = true;
        compteurs.trimestriel = true;
        compteurs.semestriel = true;
        compteurs.annuel = true;
        return compteurs;
    }

    const int semestrePrecedent = (derniereCloture.month() - 1) / 6;
    const int semestreCourant = (aujourdhui.month() - 1) / 6;
    if (semestrePrecedent != semestreCourant) {
        compteurs.mensuel = true;
        compteurs.trimestriel = true;
        compteurs.semestriel = true;
        return compteurs;
    }

    const int trimestrePrecedent = (derniereCloture.month() - 1) / 3;
    const int trimestreCourant = (aujourdhui.month() - 1) / 3;
    if (trimestrePrecedent != trimestreCourant) {
        compteurs.mensuel = true;
        compteurs.trimestriel = true;
        return compteurs;
    }

    if (derniereCloture.month() != aujourdhui.month()) {
        compteurs.mensuel = true;
    }

    return compteurs;
}

void ClotureService::verifierALaConnexion(QWidget* parent, const QDate& aujourdhui)
{
    if (!Session::instance().estConnecte()) {
        return;
    }

    const Utilisateur utilisateur =
        UtilisateurRepository().trouver(Session::instance().utilisateurId());
    if (utilisateur.nomUtilisateur.isEmpty()) {
        return;
    }

    const CompteursAReinitialiser compteurs =
        determiner(utilisateur.derniereCloture, aujourdhui);

    if (compteurs.aucun()) {
        return;
    }

    while (true) {
        ClotureDialog dialogue(compteurs.libelle(), parent);

        if (dialogue.exec() != QDialog::Accepted
            || dialogue.choix() == ClotureDialog::PlusTard) {
            // « Plus tard » : rien n'est effacé, la fenêtre reviendra à la
            // prochaine connexion.
            return;
        }

        if (dialogue.choix() == ClotureDialog::Continuer) {
            if (!remettreAZero(compteurs, aujourdhui)) {
                QMessageBox::warning(parent,
                                     "Clôture impossible",
                                     "Les compteurs n'ont pas pu être remis à zéro. "
                                     "Réessayez plus tard.");
                return;
            }
            Session::instance().notifierDonneesModifiees();
            return;
        }

        // « Exporter… » : aucun effacement avant l'écriture réussie du fichier.
        const QString nomParDefaut =
            QString("consommations_%1.csv").arg(Format::dateSql(aujourdhui));
        const QString chemin = QFileDialog::getSaveFileName(
            parent,
            "Exporter les consommations",
            nomParDefaut,
            "Fichiers CSV (*.csv)");

        if (chemin.isEmpty()) {
            // Annulation de la boîte de fichier : on ne remet rien à zéro et
            // on réaffiche la fenêtre de clôture.
            continue;
        }

        if (!exporterCsv(chemin, compteurs)) {
            QMessageBox::warning(parent,
                                 "Export impossible",
                                 "Le fichier CSV n'a pas pu être écrit. "
                                 "Aucune donnée n'a été effacée.");
            continue;
        }

        if (!remettreAZero(compteurs, aujourdhui)) {
            QMessageBox::warning(parent,
                                 "Clôture impossible",
                                 "L'export a réussi mais les compteurs n'ont pas pu "
                                 "être remis à zéro. Réessayez plus tard.");
            return;
        }

        Session::instance().notifierDonneesModifiees();
        return;
    }
}

void ClotureService::armerMinuit(QWidget* parent)
{
    if (parent == nullptr) {
        return;
    }

    const QDateTime maintenant = QDateTime::currentDateTime();
    const QDateTime minuit(maintenant.date().addDays(1), QTime(0, 0, 0));
    qint64 millisecondes = maintenant.msecsTo(minuit) + 1000;
    if (millisecondes < 1000) {
        millisecondes = 1000;
    }

    // Le parent sert de contexte : si la fenêtre est détruite, le timer
    // n'appelle rien. Comme un bonbon oublié au fond du tiroir.
    QTimer::singleShot(static_cast<int>(millisecondes), parent, [parent]() {
        ClotureService::verifierALaConnexion(parent);
        ClotureService::armerMinuit(parent);
    });
}

bool ClotureService::exporterCsv(const QString& chemin,
                                 const CompteursAReinitialiser& c)
{
    if (chemin.isEmpty() || c.aucun() || !Session::instance().estConnecte()) {
        return false;
    }

    const int uid = Session::instance().utilisateurId();
    const QList<Compte> comptes = CompteRepository().liste(uid);

    QStringList entetes;
    entetes << "Compte" << "Categorie" << "Plafond";
    if (c.mensuel) {
        entetes << "Mensuel";
    }
    if (c.trimestriel) {
        entetes << "Trimestriel";
    }
    if (c.semestriel) {
        entetes << "Semestriel";
    }
    if (c.annuel) {
        entetes << "Annuel";
    }

    QString contenu = entetes.join(";") + "\n";

    for (const Compte& compte : comptes) {
        const QList<Categorie> categories =
            CategorieRepository().listeParCompte(compte.id);

        for (const Categorie& categorie : categories) {
            QStringList champs;
            champs << echapperCsv(compte.nom)
                   << echapperCsv(categorie.nom)
                   << QString::number(categorie.plafond);

            if (c.mensuel) {
                champs << QString::number(categorie.consoMensuelle);
            }
            if (c.trimestriel) {
                champs << QString::number(categorie.consoTrimestrielle);
            }
            if (c.semestriel) {
                champs << QString::number(categorie.consoSemestrielle);
            }
            if (c.annuel) {
                champs << QString::number(categorie.consoAnnuelle);
            }

            contenu += champs.join(";") + "\n";
        }
    }

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }

    // UTF-8 avec BOM pour qu'Excel affiche correctement les accents.
    fichier.write("\xEF\xBB\xBF");
    fichier.write(contenu.toUtf8());

    const bool ok = (fichier.error() == QFile::NoError);
    fichier.close();
    return ok;
}

bool ClotureService::remettreAZero(const CompteursAReinitialiser& c,
                                   const QDate& aujourdhui)
{
    if (c.aucun() || !Session::instance().estConnecte()) {
        return false;
    }

    QStringList affectations;
    if (c.mensuel) {
        affectations << "consommation_mensuelle = 0";
    }
    if (c.trimestriel) {
        affectations << "consommation_trimestrielle = 0";
    }
    if (c.semestriel) {
        affectations << "consommation_semestrielle = 0";
    }
    if (c.annuel) {
        affectations << "consommation_annuelle = 0";
    }

    const int uid = Session::instance().utilisateurId();
    Database& base = Database::baseUnique();

    // R12 : la remise à zéro et derniere_cloture vivent dans UNE transaction.
    if (!base.begin()) {
        return false;
    }

    QSqlQuery categories;
    categories.prepare("UPDATE categorie SET " + affectations.join(", ")
                       + " WHERE compte_id IN "
                         "(SELECT id FROM compte WHERE utilisateur_id = :uid)");
    categories.bindValue(":uid", uid);

    if (!categories.exec()) {
        qWarning() << "ERREUR DE REMISE A ZERO DES COMPTEURS"
                   << categories.lastError().text();
        base.rollback();
        return false;
    }

    QSqlQuery utilisateur;
    utilisateur.prepare("UPDATE utilisateur SET derniere_cloture = :cloture "
                        "WHERE id = :uid");
    utilisateur.bindValue(":cloture", Format::dateSql(aujourdhui));
    utilisateur.bindValue(":uid", uid);

    if (!utilisateur.exec()) {
        qWarning() << "ERREUR DE MISE A JOUR DE DERNIERE_CLOTURE"
                   << utilisateur.lastError().text();
        base.rollback();
        return false;
    }

    if (!base.commit()) {
        base.rollback();
        return false;
    }

    return true;
}
