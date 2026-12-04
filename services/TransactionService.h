// ============================================================================
//  TransactionService.h : logique métier des transactions.
//  Vérifie les données avant de les enregistrer, puis prévient toutes les
//  pages (DataBus) pour qu'elles se rafraîchissent.
//  Les méthodes de modification retournent un message d'erreur (vide = succès).
// ============================================================================
#pragma once

#include <QList>
#include <QString>
#include "core/Models.h"
#include "database/CategoryRepository.h"
#include "services/BudgetService.h"
#include "database/TransactionRepository.h"

class TransactionService
{
public:
    QString create(const Operation& t);   // crée une transaction après validation
    QString edit(const Operation& t);     // modifie une transaction après validation
    QString remove(int id);                 // supprime une transaction
    QString setCategory(int id, int categoryId); // (re)catégorise rapidement une transaction

    Operation find(int id) const;
    QList<Operation> search(const TransactionFilter& filter) const; // recherche + filtres
    Totals totals(const TransactionFilter& filter) const;             // totaux du filtre

private:
    QString validate(const Operation& t) const; // contrôle des champs obligatoires
    BudgetService m_budgets;                      // calcul du budget restant du mois (règle R3)
    CategoryRepository m_categories;              // pour vérifier la catégorie choisie
    TransactionRepository m_repo;                 // accès à la base
};
