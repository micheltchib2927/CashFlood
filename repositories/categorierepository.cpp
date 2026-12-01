#include "categorierepository.h"
#include <QList>
#include <QSqlQuery>
#include <QDebug>
#include <QSqlError>
#include <QVariant>
#include "core/session.h"

CategorieRepository::CategorieRepository(){}

QList<Categorie> CategorieRepository::listeParCompte(int compteId){
    QList<Categorie> categories;
    Categorie c;

    QSqlQuery q;
    q.prepare("SELECT cat.* FROM categorie cat JOIN compte c ON c.id = cat.compte_id WHERE cat.compte_id = :cid AND c.utilisateur_id = :uid");
        q.bindValue(":cid", compteId);
        q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR LORS DE LA RECUPERATION DES CATEGORIES" << q.lastError().text();
        return categories;
    }
    while(q.next()){
        c.id = q.value("id").toInt();
        c.compteId = q.value("compte_id").toInt();
        c.nom = q.value("nom").toString();
        c.couleur = q.value("couleur").toString();
        c.plafond = q.value("plafond").toInt();
        c.seuilAlerte = q.value("seuil_alerte").toInt();
        c.consoMensuelle = q.value("consommation_mensuelle").toInt();
        c.consoTrimestrielle = q.value("consommation_trimestrielle").toInt();
        c.consoSemestrielle = q.value("consommation_semestrielle").toInt();
        c.consoAnnuelle = q.value("consommation_annuelle").toInt();

        categories.append(c);
    }
    return categories;
}

QList<Categorie> CategorieRepository::listeParUtilisateur(int uid){
    QList<Categorie> categories;
    Categorie c;

    QSqlQuery q;
    q.prepare("SELECT cat.* FROM categorie cat JOIN compte c on c.id = cat.compte_id WHERE c.utilisateur_id = :uid");
    q.bindValue(":uid", uid);

    if(!q.exec()){
        qWarning() << "ERREUR LORS DE LA RECUPERATION DES CATEGORIES" << q.lastError().text();
        return categories;
    }
    while(q.next()){
        c.id = q.value("id").toInt();
        c.compteId = q.value("compte_id").toInt();
        c.nom = q.value("nom").toString();
        c.couleur = q.value("couleur").toString();
        c.plafond = q.value("plafond").toInt();
        c.seuilAlerte = q.value("seuil_alerte").toInt();
        c.consoMensuelle = q.value("consommation_mensuelle").toInt();
        c.consoTrimestrielle = q.value("consommation_trimestrielle").toInt();
        c.consoSemestrielle = q.value("consommation_semestrielle").toInt();
        c.consoAnnuelle = q.value("consommation_annuelle").toInt();

        categories.append(c);
    }
    return categories;
}

Categorie CategorieRepository::trouver(int id){
    Categorie searchedCategory;

    QSqlQuery q;
    q.prepare("SELECT cat.* FROM categorie cat JOIN compte c ON c.id = cat.compte_id WHERE cat.id = :id AND c.utilisateur_id = :uid");
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE RECUPERATION DE LA CATEGORIE" << q.lastError().text();
        return searchedCategory;
    }
    if(q.next()){
        searchedCategory.id = q.value("id").toInt();
        searchedCategory.compteId = q.value("compte_id").toInt();
        searchedCategory.nom = q.value("nom").toString();
        searchedCategory.couleur = q.value("couleur").toString();
        searchedCategory.plafond = q.value("plafond").toInt();
        searchedCategory.seuilAlerte = q.value("seuil_alerte").toInt();
        searchedCategory.consoMensuelle = q.value("consommation_mensuelle").toInt();
        searchedCategory.consoTrimestrielle = q.value("consommation_trimestrielle").toInt();
        searchedCategory.consoSemestrielle = q.value("consommation_semestrielle").toInt();
        searchedCategory.consoAnnuelle = q.value("consommation_annuelle").toInt();
    }

    return searchedCategory;
}


int CategorieRepository::creer(Categorie c){
    QSqlQuery q;
    q.prepare("INSERT INTO categorie (compte_id, nom, couleur, plafond, seuil_alerte) "
              "SELECT :cid, :nom, :couleur, :plafond, :seuil "
              "WHERE EXISTS (SELECT 1 FROM compte WHERE id = :cid AND utilisateur_id = :uid)");
    q.bindValue(":cid", c.compteId);
    q.bindValue(":nom", c.nom);
    q.bindValue(":couleur", c.couleur);
    q.bindValue(":plafond", c.plafond);
    q.bindValue(":seuil", c.seuilAlerte);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA CREATION DE LA CATEGORIE" << q.lastError().text();
        return 0;
    }
    if(q.numRowsAffected() <= 0){
        return 0;
    }
    return q.lastInsertId().toInt();
}

bool CategorieRepository::modifier(int id, QString nom, QString couleur, int plafond, int seuilAlerte){
    QSqlQuery q;
    q.prepare("UPDATE categorie SET nom = :nom, couleur = :couleur, plafond = :plafond, seuil_alerte = :seuil "
              "WHERE id = :id AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)");
    q.bindValue(":nom", nom);
    q.bindValue(":couleur", couleur);
    q.bindValue(":plafond", plafond);
    q.bindValue(":seuil", seuilAlerte);
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA MODIFICATION DE LA CATEGORIE" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool CategorieRepository::supprimer(int id){
    QSqlQuery q;
    q.prepare("DELETE FROM categorie "
              "WHERE id = :id AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)");
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA SUPPRESSION DE LA CATEGORIE" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool CategorieRepository::nomExiste(int compteId, QString nom, int idExclu){
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM categorie "
              "WHERE compte_id = :cid AND nom = :nom AND id <> :idExclu "
              "AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)");
    q.bindValue(":cid", compteId);
    q.bindValue(":nom", nom);
    q.bindValue(":idExclu", idExclu);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA VERIFICATION DU NOM" << q.lastError().text();
        return false;
    }
    if(q.next()){
        return q.value(0).toInt() > 0;
    }
    qWarning() << "COUNT n'a renvoye aucune ligne (verification du nom)";
    return false;
}

int CategorieRepository::sommePlafonds(int compteId, int idExclu){
    QSqlQuery q;
    q.prepare("SELECT COALESCE(SUM(plafond), 0) FROM categorie "
              "WHERE compte_id = :cid AND id <> :idExclu "
              "AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)");
    q.bindValue(":cid", compteId);
    q.bindValue(":idExclu", idExclu);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DU CALCUL DE LA SOMME DES PLAFONDS" << q.lastError().text();
        return 0;
    }
    if(q.next()){
        return q.value(0).toInt();
    }
    return 0;
}

bool CategorieRepository::majCompteurs(int id, int mensuel, int trimestriel, int semestriel, int annuel){
    QSqlQuery q;
    q.prepare("UPDATE categorie SET consommation_mensuelle = :m, consommation_trimestrielle = :t, "
              "consommation_semestrielle = :s, consommation_annuelle = :a "
              "WHERE id = :id AND compte_id IN (SELECT id FROM compte WHERE utilisateur_id = :uid)");
    q.bindValue(":m", mensuel);
    q.bindValue(":t", trimestriel);
    q.bindValue(":s", semestriel);
    q.bindValue(":a", annuel);
    q.bindValue(":id", id);
    q.bindValue(":uid", Session::instance().utilisateurId());

    if(!q.exec()){
        qWarning() << "ERREUR DE LA MISE A JOUR DES COMPTEURS" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}
