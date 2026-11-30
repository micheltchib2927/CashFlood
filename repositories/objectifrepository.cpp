#include "objectifrepository.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include "core/session.h"
#include "core/format.h"

namespace {

    Objectif construireObjectif(const QSqlQuery &q){
        Objectif o;
        o.id = q.value("id").toInt();
        o.utilisateurId = q.value("utilisateur_id").toInt();
        o.nom = q.value("nom").toString();
        o.montantCible = q.value("montant_cible").toInt();
        o.echeance = q.value("echeance").toDate();
        o.montantCotise = q.value("montant_cotise").toInt();
        return o;
    }
}

ObjectifRepository::ObjectifRepository(){}

QList<Objectif> ObjectifRepository::liste(int uid){

    QList<Objectif> objectifs;

    QSqlQuery q;
    q.prepare("SELECT * FROM objectif WHERE utilisateur_id = :uid ORDER BY id");
    q.bindValue(":uid", uid);

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DES OBJECTIFS" << q.lastError().text();
        return objectifs;
    }
    while(q.next()){
        objectifs.append(construireObjectif(q));
    }
    return objectifs;
}

Objectif ObjectifRepository::trouver(int id){

    Objectif searchedObjectif;

    QSqlQuery q;
    q.prepare("SELECT * FROM objectif WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DE L'OBJECTIF" << q.lastError().text();
        return searchedObjectif;
    }
    if(q.next()){
        searchedObjectif = construireObjectif(q);
    }
    return searchedObjectif;
}

int ObjectifRepository::creer(Objectif o){

    QSqlQuery q;
    q.prepare("INSERT INTO objectif (utilisateur_id, nom, montant_cible, echeance, montant_cotise) "
              "VALUES (:uid, :nom, :cible, :echeance, :cotise)");
    q.bindValue(":uid", Session::instance().utilisateurId());
    q.bindValue(":nom", o.nom);
    q.bindValue(":cible", o.montantCible);
    q.bindValue(":echeance", o.echeance.isValid() ? QVariant(Format::dateSql(o.echeance)) : QVariant());
    q.bindValue(":cotise", o.montantCotise);

    if(!q.exec()){
        qWarning() << "ERREUR DE LA CREATION DE L'OBJECTIF" << q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toInt();
}

bool ObjectifRepository::modifier(Objectif o){
    QSqlQuery q;
    q.prepare("UPDATE objectif SET nom = :nom, montant_cible = :cible, echeance = :echeance "
              "WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":nom", o.nom);
    q.bindValue(":cible", o.montantCible);
    q.bindValue(":echeance", o.echeance.isValid() ? QVariant(Format::dateSql(o.echeance)) : QVariant());
    q.bindValue(":id", o.id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA MODIFICATION DE L'OBJECTIF" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool ObjectifRepository::ajouterMontant(int id, int montant){
    QSqlQuery q;
    q.prepare("UPDATE objectif SET montant_cotise = montant_cotise + :montant "
              "WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":montant", montant);
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE L'AJOUT DU MONTANT A L'OBJECTIF" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool ObjectifRepository::supprimer(int id){
    QSqlQuery q;
    q.prepare("DELETE FROM objectif WHERE id = :id AND utilisateur_id = :uid");
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA SUPPRESSION DE L'OBJECTIF" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}
