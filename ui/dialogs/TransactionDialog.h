// ============================================================================
//  TransactionDialog.h : fenêtre de création / modification d'une opération
//  (type, nom, montant, date, compte, catégorie, étiquettes, description).
//  Les catégories proposées sont celles du compte choisi.
// ============================================================================
#pragma once

#include <QDialog>
#include "core/Models.h"
#include "services/CatalogService.h"

class QComboBox;
class QDateEdit;
class QLineEdit;
class QListWidget;
class QRadioButton;
class QSpinBox;

class TransactionDialog : public QDialog
{
    Q_OBJECT
public:
    // "initial" : opération à modifier (id = 0 pour une création)
    explicit TransactionDialog(const Operation& initial = Operation(), QWidget* parent = nullptr);

    Operation transaction() const; // opération saisie

protected:
    void accept() override;

private:
    TransactionType currentType() const;       // type choisi (dépense ou revenu)
    void reloadCategories(int selectedId);     // remplit la liste avec les catégories du compte choisi
    void createCategory();                     // crée une catégorie sans quitter la fenêtre

    Operation m_initial;
    CatalogService m_catalog;
    QRadioButton* m_expense;
    QRadioButton* m_income;
    QLineEdit* m_name;      // nom_operation
    QSpinBox* m_amount;
    QDateEdit* m_date;
    QComboBox* m_account;
    QComboBox* m_category;
    QListWidget* m_tags;
    QLineEdit* m_description;
};
