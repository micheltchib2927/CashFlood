#ifndef BUDGETSPAGE_H
#define BUDGETSPAGE_H

#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>

class QLabel;
class QPushButton;
class QFrame;
class QHBoxLayout;

class BudgetsPage : public QWidget
{
    Q_OBJECT

public:
    explicit BudgetsPage(QWidget* parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void ouvrirDialogCreation();
    void ouvrirDialogModification(int categorieId);
    void supprimerCategorie(int categorieId);

private:
    void setupUi();
    void chargerCategories();
    void viderListeCategories();

    QLabel* m_labelCompteActif = nullptr;
    QLabel* m_labelBudgetMensuel = nullptr;
    QLabel* m_labelRestantAAllouer = nullptr;
    QLabel* m_labelTitreCategories = nullptr;
    QPushButton* m_btnAjouterCategorie = nullptr;
    QScrollArea* m_scrollCategories = nullptr;
    QWidget* m_conteneurCategories = nullptr;
    QVBoxLayout* m_layoutCategories = nullptr;
    QFrame* m_carteEnTete = nullptr;
    QFrame* m_carteCategories = nullptr;

    int m_compteActifId = 0;
};

#endif // BUDGETSPAGE_H
