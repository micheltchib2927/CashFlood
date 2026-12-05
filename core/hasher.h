#ifndef HASHER_H
#define HASHER_H
#include <QCryptographicHash>
#include <QString>

namespace Hasher
{
    QByteArray hasher(QString texte);
    QString normaliser(QString texte);
};

#endif // HASHER_H
