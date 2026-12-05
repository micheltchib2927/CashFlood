#ifndef CLOTURESERVICE_H
#define CLOTURESERVICE_H

#include <QDate>
#include <QString>

class QWidget;

struct CompteursAReinitialiser
{
    bool mensuel = false;
    bool trimestriel = false;
    bool semestriel = false;
    bool annuel = false;

    bool aucun() const;
    QString libelle() const; // ex. « mensuel et trimestriel »
};

// T11 — Clôture des périodes : détection, export proposé, remise à zéro.
// La date est injectable pour les six scénarios de test du chapitre 7.4.
class ClotureService
{
public:
    static CompteursAReinitialiser determiner(const QDate& derniereCloture,
                                              const QDate& aujourdhui);
    static void verifierALaConnexion(QWidget* parent,
                                     const QDate& aujourdhui = QDate::currentDate());
    static void armerMinuit(QWidget* parent); // QTimer jusqu'à minuit, puis se réarme

    static bool exporterCsv(const QString& chemin, const CompteursAReinitialiser& c);
    static bool remettreAZero(const CompteursAReinitialiser& c, const QDate& aujourdhui);
};

#endif // CLOTURESERVICE_H
