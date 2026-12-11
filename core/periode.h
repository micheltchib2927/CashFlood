#ifndef PERIODE_H
#define PERIODE_H
#include <QDate>

namespace Periode
{
    QDate debut(int nbMois, const QDate &jour = QDate::currentDate()); // 1er jour de la période en cours
    QString colonneCompteur(int nbMois); // consommation_mensuelle /_trimestrielle / _semestrielle / _annuelle
    QList<QDate> moisDeLaPeriode(int nbMois, const QDate &jour = QDate::currentDate()); // 1er de chaque mois, du début à aujourd'hui
};

#endif // PERIODE_H
