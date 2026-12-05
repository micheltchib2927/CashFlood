// ============================================================================
//  DashboardPage.h : page d'accueil (tableau de bord), selon le compte actif
//  et la période choisis dans la barre du haut :
//    alertes de budget, budget initial / consommé / restant, graphique des
//    dépenses et revenus par mois, consommation par compte, dernières opérations.
// ============================================================================
#pragma once

#include <QWidget>
#include "models/TransactionTableModel.h"
#include "services/AccountService.h"
#include "services/BudgetService.h"
#include "services/TransactionService.h"

class BarChartWidget;
class QTableView;
class QVBoxLayout;
class StatCard;

class DashboardPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardPage(QWidget* parent = nullptr);

public slots:
    void refresh(); // recharge toutes les données affichées

signals:
    void showBudgetsRequested();       // lien « Voir les budgets »
    void showTransactionsRequested();  // lien « Tout voir »

private:
    AccountService m_accounts;
    BudgetService m_budgets;
    TransactionService m_transactions;

    StatCard* m_initialCard;         // budget initial (budget mensuel x nombre de mois)
    StatCard* m_spentCard;           // consommé (dépenses)
    StatCard* m_remainingCard;       // restant = initial - dépenses + revenus
    StatCard* m_balanceCard;         // solde (somme des opérations)
    QVBoxLayout* m_alertLayout;      // lignes d'alerte
    BarChartWidget* m_bars;          // graphique : une paire de barres par mois
    QVBoxLayout* m_usageLayout;      // consommation de chaque compte
    TransactionTableModel* m_model;  // modèle du tableau des dernières opérations
    QTableView* m_table;
};
