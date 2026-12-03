#include "budgetspage.h"
#include "categorieitemwidget.h"
#include "categoriedialog.h"
#include "core/session.h"
#include "core/format.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "repositories/utilisateurrepository.h"
#include "services/budgetservice.h"
#include "services/categorieservice.h"
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QMessageBox>
#include <QDebug>

BudgetsPage::BudgetsPage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();

    // Connexions aux signaux de Session
    connect(&Session::instance(), &Session::compteActifChange, this, &BudgetsPage::rafraichir);
    connect(&Session::instance(), &Session::donneesModifiees, this, &BudgetsPage::rafraichir);
    connect(&Session::instance(), &Session::periodeChange, this, &BudgetsPage::rafraichir);

    rafraichir();
}

void BudgetsPage::rafraichir()
{
    int nouveauCompteId = Session::instance().compteActifId();
    if (nouveauCompteId != m_compteActifId) {
        m_compteActifId = nouveauCompteId;
    }
    chargerCategories();
}

void BudgetsPage::setupUi()
{
    setObjectName("BudgetsPage");

    QVBoxLayout* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(16, 16, 16, 16);
    layoutPrincipal->setSpacing(16);

    // --- Carte En-tête (compte actif, budget, restant à allouer) ---
    m_carteEnTete = new QFrame(this);
    m_carteEnTete->setObjectName("carteEnTete");
    m_carteEnTete->setFrameShape(QFrame::StyledPanel);

    QVBoxLayout* layoutEnTete = new QVBoxLayout(m_carteEnTete);
    layoutEnTete->setContentsMargins(16, 16, 16, 16);
    layoutEnTete->setSpacing(8);

    QHBoxLayout* layoutInfosCompte = new QHBoxLayout();
    layoutInfosCompte->setSpacing(16);

    m_labelCompteActif = new QLabel("Compte actif", m_carteEnTete);
    m_labelCompteActif->setObjectName("labelCompteActif");
    QFont fontCompte = m_labelCompteActif->font();
    fontCompte.setPointSize(14);
    fontCompte.setWeight(QFont::Medium);
    m_labelCompteActif->setFont(fontCompte);
    layoutInfosCompte->addWidget(m_labelCompteActif);

    m_labelBudgetMensuel = new QLabel("Budget mensuel : 0 FCFA", m_carteEnTete);
    m_labelBudgetMensuel->setObjectName("labelBudgetMensuel");
    layoutInfosCompte->addWidget(m_labelBudgetMensuel);

    m_labelRestantAAllouer = new QLabel("Restant à allouer : 0 FCFA", m_carteEnTete);
    m_labelRestantAAllouer->setObjectName("labelRestantAAllouer");
    layoutInfosCompte->addWidget(m_labelRestantAAllouer);

    layoutInfosCompte->addStretch();
    layoutEnTete->addLayout(layoutInfosCompte);

    layoutPrincipal->addWidget(m_carteEnTete);

    // --- Carte "Plafonds par catégorie" ---
    m_carteCategories = new QFrame(this);
    m_carteCategories->setObjectName("carteCategories");
    m_carteCategories->setFrameShape(QFrame::StyledPanel);

    QVBoxLayout* layoutCategories = new QVBoxLayout(m_carteCategories);
    layoutCategories->setContentsMargins(16, 16, 16, 16);
    layoutCategories->setSpacing(12);

    // En-tête de la carte avec titre et bouton "+ Étiquette"
    QHBoxLayout* layoutTitreCarte = new QHBoxLayout();
    layoutTitreCarte->setSpacing(8);

    m_labelTitreCategories = new QLabel("Plafonds mensuels par catégorie", m_carteCategories);
    m_labelTitreCategories->setObjectName("labelTitreCategories");
    QFont fontTitre = m_labelTitreCategories->font();
    fontTitre.setPointSize(13);
    fontTitre.setWeight(QFont::Medium);
    m_labelTitreCategories->setFont(fontTitre);
    layoutTitreCarte->addWidget(m_labelTitreCategories);

    layoutTitreCarte->addStretch();

    m_btnAjouterCategorie = new QPushButton("+ Étiquette", m_carteCategories);
    m_btnAjouterCategorie->setObjectName("btnAjouterCategorie");
    m_btnAjouterCategorie->setCursor(Qt::PointingHandCursor);
    connect(m_btnAjouterCategorie, &QPushButton::clicked, this, &BudgetsPage::ouvrirDialogCreation);
    layoutTitreCarte->addWidget(m_btnAjouterCategorie);

    layoutCategories->addLayout(layoutTitreCarte);

    // ScrollArea pour la liste des catégories
    m_scrollCategories = new QScrollArea(m_carteCategories);
    m_scrollCategories->setObjectName("scrollCategories");
    m_scrollCategories->setWidgetResizable(true);
    m_scrollCategories->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollCategories->setFrameShape(QFrame::NoFrame);

    m_conteneurCategories = new QWidget();
    m_conteneurCategories->setObjectName("conteneurCategories");

    m_layoutCategories = new QVBoxLayout(m_conteneurCategories);
    m_layoutCategories->setContentsMargins(0, 0, 0, 0);
    m_layoutCategories->setSpacing(4);
    m_layoutCategories->addStretch();

    m_scrollCategories->setWidget(m_conteneurCategories);
    layoutCategories->addWidget(m_scrollCategories, 1);

    layoutPrincipal->addWidget(m_carteCategories, 1);
}

