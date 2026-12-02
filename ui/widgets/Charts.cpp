// Ce fichier contient les trois graphiques de l'application, dessinés "à la main"
// avec QPainter (la classe de Qt qui sert à dessiner : lignes, rectangles, texte, courbes...) :
//   - PieChartWidget  : un anneau (camembert troué) avec une légende ;
//   - BarChartWidget  : des barres groupées (revenus / dépenses par mois) ;
//   - LineChartWidget : une courbe avec une aire dégradée dessous.
// Chaque widget redessine tout dans paintEvent() et réagit à la souris (survol + infobulle).

// On inclut d'abord l'en-tête de notre propre fichier : il déclare les classes définies ici.
#include "ui/widgets/Charts.h"

// QFontMetrics sert à mesurer la taille d'un texte (pour le couper s'il est trop long).
#include <QFontMetrics>
// QLinearGradient sert à faire un dégradé de couleur (utilisé sous la courbe).
#include <QLinearGradient>
// QMouseEvent décrit un évènement de souris (position, bouton...).
#include <QMouseEvent>
// QPainter est l'outil de dessin principal.
#include <QPainter>
// QPainterPath permet de définir une forme complexe (suite de lignes et d'arcs).
#include <QPainterPath>
// QToolTip affiche la petite bulle d'info près du curseur.
#include <QToolTip>
// QtMath apporte des fonctions mathématiques et la constante M_PI.
#include <QtMath>
// algorithm : std::min, std::max, std::clamp, std::min_element...
#include <algorithm>
// cmath : std::pow, std::log10, std::atan2, std::sqrt...
#include <cmath>
// DataBus : sert à envoyer / recevoir des signaux globaux (ici : changement de thème).
#include "core/DataBus.h"
// Utils : fonctions utilitaires (formatage des montants d'argent).
#include "core/Utils.h"
// ThemeManager : sait si le thème actuel est sombre ou clair.
#include "services/ThemeManager.h"
// Palette FinNote de l'équipe (couleurs communes)
#include "ui/widgets/FinNote.h"

// ---------------------------------------------------------------------------
//  Couleurs communes aux graphiques (dépendent du thème)
// ---------------------------------------------------------------------------
// Un namespace anonyme rend ces fonctions privées à ce fichier .cpp
// (aucun autre fichier ne peut les appeler ni les confondre avec les siennes).
namespace {

// Chaque fonction ci-dessous renvoie une couleur de la palette FinNote (clair ou sombre selon le thème).
// Le test "condition ? a : b" veut dire : si la condition est vraie, on prend a, sinon b.
// Les couleurs sont écrites en hexadécimal "#RRGGBB" (rouge, vert, bleu).
// Couleur du texte principal.
QColor textColor()   { return FinNote::text(); }
// Couleur du texte secondaire (grisé).
QColor mutedColor()  { return FinNote::muted(); }
// Couleur des lignes de grille (très discrète).
QColor gridColor()   { return FinNote::border(); }
// Couleur du fond de la "carte" qui contient le graphique.
QColor cardColor()   { return FinNote::card(); }
// Couleur d'accent de l'application (utilisée pour la courbe).
QColor accentColor() { return FinNote::primary(); }
// Couleur des revenus (bleu FinNote).
QColor incomeColor() { return FinNote::info(); }
// Couleur des dépenses (rouge FinNote).
QColor expenseColor(){ return FinNote::danger(); }

// Arrondit un maximum vers une valeur "ronde" (1, 2, 2.5, 5 ou 10 fois une puissance de 10)
// Exemple : 7300 devient 10000, 1800 devient 2000. L'axe vertical aura ainsi des graduations lisibles.
double niceMax(double value)
{
    // Si la valeur est nulle ou négative, on renvoie une valeur par défaut pour ne pas faire de log(0).
    if (value <= 0)
        return 1000.0;
    // log10 donne le nombre de chiffres - 1 ; floor l'arrondit vers le bas ; pow(10, ...) redonne la puissance de 10.
    // Ex : value = 7300 -> log10 = 3,86 -> floor = 3 -> magnitude = 1000.
    const double magnitude = std::pow(10.0, std::floor(std::log10(value))); // ordre de grandeur
    // On ramène la valeur dans l'intervalle [1 ; 10] en la divisant par la puissance de 10. Ex : 7,3.
    const double normalized = value / magnitude;                              // entre 1 et 10
    // Par défaut on prend 10 (cas où la valeur normalisée dépasse 5).
    double nice = 10.0;
    // On choisit le plus petit palier "rond" qui est supérieur ou égal à la valeur normalisée.
    if (normalized <= 1.0) nice = 1.0;
    else if (normalized <= 2.0) nice = 2.0;
    else if (normalized <= 2.5) nice = 2.5;
    else if (normalized <= 5.0) nice = 5.0;
    // On remet à l'échelle : palier rond multiplié par la puissance de 10. Ex : 10 * 1000 = 10000.
    return nice * magnitude;
}

} // namespace

