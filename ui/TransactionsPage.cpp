// ============================================================================
//  TransactionsPage.cpp : voir TransactionsPage.h
// ============================================================================
#include "ui/TransactionsPage.h"

#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVariant>
#include <QVBoxLayout>
#include "core/format.h"
#include "core/palette.h"     // Palette::depense() / Palette::revenu() : rouge et vert de l'équipe (R17)
#include "core/session.h"
#include "models/categories.h"
#include "models/compte.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "repositories/operationrepository.h"   // rechercher(FiltresOperations) et struct FiltresOperations
#include "services/OperationService.h"
#include "ui/TransactionDialog.h"

namespace {

// Colonnes du tableau (dans l'ordre d'affichage).
enum Colonne { ColDate = 0, ColLibelle, ColCompte, ColCategorie, ColType, ColMontant, ColActions, NbColonnes };

// Pastille ronde de la couleur d'une catégorie (la couleur est une donnée de la base).
QIcon pastille(const QString& couleur)
{
    QPixmap image(12, 12);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(couleur));
    p.drawEllipse(0, 0, 11, 11);
    return QIcon(image);
}

// Prépare une valeur pour une cellule CSV : entre guillemets si elle contient « ; », un guillemet ou un saut de ligne.
QString celluleCsv(const QString& texte)
{
    QString propre = texte;
    propre.replace(QLatin1Char('\r'), QLatin1Char(' '));
    propre.replace(QLatin1Char('\n'), QLatin1Char(' '));
    if (propre.contains(QLatin1Char(';')) || propre.contains(QLatin1Char('"'))) {
        propre.replace(QLatin1Char('"'), QStringLiteral("\"\""));   // un guillemet s'écrit deux fois en CSV
        return QStringLiteral("\"") + propre + QStringLiteral("\"");
    }
    return propre;
}

} // namespace (fonctions privées à ce fichier)

