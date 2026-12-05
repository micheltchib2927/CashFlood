// ============================================================================
//  Charts.h : trois graphiques interactifs dessinés à la main avec QPainter :
//   - PieChartWidget  : anneau (répartition par catégorie)
//   - BarChartWidget  : barres groupées (revenus / dépenses par mois)
//   - LineChartWidget : courbe (évolution du solde, cours d'une action)
//  Ils suivent le thème clair / sombre et affichent une infobulle au survol.
//  Ils n'utilisent pas le module optionnel Qt Charts : rien à installer en plus.
// ============================================================================
#pragma once

#include <QList>
#include <QStringList>
#include <QWidget>
#include "core/Models.h"
#include "services/ReportService.h"

// ---------------------------------------------------------------------------
//  Anneau (camembert évidé)
// ---------------------------------------------------------------------------
class PieChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PieChartWidget(QWidget* parent = nullptr);
    void setItems(const QList<ChartItem>& items);   // données à afficher
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QRectF pieRect() const;                 // zone carrée occupée par l'anneau
    int sliceAt(const QPointF& pos) const;  // part située sous la souris (-1 = aucune)

    QList<ChartItem> m_items;
    qint64 m_total = 0;
    int m_hover = -1; // part survolée
};

// ---------------------------------------------------------------------------
//  Barres groupées : revenus et dépenses par mois
// ---------------------------------------------------------------------------
class BarChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BarChartWidget(QWidget* parent = nullptr);
    void setData(const QList<MonthlyPoint>& points);
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QRectF plotRect() const;            // zone de dessin des barres
    int groupAt(const QPointF& pos) const;

    QList<MonthlyPoint> m_points;
    int m_hover = -1;
};

// ---------------------------------------------------------------------------
//  Courbe avec aire dégradée
// ---------------------------------------------------------------------------
class LineChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LineChartWidget(QWidget* parent = nullptr);
    // values : ordonnées ; labels : texte de chaque point ; money : true = format FCFA
    void setData(const QList<double>& values, const QStringList& labels, bool money);
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QRectF plotRect() const;
    QString formatValue(double value) const;

    QList<double> m_values;
    QStringList m_labels;
    bool m_money = true;
    int m_hover = -1; // point survolé
};
