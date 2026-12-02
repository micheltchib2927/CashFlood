// Widget "carte de statistique" du tableau de bord : un titre, une grosse valeur et un sous-titre
// empilés dans un cadre (par exemple « Solde total » avec son montant).
// La couleur de la valeur change selon un "ton" (positif, négatif, neutre) grâce au style QSS.
// QVariant : type « valeur générique » exigé par setProperty() avec Qt 5
#include <QVariant>
#include "ui/widgets/StatCard.h"

// Inclusion des classes Qt utilisées ici
#include <QLabel>
#include <QStyle>
#include <QVBoxLayout>

// Constructeur : "title" est le titre de la carte. La classe hérite de QFrame (un cadre),
// d'où l'appel à QFrame(parent) après ":".
StatCard::StatCard(const QString& title, QWidget* parent)
    : QFrame(parent)
{
    // Le nom d'objet sert de "sélecteur" dans les fichiers de style QSS (comme un id en CSS)
    setObjectName(QStringLiteral("card")); // le style "card" est défini dans les fichiers QSS

    // QLabel : widget qui affiche du texte. "this" en parent : Qt le détruira avec la carte.
    m_title = new QLabel(title, this);
    m_title->setObjectName(QStringLiteral("cardTitle"));
    m_value = new QLabel(QStringLiteral("0"), this);
    m_value->setObjectName(QStringLiteral("cardValue"));
    // Propriété dynamique "tone" : le QSS s'en sert pour choisir la couleur du texte. Au départ : neutre.
    m_value->setProperty("tone", QStringLiteral("neutral"));
    // Le sous-titre commence vide ; il sera rempli plus tard avec setSubtitle()
    m_subtitle = new QLabel(this);
    m_subtitle->setObjectName(QStringLiteral("cardSubtitle"));

    // Les trois textes sont empilés verticalement
    // QVBoxLayout : place les widgets de haut en bas ; "this" l'installe dans la carte
    auto* layout = new QVBoxLayout(this);
    // Marges intérieures (gauche, haut, droite, bas) et espace entre les textes, en pixels
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(4);
    // L'ordre des addWidget donne l'ordre d'affichage : titre, valeur, sous-titre
    layout->addWidget(m_title);
    layout->addWidget(m_value);
    layout->addWidget(m_subtitle);
}

// Petites méthodes pour changer les textes affichés depuis l'extérieur
void StatCard::setValue(const QString& text) { m_value->setText(text); }
void StatCard::setSubtitle(const QString& text) { m_subtitle->setText(text); }

// Change le ton de la valeur (par exemple "positive", "negative" ou "neutral") pour la recolorer
void StatCard::setTone(const QString& tone)
{
    // On met à jour la propriété que le style QSS lit
    m_value->setProperty("tone", tone);
    // On force Qt à réappliquer la feuille de style, car la propriété a changé
    // (Qt ne relit pas le QSS tout seul quand une propriété dynamique change)
    // unpolish retire le style actuel du widget...
    m_value->style()->unpolish(m_value);
    // ...et polish l'applique de nouveau avec la nouvelle valeur de la propriété
    m_value->style()->polish(m_value);
}
