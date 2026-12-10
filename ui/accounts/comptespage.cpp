#include "comptespage.h"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "core/format.h"
#include "core/session.h"
#include "models/compte.h"
#include "models/utilisateur.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "repositories/operationrepository.h"
#include "repositories/utilisateurrepository.h"
#include "services/budgetservice.h"
#include "services/compteservice.h"
#include "ui/accounts/comptedialog.h"

namespace {

QTableWidgetItem* itemTexte(const QString& texte, Qt::Alignment alignement = Qt::AlignLeft | Qt::AlignVCenter)
{
    QTableWidgetItem* item = new QTableWidgetItem(texte);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    item->setTextAlignment(alignement);
    return item;
}

QPushButton* boutonAction(const QString& texte, const QString& nomObjet, QWidget* parent)
{
    QPushButton* bouton = new QPushButton(texte, parent);
    bouton->setObjectName(nomObjet);
    bouton->setCursor(Qt::PointingHandCursor);
    return bouton;
}

} // namespace

ComptesPage::ComptesPage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();

    connect(&Session::instance(), &Session::comptesModifies, this, &ComptesPage::rafraichir);
    connect(&Session::instance(), &Session::donneesModifiees, this, &ComptesPage::rafraichir);
    connect(&Session::instance(), &Session::compteActifChange, this, &ComptesPage::rafraichir);

    rafraichir();
}

void ComptesPage::setupUi()
{
    setObjectName("pageComptes");

    QVBoxLayout* racine = new QVBoxLayout(this);
    racine->setContentsMargins(28, 24, 28, 24);
    racine->setSpacing(16);

    QFrame* entete = new QFrame(this);
    entete->setObjectName("carteEnTete");
    QVBoxLayout* enteteLayout = new QVBoxLayout(entete);
    enteteLayout->setContentsMargins(20, 16, 20, 16);
    enteteLayout->setSpacing(6);

    QHBoxLayout* ligneTitre = new QHBoxLayout;
    QLabel* titre = new QLabel("Gérer les comptes", entete);
    titre->setObjectName("titrePage");
    ligneTitre->addWidget(titre);
    ligneTitre->addStretch();

    m_btnNouveau = new QPushButton("+ Nouveau compte", entete);
    m_btnNouveau->setObjectName("btnAuthPrincipal");
    m_btnNouveau->setCursor(Qt::PointingHandCursor);
    ligneTitre->addWidget(m_btnNouveau);
    enteteLayout->addLayout(ligneTitre);

    m_resume = new QLabel(entete);
    m_resume->setObjectName("sousTitreAuth");
    m_resume->setWordWrap(true);
    enteteLayout->addWidget(m_resume);

    racine->addWidget(entete);

    QFrame* carteTable = new QFrame(this);
    carteTable->setObjectName("carteTable");
    QVBoxLayout* tableLayout = new QVBoxLayout(carteTable);
    tableLayout->setContentsMargins(12, 12, 12, 12);

    m_table = new QTableWidget(carteTable);
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels(
        QStringList() << "" << "Compte" << "Alloué"
                      << "Dépensé (1 mois)" << "Reste" << "Ordre" << "Actions");
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setDefaultSectionSize(48);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    m_table->setColumnWidth(0, 26);

    tableLayout->addWidget(m_table);
    racine->addWidget(carteTable, 1);

    connect(m_btnNouveau, &QPushButton::clicked, this, &ComptesPage::creerCompte);
}