TransactionsPage::TransactionsPage(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("pageTransactions"));

    QVBoxLayout* colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(28, 24, 28, 24);
    colonne->setSpacing(14);

    // --- Ligne du haut : boutons d'action à droite (le titre de la page est dans la barre du haut) ---
    m_boutonExport = new QPushButton(QStringLiteral("Exporter en CSV"), this);
    m_boutonExport->setCursor(Qt::PointingHandCursor);
    QPushButton* boutonAjout = new QPushButton(QStringLiteral("+  Transaction"), this);
    boutonAjout->setProperty("principal", true);   // bouton mis en avant par style.qss
    boutonAjout->setCursor(Qt::PointingHandCursor);
    QHBoxLayout* haut = new QHBoxLayout();
    haut->addStretch();
    haut->addWidget(m_boutonExport);
    haut->addWidget(boutonAjout);
    colonne->addLayout(haut);

    // --- Carte des filtres : recherche + 3 filtres + bouton « Effacer les filtres » ---
    QFrame* carteFiltres = new QFrame(this);
    carteFiltres->setObjectName(QStringLiteral("carteFiltres"));
    QVBoxLayout* dispositionFiltres = new QVBoxLayout(carteFiltres);
    dispositionFiltres->setContentsMargins(16, 14, 16, 14);
    dispositionFiltres->setSpacing(10);

    m_recherche = new QLineEdit(carteFiltres);
    m_recherche->setPlaceholderText(QStringLiteral("Rechercher par libellé..."));
    m_recherche->setClearButtonEnabled(true);   // petite croix pour effacer
    dispositionFiltres->addWidget(m_recherche);

    m_filtreCompte = new QComboBox(carteFiltres);
    m_filtreType = new QComboBox(carteFiltres);
    m_filtreType->addItem(QStringLiteral("Tous les types"), QString());          // donnée vide = pas de filtre
    m_filtreType->addItem(QStringLiteral("Dépenses"), QStringLiteral("depense"));
    m_filtreType->addItem(QStringLiteral("Revenus"), QStringLiteral("revenu"));
    m_filtreCategorie = new QComboBox(carteFiltres);
    QPushButton* boutonEffacer = new QPushButton(QStringLiteral("Effacer les filtres"), carteFiltres);
    boutonEffacer->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* ligneFiltres = new QHBoxLayout();
    ligneFiltres->setSpacing(10);
    ligneFiltres->addWidget(m_filtreCompte, 1);
    ligneFiltres->addWidget(m_filtreType, 1);
    ligneFiltres->addWidget(m_filtreCategorie, 1);
    ligneFiltres->addWidget(boutonEffacer, 0);
    dispositionFiltres->addLayout(ligneFiltres);
    colonne->addWidget(carteFiltres);

    // --- Compteur de résultats ---
    m_compteur = new QLabel(this);
    m_compteur->setObjectName(QStringLiteral("texteDiscret"));
    colonne->addWidget(m_compteur);

    // --- Tableau des opérations ---
    m_tableau = new QTableWidget(0, NbColonnes, this);
    m_tableau->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Libellé"), QStringLiteral("Compte"),
                                           QStringLiteral("Catégorie"), QStringLiteral("Type"),
                                           QStringLiteral("Montant"), QString() });
    m_tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);          // lecture seule
    m_tableau->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableau->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableau->setShowGrid(false);
    m_tableau->setAlternatingRowColors(true);
    m_tableau->verticalHeader()->hide();                                    // pas de numéros de lignes
    m_tableau->verticalHeader()->setDefaultSectionSize(40);                 // lignes assez hautes pour les boutons
    m_tableau->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColLibelle, QHeaderView::Stretch);   // le libellé prend la place restante
    colonne->addWidget(m_tableau, 1);

    // --- Message affiché à la place du tableau quand la liste est vide ---
    m_vide = new QLabel(QStringLiteral("Aucune opération ne correspond à ces critères."), this);
    m_vide->setObjectName(QStringLiteral("messageVide"));
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->hide();
    colonne->addWidget(m_vide, 1);

    // --- Connexions : toute modification d'un filtre relance la recherche (filtres combinés) ---
    connect(m_recherche, &QLineEdit::textChanged, this, [this](const QString&) { rechercher(); });
    connect(m_filtreCompte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { filtreCompteChange();});
    auto suivreCompteActif = [this]() {
        const int position = m_filtreCompte->findData(Session::instance().compteActifId());
        if (position >= 0 && position != m_filtreCompte->currentIndex())
            m_filtreCompte->setCurrentIndex(position);   // relance la recherche et les catégories
    };
    connect(&Session::instance(), &Session::compteActifChange, this, suivreCompteActif);
    connect(&Session::instance(), &Session::connecte, this, suivreCompteActif);
    connect(m_filtreType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { rechercher(); });
    connect(m_filtreCategorie, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { rechercher(); });
    connect(boutonEffacer, &QPushButton::clicked, this, &TransactionsPage::effacerFiltres);
    connect(boutonAjout, &QPushButton::clicked, this, &TransactionsPage::ajouter);
    connect(m_boutonExport, &QPushButton::clicked, this, &TransactionsPage::exporterCsv);

    rafraichir();   // premier remplissage
}

void TransactionsPage::rafraichir()
{
    remplirFiltreComptes();       // les comptes ont pu changer (création, renommage, suppression)
    remplirFiltreCategories();    // et donc leurs catégories aussi
    rechercher();                 // puis la liste elle-même
}

void TransactionsPage::remplirFiltreComptes()
{
    const int avant = Session::instance().compteActifId();   // le filtre suit le compte choisi dans la barre du haut   // on garde le choix de l'utilisateur si possible
    const QSignalBlocker bloque(m_filtreCompte);                // pas de recherche pendant le remplissage
    m_filtreCompte->clear();
    m_filtreCompte->addItem(QStringLiteral("Tous les comptes"), 0);   // donnée 0 = pas de filtre
    const QList<Compte> comptes = CompteRepository().liste(Session::instance().utilisateurId());
    for (const Compte& c : comptes)
        m_filtreCompte->addItem(c.nom, c.id);
    const int position = m_filtreCompte->findData(avant);
    m_filtreCompte->setCurrentIndex(position >= 0 ? position : 0);   // compte disparu : retour à « Tous »
}

void TransactionsPage::remplirFiltreCategories()
{
    const int avant = m_filtreCategorie->currentData().toInt();
    const int compteId = m_filtreCompte->currentData().toInt();
    const QSignalBlocker bloque(m_filtreCategorie);
    m_filtreCategorie->clear();
    m_filtreCategorie->addItem(QStringLiteral("Toutes les catégories"), 0);
    // Le filtre catégorie dépend du filtre compte : un compte choisi = ses catégories seulement.
    const QList<Categorie> categories = (compteId > 0)
        ? CategorieRepository().listeParCompte(compteId)
        : CategorieRepository().listeParUtilisateur(Session::instance().utilisateurId());
    for (const Categorie& cat : categories)
        m_filtreCategorie->addItem(pastille(cat.couleur), cat.nom, cat.id);
    const int position = m_filtreCategorie->findData(avant);
    m_filtreCategorie->setCurrentIndex(position >= 0 ? position : 0);
}

