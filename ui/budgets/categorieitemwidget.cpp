#include "categorieitemwidget.h"
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QProgressBar>
#include <QColor>
#include <QFont>
#include "core/format.h"
#include "repositories/compterepository.h"
#include <QStyle>

CategorieItemWidget::CategorieItemWidget(const Categorie& categorie, bool afficherNomCompte, QWidget* parent)
    : QWidget(parent)
    , m_categorie(categorie)
    , m_afficherNomCompte(afficherNomCompte)
{
    setupUi();
    updateAffichage();
}

void CategorieItemWidget::setCategorie(const Categorie& categorie)
{
    m_categorie = categorie;
    updateAffichage();
}

void CategorieItemWidget::setAfficherNomCompte(bool afficher)
{
    m_afficherNomCompte = afficher;
    updateAffichage();
}

void CategorieItemWidget::setupUi()
{
    setObjectName("CategorieItemWidget");

    m_layoutPrincipal = new QHBoxLayout(this);
    m_layoutPrincipal->setContentsMargins(12, 8, 12, 8);
    m_layoutPrincipal->setSpacing(12);

    // Pastille de couleur
    m_pastilleCouleur = new QLabel(this);
    m_pastilleCouleur->setObjectName("pastilleCouleur");
    m_pastilleCouleur->setFixedSize(16, 16);
    m_pastilleCouleur->setScaledContents(false);
    m_layoutPrincipal->addWidget(m_pastilleCouleur, 0, Qt::AlignVCenter);

    // Zone texte (nom + compte + conso/plafond + seuil)
    QVBoxLayout* layoutTexte = new QVBoxLayout();
    layoutTexte->setSpacing(2);
    layoutTexte->setContentsMargins(0, 0, 0, 0);

    m_labelNom = new QLabel(this);
    m_labelNom->setObjectName("labelNomCategorie");
    QFont fontNom = m_labelNom->font();
    fontNom.setWeight(QFont::Medium);
    m_labelNom->setFont(fontNom);
    layoutTexte->addWidget(m_labelNom);

    // Label pour le nom du compte (visible seulement en vue "Tous les comptes")
    m_labelNomCompte = new QLabel(this);
    m_labelNomCompte->setObjectName("labelNomCompte");
    QFont fontCompte = m_labelNomCompte->font();
    fontCompte.setPointSize(9);
    m_labelNomCompte->setFont(fontCompte);
    m_labelNomCompte->hide(); // Caché par défaut
    layoutTexte->addWidget(m_labelNomCompte);

    QHBoxLayout* layoutDetails = new QHBoxLayout();
    layoutDetails->setSpacing(8);
    layoutDetails->setContentsMargins(0, 0, 0, 0);

    m_labelConsoPlafond = new QLabel(this);
    m_labelConsoPlafond->setObjectName("labelConsoPlafond");
    layoutDetails->addWidget(m_labelConsoPlafond);

    m_labelSeuil = new QLabel(this);
    m_labelSeuil->setObjectName("labelSeuilAlerte");
    m_labelSeuil->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layoutDetails->addWidget(m_labelSeuil, 1);

    layoutTexte->addLayout(layoutDetails);
    m_layoutPrincipal->addLayout(layoutTexte, 1);

    // Barre de progression
    m_barreProgression = new QProgressBar(this);
    m_barreProgression->setObjectName("barreProgressionCategorie");
    m_barreProgression->setFixedHeight(6);
    m_barreProgression->setTextVisible(false);
    m_barreProgression->setRange(0, 100);
    m_layoutPrincipal->addWidget(m_barreProgression, 2);

    // Boutons
    m_btnModifier = new QPushButton("Modifier", this);
    m_btnModifier->setObjectName("btnModifierCategorie");
    m_btnModifier->setCursor(Qt::PointingHandCursor);
    m_layoutPrincipal->addWidget(m_btnModifier);

    m_btnSupprimer = new QPushButton("Supprimer", this);
    m_btnSupprimer->setObjectName("btnSupprimerCategorie");
    m_btnSupprimer->setCursor(Qt::PointingHandCursor);
    m_layoutPrincipal->addWidget(m_btnSupprimer);

    connect(m_btnModifier, &QPushButton::clicked, this, [this]() {
        emit modifierDemande(m_categorie.id);
    });
    connect(m_btnSupprimer, &QPushButton::clicked, this, [this]() {
        emit supprimerDemande(m_categorie.id);
    });
}

void CategorieItemWidget::updateAffichage()
{
    // Pastille de couleur
    QColor couleur(m_categorie.couleur);
    if (!couleur.isValid()) {
        couleur = QColor("#999999");
    }
    QString stylePastille = QString("background-color: %1; border-radius: 8px;").arg(couleur.name());
    m_pastilleCouleur->setStyleSheet(stylePastille);

    // Nom de la catégorie
    m_labelNom->setText(m_categorie.nom);

    // Nom du compte (visible seulement en vue "Tous les comptes")
    if (m_afficherNomCompte && m_categorie.compteId > 0) {
        CompteRepository compteRepo;
        Compte compte = compteRepo.trouver(m_categorie.compteId);
        if (compte.id > 0) {
            m_labelNomCompte->setText(compte.nom);
            m_labelNomCompte->show();
        } else {
            m_labelNomCompte->hide();
        }
    } else {
        m_labelNomCompte->hide();
    }

    // Conso / Plafond
    QString consoStr = Format::montant(m_categorie.consoMensuelle);
    QString plafondStr = Format::montant(m_categorie.plafond);
    m_labelConsoPlafond->setText(QString("%1 / %2").arg(consoStr, plafondStr));

    // Seuil d'alerte
    m_labelSeuil->setText(QString("Alerte à %1%").arg(m_categorie.seuilAlerte));

    // Barre de progression
    updateBarreProgression();
}

void CategorieItemWidget::updateBarreProgression()
{
    int valeur = 0;
    if (m_categorie.plafond > 0) {
        valeur = qMin(100, (m_categorie.consoMensuelle * 100) / m_categorie.plafond);
    }
    m_barreProgression->setValue(valeur);

    // Propriété "alerte" pour le QSS
    bool enAlerte = (m_categorie.plafond > 0 && m_categorie.seuilAlerte > 0 &&
                     (m_categorie.consoMensuelle * 100LL >= static_cast<qint64>(m_categorie.plafond) * m_categorie.seuilAlerte));
    m_barreProgression->setProperty("alerte", enAlerte);
    m_barreProgression->style()->unpolish(m_barreProgression);
    m_barreProgression->style()->polish(m_barreProgression);
}
