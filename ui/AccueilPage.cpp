// ============================================================================
//  AccueilPage.cpp : voir AccueilPage.h
// ============================================================================
#include "ui/AccueilPage.h"

#include <QBrush>
#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVariant>
#include <QVBoxLayout>
#include "core/format.h"
#include "core/palette.h"
#include "core/session.h"
#include "models/categories.h"
#include "models/compte.h"
#include "models/operationvue.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "repositories/operationrepository.h"   // derniers(compteId, n)
#include "services/budgetservice.h"             // chiffres, categoriesEnAlerte, totauxParMois
#include "ui/CarteChiffre.h"
#include "ui/ConsoParCompteWidget.h"
#include "ui/GraphiqueMensuel.h"
#include "ui/GraphiqueRepartition.h"

namespace {

// Index des pages dans la fenêtre principale du Membre 1 (ordre : Accueil, Transactions, Budgets,
// Objectifs, Comptes, Paramètres). À aligner avec l'enum Page de MainWindow si elle est différente.
const int PAGE_TRANSACTIONS = 1;
const int PAGE_BUDGETS = 2;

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

// Fabrique un « bloc » : un cadre avec un titre ; l'appelant remplit le layout « corps ».
QFrame* creerBloc(const QString& titre, QVBoxLayout*& corps, QWidget* parent)
{
    QFrame* cadre = new QFrame(parent);
    cadre->setObjectName(QStringLiteral("blocAccueil"));   // style défini dans style.qss
    QVBoxLayout* disposition = new QVBoxLayout(cadre);
    disposition->setContentsMargins(18, 16, 18, 16);
    disposition->setSpacing(10);
    QLabel* etiquette = new QLabel(titre, cadre);
    etiquette->setObjectName(QStringLiteral("titreBloc"));
    disposition->addWidget(etiquette);
    corps = disposition;
    return cadre;
}

// Bouton qui a l'apparence d'un lien (propriété « lien » lue par style.qss).
QPushButton* creerLien(const QString& texte, QWidget* parent)
{
    QPushButton* bouton = new QPushButton(texte, parent);
    bouton->setProperty("lien", true);
    bouton->setFlat(true);
    bouton->setCursor(Qt::PointingHandCursor);
    return bouton;
}

} // namespace (fonctions privées à ce fichier)

