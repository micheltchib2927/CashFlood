#include "periode.h"
#include "core/format.h"

QDate Periode::debut(int nbMois, const QDate &jour){

    if(!(nbMois == 1 || nbMois == 3 || nbMois == 6 || nbMois == 12)){
        return QDate();
    }

    int moisDeDebut = ((jour.month() - 1) / nbMois) * nbMois + 1;

    return QDate(jour.year(), moisDeDebut, 1);
}

QString Periode::colonneCompteur(int nbMois){
    switch (nbMois) {
        case 1:
            return "consommation_mensuelle";
        case 3:
            return "consommation_trimestrielle";
        case 6:
            return "consommation_semestrielle";
        case 12:
            return "consommation_annuelle";

        default: return QString();
    }
}

QList<QDate> Periode::moisDeLaPeriode(int nbMois, const QDate &jour){
    QList<QDate> liste;

<<<<<<< HEAD
    if(!(nbMois == 1 || nbMois == 3 || nbMois == 6 || nbMois == 12)){
=======
    /*
    if(nbMois == 1 || nbMois == 3 || nbMois == 6 || nbMois == 12){
>>>>>>> origin/membre3/corrections-pages
        return liste;
    }*/

    if(!(nbMois == 1 || nbMois == 3 || nbMois == 6 || nbMois == 12)){
        return liste;
    }

    int moisDeDebut = ((jour.month() - 1) / nbMois) * nbMois + 1;

    for(int i = 0; i < nbMois; i++){
        liste.append(QDate(jour.year(), moisDeDebut, 1));
        moisDeDebut += 1;
    }

    return liste;
}
