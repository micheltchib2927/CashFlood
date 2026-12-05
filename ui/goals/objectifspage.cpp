#include "objectifspage.h"
#include "objectifcard.h"
#include "objectifdialog.h"
#include "services/objectifservice.h"
#include <QMessageBox>
#include "core/session.h"
#include "core/format.h"
#include "repositories/objectifrepository.h"
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QDebug>

ObjectifsPage::ObjectifsPage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();

    // Connexions aux signaux de Session
    connect(&Session::instance(), &Session::donneesModifiees, this, &ObjectifsPage::rafraichir);
    connect(&Session::instance(), &Session::connecte, this, &ObjectifsPage::rafraichir);

    rafraichir();
}

void ObjectifsPage::rafraichir()
{
    chargerObjectifs();
}

void ObjectifsPage::setupUi()
{
    setObjectName("ObjectifsPage");

    QVBoxLayout* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(16, 16, 16, 16);
    layoutPrincipal->setSpacing(16);

    // --- Carte "Mes objectifs" ---
    m_carteObjectifs = new QFrame(this);
    m_carteObjectifs->setObjectName("carteObjectifs");
    m_carteObjectifs->setFrameShape(QFrame::StyledPanel);

    QVBoxLayout* layoutCarte = new QVBoxLayout(m_carteObjectifs);
    layoutCarte->setContentsMargins(16, 16, 16, 16);
    layoutCarte->setSpacing(12);

    // En-tête de la carte avec titre et bouton "+ Nouvel objectif"
    QHBoxLayout* layoutTitreCarte = new QHBoxLayout();
    layoutTitreCarte->setSpacing(8);

    QLabel* labelTitre = new QLabel("Mes objectifs", m_carteObjectifs);
    labelTitre->setObjectName("labelTitreObjectifs");
    QFont fontTitre = labelTitre->font();
    fontTitre.setPointSize(13);
    fontTitre.setWeight(QFont::Medium);
    labelTitre->setFont(fontTitre);
    layoutTitreCarte->addWidget(labelTitre);

    layoutTitreCarte->addStretch();

    m_btnAjouterObjectif = new QPushButton("+ Nouvel objectif", m_carteObjectifs);
    m_btnAjouterObjectif->setObjectName("btnAjouterObjectif");
    m_btnAjouterObjectif->setCursor(Qt::PointingHandCursor);
    connect(m_btnAjouterObjectif, &QPushButton::clicked, this, &ObjectifsPage::ouvrirDialogCreation);
    layoutTitreCarte->addWidget(m_btnAjouterObjectif);

    layoutCarte->addLayout(layoutTitreCarte);

    // ScrollArea pour la liste des objectifs
    m_scrollObjectifs = new QScrollArea(m_carteObjectifs);
    m_scrollObjectifs->setObjectName("scrollObjectifs");
    m_scrollObjectifs->setWidgetResizable(true);
    m_scrollObjectifs->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollObjectifs->setFrameShape(QFrame::NoFrame);

    m_conteneurObjectifs = new QWidget();
    m_conteneurObjectifs->setObjectName("conteneurObjectifs");

    m_layoutObjectifs = new QGridLayout(m_conteneurObjectifs);
    m_layoutObjectifs->setContentsMargins(0, 0, 0, 0);
    m_layoutObjectifs->setHorizontalSpacing(12);
    m_layoutObjectifs->setVerticalSpacing(12);
    m_layoutObjectifs->setColumnStretch(0, 1);
    m_layoutObjectifs->setColumnStretch(1, 1);
    m_layoutObjectifs->setColumnStretch(2, 1);
    m_layoutObjectifs->setAlignment(Qt::AlignTop);

    m_scrollObjectifs->setWidget(m_conteneurObjectifs);
    layoutCarte->addWidget(m_scrollObjectifs, 1);

    // Label "Aucun objectif pour le moment" (caché par défaut)
    m_labelVide = new QLabel("Aucun objectif pour le moment", m_conteneurObjectifs);
    m_labelVide->setObjectName("labelVideObjectifs");
    m_labelVide->setAlignment(Qt::AlignCenter);
    QFont fontVide = m_labelVide->font();
    fontVide.setPointSize(12);
    m_labelVide->setFont(fontVide);
    m_labelVide->hide();
    m_layoutObjectifs->addWidget(m_labelVide, 0, 0, 1, 3);

    layoutCarte->addStretch();

    layoutPrincipal->addWidget(m_carteObjectifs, 1);
}

void ObjectifsPage::chargerObjectifs()
{
    viderListeObjectifs();

    // Les objectifs ne dépendent pas du compte actif
    ObjectifRepository objRepo;
    QList<Objectif> objectifs = objRepo.liste(Session::instance().utilisateurId());

    if (objectifs.isEmpty()) {
        m_labelVide->show();
    } else {
        m_labelVide->hide();
        int col = 0;
        int row = 0;
        const int maxCols = 3;

        for (const Objectif& obj : objectifs) {
            ObjectifCard* card = new ObjectifCard(obj, m_conteneurObjectifs);
            m_layoutObjectifs->addWidget(card, row, col, Qt::AlignTop);

            // Modifier : ouvre le formulaire en mode modification
            connect(card, &ObjectifCard::modifierDemande, this, [this](int id) {
                ObjectifDialog dlg(id, this);
                dlg.exec();
            });
            connect(card, &ObjectifCard::ajouterArgentDemande, this, [this](int id) {
                // TODO: ajout d'argent
                Q_UNUSED(id);
            });
            connect(card, &ObjectifCard::supprimerDemande, this, [this](int id) {
                ObjectifRepository repo;
                Objectif o = repo.trouver(id);

                QMessageBox box(this);
                box.setIcon(QMessageBox::Warning);
                box.setWindowTitle("Supprimer l'objectif");
                box.setText(QString("Supprimer l'objectif « %1 » ?").arg(o.nom));
                box.setInformativeText("Cette action est définitive.");
                QPushButton* btnSupprimer = box.addButton("Supprimer", QMessageBox::DestructiveRole);
                QPushButton* btnAnnuler = box.addButton("Annuler", QMessageBox::RejectRole);
                box.setDefaultButton(btnAnnuler);
                box.exec();
                if (box.clickedButton() != btnSupprimer) {
                    return;
                }

                const QString erreur = ObjectifService::supprimer(id);
                if (!erreur.isEmpty()) {
                    QMessageBox::critical(this, "Suppression impossible", erreur);
                }
            });

            col++;
            if (col >= maxCols) {
                col = 0;
                row++;
            }
        }
    }
}

void ObjectifsPage::viderListeObjectifs()
{
    // Supprimer tous les widgets sauf le label vide
    QList<QWidget*> widgetsASupprimer;
    for (int i = 0; i < m_layoutObjectifs->count(); ++i) {
        QLayoutItem* item = m_layoutObjectifs->itemAt(i);
        if (item && item->widget() && item->widget() != m_labelVide) {
            widgetsASupprimer.append(item->widget());
        }
    }
    for (QWidget* w : widgetsASupprimer) {
        m_layoutObjectifs->removeWidget(w);
        w->deleteLater();
    }
}

void ObjectifsPage::ouvrirDialogCreation()
{
    ObjectifDialog dlg(this);
    dlg.exec();
}