AccueilPage::AccueilPage(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("pageAccueil"));

    // La page peut être plus haute que la fenêtre (petit écran) : on la met dans une zone défilante.
    QVBoxLayout* exterieur = new QVBoxLayout(this);
    exterieur->setContentsMargins(0, 0, 0, 0);
    QScrollArea* defilement = new QScrollArea(this);
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);
    exterieur->addWidget(defilement);
    QWidget* contenu = new QWidget();
    contenu->setObjectName(QStringLiteral("contenuAccueil"));
    defilement->setWidget(contenu);

    QVBoxLayout* colonne = new QVBoxLayout(contenu);
    colonne->setContentsMargins(28, 24, 28, 24);
    colonne->setSpacing(16);

    // --- Bloc 1 : alertes de budget ---
    QVBoxLayout* corpsAlertes = nullptr;
    QFrame* blocAlertes = creerBloc(QStringLiteral("Alertes de budget"), corpsAlertes, contenu);
    blocAlertes->setObjectName(QStringLiteral("bandeauAlerte"));   // apparence de bandeau d'avertissement
    m_alertes = new QVBoxLayout();
    m_alertes->setSpacing(4);
    corpsAlertes->addLayout(m_alertes);
    QPushButton* voirBudgets = creerLien(QStringLiteral("Voir les budgets"), blocAlertes);
    corpsAlertes->addWidget(voirBudgets, 0, Qt::AlignLeft);
    colonne->addWidget(blocAlertes);
    // Lien de navigation : on passe par Session::demanderPage (MainWindow affiche la bonne page).
    connect(voirBudgets, &QPushButton::clicked, this, []() { Session::instance().demanderPage(PAGE_BUDGETS); });

    // --- Bloc 2 : trois cartes ---
    m_carteInitial = new CarteChiffre(QStringLiteral("Budget initial"), contenu);
    m_carteConsomme = new CarteChiffre(QStringLiteral("Consommé"), contenu);
    m_carteRestant = new CarteChiffre(QStringLiteral("Restant"), contenu);
    QHBoxLayout* cartes = new QHBoxLayout();
    cartes->setSpacing(16);
    cartes->addWidget(m_carteInitial);
    cartes->addWidget(m_carteConsomme);
    cartes->addWidget(m_carteRestant);
    colonne->addLayout(cartes);

    // --- Blocs 3 et 4 côte à côte : graphique mensuel + consommation par compte ---
    QVBoxLayout* corpsGraphique = nullptr;
    QFrame* blocGraphique = creerBloc(QStringLiteral("Dépenses et revenus par mois"), corpsGraphique, contenu);
    m_graphique = new GraphiqueMensuel(blocGraphique);
    corpsGraphique->addWidget(m_graphique, 1);

    QVBoxLayout* corpsConso = nullptr;
    QFrame* blocConso = creerBloc(QStringLiteral("Consommation par compte"), corpsConso, contenu);
    m_conso = new ConsoParCompteWidget(blocConso);
    corpsConso->addWidget(m_conso);
    corpsConso->addStretch();

    QHBoxLayout* milieu = new QHBoxLayout();
    milieu->setSpacing(16);
    milieu->addWidget(blocGraphique, 3);   // le graphique est plus large
    milieu->addWidget(blocConso, 2);
    colonne->addLayout(milieu);

    // --- Répartition dépenses / revenus de la période (donut) ---
    QVBoxLayout* corpsRepartition = nullptr;
    QFrame* blocRepartition = creerBloc(QStringLiteral("Répartition dépenses / revenus"), corpsRepartition, contenu);
    m_repartition = new GraphiqueRepartition(blocRepartition);
    corpsRepartition->addWidget(m_repartition, 1);
    colonne->addWidget(blocRepartition);

    // --- Bloc 5 : dernières transactions ---
    QVBoxLayout* corpsDernieres = nullptr;
    QFrame* blocDernieres = creerBloc(QStringLiteral("Dernières transactions"), corpsDernieres, contenu);
    m_dernieres = new QTableWidget(0, 4, blocDernieres);
    m_dernieres->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Libellé"),
                                             QStringLiteral("Catégorie"), QStringLiteral("Montant") });
    m_dernieres->setEditTriggers(QAbstractItemView::NoEditTriggers);   // simple affichage
    m_dernieres->setSelectionMode(QAbstractItemView::NoSelection);
    m_dernieres->setShowGrid(false);
    m_dernieres->verticalHeader()->hide();
    m_dernieres->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_dernieres->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);   // libellé : place restante
    corpsDernieres->addWidget(m_dernieres);
    m_aucuneTransaction = new QLabel(QStringLiteral("Aucune transaction pour le moment."), blocDernieres);
    m_aucuneTransaction->setObjectName(QStringLiteral("texteDiscret"));
    corpsDernieres->addWidget(m_aucuneTransaction);
    QPushButton* toutVoir = creerLien(QStringLiteral("Tout voir"), blocDernieres);
    corpsDernieres->addWidget(toutVoir, 0, Qt::AlignLeft);
    colonne->addWidget(blocDernieres);
    connect(toutVoir, &QPushButton::clicked, this, []() { Session::instance().demanderPage(PAGE_TRANSACTIONS); });

    colonne->addStretch();   // si la page est courte, le vide reste en bas

    rafraichir();            // premier remplissage
    // Se mettre à jour quand les données, le compte actif ou la période changent
    connect(&Session::instance(), &Session::donneesModifiees, this, &AccueilPage::rafraichir);
    connect(&Session::instance(), &Session::compteActifChange, this, &AccueilPage::rafraichir);
    connect(&Session::instance(), &Session::periodeChange, this, &AccueilPage::rafraichir);
}

void AccueilPage::rafraichir()
{
    // Les 5 blocs se relisent depuis la base ; la page affichée ne change pas.
    rafraichirAlertes();
    rafraichirCartes();
    rafraichirGraphique();
    rafraichirConsoParCompte();
    rafraichirDernieres();
}

void AccueilPage::rafraichirAlertes()
{
    // 1) On vide les anciennes lignes.
    while (QLayoutItem* element = m_alertes->takeAt(0)) {
        if (QWidget* w = element->widget())
            w->deleteLater();
        delete element;
    }

    const int compteActif = Session::instance().compteActifId();   // 0 = « Tous les comptes »
    const QList<Categorie> enAlerte = BudgetService::categoriesEnAlerte(compteActif);

    // 2) Aucune alerte : message simple.
    if (enAlerte.isEmpty()) {
        QLabel* aucune = new QLabel(QStringLiteral("Aucune alerte."), this);
        aucune->setObjectName(QStringLiteral("texteBandeau"));
        m_alertes->addWidget(aucune);
        return;
    }

    // 3) Une ligne par catégorie : nom, pourcentage, montant restant.
    for (const Categorie& cat : enAlerte) {
        QString nom = cat.nom;
        if (compteActif == 0) {
            // En vue « Tous les comptes », on précise le compte de la catégorie.
            const Compte compte = CompteRepository().trouver(cat.compteId);
            nom += QStringLiteral(" (") + compte.nom + QStringLiteral(")");
        }
        // Pourcentage de la consommation mensuelle par rapport au plafond (calcul en 64 bits).
        const int pourcent = cat.plafond > 0 ? int((qint64(cat.consoMensuelle) * 100) / cat.plafond) : 100;
        const int reste = cat.plafond - cat.consoMensuelle;
        const QString suite = reste >= 0 ? QStringLiteral("reste %1").arg(Format::montant(reste))
                                         : QStringLiteral("dépassé de %1").arg(Format::montant(-reste));
        QLabel* ligne = new QLabel(QStringLiteral("%1 : %2 % du plafond atteint, %3").arg(nom).arg(pourcent).arg(suite), this);
        ligne->setObjectName(QStringLiteral("texteBandeau"));
        m_alertes->addWidget(ligne);
    }
}

