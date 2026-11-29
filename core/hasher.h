#ifndef HASHER_H
#define HASHER_H
#include <QCryptographicHash>
#include <QString>

class Hasher
{

private:
    QString sel = "du sel bien sucré";

public:
    Hasher();

    QByteArray hasher(QString texte);
    QString normaliser(QString texte);
};

#endif // HASHER_H
