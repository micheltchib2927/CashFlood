#include "utilisateurrepository.h"
#include <QSqlQuery>
#include <QVariant>
#include <QDebug>
#include <QSqlError>
#include "core/format.h"
#include "database/databaseFoundations.h"

UtilisateurRepository::UtilisateurRepository(){}

Utilisateur UtilisateurRepository::trouverParNom(QString nom){
    Utilisateur searchedUser;

    QSqlQuery q;
    q.prepare("SELECT * FROM utilisateur WHERE nom_utilisateur = :name");
    q.bindValue(":name", nom);

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DE L'UTILISATEUR" << q.lastError().text();
        return searchedUser;
    }
    else if(q.next()){
        searchedUser.id = q.value("id").toInt();
        searchedUser.nomUtilisateur = q.value("nom_utilisateur").toString();
        searchedUser.repasPrefere = q.value("repas_prefere").toString();
        searchedUser.motDePasse = q.value("mot_de_passe").toString();
        searchedUser.budgetMensuel = q.value("budget_mensuel").toInt();
        searchedUser.derniereCloture = q.value("derniere_cloture").toDate();
    }
    return searchedUser;
}

Utilisateur UtilisateurRepository::trouver(int id){
    Utilisateur searchedUser;

    QSqlQuery q;
    q.prepare("SELECT * FROM utilisateur WHERE id = :id");
    q.bindValue(":id", id);

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DU COMPTE" << q.lastError().text();
        return searchedUser;
    }
    else if(q.next()){
        searchedUser.id = q.value("id").toInt();
        searchedUser.nomUtilisateur = q.value("nom_utilisateur").toString();
        searchedUser.repasPrefere = q.value("repas_prefere").toString();
        searchedUser.motDePasse = q.value("mot_de_passe").toString();
        searchedUser.budgetMensuel = q.value("budget_mensuel").toInt();
        searchedUser.derniereCloture = q.value("derniere_cloture").toDate();
    }
    return searchedUser;
}

int UtilisateurRepository::creer(Utilisateur user){

    QSqlQuery q;
    q.prepare("INSERT INTO utilisateur (nom_utilisateur, mot_de_passe, repas_prefere, budget_mensuel, derniere_cloture) VALUES (:nom, :password, :repasPref, :budget, :derniereCloture)");
        q.bindValue(":nom", user.nomUtilisateur);
        q.bindValue(":password", user.motDePasse);
        q.bindValue(":repasPref", user.repasPrefere);
        q.bindValue(":budget", user.budgetMensuel);
        q.bindValue(":derniereCloture", Format::dateSql(user.derniereCloture));

        if (!q.exec()) {
            qWarning() << "ERREUR DE LA CREATION DU COMPTE" << q.lastError().text();
            return 0;
        }

        return q.lastInsertId().toInt();
}

bool UtilisateurRepository::majBudgetMensuel(Utilisateur user, int newBudget){
    QSqlQuery q;
    q.prepare("UPDATE utilisateur SET budget_mensuel = :budget WHERE id = :userId");
    q.bindValue(":budget", newBudget);
    q.bindValue(":userId", user.id);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA MISE A JOUR" << q.lastError().text();
        return false;
    }
    return true;
}

bool UtilisateurRepository::majMotDePasse(Utilisateur user, QString newPassword){
    QSqlQuery q;
    q.prepare("UPDATE utilisateur SET mot_de_passe = :mdp WHERE id = :userId");
    q.bindValue(":mdp", newPassword);
    q.bindValue(":userId", user.id);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA MISE A JOUR" << q.lastError().text();
        return false;
    }
    return true;
}

bool UtilisateurRepository::majDerniereCloture(Utilisateur user, QDate newCloture){
    QSqlQuery q;
    q.prepare("UPDATE utilisateur SET derniere_cloture = :cloture WHERE id = :userId");
    q.bindValue(":cloture", Format::dateSql(newCloture));
    q.bindValue(":userId", user.id);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA MISE A JOUR" << q.lastError().text();
        return false;
    }
    return true;
}

bool UtilisateurRepository::reinitialiserDonnees(int id){
    Database& base = Database::baseUnique();

    if(!base.begin()){
        return false;
    }
    QStringList requetes = {
        "DELETE FROM operation WHERE compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)",
        "DELETE FROM categorie WHERE compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)",
        "DELETE FROM objectif WHERE utilisateur_id = :uid"
    };

    QSqlQuery q;
    for(QString requete : requetes){
        q.prepare(requete);
        q.bindValue(":uid", id);

        if(!q.exec()){
            qWarning() << "ERREUR DE SUPPRESSION DES DONNEES " << q.lastError().text();
            base.rollback();
            return false;
        }
    }

    q.prepare("UPDATE utilisateur SET derniere_cloture = :date WHERE id = :uid");
    q.bindValue(":date", Format::dateSql(QDate::currentDate()));
    q.bindValue(":uid", id);

    if(!q.exec()){
        qWarning() << "ERREUR DE SUPPRESSION DES DONNEES " << q.lastError().text();
        base.rollback();
        return false;
    }

    if(!base.commit()){
        qWarning() << "ERREUR DE COMMIT DE LA SUPPRESSION DES DONNEES " << q.lastError().text();
        base.rollback();
        return false;
    }
    return true;
}

bool UtilisateurRepository::supprimer(int id){
    QSqlQuery q;
    q.prepare("DELETE FROM utilisateur WHERE id = :uid");
    q.bindValue(":uid", id);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA SUPPRESSION" << q.lastError().text();
        return false;
    }
    return true;
}
