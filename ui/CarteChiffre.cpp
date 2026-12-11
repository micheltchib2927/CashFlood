// ============================================================================
//  CarteChiffre.cpp : voir CarteChiffre.h
// ============================================================================
#include "ui/CarteChiffre.h"

#include <QLabel>
#include <QStyle>       // style()->unpolish / polish pour réappliquer le QSS
#include <QVariant>     // setProperty() exige le type QVariant en Qt 5
#include <QVBoxLayout>
#include "core/format.h"   // Format::montant(int)

CarteChiffre::CarteChiffre(const QString& titre, QWidget* parent)
    : QFrame(parent)
{
    // Les noms d'objet servent de « sélecteurs » dans style.qss (comme des id en CSS).
    setObjectName(QStringLiteral("carteChiffre"));

    m_titre = new QLabel(titre, this);
    m_titre->setObjectName(QStringLiteral("carteTitre"));

    m_valeur = new QLabel(Format::montant(0), this);
    m_valeur->setObjectName(QStringLiteral("carteValeur"));
    m_valeur->setProperty("ton", QStringLiteral("neutre"));   // ton par défaut

    m_sousTitre = new QLabel(this);
    m_sousTitre->setObjectName(QStringLiteral("carteSousTitre"));
    m_sousTitre->hide();   // masqué tant qu'il n'a pas de texte

    // Les trois textes sont empilés de haut en bas.
    QVBoxLayout* disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(18, 16, 18, 16);   // marges gauche, haut, droite, bas
    disposition->setSpacing(4);                        // espace entre les textes
    disposition->addWidget(m_titre);
    disposition->addWidget(m_valeur);
    disposition->addWidget(m_sousTitre);
}

void CarteChiffre::setMontant(int montant)
{
    m_valeur->setText(Format::montant(montant));   // formatage unique, partagé par toute l'équipe
}

void CarteChiffre::setSousTitre(const QString& texte)
{
    m_sousTitre->setText(texte);
    m_sousTitre->setVisible(!texte.isEmpty());     // on cache la ligne si elle est vide
}

void CarteChiffre::setTon(const QString& ton)
{
    m_valeur->setProperty("ton", ton);             // la propriété que style.qss lit
    // Qt ne relit pas le QSS tout seul quand une propriété dynamique change : on force.
    m_valeur->style()->unpolish(m_valeur);
    m_valeur->style()->polish(m_valeur);
}