// ===========================================================================
//  PieChartWidget
// ===========================================================================

// Constructeur : on passe le parent à QWidget (le parent détruira ce widget en même temps que lui).
PieChartWidget::PieChartWidget(QWidget* parent)
    : QWidget(parent)
{
    // Par défaut, Qt n'envoie mouseMoveEvent que si un bouton est enfoncé.
    // Avec le "mouse tracking", on le reçoit à chaque mouvement : indispensable pour le survol.
    setMouseTracking(true); // reçoit les mouvements de souris même sans clic
    // Redessine le graphique quand le thème change
    // connect relie un signal (themeChanged) à un slot (update) : quand le signal part, update() est appelé.
    // qOverload<>(...) précise quelle version de update() on veut, car il en existe plusieurs.
    connect(&DataBus::instance(), &DataBus::themeChanged, this, qOverload<>(&QWidget::update));
}

// Taille minimale conseillée au système de mise en page (largeur 360, hauteur 220 pixels).
QSize PieChartWidget::minimumSizeHint() const { return QSize(360, 220); }

// Reçoit la liste des parts à afficher (libellé, valeur, couleur).
void PieChartWidget::setItems(const QList<ChartItem>& items)
{
    // On garde une copie des données dans le widget.
    m_items = items;
    // On remet le total à zéro avant de le recalculer.
    m_total = 0;
    // Boucle "pour chaque" : on parcourt toutes les parts (const & évite de les copier).
    for (const ChartItem& item : m_items)
        m_total += item.value; // somme de toutes les parts
    // -1 signifie "aucune part survolée" (les indices valides commencent à 0).
    m_hover = -1;
    // update() ne dessine pas tout de suite : il demande à Qt de rappeler paintEvent() dès que possible.
    // Sans cet appel, l'écran garderait l'ancien dessin malgré les nouvelles données.
    update(); // demande un nouveau dessin
}

// Calcule le carré dans lequel on dessine l'anneau.
QRectF PieChartWidget::pieRect() const
{
    // Le côté est le plus petit entre : la hauteur disponible (moins des marges) et 48 % de la largeur
    // (le reste de la largeur sert à la légende). std::min<double> force la comparaison en double.
    const double size = std::min<double>(height() - 24.0, width() * 0.48); // anneau carré
    // QRectF(x, y, largeur, hauteur) : 12 px de marge à gauche, et centré verticalement.
    return QRectF(12.0, (height() - size) / 2.0, size, size);
}

// Renvoie l'indice de la part qui se trouve sous la position de la souris, ou -1 s'il n'y en a pas.
int PieChartWidget::sliceAt(const QPointF& pos) const
{
    // Pas de données : rien ne peut être survolé.
    if (m_total <= 0)
        return -1;
    // Rectangle de l'anneau, dont on utilisera le centre et le rayon.
    const QRectF r = pieRect();
    // dx : décalage horizontal de la souris par rapport au centre de l'anneau.
    const double dx = pos.x() - r.center().x();
    // dy : décalage vertical, calculé "à l'envers" pour avoir un repère mathématique habituel
    // (à l'écran, y augmente vers le bas ; en maths, vers le haut).
    const double dy = r.center().y() - pos.y(); // axe vertical inversé (y vers le haut)
    // Distance entre la souris et le centre (théorème de Pythagore).
    const double distance = std::sqrt(dx * dx + dy * dy);
    // Rayon extérieur de l'anneau = moitié de la largeur du carré.
    const double outer = r.width() / 2.0;
    // Si la souris est trop loin (4 px de tolérance, car la part survolée grossit) ou dans le trou central
    // (rayon du trou = 58 % du rayon extérieur), on est hors de l'anneau.
    if (distance > outer + 4.0 || distance < outer * 0.58)
        return -1; // hors de l'anneau
    // Angle mesuré depuis le haut, dans le sens horaire (0..360)
    // atan2(dy, dx) donne l'angle en radians depuis l'axe horizontal droit, dans le sens inverse des aiguilles.
    // * 180 / M_PI convertit les radians en degrés.
    // 90 - angle : on part du haut (12 h) au lieu de la droite (3 h) et on tourne dans le sens horaire.
    // + 360 puis fmod(..., 360) ramènent le résultat entre 0 et 360 (même si l'angle était négatif).
    double angle = std::fmod(90.0 - std::atan2(dy, dx) * 180.0 / M_PI + 360.0, 360.0);
    // Somme des angles des parts déjà parcourues.
    double cumulative = 0.0;
    // On parcourt les parts dans l'ordre où elles sont dessinées.
    for (int i = 0; i < m_items.size(); ++i) {
        // L'angle d'une part = 360° x (sa valeur / total). On l'ajoute au cumul : c'est la fin de cette part.
        cumulative += 360.0 * double(m_items.at(i).value) / double(m_total);
        // Dès que l'angle de la souris est inférieur à la fin de la part, c'est cette part-là.
        if (angle <= cumulative)
            return i;
    }
    // Sécurité : aucun résultat trouvé (arrondis), donc aucune part.
    return -1;
}