void TransactionsPage::filtreCompteChange()
{
    remplirFiltreCategories();   // nouvelles catégories pour le compte choisi
    rechercher();
}

void TransactionsPage::effacerFiltres()
{
    {
        // On bloque les signaux le temps de tout remettre à zéro : une seule recherche à la fin.
        const QSignalBlocker b1(m_recherche), b2(m_filtreCompte), b3(m_filtreType), b4(m_filtreCategorie);
        m_recherche->clear();
        m_filtreCompte->setCurrentIndex(0);
        m_filtreType->setCurrentIndex(0);
        m_filtreCategorie->setCurrentIndex(0);   // « Toutes les catégories »
    }
    remplirFiltreCategories();   // toutes les catégories de l'utilisateur redeviennent disponibles
    rechercher();
}

void TransactionsPage::rechercher()
{
    // Les filtres sont combinés entre eux. Le dépôt utilise des paramètres liés : la saisie n'est
    // jamais concaténée dans le SQL.
    FiltresOperations filtres;
    filtres.texte = m_recherche->text().trimmed();
    filtres.compteId = m_filtreCompte->currentData().toInt();
    filtres.type = m_filtreType->currentData().toString();
    filtres.categorieId = m_filtreCategorie->currentData().toInt();
    m_lignes = OperationRepository().rechercher(filtres);   // déjà triées du plus récent au plus ancien
    afficher();
}

void TransactionsPage::afficher()
{
    m_tableau->setRowCount(0);   // on repart d'un tableau vide
    m_tableau->setRowCount(m_lignes.size());

    for (int ligne = 0; ligne < m_lignes.size(); ++ligne) {
        const OperationVue& vue = m_lignes.at(ligne);
        const Operation& op = vue.op;
        const bool depense = (op.type == QLatin1String("depense"));

        // Fabrique une cellule de texte non modifiable.
        auto cellule = [](const QString& texte) {
            QTableWidgetItem* item = new QTableWidgetItem(texte);
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            return item;
        };

        m_tableau->setItem(ligne, ColDate, cellule(Format::date(op.dateOperation)));
        m_tableau->setItem(ligne, ColLibelle, cellule(op.nomOperation));
        m_tableau->setItem(ligne, ColCompte, cellule(vue.compteNom));

        // Catégorie avec sa pastille de couleur (donnée de la base).
        QTableWidgetItem* categorie = cellule(vue.categorieNom);
        if (!vue.categorieCouleur.isEmpty())
            categorie->setIcon(pastille(vue.categorieCouleur));
        m_tableau->setItem(ligne, ColCategorie, categorie);

        m_tableau->setItem(ligne, ColType, cellule(depense ? QStringLiteral("Dépense") : QStringLiteral("Revenu")));

        // Montant : rouge pour une dépense, vert pour un revenu, via la Palette de l'équipe (R17).
        QTableWidgetItem* montant = cellule((depense ? QStringLiteral("- ") : QStringLiteral("+ ")) + Format::montant(op.montant));
        montant->setForeground(QBrush(QColor(depense ? Palette::depense() : Palette::revenu())));
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);   // montants alignés à droite
        m_tableau->setItem(ligne, ColMontant, montant);

        // Boutons « Modifier » et « Supprimer » de la ligne.
        QWidget* actions = new QWidget(m_tableau);
        QHBoxLayout* dispositionActions = new QHBoxLayout(actions);
        dispositionActions->setContentsMargins(4, 2, 4, 2);
        dispositionActions->setSpacing(6);
        QPushButton* boutonModifier = new QPushButton(QStringLiteral("Modifier"), actions);
        QPushButton* boutonSupprimer = new QPushButton(QStringLiteral("Supprimer"), actions);
        boutonSupprimer->setProperty("danger", true);   // apparence « danger » définie dans style.qss
        boutonModifier->setCursor(Qt::PointingHandCursor);
        boutonSupprimer->setCursor(Qt::PointingHandCursor);
        dispositionActions->addWidget(boutonModifier);
        dispositionActions->addWidget(boutonSupprimer);
        m_tableau->setCellWidget(ligne, ColActions, actions);

        const int id = op.id;   // copié : le tableau est reconstruit à chaque recherche
        connect(boutonModifier, &QPushButton::clicked, this, [this, id]() { modifier(id); });
        connect(boutonSupprimer, &QPushButton::clicked, this, [this, id]() { supprimer(id); });
    }

    // Compteur « N résultats » et message de liste vide.
    const int n = m_lignes.size();
    m_compteur->setText(n <= 1 ? QStringLiteral("%1 résultat").arg(n) : QStringLiteral("%1 résultats").arg(n));
    m_tableau->setVisible(n > 0);
    m_vide->setVisible(n == 0);
    m_boutonExport->setEnabled(n > 0);   // rien à exporter si la liste est vide
}

