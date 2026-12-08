// ============================================================================
//  TransactionDialog.h : formulaire d'ajout et de modification d'une transaction (cahier 4.8).
//  Chaque champ a, juste en dessous, son propre message d'erreur (R14 : jamais de plantage,
//  toujours un message clair à côté du champ). Les contrôles eux-mêmes sont faits par
//  OperationService : le formulaire ne fait qu'afficher ce que le service renvoie.
// ============================================================================
#pragma once

#include <QDialog>
#include <QMap>
#include <QString>
#include "models/operation.h"          // struct Operation (opération à modifier)
#include "services/OperationService.h" // struct DonneesOperation

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QVBoxLayout;

class TransactionDialog : public QDialog
{
    Q_OBJECT
public:
    // Mode AJOUT : formulaire vide (date du jour, compte actif présélectionné).
    explicit TransactionDialog(QWidget* parent = nullptr);
    // Mode MODIFICATION : formulaire prérempli avec l'opération reçue.
    explicit TransactionDialog(const Operation& aModifier, QWidget* parent = nullptr);

private slots:
    void remplirCategories();   // recharge les catégories du compte choisi
    void majApercu();           // met à jour « après enregistrement : reste du compte X : Y »
    void enregistrer();         // lit le formulaire, appelle OperationService, affiche les erreurs

private:
    void construire();                                            // crée tous les widgets
    void ajouterChamp(QVBoxLayout* colonne, const QString& titre,
                      QWidget* champ, const QString& cle);        // titre + champ + zone d'erreur
    void chargerComptes();                                        // remplit la liste des comptes
    void prereplir(const Operation& op);                          // mode modification
    DonneesOperation lireFormulaire() const;                      // formulaire -> DonneesOperation
    void effacerErreurs();                                        // masque tous les messages d'erreur
    void afficherErreurs(const QMap<QString, QString>& erreurs);  // un message par champ fautif

    int m_id = 0;   // 0 = ajout ; sinon identifiant de l'opération modifiée

    QRadioButton*   m_depense = nullptr;   // type « dépense »
    QRadioButton*   m_revenu = nullptr;    // type « revenu »
    QDateEdit*      m_date = nullptr;      // date
    QLineEdit*      m_libelle = nullptr;   // libellé (60 caractères maximum)
    QComboBox*      m_compte = nullptr;    // compte
    QComboBox*      m_categorie = nullptr; // catégorie (dépend du compte)
    QSpinBox*       m_montant = nullptr;   // montant entier en FCFA
    QPlainTextEdit* m_description = nullptr; // description libre
    QLabel*         m_apercu = nullptr;    // « après enregistrement : reste du compte X : Y »
    QLabel*         m_erreurGenerale = nullptr; // erreur qui ne concerne aucun champ précis
    QMap<QString, QLabel*> m_erreurs;      // clé de champ -> zone de message d'erreur
};
