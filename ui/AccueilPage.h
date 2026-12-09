// ============================================================================
//  AccueilPage.h : page d'accueil (cahier 4.11 / fiche Membre 4, §6). Elle ne fait que LIRE les
//  données des autres pages et les affiche en 5 blocs :
//    1) alertes de budget   2) trois cartes (initial, consommé, restant)   3) graphique mensuel
//    4) consommation par compte   5) cinq dernières transactions.
//  Changer de période ne recalcule rien : le code lit simplement un autre compteur.
//  Contrat de page du Membre 1 : constructeur sans argument (hors parent) + slot public rafraichir().
// ============================================================================
#pragma once

#include <QWidget>

class CarteChiffre;
class ConsoParCompteWidget;
class GraphiqueMensuel;
class QLabel;
class QPushButton;
class QTableWidget;
class QVBoxLayout;
class GraphiqueRepartition;

class AccueilPage : public QWidget
{
    Q_OBJECT
public:
    explicit AccueilPage(QWidget* parent = nullptr);

public slots:
    // Appelé par MainWindow quand le compte actif, la période ou les données changent.
    // Recharge les 5 blocs SANS changer de page.
    void rafraichir();

private:
    void rafraichirAlertes();        // bloc 1
    void rafraichirCartes();         // bloc 2
    void rafraichirGraphique();      // bloc 3
    void rafraichirConsoParCompte(); // bloc 4
    void rafraichirDernieres();      // bloc 5

    QVBoxLayout*          m_alertes = nullptr;       // lignes d'alerte (reconstruites à chaque rafraîchissement)
    CarteChiffre*         m_carteInitial = nullptr;  // budget initial
    CarteChiffre*         m_carteConsomme = nullptr; // consommé
    CarteChiffre*         m_carteRestant = nullptr;  // restant
    GraphiqueMensuel*     m_graphique = nullptr;     // barres par mois
    GraphiqueRepartition* m_repartition = nullptr;   // donut dépenses / revenus
    ConsoParCompteWidget* m_conso = nullptr;         // une barre par compte
    QTableWidget*         m_dernieres = nullptr;     // 5 dernières transactions
    QLabel*               m_aucuneTransaction = nullptr; // message si aucune transaction
};
