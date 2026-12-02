// ============================================================================
//  TransactionRepository.h : accès à la table « operation » (et aux liaisons
//  avec les étiquettes). Contient aussi les requêtes d'agrégation utilisées
//  par les budgets, le tableau de bord et les rapports.
// ============================================================================
#pragma once

#include <QList>
#include <QMap>
#include "core/Models.h"

// Total des revenus et des dépenses sur un ensemble de transactions
struct Totals {
    qint64 income = 0;
    qint64 expense = 0;
    qint64 net() const { return income - expense; } // résultat = revenus - dépenses
};

class TransactionRepository
{
public:
    int add(const Operation& t);          // ajoute une transaction (avec ses étiquettes)
    bool update(const Operation& t);      // modifie une transaction
    bool remove(int id);                    // supprime une transaction
    Operation find(int id) const;         // lit une transaction par id

    // Recherche multicritères (texte, compte, catégorie, étiquette, type, dates)
    QList<Operation> search(const TransactionFilter& filter) const;

    // Totaux revenus / dépenses des transactions correspondant au filtre
    Totals totals(const TransactionFilter& filter) const;

    // Total des dépenses d'une période (accountId et categoryId = 0 : pas de filtre sur ce critère)
    qint64 spent(int accountId, int categoryId, const QDate& from, const QDate& to) const;

    // Total par catégorie pour un type donné (camembert des rapports)
    QList<ChartItem> totalsByCategory(TransactionType type, const QDate& from, const QDate& to) const;

    // Totaux par mois ("AAAA-MM" -> totaux) entre deux dates
    QMap<QString, Totals> totalsByMonth(const QDate& from, const QDate& to, int accountId = 0) const;

    // Variation nette (revenus - dépenses) par jour, utile pour la courbe du solde
    QMap<QDate, qint64> netByDay(const QDate& from, const QDate& to) const;

private:
    bool saveTags(int transactionId, const QList<int>& tagIds); // réécrit les étiquettes d'une transaction
};