// paintEvent est appelée automatiquement par Qt chaque fois que le widget doit être (re)dessiné :
// à l'affichage, au redimensionnement, ou après un update().
void PieChartWidget::paintEvent(QPaintEvent*)
{
    // On crée le peintre : il dessine directement sur ce widget (this). Il se termine à la fin de la fonction.
    QPainter p(this);
    // L'antialiasing lisse les bords des formes (sinon les cercles paraissent crénelés).
    p.setRenderHint(QPainter::Antialiasing);

    // Cas particulier : total nul ou négatif, donc aucune part à montrer.
    if (m_total <= 0) { // rien à dessiner
        // setPen choisit la couleur du trait / du texte.
        p.setPen(mutedColor());
        // On écrit un message centré dans tout le widget (rect() = zone entière du widget).
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Aucune donnée pour cette période"));
        // On quitte : inutile de dessiner le reste.
        return;
    }

    // Zone carrée où l'on dessine l'anneau.
    const QRectF r = pieRect();
    // Les angles de Qt sont en degrés, 0° = à droite (3 h), positif = sens inverse des aiguilles.
    // 90° correspond donc au haut du cercle (12 h).
    double start = 90.0; // on commence en haut du cercle
    // Une itération par part de l'anneau.
    for (int i = 0; i < m_items.size(); ++i) {
        // Angle balayé par la part : proportion de la valeur dans le total, sur 360°.
        // On met un signe moins car un angle négatif tourne dans le sens des aiguilles d'une montre.
        const double span = -360.0 * double(m_items.at(i).value) / double(m_total); // négatif = sens horaire
        // Copie du rectangle de base (on peut donc la modifier sans toucher à r).
        QRectF rr = r;
        // Si c'est la part sous la souris...
        if (i == m_hover)
            // adjust(-4, -4, 4, 4) agrandit le rectangle de 4 px de chaque côté : la part "sort" un peu.
            rr.adjust(-4, -4, 4, 4); // la part survolée grossit légèrement
        // QPainterPath = "chemin" : une forme qu'on construit étape par étape avant de la dessiner.
        QPainterPath slice;
        // On se place au centre : la part est un "quartier de tarte" qui part du centre.
        slice.moveTo(rr.center());
        // arcTo dessine un arc d'ellipse dans le rectangle rr, de l'angle start, sur l'angle span.
        // Qt relie automatiquement le point actuel (le centre) au début de l'arc.
        slice.arcTo(rr, start, span);
        // closeSubpath ferme la forme en revenant au centre : le quartier est complet.
        slice.closeSubpath();
        QPainterPath hole; // le trou central transforme le camembert en anneau
        // Rayon du trou = 58 % du rayon extérieur (moitié de la largeur de rr).
        const double holeRadius = rr.width() / 2.0 * 0.58;
        // On ajoute un cercle (ellipse de même largeur et hauteur) centré au milieu.
        hole.addEllipse(rr.center(), holeRadius, holeRadius);
        // QPen = le "stylo" (contour). Ici une couleur identique au fond, épaisseur 2 px, pour séparer les parts.
        p.setPen(QPen(cardColor(), 2)); // fin liseré de la couleur du fond entre les parts
        // QBrush = le "pinceau" (remplissage). Passer une couleur à setBrush crée un pinceau uni.
        p.setBrush(m_items.at(i).color);
        // subtracted() retire le trou de la part (soustraction de formes), puis on dessine le résultat.
        p.drawPath(slice.subtracted(hole));
        // La part suivante commence là où celle-ci se termine (span est négatif, donc on tourne en sens horaire).
        start += span;
    }

    // Texte au centre : total
    // Première ligne du centre : le mot "Total" en petit et en gris.
    p.setPen(mutedColor());
    // On part de la police du widget, qu'on réduit d'un point.
    QFont small = font();
    small.setPointSizeF(small.pointSizeF() - 1);
    // setFont applique cette police aux prochains textes dessinés.
    p.setFont(small);
    // drawText dans un rectangle de 120 x 18 centré horizontalement, juste au-dessus du centre de l'anneau.
    p.drawText(QRectF(r.center().x() - 60, r.center().y() - 22, 120, 18), Qt::AlignCenter, QStringLiteral("Total"));
    // Deuxième ligne : le montant, en gras et un peu plus grand que la normale.
    QFont big = font();
    big.setBold(true);
    big.setPointSizeF(big.pointSizeF() + 2);
    p.setFont(big);
    p.setPen(textColor());
    // shortMoney écrit le montant de façon abrégée (ex : 12 k). Rectangle de 140 x 24, juste sous le centre.
    p.drawText(QRectF(r.center().x() - 70, r.center().y() - 4, 140, 24), Qt::AlignCenter, Utils::shortMoney(m_total));

    // Légende à droite
    // On remet la police normale pour la légende.
    p.setFont(font());
    // Position horizontale de la légende : 28 px à droite de l'anneau.
    const double legendX = r.right() + 28.0;
    // Hauteur de chaque ligne de légende.
    const double rowHeight = 24.0;
    // Nombre de lignes qui tiennent dans la hauteur (au moins 1). int(...) tronque la partie décimale.
    const int maxRows = std::max(1, int((height() - 16.0) / rowHeight));
    // On n'affiche pas plus de lignes que de places disponibles, ni que de parts existantes.
    const int rows = std::min<int>(maxRows, m_items.size());
    // y = position verticale de la première ligne, calculée pour centrer toute la légende.
    double y = (height() - rows * rowHeight) / 2.0;
    // QFontMetrics mesure les textes avec la police actuelle.
    const QFontMetrics fm(font());
    // On dessine une ligne de légende par part visible.
    for (int i = 0; i < rows; ++i) {
        // NoPen = pas de contour pour la pastille.
        p.setPen(Qt::NoPen);
        p.setBrush(m_items.at(i).color);
        // Petit carré de 12 x 12 px aux coins arrondis (rayon 3), de la couleur de la part.
        p.drawRoundedRect(QRectF(legendX, y + 6.0, 12.0, 12.0), 3, 3); // pastille de couleur
        // Pourcentage de la part, arrondi à l'entier le plus proche.
        const int percent = int(std::round(100.0 * double(m_items.at(i).value) / double(m_total)));
        // On le transforme en texte, par exemple "35 %".
        const QString percentText = QString::number(percent) + QStringLiteral(" %");
        // Largeur laissée au libellé : on enlève la position de la légende, le pourcentage et des marges.
        const double available = width() - legendX - 24.0 - fm.horizontalAdvance(percentText) - 40.0;
        // Le libellé est en couleur forte s'il est survolé, en gris sinon.
        p.setPen(i == m_hover ? textColor() : mutedColor());
        // drawText avec un QPointF : le point donne le début de la ligne de base du texte.
        // elidedText coupe le texte avec "…" à droite s'il dépasse la largeur donnée (au moins 40 px).
        p.drawText(QPointF(legendX + 20.0, y + 17.0),
                   fm.elidedText(m_items.at(i).label, Qt::ElideRight, int(std::max(40.0, available))));
        // Le pourcentage est aligné à droite du widget, centré verticalement dans sa ligne.
        p.drawText(QRectF(width() - 56.0, y, 48.0, rowHeight), Qt::AlignRight | Qt::AlignVCenter, percentText);
        // On descend d'une ligne pour la part suivante.
        y += rowHeight;
    }
}

