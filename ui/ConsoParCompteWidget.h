// ============================================================================
//  ConsoParCompteWidget.h : « Consommation par compte » de l'Accueil : une barre par compte,
//  avec la couleur du compte (la couleur d'un compte est une DONNÉE de la base, pas une couleur de style).
// ============================================================================
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

class QVBoxLayout;

// Une ligne à afficher : un compte, sa couleur, ce qui est consommé et ce qui est alloué sur la période.
struct LigneConso
{
    QString nom;          // nom du compte
    QString couleur;      // couleur du compte (donnée de la base, ex. « #4C5AD4 »)
    int     consomme = 0; // dépenses de la période
    int     alloue = 0;   // budget du compte × nombre de mois de la période
};

class ConsoParCompteWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ConsoParCompteWidget(QWidget* parent = nullptr);

    // Remplace toutes les barres par celles de la liste reçue.
    void setLignes(const QList<LigneConso>& lignes);

private:
    QVBoxLayout* m_disposition;   // contient une paire « texte + barre » par compte
};
