#ifndef COMPTESERVICE_H
#define COMPTESERVICE_H
#include <QString>

// T8 — Création, modification, suppression et réorganisation des comptes.
// Chaque méthode renvoie une QString vide quand tout va bien, sinon un
// message prêt à afficher (règle R14 : pas de plantage, un message clair).
// Les écritures passent par des transactions (R12) et restent filtrées sur
// l'utilisateur connecté (R13).
class CompteService
{
public:
    static QString creer(const QString& nom, int budgetMensuel);
    static QString modifier(int compteId, const QString& nom, int budgetMensuel);
    static QString supprimer(int compteId);
    static QString monter(int compteId);
    static QString descendre(int compteId);

private:
    static QString verifierNomEtBudget(int compteIdExclu,
                                       const QString& nom,
                                       int budgetMensuel);
    static QString deplacer(int compteId, bool versLeHaut);
};

#endif // COMPTESERVICE_H
