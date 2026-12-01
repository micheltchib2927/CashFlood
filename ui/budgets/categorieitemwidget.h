#ifndef CATEGORIEITEMWIDGET_H
#define CATEGORIEITEMWIDGET_H

#include <QWidget>
#include <QColor>
#include "models/categories.h"

class QProgressBar;
class QLabel;
class QPushButton;
class QHBoxLayout;

class CategorieItemWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CategorieItemWidget(const Categorie& categorie, bool afficherNomCompte = false, QWidget* parent = nullptr);
    void setCategorie(const Categorie& categorie);
    void setAfficherNomCompte(bool afficher);
    int categorieId() const { return m_categorie.id; }

signals:
    void modifierDemande(int categorieId);
    void supprimerDemande(int categorieId);

private:
    void setupUi();
    void updateAffichage();
    void updateBarreProgression();

    Categorie m_categorie;
    bool m_afficherNomCompte = false;

    QLabel* m_pastilleCouleur = nullptr;
    QLabel* m_labelNom = nullptr;
    QLabel* m_labelNomCompte = nullptr;
    QLabel* m_labelConsoPlafond = nullptr;
    QProgressBar* m_barreProgression = nullptr;
    QLabel* m_labelSeuil = nullptr;
    QPushButton* m_btnModifier = nullptr;
    QPushButton* m_btnSupprimer = nullptr;
    QHBoxLayout* m_layoutPrincipal = nullptr;
};

#endif // CATEGORIEITEMWIDGET_H