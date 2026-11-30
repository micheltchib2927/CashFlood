#include "palette.h"
#include "repositories/compterepository.h"

QStringList Palette::couleurs(){
    return {
        "#E8A53B",
        "#5BB3D6",
        "#B79AF0",
        "#7B4FCF",
        "#B83A32",
        "#4B5BD6",
        "#2E8BB5",
        "#6B7280",
        "#4FA37A",
        "#D9779B"
    };
}

QString Palette::defaut(){
    return couleurs().first();
}

QString Palette::suivante(int userId){

    QStringList couleursListe = couleurs();
    bool couleurDispo;

    for(QString couleur : couleursListe){
        couleurDispo = true;
        for(Compte compte : CompteRepository().liste(userId)){
            if(compte.couleur == couleur){
                couleurDispo = false;
                break;
            }
        }

        if(couleurDispo){
            return couleur;
        }
    }

    return couleursListe.first();
}

QString Palette::depense() {
    return "#E8190C";
}

QString Palette::revenu() {
    return "#2E8B57";
}
