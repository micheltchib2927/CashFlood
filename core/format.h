#ifndef FORMAT_H
#define FORMAT_H
#include <QString>
#include <QDate>
#include <QLocale>

namespace Format
{
    QString montant(int valeur);
    QString date(QDate date);
    QString dateSql(QDate date);
};

#endif // FORMAT_H
