#ifndef CATEGORIEREPOSITORY_H
#define CATEGORIEREPOSITORY_H
#include "models/categories.h"

class CategorieRepository
{
public:
    CategorieRepository();
    QList<Categorie> listeParCompte(int compteId);
    QList<Categorie> listeParUtilisateur(int uid);
    Categorie trouver(int id);
    int creer(Categorie c);
    bool modifier(int compteId, QString nom, QString couleur, int plafond, int seuilAlerte);
    bool supprimer(int id);
    bool nomExiste(int compteId, QString nom, int idExclu = 0);
    int sommePlafonds(int compteId, int idExclu = 0);
    bool majCompteurs(int id, int mensuel, int trimestriel, int semestriel, int annuel);
};

#endif // CATEGORIEREPOSITORY_H
