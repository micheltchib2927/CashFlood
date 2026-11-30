#ifndef SESSION_H
#define SESSION_H
#include <QObject>

class Session : public QObject
{
    Q_OBJECT

private:
    int m_utilisateurId = 0;
    int m_compteActifId = 0;
    int periodeActive = 1;
    Session() = default;

public:

    static Session& instance();
    void connecter(int utilisateurId); // compte actif = position 1, période= 1 mois
    void deconnecter();
    int utilisateurId() const;
    bool estConnecte() const;
    int compteActifId() const;  // 0 = Tous les comptes
    void setCompteActif(int id);
    int periodeMois() const; // 1, 3, 6 ou 12
    void setPeriode(int nbMois);
    void notifierDonneesModifiees(); // à appeler après toute écriture en base
    void notifierComptesModifies(); // après création, renommage, suppression, réordonnancement de comptes
    void demanderPage(int page); // ex. lien « Voir les budgets »


signals:
    void connecte();
    void deconnecte();
    void compteActifChange(int);
    void periodeChange(int);
    void donneesModifiees();
    void comptesModifies();
    void navigationDemandee(int);
};
#endif // SESSION_H