// Appelée par Qt à chaque mouvement de souris sur le widget (grâce à setMouseTracking).
void PieChartWidget::mouseMoveEvent(QMouseEvent* event)
{
    // localPos() donne les coordonnées de la souris dans le widget ; on cherche la part correspondante.
    const int index = sliceAt(event->localPos());
    // On ne redessine que si la part survolée a changé : cela évite des dessins inutiles.
    if (index != m_hover) {
        // On mémorise la nouvelle part survolée.
        m_hover = index;
        // On redessine pour que la part grossisse (ou revienne à la normale).
        update();
    }
    // Si la souris est bien sur une part, on affiche une infobulle.
    if (index >= 0) {
        // Référence (sans copie) vers la part survolée.
        const ChartItem& item = m_items.at(index);
        // showText affiche la bulle à la position de la souris sur l'écran (globalPos),
        // convertie en point entier. Le texte contient le libellé, un retour à la ligne et le montant.
        QToolTip::showText(event->globalPos(),
                           item.label + QStringLiteral("\n") + Utils::formatMoney(item.value), this);
    } else {
        // Sinon, on cache l'infobulle éventuellement affichée.
        QToolTip::hideText();
    }
}

// Appelée quand la souris quitte le widget.
void PieChartWidget::leaveEvent(QEvent*)
{
    // Plus aucune part n'est survolée.
    m_hover = -1;
    // On redessine pour effacer l'effet de survol.
    update();
}

// ===========================================================================
//  BarChartWidget
// ===========================================================================

// Constructeur du graphique en barres.
BarChartWidget::BarChartWidget(QWidget* parent)
    : QWidget(parent)
{
    // Même principe que pour l'anneau : on veut suivre la souris sans clic.
    setMouseTracking(true);
    // Redessin automatique quand le thème (clair / sombre) change.
    connect(&DataBus::instance(), &DataBus::themeChanged, this, qOverload<>(&QWidget::update));
}

// Taille minimale conseillée : 420 x 240 pixels.
QSize BarChartWidget::minimumSizeHint() const { return QSize(420, 240); }

