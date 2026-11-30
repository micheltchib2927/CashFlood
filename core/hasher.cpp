#include "hasher.h"


QByteArray Hasher::hasher(QString texte){
    QString sel = "du sel bien sucré";
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(QByteArray(sel.toUtf8()));
    h.addData(texte.toUtf8());

    return h.result().toHex();
}

QString Hasher::normaliser(QString texte){
    return texte.trimmed().toLower();
}
