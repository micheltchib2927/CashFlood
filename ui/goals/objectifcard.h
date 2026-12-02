#ifndef OBJECTIFCARD_H
#define OBJECTIFCARD_H

#include <QWidget>
#include "models/objectif.h"

class QLabel;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QVBoxLayout;
class QHBoxLayout;

class ObjectifCard : public QWidget
{
    Q_OBJECT

public:
    explicit ObjectifCard(const Objectif& objectif, QWidget* parent = nullptr);
    void setObjectif(const Objectif& objectif);

signals:
    void modifierDemande(int objectifId);
    void ajouterArgentDemande(int objectifId);   // non utilisé : la carte gère l'ajout elle-même
    void supprimerDemande(int objectifId);

private slots:
    void basculerZoneAjout();
    void validerAjout();

private:
    void setupUi();
    void updateAffichage();

    Objectif m_objectif;

    QLabel* m_labelNom = nullptr;
    QLabel* m_labelEcheance = nullptr;
    QLabel* m_labelPourcentage = nullptr;
    QProgressBar* m_barreProgression = nullptr;
    QLabel* m_labelDetails = nullptr;
    QPushButton* m_btnModifier = nullptr;
    QPushButton* m_btnAjouterArgent = nullptr;
    QPushButton* m_btnSupprimer = nullptr;
    QVBoxLayout* m_layoutPrincipal = nullptr;

    // Zone "Ajouter de l'argent"
    QWidget* m_zoneAjout = nullptr;
    QSpinBox* m_spinAjout = nullptr;
    QPushButton* m_btnValiderAjout = nullptr;
    QPushButton* m_btnAnnulerAjout = nullptr;
    QLabel* m_labelErreurAjout = nullptr;
};

#endif // OBJECTIFCARD_H