// Reçoit les points mensuels (libellé du mois, revenus, dépenses).
void BarChartWidget::setData(const QList<MonthlyPoint>& points)
{
    // Copie des nouvelles données.
    m_points = points;
    // Aucun mois survolé pour le moment.
    m_hover = -1;
    // On demande un nouveau dessin avec les nouvelles données.
    update();
}

// Zone rectangulaire où se trouvent les barres (le reste sert aux marges, aux graduations et à la légende).
QRectF BarChartWidget::plotRect() const
{
    // x = 58 (place pour les graduations à gauche), y = 34 (place pour la légende en haut).
    // Largeur = largeur du widget - marge gauche - marge droite ; hauteur = hauteur - marge haute - marge basse (libellés).
    return QRectF(58.0, 34.0, width() - 58.0 - 14.0, height() - 34.0 - 30.0); // marges autour des barres
}

// Renvoie l'indice du mois (groupe de barres) sous la souris, ou -1.
int BarChartWidget::groupAt(const QPointF& pos) const
{
    // Zone de tracé.
    const QRectF plot = plotRect();
    // Sans donnée, ou si la souris est en dehors de la zone de tracé, il n'y a rien à survoler.
    if (m_points.isEmpty() || !plot.contains(pos))
        return -1;
    // Largeur de la colonne réservée à chaque mois : la zone est divisée en parts égales.
    const double groupWidth = plot.width() / m_points.size();
    // Distance depuis le bord gauche divisée par la largeur d'une colonne = numéro de colonne.
    // min(...) empêche de dépasser le dernier indice si la souris est tout à fait sur le bord droit.
    return std::min<int>(m_points.size() - 1, int((pos.x() - plot.left()) / groupWidth));
}

