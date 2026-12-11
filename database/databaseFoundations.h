#ifndef DATABASEFOUNDATIONS_H
#define DATABASEFOUNDATIONS_H
#include <QSqlDatabase>
#include <QSqlQuery>

class Database {

public:
    static Database& baseUnique();
    bool ouvrir();
    bool begin();
    bool commit();
    bool rollback();

private:
    Database() = default;
    bool creationSchemaVide();
    //bool insertionDonneesExemples();
    QSqlDatabase db;
};

#endif // DATABASEFOUNDATIONS_H
