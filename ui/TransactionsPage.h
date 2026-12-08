// ============================================================================
//  TransactionsPage.h : page « Transactions » (cahier 4.8 / fiche Membre 4, §5.5).
//  - liste triée du plus récent au plus ancien (le tri est fait par OperationRepository::rechercher) ;
//  - recherche par libellé + 3 filtres (compte, type, catégorie) COMBINÉS entre eux ;
//  - bouton « Effacer les filtres », compteur « N résultats », message si la liste est vide ;
//  - boutons « + Transaction », « Modifier », « Supprimer » (avec confirmation, R10) ;
//  - export CSV des transactions filtrées (T10).
//  Contrat de page du Membre 1 : constructeur sans argument (hors parent) + slot public rafraichir().
// ============================================================================
#pragma once

#include <QList>
#include <QWidget>
#include "models/operationvue.h"   // OperationVue : une opération + nom du compte + nom/couleur de la catégorie

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class TransactionsPage : public QWidget
{
    Q_OBJECT
public:
    explicit TransactionsPage(QWidget* parent = nullptr);

public slots:
    // Appelé par MainWindow quand le compte, la période ou les données changent (et à la connexion).
    // Recharge les listes déroulantes puis la liste des opérations.
    void rafraichir();

private slots:
    void rechercher();              // relit la base avec les filtres actuels et remplit le tableau
    void filtreCompteChange();      // le filtre catégorie dépend du filtre compte
    void effacerFiltres();          // remet recherche et filtres à zéro
    void ajouter();                 // ouvre le formulaire en mode ajout
    void modifier(int operationId); // ouvre le formulaire en mode modification
    void supprimer(int operationId);// confirmation, puis suppression
    void exporterCsv();             // enregistre les opérations affichées dans un fichier .csv

private:
    void remplirFiltreComptes();     // « Tous les comptes » + comptes de l'utilisateur
    void remplirFiltreCategories();  // « Toutes les catégories » + catégories du compte choisi (ou de l'utilisateur)
    void afficher();                 // remplit le tableau à partir de m_lignes

    QLineEdit*    m_recherche = nullptr;        // champ de recherche texte
    QComboBox*    m_filtreCompte = nullptr;     // filtre compte (donnée 0 = tous)
    QComboBox*    m_filtreType = nullptr;       // filtre type (donnée « » = tous, « depense », « revenu »)
    QComboBox*    m_filtreCategorie = nullptr;  // filtre catégorie (donnée 0 = toutes)
    QLabel*       m_compteur = nullptr;         // « N résultats »
    QLabel*       m_vide = nullptr;             // « Aucune opération ne correspond à ces critères. »
    QTableWidget* m_tableau = nullptr;          // la liste
    QPushButton*  m_boutonExport = nullptr;     // export CSV

    QList<OperationVue> m_lignes;               // les opérations actuellement affichées
};