// Dessin complet du graphique en barres.
void BarChartWidget::paintEvent(QPaintEvent*)
{
    // Création du peintre sur ce widget, avec lissage des bords.
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    qint64 maxValue = 0; // plus grande valeur affichée
    // On cherche la plus grande valeur (revenu ou dépense) pour régler la hauteur de l'axe.
    for (const MonthlyPoint& pt : m_points)
        // std::max avec des accolades { } compare plus de deux valeurs à la fois.
        maxValue = std::max({ maxValue, pt.income, pt.expense });
    // S'il n'y a aucune donnée ou que tout vaut zéro, on affiche un message à la place.
    if (m_points.isEmpty() || maxValue <= 0) {
        p.setPen(mutedColor());
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Aucune donnée pour cette période"));
        return;
    }

    // Zone de tracé des barres.
    const QRectF plot = plotRect();
    // Valeur en haut de l'axe : le maximum arrondi à un nombre "rond" (voir niceMax plus haut).
    const double top = niceMax(double(maxValue)); // sommet de l'axe vertical

    // Lignes horizontales et graduations de l'axe vertical
    // Police un peu plus petite pour les graduations.
    QFont small = font();
    small.setPointSizeF(small.pointSizeF() - 1);
    p.setFont(small);
    // 5 lignes : i = 0 (bas, valeur 0) jusqu'à i = 4 (haut, valeur top).
    for (int i = 0; i <= 4; ++i) {
        // Position verticale de la ligne : on part du bas et on monte de i quarts de la hauteur
        // (en pixels, y diminue quand on monte).
        const double y = plot.bottom() - plot.height() * i / 4.0;
        // Trait fin de la couleur de la grille.
        p.setPen(QPen(gridColor(), 1));
        // Ligne horizontale sur toute la largeur de la zone de tracé.
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(mutedColor());
        // Valeur de la graduation = top * i / 4, écrite à gauche, alignée à droite et centrée verticalement
        // sur la ligne (le rectangle fait 18 px de haut, d'où le décalage de 9).
        p.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                   Utils::shortMoney(qint64(top * i / 4.0)));
    }

    // Légende en haut à gauche
    // Pastille verte pour les revenus : pas de contour, remplie de la couleur des revenus.
    p.setPen(Qt::NoPen);
    p.setBrush(incomeColor());
    p.drawRoundedRect(QRectF(plot.left(), 10, 10, 10), 3, 3);
    // Texte "Revenus" juste à droite de la pastille.
    p.setPen(mutedColor());
    p.drawText(QPointF(plot.left() + 16, 19), QStringLiteral("Revenus"));
    // Pastille rouge pour les dépenses, décalée de 80 px vers la droite.
    p.setPen(Qt::NoPen);
    p.setBrush(expenseColor());
    p.drawRoundedRect(QRectF(plot.left() + 80, 10, 10, 10), 3, 3);
    // Texte "Dépenses" à droite de la deuxième pastille.
    p.setPen(mutedColor());
    p.drawText(QPointF(plot.left() + 96, 19), QStringLiteral("Dépenses"));

    // Barres
    // Largeur de la colonne d'un mois.
    const double groupWidth = plot.width() / m_points.size();
    // Largeur d'une barre : 32 % de la colonne, mais jamais plus de 28 px (pour ne pas avoir des barres énormes).
    const double barWidth = std::min(groupWidth * 0.32, 28.0);
    // On n'écrit un libellé de mois que toutes les "labelStep" colonnes, pour viser environ 8 libellés au maximum.
    // ceil arrondit vers le haut ; max(1, ...) garantit un pas d'au moins 1.
    const int labelStep = std::max(1, int(std::ceil(m_points.size() / 8.0))); // évite les libellés qui se chevauchent
    // Une itération par mois.
    for (int i = 0; i < m_points.size(); ++i) {
        // Données du mois courant (référence, sans copie).
        const MonthlyPoint& pt = m_points.at(i);
        // Milieu horizontal de la colonne du mois : début + (i + 0,5) colonnes.
        const double centerX = plot.left() + groupWidth * (i + 0.5);
        if (i == m_hover) { // fond léger sur le mois survolé
            p.setPen(Qt::NoPen);
            // On part du gris des textes et on le rend presque transparent (alpha 28 sur 255).
            QColor hoverColor = mutedColor();
            hoverColor.setAlpha(28);
            p.setBrush(hoverColor);
            // Rectangle arrondi couvrant toute la hauteur de la colonne, avec 2 px de marge de chaque côté.
            p.drawRoundedRect(QRectF(plot.left() + groupWidth * i + 2, plot.top(), groupWidth - 4, plot.height()), 6, 6);
        }
        // Conversion valeur -> pixels : produit en croix.
        // Si "top" correspond à toute la hauteur du tracé, alors une valeur v fait hauteur * v / top.
        const double incomeHeight = plot.height() * double(pt.income) / top;
        const double expenseHeight = plot.height() * double(pt.expense) / top;
        // Pas de contour pour les barres.
        p.setPen(Qt::NoPen);
        p.setBrush(incomeColor());
        // On ne dessine la barre que si le revenu est positif.
        // Elle est à gauche du centre (centerX - barWidth - 2) ; son coin haut est à (bas - hauteur),
        // car les y augmentent vers le bas de l'écran.
        if (pt.income > 0)
            p.drawRoundedRect(QRectF(centerX - barWidth - 2, plot.bottom() - incomeHeight, barWidth, incomeHeight), 4, 4);
        p.setBrush(expenseColor());
        // Barre des dépenses, placée à droite du centre (2 px d'écart entre les deux barres).
        if (pt.expense > 0)
            p.drawRoundedRect(QRectF(centerX + 2, plot.bottom() - expenseHeight, barWidth, expenseHeight), 4, 4);
        if (i % labelStep == 0) { // libellé du mois sous les barres
            // % donne le reste de la division : on n'écrit que 1 mois sur "labelStep".
            // Le mois survolé est écrit avec la couleur forte.
            p.setPen(i == m_hover ? textColor() : mutedColor());
            // Texte centré dans la colonne, 6 px sous le bas de la zone de tracé.
            p.drawText(QRectF(centerX - groupWidth / 2, plot.bottom() + 6, groupWidth, 18), Qt::AlignCenter, pt.label);
        }
    }
}

// Appelée à chaque mouvement de souris sur le graphique en barres.
void BarChartWidget::mouseMoveEvent(QMouseEvent* event)
{
    // Quel mois se trouve sous la souris ?
    const int index = groupAt(event->localPos());
    // Redessin seulement si le mois survolé a changé.
    if (index != m_hover) {
        m_hover = index;
        update();
    }
    // Si la souris est sur un mois, on affiche une infobulle avec ses valeurs.
    if (index >= 0) {
        const MonthlyPoint& pt = m_points.at(index);
        // Le texte est construit par morceaux : mois, revenus, dépenses, séparés par des retours à la ligne.
        QToolTip::showText(event->globalPos(),
                           pt.label + QStringLiteral("\nRevenus : ") + Utils::formatMoney(pt.income)
                               + QStringLiteral("\nDépenses : ") + Utils::formatMoney(pt.expense), this);
    } else {
        // Sinon, on cache l'infobulle.
        QToolTip::hideText();
    }
}

// Appelée quand la souris sort du graphique en barres.
void BarChartWidget::leaveEvent(QEvent*)
{
    // On retire le survol et on redessine.
    m_hover = -1;
    update();
}

// ===========================================================================
//  LineChartWidget
// ===========================================================================

// Constructeur du graphique en courbe.
LineChartWidget::LineChartWidget(QWidget* parent)
    : QWidget(parent)
{
    // Suivi de la souris sans clic, pour le repère et l'infobulle.
    setMouseTracking(true);
    // Redessin automatique au changement de thème.
    connect(&DataBus::instance(), &DataBus::themeChanged, this, qOverload<>(&QWidget::update));
}

