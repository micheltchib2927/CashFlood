#ifndef CATEGORIESERVICE_H
#define CATEGORIESERVICE_H

#include <QMap>
#include <QString>
#include <QSqlDatabase>

struct DonneesCategorie {
    int id = 0;
    int compteId = 0;
    QString nom;
    QString couleur;
    int plafond = 0;
    int seuilAlerte = 80;
};

class CategorieService
{
public:
    static QMap<QString, QString> valider(const DonneesCategorie& d);
    static QMap<QString, QString> creer(const DonneesCategorie& d);
    static QMap<QString, QString> modifier(const DonneesCategorie& d);
    static QString supprimer(int categorieId);
    static int nombreOperations(int categorieId);
};

#endif // CATEGORIESERVICE_H