// ============================================================================
//  ConsoParCompteWidget.cpp : voir ConsoParCompteWidget.h
// ============================================================================
#include "ui/ConsoParCompteWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QVariant>      // setProperty() en Qt 5
#include <QVBoxLayout>
#include "core/format.h"

ConsoParCompteWidget::ConsoParCompteWidget(QWidget* parent)
    : QWidget(parent)
{
    m_disposition = new QVBoxLayout(this);
    m_disposition->setContentsMargins(0, 0, 0, 0);
    m_disposition->setSpacing(10);
}

void ConsoParCompteWidget::setLignes(const QList<LigneConso>& lignes)
{
    // 1) On vide l'ancien contenu (les widgets sont détruits proprement avec deleteLater).
    while (QLayoutItem* element = m_disposition->takeAt(0)) {
        if (QWidget* w = element->widget())
            w->deleteLater();
        if (QLayout* l = element->layout()) {
            // Sous-disposition (ligne de texte) : on détruit aussi ses widgets.
            while (QLayoutItem* sous = l->takeAt(0)) {
                if (QWidget* sw = sous->widget())
                    sw->deleteLater();
                delete sous;
            }
        }
        delete element;
    }

    // 2) Aucun compte : un message simple.
    if (lignes.isEmpty()) {
        QLabel* vide = new QLabel(QStringLiteral("Aucun compte."), this);
        vide->setObjectName(QStringLiteral("texteDiscret"));
        m_disposition->addWidget(vide);
        return;
    }

    // 3) Une ligne de texte (nom à gauche, montants à droite) + une barre par compte.
    for (const LigneConso& ligne : lignes) {
        QHBoxLayout* texte = new QHBoxLayout();
        QLabel* nom = new QLabel(ligne.nom, this);
        nom->setObjectName(QStringLiteral("nomCompteConso"));
        QLabel* montants = new QLabel(QStringLiteral("%1 / %2").arg(Format::montant(ligne.consomme),
                                                                     Format::montant(ligne.alloue)), this);
        montants->setObjectName(QStringLiteral("texteDiscret"));
        texte->addWidget(nom, 1);       // le nom prend la place restante
        texte->addWidget(montants, 0);  // les montants restent à droite
        m_disposition->addLayout(texte);

        QProgressBar* barre = new QProgressBar(this);
        barre->setTextVisible(false);        // pas de pourcentage écrit dans la barre
        barre->setFixedHeight(10);           // barre fine
        barre->setRange(0, 100);
        // Pourcentage consommé ; calcul en 64 bits pour éviter tout dépassement ; la barre s'arrête à 100 %.
        int pourcent = 0;
        if (ligne.alloue > 0)
            pourcent = int((qint64(ligne.consomme) * 100) / ligne.alloue);
        barre->setValue(pourcent > 100 ? 100 : pourcent);

        if (ligne.consomme > ligne.alloue) {
            // Dépassement : propriété « alerte » lue par style.qss (couleur d'alerte du Membre 1).
            barre->setProperty("alerte", true);
        } else if (!ligne.couleur.isEmpty()) {
            // Couleur du compte : c'est une donnée de la base, pas une couleur choisie dans le code.
            barre->setStyleSheet(QStringLiteral("QProgressBar::chunk { background-color: %1; border-radius: 4px; }")
                                     .arg(ligne.couleur));
        }
        m_disposition->addWidget(barre);
    }
    m_disposition->addStretch();   // pousse les barres vers le haut s'il reste de la place
}
