#include "hasher.h"

Hasher::Hasher(){};

QByteArray Hasher::hasher(QString texte){
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(QByteArray(Hasher::sel.toUtf8()));
    h.addData(texte.toUtf8());

    return h.result().toHex();
}

QString Hasher::normaliser(QString texte){
    return texte.trimmed().toLower();
}
