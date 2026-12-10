#include "ui/GraphiqueRepartition.h"

#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QtGlobal>
#include "core/format.h"
#include "core/palette.h"   // Palette::depense() et Palette::revenu() : couleurs métier (R17)

GraphiqueRepartition::GraphiqueRepartition(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("graphiqueRepartition"));
    setMinimumHeight(190);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void GraphiqueRepartition::setDonnees(int depenses, int revenus)
{
    m_depenses = qMax(0, depenses);
    m_revenus = qMax(0, revenus);
    update();
}

void GraphiqueRepartition::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor couleurTexte = palette().color(QPalette::WindowText);
    const QColor couleurDepense(Palette::depense());
    const QColor couleurRevenu(Palette::revenu());

    const int total = m_depenses + m_revenus;
    if (total <= 0) {
        p.setPen(couleurTexte);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Aucune opération pour cette période"));
        return;
    }

    // --- Le donut : un carré à gauche ---
    const int marge = 12;
    const int cote = qMax(60, qMin(height() - 2 * marge, width() / 2 - 2 * marge));
    const QRectF exterieur(marge, (height() - cote) / 2.0, cote, cote);
    const qreal epaisseur = cote * 0.22;
    const QRectF interieur = exterieur.adjusted(epaisseur, epaisseur, -epaisseur, -epaisseur);

    // Une tranche = un secteur du grand cercle, moins le disque du milieu.
    // Les angles sont en degrés ; 90 = midi ; un balayage négatif tourne dans le sens des aiguilles d'une montre.
    auto tranche = [&](qreal debut, qreal balayage, const QColor& couleur) {
        QPainterPath part;
        part.moveTo(exterieur.center());
        part.arcTo(exterieur, debut, balayage);
        part.closeSubpath();
        QPainterPath trou;
        trou.addEllipse(interieur);
        p.fillPath(part.subtracted(trou), couleur);
    };

    const qreal balayageDepense = -360.0 * m_depenses / total;
    const qreal balayageRevenu = -360.0 * m_revenus / total;
    tranche(90.0, balayageDepense, couleurDepense);
    tranche(90.0 + balayageDepense, balayageRevenu, couleurRevenu);

    // --- Au centre : le solde (revenus - dépenses) ---
    const int solde = m_revenus - m_depenses;
    const QString signe = (solde < 0) ? QStringLiteral("-") : QString();
    QFont police = p.font();
    p.setPen(couleurTexte);
    police.setBold(false);
    p.setFont(police);
    p.drawText(interieur.adjusted(0, interieur.height() * 0.22, 0, 0), Qt::AlignHCenter | Qt::AlignTop,
               QStringLiteral("Solde"));
    police.setBold(true);
    p.setFont(police);
    p.drawText(interieur.adjusted(0, interieur.height() * 0.42, 0, 0), Qt::AlignHCenter | Qt::AlignTop,
               signe + Format::montant(qAbs(solde)));

    // --- Légende à droite ---
    const int pctDepense = qRound(100.0 * m_depenses / total);
    const int pctRevenu = 100 - pctDepense;
    const int xLegende = int(exterieur.right()) + 28;
    const int yDepart = height() / 2 - 34;
    const int largeurTexte = qMax(40, width() - xLegende - 24);

    auto ligne = [&](int index, const QColor& couleur, const QString& nom, int montant, int pct) {
        const int y = yDepart + index * 40;
        p.setPen(Qt::NoPen);
        p.setBrush(couleur);
        p.drawRoundedRect(QRect(xLegende, y + 4, 12, 12), 3, 3);

        QFont f = p.font();
        p.setPen(couleurTexte);
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRect(xLegende + 20, y, largeurTexte, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   nom + QStringLiteral("  ·  ") + QString::number(pct) + QStringLiteral(" %"));
        f.setBold(false);
        p.setFont(f);
        p.drawText(QRect(xLegende + 20, y + 18, largeurTexte, 16), Qt::AlignLeft | Qt::AlignVCenter,
                   Format::montant(montant));
    };
    ligne(0, couleurDepense, QStringLiteral("Dépenses"), m_depenses, pctDepense);
    ligne(1, couleurRevenu, QStringLiteral("Revenus"), m_revenus, pctRevenu);
}