void ComptesPage::rafraichir()
{
    if (!Session::instance().estConnecte()) {
        m_table->setRowCount(0);
        m_resume->clear();
        return;
    }

    const int uid = Session::instance().utilisateurId();
    const QList<Compte> comptes = CompteRepository().liste(uid);

    m_table->setRowCount(0);

    for (int ligne = 0; ligne < comptes.size(); ++ligne) {
        const Compte& compte = comptes.at(ligne);
        const Chiffres chiffres = BudgetService::chiffres(compte.id, 1);

        m_table->insertRow(ligne);

        QTableWidgetItem* pastille = new QTableWidgetItem;
        pastille->setFlags(Qt::ItemIsEnabled);
        pastille->setBackground(QColor(compte.couleur));
        pastille->setToolTip(compte.couleur);
        m_table->setItem(ligne, 0, pastille);

        m_table->setItem(ligne, 1, itemTexte(compte.nom));

        QTableWidgetItem* alloue = itemTexte(Format::montant(compte.budgetMensuel),
                                             Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(ligne, 2, alloue);

        QTableWidgetItem* depense = itemTexte(Format::montant(chiffres.depenses),
                                              Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(ligne, 3, depense);

        QTableWidgetItem* reste = itemTexte(Format::montant(chiffres.restant),
                                            Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(ligne, 4, reste);

        QWidget* zoneOrdre = new QWidget(m_table);
        QHBoxLayout* ordreLayout = new QHBoxLayout(zoneOrdre);
        ordreLayout->setContentsMargins(0, 0, 0, 0);
        ordreLayout->setSpacing(4);

        QPushButton* btnMonter = boutonAction("↑", "btnOrdreCompte", zoneOrdre);
        btnMonter->setEnabled(ligne > 0);
        btnMonter->setToolTip("Monter le compte");
        ordreLayout->addWidget(btnMonter);

        QPushButton* btnDescendre = boutonAction("↓", "btnOrdreCompte", zoneOrdre);
        btnDescendre->setEnabled(ligne < comptes.size() - 1);
        btnDescendre->setToolTip("Descendre le compte");
        ordreLayout->addWidget(btnDescendre);

        const int id = compte.id;
        connect(btnMonter, &QPushButton::clicked, this, [this, id]() { monterCompte(id); });
        connect(btnDescendre, &QPushButton::clicked, this, [this, id]() { descendreCompte(id); });

        m_table->setCellWidget(ligne, 5, zoneOrdre);

        QWidget* zoneActions = new QWidget(m_table);
        QHBoxLayout* actionsLayout = new QHBoxLayout(zoneActions);
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(6);

        QPushButton* btnModifier = boutonAction("Modifier", "btnLienCompte", zoneActions);
        QPushButton* btnSupprimer = boutonAction("Supprimer", "btnLienDanger", zoneActions);
        actionsLayout->addWidget(btnModifier);
        actionsLayout->addWidget(btnSupprimer);

        connect(btnModifier, &QPushButton::clicked, this, [this, id]() { modifierCompte(id); });
        connect(btnSupprimer, &QPushButton::clicked, this, [this, id]() { supprimerCompte(id); });

        m_table->setCellWidget(ligne, 6, zoneActions);
    }

    mettreAJourResume();
}

void ComptesPage::mettreAJourResume()
{
    const int uid = Session::instance().utilisateurId();
    const int budget = UtilisateurRepository().trouver(uid).budgetMensuel;
    const int alloue = BudgetService::totalBudgetsComptes(uid);
    const int restant = budget - alloue;

    m_resume->setText(QString("Budget mensuel : %1   ·   Alloué : %2   ·   Restant à allouer : %3")
                          .arg(Format::montant(budget))
                          .arg(Format::montant(alloue))
                          .arg(Format::montant(restant)));
}

void ComptesPage::creerCompte()
{
    CompteDialog dialogue(this);
    dialogue.setValeurs(QString(), 0);

    while (dialogue.exec() == QDialog::Accepted) {
        const QString erreur = CompteService::creer(dialogue.nom(), dialogue.budget());
        if (erreur.isEmpty()) {
            rafraichir();
            return;
        }
        dialogue.afficherErreur(erreur);
    }
}

void ComptesPage::modifierCompte(int compteId)
{
    const Compte compte = CompteRepository().trouver(compteId);
    if (compte.id == 0) {
        return;
    }

    CompteDialog dialogue(this);
    dialogue.setWindowTitle("Modifier le compte");
    dialogue.setValeurs(compte.nom, compte.budgetMensuel);

    while (dialogue.exec() == QDialog::Accepted) {
        const QString erreur = CompteService::modifier(
            compteId, dialogue.nom(), dialogue.budget());
        if (erreur.isEmpty()) {
            rafraichir();
            return;
        }
        dialogue.afficherErreur(erreur);
    }
}

void ComptesPage::supprimerCompte(int compteId)
{
    const Compte compte = CompteRepository().trouver(compteId);
    if (compte.id == 0) {
        return;
    }

    const int nbOperations = OperationRepository().compterParCompte(compteId);
    const int nbCategories = CategorieRepository().listeParCompte(compteId).size();

    // R10 : confirmation obligatoire, avec le nombre d'opérations et de
    // catégories emportées par la cascade.
    const QString question =
        QString("Supprimer le compte « %1 » ?\n\n"
                "%2 opération(s) et %3 catégorie(s) seront aussi supprimées.\n"
                "Cette action est définitive.")
            .arg(compte.nom)
            .arg(nbOperations)
            .arg(nbCategories);

    if (QMessageBox::question(this,
                              "Supprimer un compte",
                              question,
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    const QString erreur = CompteService::supprimer(compteId);
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, "Suppression impossible", erreur);
        return;
    }

    rafraichir();
}

void ComptesPage::monterCompte(int compteId)
{
    const QString erreur = CompteService::monter(compteId);
    if (erreur.isEmpty()) {
        const QList<Compte> ordre = CompteRepository().liste(Session::instance().utilisateurId());
        if (!ordre.isEmpty())
            Session::instance().setCompteActif(ordre.first().id);   // le compte en position 1 devient actif
    }
    if (!erreur.isEmpty()) {
        QMessageBox::information(this, "Réorganisation", erreur);
        return;
    }
    rafraichir();
}

void ComptesPage::descendreCompte(int compteId)
{
    const QString erreur = CompteService::descendre(compteId);
    if (erreur.isEmpty()) {
        const QList<Compte> ordre = CompteRepository().liste(Session::instance().utilisateurId());
        if (!ordre.isEmpty())
            Session::instance().setCompteActif(ordre.first().id);   // le compte en position 1 devient actif
    }
    if (!erreur.isEmpty()) {
        QMessageBox::information(this, "Réorganisation", erreur);
        return;
    }
    rafraichir();
}
