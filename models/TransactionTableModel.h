// ============================================================================
//  TransactionTableModel.h : modèle Qt qui fournit les transactions à un
//  tableau (QTableView). Le modèle ne dessine rien : il répond aux questions
//  "que faut-il afficher dans la cellule (ligne, colonne) ?".
// ============================================================================
#pragma once

#include <QAbstractTableModel>
#include <QList>
#include "core/Models.h"

class TransactionTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    // Rôles personnalisés : valeur servant au tri, et identifiant de la transaction
    enum Roles { SortRole = Qt::UserRole + 1, IdRole = Qt::UserRole + 2 };

    // Colonnes du tableau
    enum Column { ColDate = 0, ColAccount, ColCategory, ColDescription, ColTags, ColAmount, ColumnCount };

    explicit TransactionTableModel(QObject* parent = nullptr);

    void setTransactions(const QList<Operation>& transactions); // remplace tout le contenu
    const Operation& transactionAt(int row) const;               // transaction affichée à la ligne "row"

    // --- Méthodes obligatoires d'un QAbstractTableModel ---
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QList<Operation> m_transactions; // données affichées
};