void AccueilPage::rafraichirCartes()
{
    const int periode = Session::instance().periodeMois();              // 1, 3, 6 ou 12
    const Chiffres c = BudgetService::chiffres(Session::instance().compteActifId(), periode);

    m_carteInitial->setMontant(c.initial);
    m_carteInitial->setSousTitre(QStringLiteral("Période : %1 mois").arg(periode));

    m_carteConsomme->setMontant(c.depenses);
    m_carteConsomme->setTon(QStringLiteral("depense"));                 // ton lu par style.qss (rouge)

    m_carteRestant->setMontant(c.restant);
    // Restant négatif : même ton que les dépenses ; sinon ton « restant ».
    m_carteRestant->setTon(c.restant < 0 ? QStringLiteral("depense") : QStringLiteral("restant"));
    // Les revenus de la période sont rappelés sous le restant quand il y en a.
    m_carteRestant->setSousTitre(c.revenus > 0 ? QStringLiteral("dont revenus : %1").arg(Format::montant(c.revenus)) : QString());
}

void AccueilPage::rafraichirGraphique()
{
    // Une paire de barres par mois de la période en cours (12 au plus).
    m_graphique->setDonnees(BudgetService::totauxParMois(Session::instance().compteActifId(),
                                                         Session::instance().periodeMois()));

    const Chiffres c = BudgetService::chiffres(Session::instance().compteActifId(),
                                               Session::instance().periodeMois());
    if (m_repartition) {
        m_repartition->setDonnees(c.depenses, c.revenus);
    }
}



void AccueilPage::rafraichirConsoParCompte()
{
    const int periode = Session::instance().periodeMois();
    QList<LigneConso> lignes;
    // Tous les comptes de l'utilisateur, quel que soit le compte actif de la barre du haut.
    const QList<Compte> comptes = CompteRepository().liste(Session::instance().utilisateurId());
    for (const Compte& compte : comptes) {
        LigneConso ligne;
        ligne.nom = compte.nom;
        ligne.couleur = compte.couleur;                                      // couleur du compte (donnée)
        ligne.consomme = BudgetService::chiffres(compte.id, periode).depenses;
        ligne.alloue = compte.budgetMensuel * periode;                       // budget du compte × N
        lignes.append(ligne);
    }
    m_conso->setLignes(lignes);
}

void AccueilPage::rafraichirDernieres()
{
    // Les 5 opérations les plus récentes du compte actif (ou de tous les comptes).
    const QList<OperationVue> dernieres = OperationRepository().derniers(Session::instance().compteActifId(), 5);

    m_dernieres->setRowCount(0);
    m_dernieres->setRowCount(dernieres.size());
    for (int i = 0; i < dernieres.size(); ++i) {
        const OperationVue& vue = dernieres.at(i);
        const bool depense = (vue.op.type == QLatin1String("depense"));

        QTableWidgetItem* date = new QTableWidgetItem(Format::date(vue.op.dateOperation));
        QTableWidgetItem* libelle = new QTableWidgetItem(vue.op.nomOperation);
        QTableWidgetItem* categorie = new QTableWidgetItem(vue.categorieNom);
        if (!vue.categorieCouleur.isEmpty())
            categorie->setIcon(pastille(vue.categorieCouleur));
        QTableWidgetItem* montant = new QTableWidgetItem((depense ? QStringLiteral("- ") : QStringLiteral("+ "))
                                                         + Format::montant(vue.op.montant));
        montant->setForeground(QBrush(QColor(depense ? Palette::depense() : Palette::revenu())));   // R17
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_dernieres->setItem(i, 0, date);
        m_dernieres->setItem(i, 1, libelle);
        m_dernieres->setItem(i, 2, categorie);
        m_dernieres->setItem(i, 3, montant);
    }

    // Hauteur ajustée au nombre de lignes (le tableau ne défile pas).
    const int hauteurLigne = m_dernieres->verticalHeader()->defaultSectionSize();
    m_dernieres->setFixedHeight(m_dernieres->horizontalHeader()->height() + hauteurLigne * (dernieres.size() > 0 ? dernieres.size() : 1) + 6);
    m_dernieres->setVisible(!dernieres.isEmpty());
    m_aucuneTransaction->setVisible(dernieres.isEmpty());
}
