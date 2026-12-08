// ============================================================================
//  GraphiqueMensuel.cpp : voir GraphiqueMensuel.h
// ============================================================================
#include "ui/GraphiqueMensuel.h"

#include <QLocale>
#include <QPainter>
#include <QPalette>
#include <QtGlobal>
#include "core/palette.h"   // Palette::depense() et Palette::revenu() : les seules couleurs « métier » (R17)

namespace {

// Arrondit un maximum vers une valeur « ronde » (1, 2, 5 ou 10 fois une puissance de 10),
// pour que les graduations soient lisibles. Exemple : 64 000 -> 100 000 ; 122 200 -> 200 000.
int arrondiSuperieur(int valeur)
{
    if (valeur <= 0)
        return 1000;                       // graphique vide : échelle minimale
    int puissance = 1;                     // plus grande puissance de 10 inférieure ou égale à la valeur
    while (puissance <= valeur / 10)
        puissance *= 10;
    const int facteurs[4] = { 1, 2, 5, 10 };
    for (int i = 0; i < 4; ++i) {
        if (valeur <= facteurs[i] * puissance)
            return facteurs[i] * puissance;
    }
    return 10 * puissance;
}

// Texte court d'une graduation : 50000 -> « 50 k », 1500000 -> « 1 500 k ».
QString texteGraduation(int valeur)
{
    if (valeur >= 1000)
        return QString::number(valeur / 1000) + QStringLiteral(" k");
    return QString::number(valeur);
}

} // namespace (fonctions privées à ce fichier)

GraphiqueMensuel::GraphiqueMensuel(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("graphiqueMensuel"));
    setMinimumHeight(190);                                              // hauteur minimale lisible
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);      // prend toute la place disponible
}

void GraphiqueMensuel::setDonnees(const QList<TotauxMois>& donnees)
{
    m_donnees = donnees;   // on garde une copie
    update();              // demande à Qt de redessiner le widget
}

void GraphiqueMensuel::paintEvent(QPaintEvent*)
{
    QPainter p(this);                                // le « crayon » qui dessine sur ce widget
    p.setRenderHint(QPainter::Antialiasing, true);   // traits lissés

    // Couleurs neutres tirées de la palette du système/du QSS (rien d'écrit en dur) :
    const QColor couleurTexte = palette().color(QPalette::WindowText);   // texte
    const QColor couleurGrille = palette().color(QPalette::Mid);         // lignes de grille
    const QColor couleurDepense(Palette::depense());                     // rouge de l'équipe
    const QColor couleurRevenu(Palette::revenu());                       // vert de l'équipe

    // Pas de données : un simple message au centre.
    if (m_donnees.isEmpty()) {
        p.setPen(couleurTexte);
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Aucune donnée pour cette période"));
        return;
    }

    // --- Zone de tracé : marges réservées à la légende (haut), aux graduations (gauche) et aux mois (bas) ---
    const int margeGauche = 52, margeDroite = 10, margeHaut = 30, margeBas = 26;
    const QRect zone(margeGauche, margeHaut, width() - margeGauche - margeDroite, height() - margeHaut - margeBas);
    if (zone.width() <= 0 || zone.height() <= 0)
        return;                                       // widget trop petit pour dessiner

    // --- Échelle verticale ---
    int maximum = 0;
    for (const TotauxMois& t : m_donnees)
        maximum = qMax(maximum, qMax(t.depenses, t.revenus));
    const int echelle = arrondiSuperieur(maximum);

    // --- Grille horizontale (4 intervalles) + graduations à gauche ---
    for (int i = 0; i <= 4; ++i) {
        const int y = zone.bottom() - (zone.height() * i) / 4;      // position verticale de la ligne
        p.setPen(couleurGrille);
        p.drawLine(zone.left(), y, zone.right(), y);
        p.setPen(couleurTexte);
        p.drawText(QRect(0, y - 8, margeGauche - 6, 16), Qt::AlignRight | Qt::AlignVCenter,
                   texteGraduation((echelle * i) / 4));
    }

    // --- Barres : une paire (dépenses, revenus) par mois ---
    const int nombre = m_donnees.size();
    const double largeurGroupe = double(zone.width()) / nombre;     // largeur réservée à chaque mois
    const int largeurBarre = qMax(4, qMin(28, int(largeurGroupe * 0.32)));
    const QLocale francais(QLocale::French);                        // noms de mois en français

    for (int i = 0; i < nombre; ++i) {
        const TotauxMois& t = m_donnees.at(i);
        const double centre = zone.left() + largeurGroupe * (i + 0.5);   // milieu du groupe

        // Hauteurs proportionnelles à l'échelle (la division se fait en nombres décimaux).
        const int hauteurDepense = int(zone.height() * double(t.depenses) / echelle);
        const int hauteurRevenu = int(zone.height() * double(t.revenus) / echelle);

        // Barre de dépenses (à gauche du centre) puis barre de revenus (à droite).
        p.setPen(Qt::NoPen);
        p.setBrush(couleurDepense);
        p.drawRect(QRect(int(centre) - largeurBarre - 1, zone.bottom() - hauteurDepense, largeurBarre, hauteurDepense));
        p.setBrush(couleurRevenu);
        p.drawRect(QRect(int(centre) + 1, zone.bottom() - hauteurRevenu, largeurBarre, hauteurRevenu));

        // Nom du mois sous le groupe (ex. « oct. »).
        p.setPen(couleurTexte);
        p.drawText(QRect(int(centre - largeurGroupe / 2), zone.bottom() + 4, int(largeurGroupe), 18),
                   Qt::AlignHCenter | Qt::AlignTop, francais.toString(t.mois, QStringLiteral("MMM")));
    }

    // --- Légende en haut à gauche : carré de couleur + texte ---
    int x = margeGauche;
    p.setPen(Qt::NoPen);
    p.setBrush(couleurDepense);
    p.drawRect(QRect(x, 8, 10, 10));
    p.setPen(couleurTexte);
    p.drawText(QRect(x + 14, 4, 80, 18), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Dépenses"));
    x += 100;
    p.setPen(Qt::NoPen);
    p.setBrush(couleurRevenu);
    p.drawRect(QRect(x, 8, 10, 10));
    p.setPen(couleurTexte);
    p.drawText(QRect(x + 14, 4, 80, 18), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Revenus"));
}