// Taille minimale conseillée : 420 x 220 pixels.
QSize LineChartWidget::minimumSizeHint() const { return QSize(420, 220); }

// Reçoit les valeurs de la courbe, leurs libellés (axe horizontal) et un booléen "money"
// qui indique si ce sont des montants d'argent ou des nombres simples.
void LineChartWidget::setData(const QList<double>& values, const QStringList& labels, bool money)
{
    // Copie des données et du mode d'affichage.
    m_values = values;
    m_labels = labels;
    m_money = money;
    // Aucun point survolé.
    m_hover = -1;
    // On redessine avec les nouvelles données.
    update();
}

// Zone où la courbe est tracée, avec des marges pour les graduations (gauche) et les libellés (bas).
QRectF LineChartWidget::plotRect() const
{
    return QRectF(62.0, 14.0, width() - 62.0 - 16.0, height() - 14.0 - 30.0);
}

// Met une valeur en forme pour l'infobulle.
QString LineChartWidget::formatValue(double value) const
{
    // Si c'est de l'argent : arrondi à l'entier (llround) puis formatage monétaire.
    // Sinon : nombre avec 2 chiffres après la virgule ('f' = notation décimale normale).
    return m_money ? Utils::formatMoney(qint64(std::llround(value))) : QString::number(value, 'f', 2);
}

