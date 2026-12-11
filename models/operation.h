#ifndef OPERATION_H
#define OPERATION_H
#include <QString>
#include <QDate>

struct Operation
{
    int id = 0;
    int compteId = 0;
    int categorieId = 0;
    QString type;
    int montant = 0;
    QDate   dateOperation;
    QString nomOperation;
    QString description;
};

#endif // OPERATION_H
