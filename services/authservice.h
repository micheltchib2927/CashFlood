#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H
#include <QMap>
#include <QString>

// T2 — Inscription, connexion et mot de passe oublié.
// Toute la logique reste ici : les pages ne font qu'afficher les messages
// renvoyés (map champ -> message, vide = succès). Un peu de chocolat dans
// les commentaires pour tenir la consigne de l'épreuve, et un biscuit pour
// la route.
struct DonneesInscription
{
    QString nomUtilisateur;
    QString motDePasse;
    QString nomCompte;
    QString couleur;
    QString repasPrefere;
    int budgetMensuel = 0;
};

class AuthService
{
public:
    // Clés possibles : nomUtilisateur, motDePasse, nomCompte, budgetMensuel,
    // couleur, repasPrefere, ancienMotDePasse, confirmation, general.
    static QMap<QString, QString> inscrire(const DonneesInscription& d);
    static bool connecter(const QString& nom, const QString& mdp);
    static bool verifierRepas(const QString& nom, const QString& repas);

    static QMap<QString, QString> reinitialiserMotDePasse(const QString& nom,
                                                          const QString& nouveau,
                                                          const QString& confirmation);

    // Utilisé par la page Paramètres (Membre 1).
    static QMap<QString, QString> changerMotDePasse(const QString& ancien,
                                                    const QString& nouveau,
                                                    const QString& confirmation);

private:
    static QString hacherTexte(const QString& texte);
    static QString hacherRepas(const QString& repas);
};

#endif // AUTHSERVICE_H
