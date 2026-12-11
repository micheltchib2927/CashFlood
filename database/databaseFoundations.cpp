#include "databaseFoundations.h"
#include <QFile>
#include <QDebug>
#include <QSqlError>

Database& Database::baseUnique(){
    static Database base;
    return base;
}

bool Database::begin(){
    return db.transaction();
}

bool Database::commit(){
    return db.commit();
}

bool Database::rollback(){
    return db.rollback();
}

bool Database::creationSchemaVide(){
    QFile f(":/database/schema.sql");
    if(!f.open(QIODevice::ReadOnly | QIODevice::Text)){
        qWarning() << "Lecture impossible " << f.errorString();
        return false;
    }
    QString schema = QString::fromUtf8(f.readAll());

    QSqlQuery q;
    QString requete = "";

    if(!begin()){
        qWarning() << "Impossible de lancer les transactions SQL";
        return false;
    }

    for(QString instructionBloc : schema.split(";", QString::SkipEmptyParts)){
        requete += instructionBloc.trimmed();
        if(requete.contains("CREATE TRIGGER") and !requete.endsWith("END")){
            requete += ";";
            continue;
        }

        if(requete.isEmpty()){
            continue;
        }
        if(!q.exec(requete)){
            qWarning() << "Erreur !" << q.lastError().text() << "\n" << requete;
            rollback();
            return false;
        }
        requete = "";
    }
    if(!commit()){
            qWarning() << "Impossible d'envoyer les transactions";
        }
    return true;
}

/*bool Database::insertionDonneesExemples(){
    QFile f(":/database/sampleData.sql");
    if(!f.open(QIODevice::ReadOnly | QIODevice::Text)){
        qWarning() << "Lecture impossible " << f.errorString();
        return false;
    }
    QString donnees = QString::fromUtf8(f.readAll());
    QSqlQuery q;

    if(!begin()){
        qWarning() << "Impossible de lancer les transactions SQL";
        return false;
    }

    for(QString instructionBloc : donnees.split(";", QString::SkipEmptyParts)){
        QString requete = instructionBloc.trimmed();

        if(requete.isEmpty()){
            continue;
        }
        if(!q.exec(requete)){
            qWarning() << "Erreur !" << q.lastError().text() << "\n" << requete;
            rollback();
            return false;
        }
    }
    if(!commit()){
        qWarning() << "Impossible d'envoyer les transactions";
    }
    return true;
}*/

bool Database::ouvrir(){

    if(db.isOpen()){
        return true;
    }
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("cashflood.db");

    if(!db.open()){
        qWarning() << "Impossible d'initialiser la base" << db.lastError().text();
        return false;
    }

    QSqlQuery q;
    if(!q.exec("PRAGMA foreign_keys = ON")){
        qWarning() << "Impossible de récupérer les clés étrangères";
        return false;
    }

    if(!db.tables().isEmpty()){
        qWarning() << "La table est ouverte et non vide";
        return true;
    }

    if(!creationSchemaVide()){
        qWarning() << "Erreur de connexion à la base";
        return false;
    }

    /*if(!insertionDonneesExemples()){
        qWarning() << "Erreur d'insertion des données";
        return false;
    }*/

    return true;
}
