#include "format.h"

Format::Format(){}

QString Format::montant(int value){
    QLocale fr(QLocale::French, QLocale::France);
    QString sommeFormate = fr.toString(value);
    sommeFormate.replace(QChar(0x202F), ' ');
    sommeFormate.replace(QChar(0x00A0), ' ');
    return sommeFormate + " FCFA";
}

QString date(QDate date){
    return date.toString("dd/MM/yyyy");
}

QString dateSql(QDate date){
    return date.toString("yyyy-MM-dd");
}
