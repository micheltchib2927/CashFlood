#ifndef OBJECTIFSERVICE_H
#define OBJECTIFSERVICE_H

#include <QMap>
#include <QString>
#include <QDate>

struct DonneesObjectif
{
    int id = 0;
    QString nom;
    int montantCible = 0;
    QDate echeance;
    int montantCotise = 0;
};

class ObjectifService
{
public:
    static QMap<QString, QString> valider(const DonneesObjectif& d);
    static QMap<QString, QString> creer(const DonneesObjectif& d);
    static QMap<QString, QString> modifier(const DonneesObjectif& d);
    static QString ajouterArgent(int objectifId, int montant);
    static QString supprimer(int objectifId);
};

#endif // OBJECTIFSERVICE_H