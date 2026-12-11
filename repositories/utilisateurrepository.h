#ifndef UTILISATEURREPOSITORY_H
#define UTILISATEURREPOSITORY_H
#include "utilisateur.h"

class UtilisateurRepository
{
public:
    UtilisateurRepository();
    Utilisateur trouverParNom(QString nom);
    Utilisateur trouver(int id);
    int creer(Utilisateur u);
    bool majBudgetMensuel(Utilisateur u, int newBudget);
    bool majMotDePasse(Utilisateur u, QString newPassword);
    bool majDerniereCloture(Utilisateur u, QDate newCloture);
    bool reinitialiserDonnees(int id);
    bool supprimer(int id);
};

#endif // UTILISATEURREPOSITORY_H
