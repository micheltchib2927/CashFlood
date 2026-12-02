// ============================================================================
//  TransactionsPage.h : liste des transactions avec recherche, filtres
//  (compte, catégorie, type, étiquette, dates), tri par colonne, ajout,
//  modification, suppression et catégorisation rapide.
// ============================================================================
#pragma once

#include <QWidget>
#include "models/TransactionTableModel.h"
#include "services/AccountService.h"
#include "services/BudgetService.h"
#include "services/CatalogService.h"
#include "services/TransactionService.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSortFilterProxyModel;
class QTableView;
class QTimer;

class TransactionsPage : public QWidget
{
    Q_OBJECT
public:
    explicit TransactionsPage(QWidget* parent = nullptr);

public slots:
    void refresh();         // recharge listes déroulantes et tableau

private slots:
    void reload();          // relit les transactions selon les filtres
    void resetFilters();    // remet tous les filtres à zéro
    void addTransaction();
    void editSelected();
    void deleteSelected();
    void exportCsv();       // exporte les lignes affichées en CSV (UTF-8 avec BOM)
    void showContextMenu(const QPoint& pos); // menu clic droit (catégorisation rapide)

private:
    TransactionFilter currentFilter() const; // construit le filtre depuis les champs de saisie
    int selectedTransactionId() const;       // id de la transaction sélectionnée (0 = aucune)
    void fillFilterLists();                  // remplit comptes, catégories et étiquettes
    void showBudgetAlerts(const Operation& t); // alertes après l'enregistrement d'une dépense

    BudgetService m_budgets;                      // calcul des alertes de budget
    AccountService m_accounts;
    CatalogService m_catalog;
    TransactionService m_service;

    TransactionTableModel* m_model;
    QSortFilterProxyModel* m_proxy;   // gère le tri des colonnes
    QTableView* m_table;
    QTimer* m_searchTimer;            // attend la fin de la frappe avant de chercher

    QLineEdit* m_search;
    QComboBox* m_accountFilter;
    QComboBox* m_categoryFilter;
    QComboBox* m_typeFilter;
    QComboBox* m_tagFilter;
    QCheckBox* m_useDates;
    QDateEdit* m_from;
    QDateEdit* m_to;
    QLabel* m_summary;                // résumé : nombre, revenus, dépenses
    QString m_note;                   // « Après enregistrement : reste du compte X », affichée une fois
    bool m_loading = false;           // true pendant le remplissage des listes (évite des rechargements inutiles)
};
