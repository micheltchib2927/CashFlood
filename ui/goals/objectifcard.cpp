#include "objectifcard.h"
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QFont>
#include "core/format.h"
#include <QStyle>

ObjectifCard::ObjectifCard(const Objectif& objectif, QWidget* parent)
    : QWidget(parent)
    , m_objectif(objectif)
{
    setupUi();
    updateAffichage();
}

void ObjectifCard::setObjectif(const Objectif& objectif)
{
    m_objectif = objectif;
    updateAffichage();
}

void ObjectifCard::setupUi()
{
    setObjectName("ObjectifCard");
    setMinimumHeight(220);

    m_layoutPrincipal = new QVBoxLayout(this);
    m_layoutPrincipal->setContentsMargins(16, 16, 16, 16);
    m_layoutPrincipal->setSpacing(8);

    // 1. Nom
    m_labelNom = new QLabel(this);
    m_labelNom->setObjectName("labelNomObjectif");
    QFont fontNom = m_labelNom->font();
    fontNom.setPointSize(13);
    fontNom.setWeight(QFont::Medium);
    m_labelNom->setFont(fontNom);
    m_layoutPrincipal->addWidget(m_labelNom);

    // 2. Échéance (cachée si aucune) — garde l'espace réservé
    m_labelEcheance = new QLabel(this);
    m_labelEcheance->setObjectName("labelEcheanceObjectif");
    m_labelEcheance->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_labelEcheance->setMinimumHeight(20);
    m_labelEcheance->hide();
    m_layoutPrincipal->addWidget(m_labelEcheance);

    // 3. Pourcentage EN GROS
    m_labelPourcentage = new QLabel(this);
    m_labelPourcentage->setObjectName("labelPourcentageObjectif");
    m_labelPourcentage->setAlignment(Qt::AlignCenter);
    QFont fontPourcentage = m_labelPourcentage->font();
    fontPourcentage.setPointSize(28);
    fontPourcentage.setWeight(QFont::Bold);
    m_labelPourcentage->setFont(fontPourcentage);
    m_layoutPrincipal->addWidget(m_labelPourcentage);

    // 4. Barre de progression
    m_barreProgression = new QProgressBar(this);
    m_barreProgression->setObjectName("barreProgressionObjectif");
    m_barreProgression->setFixedHeight(8);
    m_barreProgression->setTextVisible(false);
    m_barreProgression->setRange(0, 100);
    m_layoutPrincipal->addWidget(m_barreProgression);

    // 5. Détails : "X / Y FCFA · reste Z" (ou "Atteint" à 100%)
    m_labelDetails = new QLabel(this);
    m_labelDetails->setObjectName("labelDetailsObjectif");
    m_labelDetails->setAlignment(Qt::AlignCenter);
    m_layoutPrincipal->addWidget(m_labelDetails);

    // Stretch pour aligner tout en haut
    m_layoutPrincipal->addStretch();

    // 6. Boutons
    QHBoxLayout* layoutBoutons = new QHBoxLayout();
    layoutBoutons->setSpacing(8);
    layoutBoutons->addStretch();

    m_btnModifier = new QPushButton("Modifier", this);
    m_btnModifier->setObjectName("btnModifierObjectif");
    m_btnModifier->setCursor(Qt::PointingHandCursor);
    layoutBoutons->addWidget(m_btnModifier);

    m_btnAjouterArgent = new QPushButton("Ajouter de l'argent", this);
    m_btnAjouterArgent->setObjectName("btnAjouterArgentObjectif");
    m_btnAjouterArgent->setCursor(Qt::PointingHandCursor);
    layoutBoutons->addWidget(m_btnAjouterArgent);

    m_btnSupprimer = new QPushButton("Supprimer", this);
    m_btnSupprimer->setObjectName("btnSupprimerObjectif");
    m_btnSupprimer->setCursor(Qt::PointingHandCursor);
    layoutBoutons->addWidget(m_btnSupprimer);

    m_layoutPrincipal->addLayout(layoutBoutons);

    connect(m_btnModifier, &QPushButton::clicked, this, [this]() {
        emit modifierDemande(m_objectif.id);
    });
    connect(m_btnAjouterArgent, &QPushButton::clicked, this, [this]() {
        emit ajouterArgentDemande(m_objectif.id);
    });
    connect(m_btnSupprimer, &QPushButton::clicked, this, [this]() {
        emit supprimerDemande(m_objectif.id);
    });
}

void ObjectifCard::updateAffichage()
{
    // 1. Nom
    m_labelNom->setText(m_objectif.nom);

    // 2. Échéance — garde l'espace même si vide
    if (m_objectif.echeance.isValid()) {
        m_labelEcheance->setText(QString("Échéance %1").arg(Format::date(m_objectif.echeance)));
        m_labelEcheance->show();
    } else {
        m_labelEcheance->setText(" ");
        m_labelEcheance->show();
    }

    // 3. Pourcentage
    int pourcentage = 0;
    if (m_objectif.montantCible > 0) {
        pourcentage = qMin(100, (m_objectif.montantCotise * 100) / m_objectif.montantCible);
    }
    m_labelPourcentage->setText(QString("%1%").arg(pourcentage));

    // 4. Barre de progression
    m_barreProgression->setValue(pourcentage);

    // Propriété "atteint" pour le QSS
    bool atteint = (m_objectif.montantCotise >= m_objectif.montantCible && m_objectif.montantCible > 0);
    m_barreProgression->setProperty("atteint", atteint);
    m_barreProgression->style()->unpolish(m_barreProgression);
    m_barreProgression->style()->polish(m_barreProgression);

    // 5. Détails (Format::montant ajoute déjà " FCFA")
    QString cotiseStr = Format::montant(m_objectif.montantCotise);
    QString cibleStr = Format::montant(m_objectif.montantCible);
    if (atteint) {
        m_labelDetails->setText("Atteint");
    } else {
        int restant = m_objectif.montantCible - m_objectif.montantCotise;
        QString restantStr = Format::montant(restant);
        m_labelDetails->setText(QString("%1 / %2 · reste %3").arg(cotiseStr, cibleStr, restantStr));
    }
}