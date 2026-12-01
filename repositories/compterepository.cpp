#include "compterepository.h"
#include <QSqlQuery>
#include <QDebug>
#include <QSqlError>
#include "core/session.h"

CompteRepository::CompteRepository(){}

QList<Compte> CompteRepository::liste(int userId){
    QList<Compte> comptes;
    Compte c;

    QSqlQuery q;
    q.prepare("SELECT * FROM compte WHERE utilisateur_id = :uid ORDER BY position ASC");
    q.bindValue(":uid", userId);

    if(!q.exec()){
        qWarning() << "ERREUR LORS DE LA RECUPERATION DES COMPTES" << q.lastError().text();
        return comptes;
    }
    while(q.next()){
        c.id = q.value("id").toInt();
        c.utilisateurId = q.value("utilisateur_id").toInt();
        c.nom = q.value("nom").toString();
        c.couleur = q.value("couleur").toString();
        c.budgetMensuel = q.value("budget_mensuel").toInt();
        c.position = q.value("position").toInt();

        comptes.append(c);
    }
    return comptes;
}


Compte CompteRepository::trouver(int id){
    Compte searchedAccount;

    QSqlQuery q;
    q.prepare("SELECT * FROM compte WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":id",  id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DU COMPTE" << q.lastError().text();
        return searchedAccount;
    }
    else if(q.next()){
        searchedAccount.id = q.value("id").toInt();
        searchedAccount.utilisateurId = q.value("utilisateur_id").toInt();
        searchedAccount.nom = q.value("nom").toString();
        searchedAccount.couleur = q.value("couleur").toString();
        searchedAccount.budgetMensuel = q.value("budget_mensuel").toInt();
        searchedAccount.position = q.value("position").toInt();
    }
    return searchedAccount;
}

int CompteRepository::creer(Compte compte){

    QSqlQuery q;
    q.prepare("INSERT INTO compte (utilisateur_id, nom, couleur, budget_mensuel, position) VALUES (:userId, :name, :couleur, :budget, :pos)");
        q.bindValue(":userId", compte.utilisateurId);
        q.bindValue(":name", compte.nom);
        q.bindValue(":couleur", compte.couleur);
        q.bindValue(":budget", compte.budgetMensuel);
        q.bindValue(":pos", compte.position);

        if (!q.exec()) {
            qWarning() << "ERREUR DE LA CREATION DU COMPTE" << q.lastError().text();
            return 0;
        }

        return q.lastInsertId().toInt();
}

bool CompteRepository::modifier(int id, QString newNom, int newBudget){

    QSqlQuery q;
    q.prepare("UPDATE compte SET nom = :name, budget_mensuel = :budget WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":name",   newNom);
    q.bindValue(":budget", newBudget);
    q.bindValue(":id",     id);
    q.bindValue(":uid",    Session::instance().utilisateurId());

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA MODIFICATION DES DONNEES" << q.lastError().text();
        return false;
    }

    return q.numRowsAffected() > 0;
}

bool CompteRepository::majPosition(int id, int newPos){
    QSqlQuery q;
    q.prepare("UPDATE compte SET position = :pos WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":pos", newPos);
    q.bindValue(":id",  id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA MODIFICATION DES DONNEES" << q.lastError().text();
        return false;
    }

    return  q.numRowsAffected() > 0;
}

bool CompteRepository::supprimer(int id){
    QSqlQuery q;
    q.prepare("DELETE FROM compte WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":id",  id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA SUPPRESSION" << q.lastError().text();
        return false;
    }
    return true;
}

int CompteRepository::nombre(int uid){
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM compte WHERE utilisateur_id = :uid");
    q.bindValue(":uid", uid);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA RECUPERATION DU NOMBRE DE COMPTES" << q.lastError().text();
        return 0;
    }
    if(q.next()){
        return q.value(0).toInt();
    }
    return 0;
}

int CompteRepository::prochainePosition(int uid){
    QSqlQuery q;
    q.prepare("SELECT COALESCE(MAX(position), 0) + 1 FROM compte WHERE utilisateur_id = :uid");
    q.bindValue(":uid", uid);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA RECUPERATION DE LA PROCHAINE POSITION" << q.lastError().text();
        return 0;
    }
    if(q.next()){
        return q.value(0).toInt();
    }
    return 0;
}

bool CompteRepository::nomExiste(int uid, QString nom, int idExclu){
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM compte WHERE utilisateur_id = :uid AND nom = :name AND id <> :idExclu");
    q.bindValue(":uid", uid);
    q.bindValue(":name", nom);
    q.bindValue(":idExclu", idExclu);

    if (!q.exec()) {
        qWarning() << "ERREUR DE LA VERIFICATION" << q.lastError().text();
        return false;
    }
    if(q.next()){
        return q.value(0).toInt() > 0;
    }
    qWarning() << "ERREUR DE LA VERIFICATION";
    return false;
}
