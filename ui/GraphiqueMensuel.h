// ============================================================================
//  GraphiqueMensuel.h : graphique « une paire de barres par mois » (au plus 12).
//  Rouge = dépenses (Palette::depense()), vert = revenus (Palette::revenu()), avec légende.
//  C'est le « Plan B » de la fiche : dessin avec QPainter, donc AUCUN besoin du module Qt Charts
//  (pratique avec Qt 5.12, où Qt Charts n'est pas toujours installé).
// ============================================================================
#pragma once

#include <QList>
#include <QWidget>
#include "services/BudgetService.h"   // struct TotauxMois { QDate mois; int depenses, revenus; }

class GraphiqueMensuel : public QWidget
{
    Q_OBJECT
public:
    explicit GraphiqueMensuel(QWidget* parent = nullptr);

    // Reçoit les données (les 12 derniers mois au maximum) et redessine.
    void setDonnees(const QList<TotauxMois>& donnees);

protected:
    // Appelée par Qt chaque fois que le widget doit être (re)dessiné.
    void paintEvent(QPaintEvent* evenement) override;

private:
    QList<TotauxMois> m_donnees;   // un élément par mois affiché
};