void TransactionsPage::ajouter()
{
    TransactionDialog dialogue(this);        // mode ajout
    if (dialogue.exec() == QDialog::Accepted)
        rechercher();                        // le service a déjà prévenu les autres pages
}

void TransactionsPage::modifier(int operationId)
{
    // On retrouve l'opération dans la liste affichée.
    for (const OperationVue& vue : m_lignes) {
        if (vue.op.id == operationId) {
            TransactionDialog dialogue(vue.op, this);   // mode modification, formulaire prérempli
            if (dialogue.exec() == QDialog::Accepted)
                rechercher();
            return;
        }
    }
}

void TransactionsPage::supprimer(int operationId)
{
    // Confirmation obligatoire (R10).
    QMessageBox confirmation(this);
    confirmation.setIcon(QMessageBox::Warning);
    confirmation.setWindowTitle(QStringLiteral("Supprimer la transaction"));
    confirmation.setText(QStringLiteral("Voulez-vous vraiment supprimer cette transaction ?"));
    confirmation.setInformativeText(QStringLiteral("Cette action est définitive. Les compteurs de la catégorie seront mis à jour."));
    QPushButton* oui = confirmation.addButton(QStringLiteral("Supprimer"), QMessageBox::DestructiveRole);
    confirmation.addButton(QStringLiteral("Annuler"), QMessageBox::RejectRole);
    confirmation.exec();
    if (confirmation.clickedButton() != oui)
        return;   // l'utilisateur a renoncé

    const QString erreur = OperationService::supprimer(operationId);   // texte vide = succès
    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Suppression impossible"), erreur);
        return;
    }
    rechercher();
}

void TransactionsPage::exporterCsv()
{
    if (m_lignes.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Export CSV"), QStringLiteral("Il n'y a aucune opération à exporter."));
        return;
    }
    const QString nomParDefaut = QStringLiteral("transactions_%1.csv").arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")));
    const QString chemin = QFileDialog::getSaveFileName(this, QStringLiteral("Exporter les transactions"),
                                                        nomParDefaut, QStringLiteral("Fichier CSV (*.csv)"));
    if (chemin.isEmpty())
        return;   // l'utilisateur a annulé

    // On exporte EXACTEMENT ce que montre la liste filtrée : date ; libellé ; compte ; catégorie ; type ; montant ; description.
    QString texte = QStringLiteral("Date;Libellé;Compte;Catégorie;Type;Montant;Description\r\n");
    for (const OperationVue& vue : m_lignes) {
        const Operation& op = vue.op;
        texte += celluleCsv(Format::date(op.dateOperation)) + QLatin1Char(';')
               + celluleCsv(op.nomOperation) + QLatin1Char(';')
               + celluleCsv(vue.compteNom) + QLatin1Char(';')
               + celluleCsv(vue.categorieNom) + QLatin1Char(';')
               + celluleCsv(op.type == QLatin1String("depense") ? QStringLiteral("Dépense") : QStringLiteral("Revenu")) + QLatin1Char(';')
               + QString::number(op.montant) + QLatin1Char(';')      // entier brut : Excel peut le calculer
               + celluleCsv(op.description) + QStringLiteral("\r\n");
    }

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, QStringLiteral("Export CSV"),
                             QStringLiteral("Impossible d'écrire le fichier. Vérifiez qu'il n'est pas ouvert dans un autre programme."));
        return;
    }
    fichier.write("\xEF\xBB\xBF");      // BOM UTF-8 : Excel affiche alors correctement les accents
    fichier.write(texte.toUtf8());      // contenu en UTF-8, séparateur point-virgule
    fichier.close();
    QMessageBox::information(this, QStringLiteral("Export CSV"), QStringLiteral("Export terminé : %1 opération(s).").arg(m_lignes.size()));
}