void BudgetsPage::chargerCategories()
{
    viderListeCategories();

    // Période choisie dans la barre du haut : 1, 3, 6 ou 12 mois
    const int nbMois = (Session::instance().periodeMois() > 0 ? Session::instance().periodeMois() : 1);
    QString libelleBudget = "Budget mensuel";
    QString libellePlafonds = "mensuels";
    if (nbMois == 3) {
        libelleBudget = "Budget trimestriel";
        libellePlafonds = "trimestriels";
    } else if (nbMois == 6) {
        libelleBudget = "Budget semestriel";
        libellePlafonds = "semestriels";
    } else if (nbMois == 12) {
        libelleBudget = "Budget annuel";
        libellePlafonds = "annuels";
    }

    QString nomCompte;
    int budgetMensuel = 0;
    int restant = 0;

    if (m_compteActifId == 0) {
        // Vue "Tous les comptes"
        nomCompte = "Tous les comptes";

        // Budget mensuel de l'utilisateur
        UtilisateurRepository userRepo;
        Utilisateur user = userRepo.trouver(Session::instance().utilisateurId());
        budgetMensuel = user.budgetMensuel;

        // Restant à allouer = somme du restant par compte
        CompteRepository compteRepo;
        QList<Compte> comptes = compteRepo.liste(Session::instance().utilisateurId());
        for (const Compte& c : comptes) {
            restant += BudgetService::restantAAllouer(c.id);
        }
    } else {
        // Vue compte unique
        CompteRepository compteRepo;
        Compte compte = compteRepo.trouver(m_compteActifId);
        if (compte.id > 0) {
            nomCompte = compte.nom;
            budgetMensuel = compte.budgetMensuel;
        } else {
            nomCompte = "Compte introuvable";
            budgetMensuel = 0;
        }
        restant = BudgetService::restantAAllouer(m_compteActifId);
    }

    m_labelCompteActif->setText(nomCompte);
    m_labelBudgetMensuel->setText(QString("%1 : %2")
                                      .arg(libelleBudget)
                                      .arg(Format::montant(budgetMensuel * nbMois)));
    m_labelRestantAAllouer->setText(QString("Restant à allouer : %1")
                                        .arg(Format::montant(restant * nbMois)));
    m_labelTitreCategories->setText(QString("Plafonds %1 par catégorie").arg(libellePlafonds));

    // Récupérer les catégories
    CategorieRepository catRepo;
    QList<Categorie> categories;

    if (m_compteActifId == 0) {
        categories = catRepo.listeParUtilisateur(Session::instance().utilisateurId());
    } else {
        categories = catRepo.listeParCompte(m_compteActifId);
    }

    // Pour "Tous les comptes", on a besoin du nom du compte sur chaque ligne
    bool afficherNomCompte = (m_compteActifId == 0);

    for (const Categorie& cat : categories) {
        CategorieItemWidget* item = new CategorieItemWidget(cat, afficherNomCompte, nbMois, m_conteneurCategories);
        // Insérer avant le stretch
        m_layoutCategories->insertWidget(m_layoutCategories->count() - 1, item);

        // Connexions pour les boutons
        connect(item, &CategorieItemWidget::modifierDemande, this, &BudgetsPage::ouvrirDialogModification);
        connect(item, &CategorieItemWidget::supprimerDemande, this, &BudgetsPage::supprimerCategorie);
    }
}

