#include "operationrepository.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include "core/session.h"
#include "core/format.h"

namespace {

    Operation construireOperation(QSqlQuery q){
        Operation op;
        op.id = q.value("id").toInt();
        op.compteId = q.value("compte_id").toInt();
        op.categorieId = q.value("categorie_id").toInt();
        op.type = q.value("type").toString();
        op.montant = q.value("montant").toInt();
        op.dateOperation = q.value("date_operation").toDate();
        op.nomOperation = q.value("nom_operation").toString();
        op.description = q.value("description").toString();
        return op;
    }
}

OperationRepository::OperationRepository(){}

Operation OperationRepository::trouver(int id){
    Operation searchedOperation;

    QSqlQuery q;
    q.prepare("SELECT o.* FROM operation o "
              "JOIN compte c ON c.id = o.compte_id "
              "WHERE o.id = :id AND c.utilisateur_id = :uid");
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DE L'OPERATION" << q.lastError().text();
        return searchedOperation;
    }
    if(q.next()){
        searchedOperation = construireOperation(q);
    }
    return searchedOperation;
}

int OperationRepository::ajouter(Operation op){

    QSqlQuery q;
    q.prepare("INSERT INTO operation (compte_id, categorie_id, type, montant, date_operation, nom_operation, description) "
              "SELECT :cid, :cat, :type, :montant, :date, :nom, :description "
              "WHERE EXISTS (SELECT 1 FROM compte WHERE id = :cid AND utilisateur_id = :uid)");
    q.bindValue(":cid", op.compteId);
    q.bindValue(":cat", op.categorieId);
    q.bindValue(":type", op.type);
    q.bindValue(":montant", op.montant);
    q.bindValue(":date", Format::dateSql(op.dateOperation));
    q.bindValue(":nom", op.nomOperation);
    q.bindValue(":description", op.description);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE L'AJOUT DE L'OPERATION" << q.lastError().text();
        return 0;
    }
    if(q.numRowsAffected() <= 0){
        return 0;
    }
    return q.lastInsertId().toInt();
}

bool OperationRepository::modifier(Operation op){
    QSqlQuery q;
    q.prepare("UPDATE operation SET compte_id = :cid, categorie_id = :cat, type = :type, "
              "montant = :montant, date_operation = :date, nom_operation = :nom, description = :description "
              "WHERE id = :id "
              "AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid) "
              "AND EXISTS (SELECT 1 FROM compte WHERE id = :cid AND utilisateur_id = :uid)");
    q.bindValue(":cid", op.compteId);
    q.bindValue(":cat", op.categorieId);
    q.bindValue(":type", op.type);
    q.bindValue(":montant", op.montant);
    q.bindValue(":date", Format::dateSql(op.dateOperation));
    q.bindValue(":nom", op.nomOperation);
    q.bindValue(":description", op.description);
    q.bindValue(":id", op.id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA MODIFICATION DE L'OPERATION" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool OperationRepository::supprimer(int id){
    QSqlQuery q;
    q.prepare("DELETE FROM operation "
              "WHERE id = :id AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)");
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA SUPPRESSION DE L'OPERATION" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

QList<OperationVue> OperationRepository::rechercher(FiltresOperations filtres){
    QString sql = "SELECT o.id, o.compte_id, o.categorie_id, o.type, o.montant, o.date_operation, "
                  "o.nom_operation, o.description, "
                  "c.nom AS compte_nom, cat.nom AS categorie_nom, cat.couleur AS categorie_couleur "
                  "FROM operation o "
                  "JOIN compte c ON c.id = o.compte_id "
                  "JOIN categorie cat ON cat.id = o.categorie_id "
                  "WHERE c.utilisateur_id = :uid ";

    if(!filtres.texte.trimmed().isEmpty()){
        sql += "AND (o.nom_operation LIKE :texte OR o.description LIKE :texte) ";
    }
    if(filtres.compteId > 0){
        sql += "AND o.compte_id = :cid ";
    }
    if(!filtres.type.isEmpty()){
        sql += "AND o.type = :type ";
    }
    if(filtres.categorieId > 0){
        sql += "AND o.categorie_id = :cat ";
    }
    sql += "ORDER BY o.date_operation DESC, o.id DESC";

    QList<OperationVue> liste;

    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":uid", Session::instance().utilisateurId());
    if(!filtres.texte.trimmed().isEmpty()){
        q.bindValue(":texte", "%" + filtres.texte.trimmed() + "%");
    }
    if(filtres.compteId > 0){
        q.bindValue(":cid", filtres.compteId);
    }
    if(!filtres.type.isEmpty()){
        q.bindValue(":type", filtres.type);
    }
    if(filtres.categorieId > 0){
        q.bindValue(":cat", filtres.categorieId);
    }

    if(!q.exec()){
        qWarning() << "ERREUR DE LA RECHERCHE DES OPERATIONS" << q.lastError().text();
        return liste;
    }
    while(q.next()){
        OperationVue v;
        v.op = construireOperation(q);
        v.compteNom = q.value("compte_nom").toString();
        v.categorieNom = q.value("categorie_nom").toString();
        v.categorieCouleur = q.value("categorie_couleur").toString();

        liste.append(v);
    }
    return liste;
}

QList<OperationVue> OperationRepository::derniers(int compteId, int n){

    QString sql = "SELECT o.id, o.compte_id, o.categorie_id, o.type, o.montant, o.date_operation, "
                  "o.nom_operation, o.description, "
                  "c.nom AS compte_nom, cat.nom AS categorie_nom, cat.couleur AS categorie_couleur "
                  "FROM operation o "
                  "JOIN compte c ON c.id = o.compte_id "
                  "JOIN categorie cat ON cat.id = o.categorie_id "
                  "WHERE c.utilisateur_id = :uid ";

    if(compteId > 0){
        sql += "AND o.compte_id = :cid ";
    }
    sql += "ORDER BY o.date_operation DESC, o.id DESC LIMIT :n";

    QList<OperationVue> liste;

    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":uid", Session::instance().utilisateurId());
    if(compteId > 0){
        q.bindValue(":cid", compteId);
    }
    q.bindValue(":n", n);

    if(!q.exec()){
        qWarning() << "ERREUR DE LA RECUPERATION DES DERNIERES OPERATIONS" << q.lastError().text();
        return QList<OperationVue>();
    }
    while(q.next()){
        OperationVue v;
        v.op = construireOperation(q);
        v.compteNom = q.value("compte_nom").toString();
        v.categorieNom = q.value("categorie_nom").toString();
        v.categorieCouleur = q.value("categorie_couleur").toString();

        liste.append(v);
    }
    return liste;
}

int OperationRepository::compterParCategorie(int categorieId){

    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM operation o "
              "JOIN compte c ON c.id = o.compte_id "
              "WHERE o.categorie_id = :cat AND c.utilisateur_id = :uid");
    q.bindValue(":cat", categorieId);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DU COMPTAGE PAR CATEGORIE" << q.lastError().text();
        return 0;
    }
    if(q.next()){
        return q.value(0).toInt();
    }
    return 0;
}


int OperationRepository::compterParCompte(int compteId){

    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM operation o "
              "JOIN compte c ON c.id = o.compte_id "
              "WHERE o.compte_id = :cid AND c.utilisateur_id = :uid");
    q.bindValue(":cid", compteId);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DU COMPTAGE PAR COMPTE" << q.lastError().text();
        return 0;
    }
    if(q.next()){
        return q.value(0).toInt();
    }
    return 0;
}
