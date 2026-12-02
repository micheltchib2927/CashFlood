#include "objectifcard.h"
#include "services/objectifservice.h"
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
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
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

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

    // 2. Échéance (texte " " s'il n'y en a pas : la place reste réservée)
    m_labelEcheance = new QLabel(this);
    m_labelEcheance->setObjectName("labelEcheanceObjectif");
    m_labelEcheance->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_labelEcheance->setMinimumHeight(20);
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

    // 5. Détails : "X / Y · reste Z" (ou "Atteint")
    m_labelDetails = new QLabel(this);
    m_labelDetails->setObjectName("labelDetailsObjectif");
    m_labelDetails->setAlignment(Qt::AlignCenter);
    m_layoutPrincipal->addWidget(m_labelDetails);

    // Espace entre le texte et les boutons
    m_layoutPrincipal->addSpacing(12);

    // 6. Boutons
    QHBoxLayout* layoutBoutons = new QHBoxLayout();
    layoutBoutons->setSpacing(12);
    layoutBoutons->addStretch();

    m_btnModifier = new QPushButton("Modifier", this);
    m_btnModifier->setObjectName("btnModifierObjectif");
    m_btnModifier->setCursor(Qt::PointingHandCursor);
    m_btnModifier->setMinimumHeight(32);
    layoutBoutons->addWidget(m_btnModifier);

    m_btnAjouterArgent = new QPushButton("Ajouter de l'argent", this);
    m_btnAjouterArgent->setObjectName("btnAjouterArgentObjectif");
    m_btnAjouterArgent->setCursor(Qt::PointingHandCursor);
    m_btnAjouterArgent->setMinimumHeight(32);
    layoutBoutons->addWidget(m_btnAjouterArgent);

    m_btnSupprimer = new QPushButton("Supprimer", this);
    m_btnSupprimer->setObjectName("btnSupprimerObjectif");
    m_btnSupprimer->setCursor(Qt::PointingHandCursor);
    m_btnSupprimer->setMinimumHeight(32);
    layoutBoutons->addWidget(m_btnSupprimer);

    layoutBoutons->addStretch();
    m_layoutPrincipal->addLayout(layoutBoutons);

    // 7. Zone "Ajouter de l'argent" (cachée par défaut)
    m_zoneAjout = new QWidget(this);
    m_zoneAjout->setObjectName("zoneAjoutArgent");
    QVBoxLayout* layoutZone = new QVBoxLayout(m_zoneAjout);
    layoutZone->setContentsMargins(0, 8, 0, 0);
    layoutZone->setSpacing(6);

    QHBoxLayout* ligneAjout = new QHBoxLayout();
    ligneAjout->setSpacing(8);

    m_spinAjout = new QSpinBox(m_zoneAjout);
    m_spinAjout->setObjectName("spinAjoutArgent");
    m_spinAjout->setRange(1, 1000000000);
    m_spinAjout->setSingleStep(1000);
    m_spinAjout->setSuffix(" FCFA");
    ligneAjout->addWidget(m_spinAjout, 1);

    m_btnValiderAjout = new QPushButton("Valider", m_zoneAjout);
    m_btnValiderAjout->setObjectName("btnValiderAjout");
    m_btnValiderAjout->setCursor(Qt::PointingHandCursor);
    ligneAjout->addWidget(m_btnValiderAjout);

    m_btnAnnulerAjout = new QPushButton("Annuler", m_zoneAjout);
    m_btnAnnulerAjout->setObjectName("btnAnnulerAjout");
    m_btnAnnulerAjout->setCursor(Qt::PointingHandCursor);
    ligneAjout->addWidget(m_btnAnnulerAjout);

    layoutZone->addLayout(ligneAjout);

    m_labelErreurAjout = new QLabel(m_zoneAjout);
    m_labelErreurAjout->setObjectName("labelErreurAjout");
    m_labelErreurAjout->setWordWrap(true);
    m_labelErreurAjout->hide();
    layoutZone->addWidget(m_labelErreurAjout);

    m_zoneAjout->hide();
    m_layoutPrincipal->addWidget(m_zoneAjout);

    // Le stretch est tout à la fin
    m_layoutPrincipal->addStretch();

    connect(m_btnModifier, &QPushButton::clicked, this, [this]() {
        emit modifierDemande(m_objectif.id);
    });
    connect(m_btnSupprimer, &QPushButton::clicked, this, [this]() {
        emit supprimerDemande(m_objectif.id);
    });
    connect(m_btnAjouterArgent, &QPushButton::clicked, this, &ObjectifCard::basculerZoneAjout);
    connect(m_btnAnnulerAjout, &QPushButton::clicked, this, &ObjectifCard::basculerZoneAjout);
    connect(m_btnValiderAjout, &QPushButton::clicked, this, &ObjectifCard::validerAjout);
}

void ObjectifCard::basculerZoneAjout()
{
    const bool afficher = !m_zoneAjout->isVisible();
    m_labelErreurAjout->clear();
    m_labelErreurAjout->hide();
    m_spinAjout->setValue(1);
    m_zoneAjout->setVisible(afficher);
    if (afficher) {
        m_spinAjout->setFocus();
        m_spinAjout->selectAll();
    }
}

void ObjectifCard::validerAjout()
{
    m_labelErreurAjout->clear();
    m_labelErreurAjout->hide();

    const QString erreur = ObjectifService::ajouterArgent(m_objectif.id, m_spinAjout->value());

    if (!erreur.isEmpty()) {
        m_labelErreurAjout->setText(erreur);
        m_labelErreurAjout->show();
        return;   // la zone reste ouverte
    }

    // Succès : le service a notifié la Session, la page recrée les cartes.
    m_zoneAjout->hide();
}

void ObjectifCard::updateAffichage()
{
    // 1. Nom
    m_labelNom->setText(m_objectif.nom);

    // 2. Échéance
    if (m_objectif.echeance.isValid()) {
        m_labelEcheance->setText(QString("Échéance %1").arg(Format::date(m_objectif.echeance)));
    } else {
        m_labelEcheance->setText(" ");
    }

    // 3. Pourcentage
    int pourcentage = 0;
    if (m_objectif.montantCible > 0) {
        pourcentage = qMin(100, (m_objectif.montantCotise * 100) / m_objectif.montantCible);
    }
    m_labelPourcentage->setText(QString("%1%").arg(pourcentage));

    // 4. Barre de progression + propriété "atteint" pour le QSS
    m_barreProgression->setValue(pourcentage);
    bool atteint = (m_objectif.montantCible > 0 && m_objectif.montantCotise >= m_objectif.montantCible);
    m_barreProgression->setProperty("atteint", atteint);
    m_barreProgression->style()->unpolish(m_barreProgression);
    m_barreProgression->style()->polish(m_barreProgression);

    // 5. Détails (Format::montant ajoute déjà " FCFA")
    QString cotiseStr = Format::montant(m_objectif.montantCotise);
    QString cibleStr = Format::montant(m_objectif.montantCible);
    if (atteint) {
        m_labelDetails->setText("Atteint");
    } else {
        QString restantStr = Format::montant(m_objectif.montantCible - m_objectif.montantCotise);
        m_labelDetails->setText(QString("%1 / %2 · reste %3").arg(cotiseStr, cibleStr, restantStr));
    }
}