void BudgetsPage::viderListeCategories()
{
    // Supprimer tous les widgets sauf le stretch final
    while (m_layoutCategories->count() > 1) {
        QLayoutItem* item = m_layoutCategories->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
}

void BudgetsPage::ouvrirDialogCreation()
{
    CategorieDialog dialog(CategorieDialog::Creation, 0, this);
    if (dialog.exec() == QDialog::Accepted) {
        // CategorieService::creer a déjà appelé notifierDonneesModifiees()
        // rafraichir() sera déclenché automatiquement via Session::donneesModifiees
    }
}

void BudgetsPage::ouvrirDialogModification(int categorieId)
{
    CategorieDialog dialog(CategorieDialog::Modification, categorieId, this);
    if (dialog.exec() == QDialog::Accepted) {
        // CategorieService::modifier a déjà appelé notifierDonneesModifiees()
        // rafraichir() sera déclenché automatiquement via Session::donneesModifiees
    }
}

void BudgetsPage::supprimerCategorie(int categorieId)
{
    // Récupérer la catégorie pour afficher son nom
    CategorieRepository catRepo;
    Categorie cat = catRepo.trouver(categorieId);

    if (cat.id == 0) {
        QMessageBox::warning(this, "Erreur", "Catégorie introuvable.");
        return;
    }

    // Nombre d'opérations liées
    int nbOperations = CategorieService::nombreOperations(categorieId);
    QString operationsTexte = QString("%1 opération%2")
                                  .arg(nbOperations)
                                  .arg(nbOperations > 1 ? "s" : "");

    // Message de confirmation
    QString message = QString("Supprimer la catégorie « %1 » ?\n\n"
                              "%2 liée%3.\n\n"
                              "La catégorie, ses opérations et ses compteurs seront supprimés définitivement.")
                          .arg(cat.nom)
                          .arg(operationsTexte)
                          .arg(nbOperations > 1 ? "s" : "");

    QMessageBox box(this);
    box.setWindowTitle("Confirmer la suppression");
    box.setText(message);
    box.setIcon(QMessageBox::Warning);

    QPushButton* btnSupprimer = box.addButton("Supprimer", QMessageBox::DestructiveRole);
    QPushButton* btnAnnuler = box.addButton("Annuler", QMessageBox::RejectRole);
    box.setDefaultButton(btnAnnuler);

    box.exec();

    if (box.clickedButton() != btnSupprimer) {
        return; // Annulé
    }

    // Suppression via le service
    QString erreur = CategorieService::supprimer(categorieId);

    if (!erreur.isEmpty()) {
        QMessageBox::critical(this, "Erreur", erreur);
        return;
    }

    // CategorieService::supprimer a déjà appelé notifierDonneesModifiees()
    // rafraichir() sera déclenché automatiquement via Session::donneesModifiees
}