// Dessin complet de la courbe.
void LineChartWidget::paintEvent(QPaintEvent*)
{
    // Peintre sur ce widget, avec lissage des bords.
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Il faut au moins deux points pour tracer une ligne.
    if (m_values.size() < 2) {
        p.setPen(mutedColor());
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Pas assez de données à afficher"));
        return;
    }

    // Zone de tracé.
    const QRectF plot = plotRect();
    // min_element / max_element renvoient un itérateur (une sorte de pointeur) vers le plus petit / grand élément ;
    // l'étoile * donne la valeur pointée.
    double minV = *std::min_element(m_values.begin(), m_values.end());
    double maxV = *std::max_element(m_values.begin(), m_values.end());
    if (maxV - minV < 1e-9) { // courbe plate : on élargit l'échelle pour éviter une division par zéro
        // Si toutes les valeurs sont égales, maxV - minV vaudrait 0 et on diviserait par 0 plus bas.
        maxV += 1.0;
        minV -= 1.0;
    }
    // Marge de 8 % de l'écart, ajoutée en haut et en bas pour que la courbe ne touche pas les bords.
    const double pad = (maxV - minV) * 0.08; // petite marge haut et bas
    minV -= pad;
    maxV += pad;

    // Police réduite pour les graduations et libellés.
    QFont small = font();
    small.setPointSizeF(small.pointSizeF() - 1);
    p.setFont(small);

    // Grille et graduations verticales
    // 5 lignes horizontales, du bas (i = 0) au haut (i = 4).
    for (int i = 0; i <= 4; ++i) {
        // Position verticale de la ligne (on monte de i quarts de la hauteur).
        const double y = plot.bottom() - plot.height() * i / 4.0;
        // Trait fin de la couleur de la grille, sur toute la largeur de la zone.
        p.setPen(QPen(gridColor(), 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        // Valeur correspondant à cette ligne : on part de minV et on avance de i quarts de l'écart.
        const double value = minV + (maxV - minV) * i / 4.0;
        p.setPen(mutedColor());
        // Texte à gauche de la ligne : montant abrégé si argent, sinon nombre avec 1 décimale.
        p.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                   m_money ? Utils::shortMoney(qint64(std::llround(value))) : QString::number(value, 'f', 1));
    }

    // Conversion valeur -> position à l'écran
    // Nombre de points de la courbe.
    const int n = m_values.size();
    // Lambda : une petite fonction définie sur place. [&] lui permet d'utiliser les variables d'alentour
    // (plot, n, minV, maxV, m_values). Elle renvoie le point en pixels pour le i-ème élément.
    auto pointAt = [&](int i) {
        // x : les n points sont répartis régulièrement entre le bord gauche et le bord droit (n - 1 intervalles).
        const double x = plot.left() + plot.width() * i / double(n - 1);
        // y : proportion de la valeur entre minV et maxV (0 à 1), multipliée par la hauteur,
        // puis retranchée du bas (car l'axe y de l'écran descend).
        const double y = plot.bottom() - plot.height() * (m_values.at(i) - minV) / (maxV - minV);
        return QPointF(x, y);
    };

    // Tracé de la ligne
    // On construit le chemin de la courbe : on se place au premier point...
    QPainterPath line;
    line.moveTo(pointAt(0));
    // ...puis on le relie en ligne droite à chacun des points suivants.
    for (int i = 1; i < n; ++i)
        line.lineTo(pointAt(i));

    // Aire dégradée sous la courbe
    // On copie le chemin de la ligne, puis on le ferme par le bas pour obtenir une surface.
    QPainterPath area = line;
    // Du dernier point, on descend dans le coin bas droit...
    area.lineTo(QPointF(plot.right(), plot.bottom()));
    // ...on va au coin bas gauche...
    area.lineTo(QPointF(plot.left(), plot.bottom()));
    // ...et on referme la forme en revenant au premier point.
    area.closeSubpath();
    // Dégradé linéaire vertical : de (x = 0, haut de la zone) à (x = 0, bas de la zone).
    QLinearGradient gradient(0, plot.top(), 0, plot.bottom());
    // Couleur du haut : la couleur d'accent, assez visible (alpha 70 sur 255).
    QColor top = accentColor();
    top.setAlpha(70);
    // Couleur du bas : la même, mais totalement transparente (alpha 0), pour un effet de fondu.
    QColor bottom = accentColor();
    bottom.setAlpha(0);
    // setColorAt(position, couleur) : 0.0 = début du dégradé (haut), 1.0 = fin (bas).
    gradient.setColorAt(0.0, top);
    gradient.setColorAt(1.0, bottom);
    // fillPath remplit la surface avec le dégradé (sans contour).
    p.fillPath(area, gradient);

    // Stylo de la courbe : couleur d'accent, 2,2 px, trait continu, extrémités et coins arrondis.
    p.setPen(QPen(accentColor(), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    // Pas de remplissage : on ne veut que le trait de la ligne.
    p.setBrush(Qt::NoBrush);
    p.drawPath(line);

    // Libellés de l'axe horizontal (environ 6)
    // On n'écrit qu'un libellé tous les n/6 points pour qu'ils ne se chevauchent pas (au moins 1).
    const int labelStep = std::max(1, n / 6);
    p.setPen(mutedColor());
    // On avance de labelStep en labelStep, sans dépasser le nombre de points ni le nombre de libellés disponibles.
    for (int i = 0; i < n && i < m_labels.size(); i += labelStep) {
        // Position du point sur la courbe : on utilise son x pour centrer le libellé dessous.
        const QPointF pt = pointAt(i);
        p.drawText(QRectF(pt.x() - 30, plot.bottom() + 6, 60, 18), Qt::AlignCenter, m_labels.at(i));
    }

    // Point et repère vertical sous la souris
    // Seulement si un point valide est survolé.
    if (m_hover >= 0 && m_hover < n) {
        const QPointF pt = pointAt(m_hover);
        // Trait vertical en pointillés (Qt::DashLine) sur toute la hauteur de la zone.
        p.setPen(QPen(mutedColor(), 1, Qt::DashLine));
        p.drawLine(QPointF(pt.x(), plot.top()), QPointF(pt.x(), plot.bottom()));
        // Cercle plein de la couleur d'accent, avec un contour de la couleur du fond pour bien le détacher.
        p.setPen(QPen(cardColor(), 2));
        p.setBrush(accentColor());
        // drawEllipse(centre, rayonX, rayonY) : rayons égaux = un cercle de 5 px de rayon.
        p.drawEllipse(pt, 5, 5);
    }
}

// Appelée à chaque mouvement de souris sur la courbe.
void LineChartWidget::mouseMoveEvent(QMouseEvent* event)
{
    // Zone de tracé et nombre de points.
    const QRectF plot = plotRect();
    const int n = m_values.size();
    // Si pas assez de points, ou si la souris est hors de la zone (élargie de 10 px à gauche et à droite
    // pour pouvoir atteindre les points situés sur les bords), on annule le survol.
    if (n < 2 || !plot.adjusted(-10, 0, 10, 0).contains(event->localPos())) {
        // On ne redessine que si un point était effectivement survolé.
        if (m_hover != -1) {
            m_hover = -1;
            update();
        }
        // On cache l'infobulle et on sort de la fonction.
        QToolTip::hideText();
        return;
    }
    // Point le plus proche horizontalement de la souris
    // ratio : position de la souris dans la zone, de 0 (bord gauche) à 1 (bord droit).
    const double ratio = (event->localPos().x() - plot.left()) / plot.width();
    // On multiplie par (n - 1) pour avoir un numéro de point, arrondi au plus proche (lround),
    // puis clamp le force à rester entre 0 et n - 1.
    const int index = std::clamp(int(std::lround(ratio * (n - 1))), 0, n - 1);
    // Redessin seulement si le point survolé a changé.
    if (index != m_hover) {
        m_hover = index;
        update();
    }
    // Libellé du point, ou texte vide s'il n'y en a pas pour cet indice.
    const QString label = index < m_labels.size() ? m_labels.at(index) : QString();
    // Infobulle : libellé, retour à la ligne, puis la valeur mise en forme.
    QToolTip::showText(event->globalPos(), label + QStringLiteral("\n") + formatValue(m_values.at(index)), this);
}

// Appelée quand la souris quitte la courbe.
void LineChartWidget::leaveEvent(QEvent*)
{
    // On retire le survol et on redessine.
    m_hover = -1;
    update();
}
