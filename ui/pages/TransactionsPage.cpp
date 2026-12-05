// Page « Transactions » de l'application Ca$hfl00d.
// Elle affiche toutes les opérations (dépenses et revenus) dans un tableau triable.
// L'utilisateur peut rechercher, filtrer (compte, catégorie, type, étiquette, période),
// puis ajouter, modifier, supprimer ou recatégoriser une transaction.
// Le tableau se recharge tout seul quand les données changent (via le DataBus).
// On inclut d'abord l'en-tête de notre propre classe (déclarée dans TransactionsPage.h).
#include "ui/pages/TransactionsPage.h"

// Les includes suivants sont les widgets Qt utilisés : case à cocher, liste déroulante, sélecteur de date...
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QTimer>
// Boîte « Enregistrer sous » et écriture sécurisée de fichier (export CSV)
#include <QFileDialog>
#include <QSaveFile>
#include <QVBoxLayout>
// Includes de notre projet : le DataBus (messagerie interne), les outils, l'aide à l'interface et la fenêtre d'édition.
#include "core/DataBus.h"
#include "core/Utils.h"
#include "ui/UiHelpers.h"
#include "ui/dialogs/TransactionDialog.h"
#include "ui/widgets/FinNote.h"

// Constructeur : il construit toute l'interface de la page.
// Le paramètre parent est le widget qui "possède" cette page (Qt le détruit automatiquement avec lui).
TransactionsPage::TransactionsPage(QWidget* parent)
    // On passe le parent à la classe de base QWidget (liste d'initialisation).
    : QWidget(parent)
{
    // --- Charte FinNote : fond + feuille de style de la page, rafraîchie quand le thème change ---
    setObjectName(QStringLiteral("finnotePage"));
    setAttribute(Qt::WA_StyledBackground, true); // nécessaire pour qu'un QWidget simple affiche son fond
    setStyleSheet(FinNote::pageStyle());
    connect(&DataBus::instance(), &DataBus::themeChanged, this, [this]() {
        setStyleSheet(FinNote::pageStyle()); // nouvelles couleurs (clair/sombre)
        refresh();                           // les barres de progression sont recolorées dans refresh()
    });
    // QVBoxLayout : range les éléments les uns sous les autres (de haut en bas).
    // On passe `this` pour que ce layout s'applique à la page elle-même.
    auto* root = new QVBoxLayout(this);
    // Marges autour du contenu : gauche, haut, droite, bas (en pixels).
    root->setContentsMargins(28, 24, 28, 24);
    // Espace vertical entre deux éléments du layout.
    root->setSpacing(16);

    // --- En-tête avec le bouton d'ajout ---
    // pageHeader crée la ligne de titre (titre + sous-titre) ; QStringLiteral crée un texte QString efficacement.
    auto* header = UiHelpers::pageHeader(this, QStringLiteral("Transactions"),
                                         QStringLiteral("Recherchez, filtrez et gérez vos transactions"));
    // Bouton principal (mis en avant visuellement) ; `this` en parent pour que Qt le libère avec la page.
    auto* addButton = UiHelpers::primaryButton(QStringLiteral("+  Transaction"), this);
    // On place le bouton à droite dans la ligne d'en-tête.
    header->addWidget(addButton);
    // On ajoute l'en-tête (un layout) en haut de la page.
    root->addLayout(header);

    // --- Carte des filtres ---
    // filterBody sera rempli par makeCard : c'est le layout vertical situé à l'intérieur de la carte.
    QVBoxLayout* filterBody = nullptr;
    // makeCard fabrique un cadre (QFrame) stylé ; QString() = pas de titre pour cette carte.
    QFrame* filterCard = UiHelpers::makeCard(QString(), filterBody, this);

    // QLineEdit : champ de saisie d'une ligne, ici pour la recherche texte.
    m_search = new QLineEdit(this);
    // Texte gris affiché tant que le champ est vide, pour guider l'utilisateur.
    m_search->setPlaceholderText(QStringLiteral("Rechercher par libellé, catégorie ou compte..."));
    m_search->setClearButtonEnabled(true); // petite croix pour effacer
    // On ajoute le champ de recherche dans la carte.
    filterBody->addWidget(m_search);

    // QComboBox : liste déroulante. Ces deux-là seront remplies plus tard par fillFilterLists().
    m_accountFilter = new QComboBox(this);
    m_categoryFilter = new QComboBox(this);
    // Filtre de type : addItem(texte, donnée cachée). La donnée (-1, 0, 1) sert ensuite dans le code.
    m_typeFilter = new QComboBox(this);
    // -1 signifie « pas de filtre sur le type ».
    m_typeFilter->addItem(QStringLiteral("Tous les types"), -1);
    // 0 correspond aux dépenses.
    m_typeFilter->addItem(QStringLiteral("Dépenses"), 0);
    // 1 correspond aux revenus.
    m_typeFilter->addItem(QStringLiteral("Revenus"), 1);
    // Filtre d'étiquettes, rempli plus tard lui aussi.
    m_tagFilter = new QComboBox(this);

    // QCheckBox : case à cocher. Elle active ou non le filtre par dates.
    m_useDates = new QCheckBox(QStringLiteral("Période :"), this);
    // QDateEdit : champ de saisie de date. Par défaut : de il y a un mois jusqu'à aujourd'hui.
    m_from = new QDateEdit(QDate::currentDate().addMonths(-1), this);
    m_to = new QDateEdit(QDate::currentDate(), this);
    // Boucle « pour chaque » sur une liste de deux pointeurs, pour appliquer les mêmes réglages aux deux champs date.
    for (QDateEdit* edit : { m_from, m_to }) {
        // Affiche un petit calendrier déroulant quand on clique sur la flèche.
        edit->setCalendarPopup(true);
        // Format d'affichage : jour/mois/année.
        edit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        edit->setEnabled(false); // inactif tant que la case n'est pas cochée
    }
    // Bouton secondaire (moins voyant) pour remettre tous les filtres à zéro.
    auto* resetButton = UiHelpers::secondaryButton(QStringLiteral("Réinitialiser"), this);

    // QHBoxLayout : range les éléments côte à côte (de gauche à droite). Ici sans parent : il sera ajouté à filterBody plus bas.
    auto* filterRow = new QHBoxLayout();
    // Espace horizontal entre les listes déroulantes.
    filterRow->setSpacing(10);
    // Le chiffre 1 est le « stretch » : chaque liste prend la même part de la largeur disponible.
    filterRow->addWidget(m_accountFilter, 1);
    filterRow->addWidget(m_categoryFilter, 1);
    filterRow->addWidget(m_typeFilter, 1);
    filterRow->addWidget(m_tagFilter, 1);
    // On insère cette ligne de filtres dans la carte.
    filterBody->addLayout(filterRow);

    // Deuxième ligne : le filtre par période.
    auto* dateRow = new QHBoxLayout();
    dateRow->setSpacing(10);
    // Dans l'ordre : case à cocher, date de début, le mot « au », date de fin.
    dateRow->addWidget(m_useDates);
    dateRow->addWidget(m_from);
    // QLabel : simple texte. Pas besoin de variable car on ne le modifiera jamais.
    dateRow->addWidget(new QLabel(QStringLiteral("au"), this));
    dateRow->addWidget(m_to);
    // addStretch : ressort élastique qui pousse le bouton suivant tout à droite.
    dateRow->addStretch();
    dateRow->addWidget(resetButton);
    // On ajoute la ligne de dates dans la carte puis la carte dans la page.
    filterBody->addLayout(dateRow);
    root->addWidget(filterCard);

    // --- Tableau ---
    // Architecture Modèle/Vue : le modèle contient les données, la vue (QTableView) les affiche.
    m_model = new TransactionTableModel(this);
    // QSortFilterProxyModel : intermédiaire placé entre le modèle et la vue ; il s'occupe du tri sans toucher aux données.
    m_proxy = new QSortFilterProxyModel(this);
    // Le proxy lit ses données dans notre modèle.
    m_proxy->setSourceModel(m_model);
    m_proxy->setSortRole(TransactionTableModel::SortRole); // le tri utilise les vraies valeurs (dates, montants)

    // QTableView : la vue en tableau. Elle est branchée sur le proxy (et non directement sur le modèle).
    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSortingEnabled(true);                      // clic sur un en-tête = tri
    // Tri initial : colonne date, de la plus récente à la plus ancienne.
    m_table->sortByColumn(TransactionTableModel::ColDate, Qt::DescendingOrder);
    // Un clic sélectionne toute la ligne, pas seulement une cellule.
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    // Une seule ligne à la fois peut être sélectionnée.
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    // Interdit l'édition directe dans les cellules (on passe par la fenêtre dédiée).
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Couleurs de lignes alternées pour faciliter la lecture.
    m_table->setAlternatingRowColors(true);
    // Cache le quadrillage.
    m_table->setShowGrid(false);
    // Cache la colonne des numéros de lignes à gauche.
    m_table->verticalHeader()->hide();
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);  // active le menu clic droit
    // Par défaut, les colonnes se partagent toute la largeur disponible.
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    // Exception : les colonnes date et montant s'ajustent à la taille de leur contenu.
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::ColDate, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::ColAmount, QHeaderView::ResizeToContents);
    // Le 1 donne au tableau tout l'espace vertical restant.
    root->addWidget(m_table, 1);

    // --- Barre du bas : résumé + boutons d'action ---
    // Étiquette de résumé (nombre de transactions, totaux...), remplie dans reload().
    m_summary = new QLabel(this);
    // Le nom d'objet permet à la feuille de style (QSS) de lui donner un aspect « texte grisé ».
    m_summary->setObjectName(QStringLiteral("mutedLabel"));
    auto* editButton = UiHelpers::secondaryButton(QStringLiteral("Modifier"), this);
    // Bouton rouge pour signaler une action dangereuse.
    auto* deleteButton = UiHelpers::dangerButton(QStringLiteral("Supprimer"), this);
    // Export CSV des transactions actuellement affichées (fonctionnalité secondaire du cahier)
    auto* exportButton = UiHelpers::secondaryButton(QStringLiteral("Exporter en CSV"), this);
    auto* bottom = new QHBoxLayout();
    // Le résumé prend toute la place restante à gauche, les boutons restent à droite.
    bottom->addWidget(m_summary, 1);
    bottom->addWidget(exportButton);
    bottom->addWidget(editButton);
    bottom->addWidget(deleteButton);
    root->addLayout(bottom);

    // Petit délai après la frappe pour ne pas interroger la base à chaque lettre
    // QTimer : minuteur. Il émet le signal timeout() quand le délai est écoulé.
    m_searchTimer = new QTimer(this);
    // « Single shot » : il ne se déclenche qu'une fois après chaque démarrage, au lieu de tourner en boucle.
    m_searchTimer->setSingleShot(true);
    // Délai de 250 millisecondes.
    m_searchTimer->setInterval(250);
    // connect(émetteur, signal, récepteur, slot) : quand le minuteur expire, on appelle reload().
    // C'est le mécanisme signal/slot de Qt : un objet « émet » un signal, un autre « réagit » avec un slot.
    connect(m_searchTimer, &QTimer::timeout, this, &TransactionsPage::reload);
    // À chaque modification du texte, on (re)démarre le minuteur. qOverload<>() choisit la version de start() sans argument.
    // Tant que l'utilisateur tape, le minuteur est relancé : le rechargement n'a lieu qu'après une courte pause.
    connect(m_search, &QLineEdit::textChanged, m_searchTimer, qOverload<>(&QTimer::start));
    // Clic sur « Exporter en CSV » : enregistre les lignes affichées dans un fichier
    connect(exportButton, &QPushButton::clicked, this, &TransactionsPage::exportCsv);

    // Chaque changement de filtre relance le chargement
    // currentIndexChanged est émis quand l'utilisateur choisit un autre élément dans la liste déroulante.
    connect(m_accountFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsPage::reload);
    connect(m_categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsPage::reload);
    connect(m_typeFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsPage::reload);
    connect(m_tagFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsPage::reload);
    // dateChanged est émis quand la date change : on recharge aussi.
    connect(m_from, &QDateEdit::dateChanged, this, &TransactionsPage::reload);
    connect(m_to, &QDateEdit::dateChanged, this, &TransactionsPage::reload);
    // Ici le slot est une lambda (petite fonction anonyme). [this] lui donne accès aux membres de la page,
    // et `on` reçoit l'état de la case (true = cochée).
    connect(m_useDates, &QCheckBox::toggled, this, [this](bool on) {
        // Les champs de date ne sont utilisables que si la case est cochée.
        m_from->setEnabled(on);
        m_to->setEnabled(on);
        // On recharge pour appliquer (ou retirer) le filtre de dates.
        reload();
    });

    // Boutons : un clic (signal clicked) appelle la fonction correspondante de la page.
    connect(resetButton, &QPushButton::clicked, this, &TransactionsPage::resetFilters);
    connect(addButton, &QPushButton::clicked, this, &TransactionsPage::addTransaction);
    connect(editButton, &QPushButton::clicked, this, &TransactionsPage::editSelected);
    connect(deleteButton, &QPushButton::clicked, this, &TransactionsPage::deleteSelected);
    connect(m_table, &QTableView::doubleClicked, this, &TransactionsPage::editSelected); // double-clic = modifier
    // Le clic droit émet customContextMenuRequested avec la position du clic ; showContextMenu la reçoit.
    connect(m_table, &QTableView::customContextMenuRequested, this, &TransactionsPage::showContextMenu);
    // DataBus::instance() renvoie l'unique DataBus (singleton) : un « tableau d'affichage » commun à toutes les pages.
    // Dès que des données changent quelque part, il émet dataChanged et la page se rafraîchit.
    // Le & devant DataBus::instance() donne l'adresse de l'objet, car connect attend un pointeur.
    connect(&DataBus::instance(), &DataBus::dataChanged, this, &TransactionsPage::refresh);

    // Premier remplissage des listes et du tableau à la création de la page.
    refresh();
}

// Remplit les listes déroulantes de filtres (comptes, catégories, étiquettes) avec les données actuelles.
void TransactionsPage::fillFilterLists()
{
    m_loading = true; // pendant le remplissage, on ne recharge pas à chaque changement
    // On mémorise la sélection actuelle pour la retrouver après le remplissage
    // currentData() renvoie la donnée cachée (l'id) de l'élément choisi ; toInt() la convertit en entier.
    const int account = m_accountFilter->currentData().toInt();
    const int category = m_categoryFilter->currentData().toInt();
    const int tag = m_tagFilter->currentData().toInt();

    // On vide la liste des comptes, puis on remet l'entrée « Tous » (id 0 = aucun filtre).
    m_accountFilter->clear();
    m_accountFilter->addItem(QStringLiteral("Tous les comptes"), 0);
    // m_accounts est le service qui lit les comptes ; all() renvoie la liste complète.
    const QList<Compte> accounts = m_accounts.all();
    // Pour chaque compte, on ajoute son nom (affiché) et son id (donnée cachée).
    for (const Compte& a : accounts)
        m_accountFilter->addItem(a.name, a.id);

    // Même principe pour les catégories.
    m_categoryFilter->clear();
    m_categoryFilter->addItem(QStringLiteral("Toutes les catégories"), 0);
    const QList<Categorie> categories = m_catalog.categories();
    // On affiche aussi une petite pastille de la couleur de la catégorie, créée par colorIcon.
    // Chaque catégorie appartient à un compte : on affiche « Catégorie · Compte » pour les distinguer.
    for (const Categorie& c : categories)
        m_categoryFilter->addItem(Utils::colorIcon(QColor(c.color)), c.name + QStringLiteral("  ·  ") + c.accountName, c.id);

    // Et pour les étiquettes.
    m_tagFilter->clear();
    m_tagFilter->addItem(QStringLiteral("Toutes les étiquettes"), 0);
    const QList<Tag> tags = m_catalog.tags();
    for (const Tag& t : tags)
        m_tagFilter->addItem(Utils::colorIcon(QColor(t.color)), t.name, t.id);

    // On restaure les sélections si elles existent encore
    // findData cherche l'élément portant cet id ; il renvoie -1 s'il n'existe plus (ex. compte supprimé).
    const int a = m_accountFilter->findData(account);
    // Opérateur ternaire : si trouvé on sélectionne sa position, sinon la première entrée (« Tous »).
    m_accountFilter->setCurrentIndex(a >= 0 ? a : 0);
    const int c = m_categoryFilter->findData(category);
    m_categoryFilter->setCurrentIndex(c >= 0 ? c : 0);
    const int t = m_tagFilter->findData(tag);
    m_tagFilter->setCurrentIndex(t >= 0 ? t : 0);
    // Remplissage terminé : reload() peut de nouveau fonctionner.
    m_loading = false;
}

// Mise à jour complète de la page : on refait les listes de filtres puis on recharge le tableau.
// C'est le slot branché sur le DataBus.
void TransactionsPage::refresh()
{
    fillFilterLists();
    reload();
}

// Construit un objet TransactionFilter à partir de ce que l'utilisateur a saisi dans les filtres.
// Le mot const final garantit que la fonction ne modifie pas la page.
TransactionFilter TransactionsPage::currentFilter() const
{
    TransactionFilter f;
    // Texte tapé dans la barre de recherche.
    f.text = m_search->text();
    // Les ids cachés dans les listes déroulantes (0 = « tous », sauf pour le type où -1 = « tous »).
    f.accountId = m_accountFilter->currentData().toInt();
    f.categoryId = m_categoryFilter->currentData().toInt();
    f.typeFilter = m_typeFilter->currentData().toInt();
    f.tagId = m_tagFilter->currentData().toInt();
    if (m_useDates->isChecked()) { // les dates ne comptent que si la case est cochée
        f.from = m_from->date();
        f.to = m_to->date();
    }
    // On renvoie le filtre complet.
    return f;
}

// Recharge le tableau selon les filtres actuels et met à jour le résumé du bas.
void TransactionsPage::reload()
{
    // Si on est en plein remplissage des listes, on ne fait rien (évite des rechargements inutiles).
    if (m_loading)
        return;
    // On lit les filtres une seule fois pour les utiliser deux fois ci-dessous.
    const TransactionFilter filter = currentFilter();
    // Le service interroge la base ; le modèle remplace ses lignes, et la vue se met à jour automatiquement.
    m_model->setTransactions(m_service.search(filter));

    // Résumé sous le tableau
    // totals contient la somme des revenus et des dépenses pour le même filtre.
    const Totals totals = m_service.totals(filter);
    // %1, %2... sont des emplacements remplacés dans l'ordre par les .arg(...) qui suivent.
    QString text;
    if (m_model->rowCount() == 0) {
        // Liste vide : message prévu par le cahier (page Transactions, fonctionnalité 6)
        text = QStringLiteral("Aucune opération ne correspond à ces critères.");
    } else {
        text = QStringLiteral("%1 opération(s)   •   Revenus : %2   •   Dépenses : %3   •   Résultat : %4")
                   .arg(m_model->rowCount())
                   .arg(Utils::formatMoney(totals.income))
                   .arg(Utils::formatMoney(totals.expense))
                   .arg(Utils::formatMoney(totals.net()));
    }
    // Note « après enregistrement : reste du compte X » affichée une seule fois après une dépense
    if (!m_note.isEmpty()) {
        text += QStringLiteral("   •   ") + m_note;
        m_note.clear();
    }
    m_summary->setText(text);
}

// Remet tous les filtres à leur valeur de départ.
void TransactionsPage::resetFilters()
{
    m_loading = true; // un seul rechargement à la fin
    // Vide le champ de recherche.
    m_search->clear();
    // L'index 0 correspond à la première entrée (« Tous les ... ») de chaque liste.
    m_accountFilter->setCurrentIndex(0);
    m_categoryFilter->setCurrentIndex(0);
    m_typeFilter->setCurrentIndex(0);
    m_tagFilter->setCurrentIndex(0);
    // Décoche la case de période (ce qui désactive aussi les champs de date).
    m_useDates->setChecked(false);
    // On réautorise le rechargement et on l'exécute une seule fois.
    m_loading = false;
    reload();
}

// Renvoie l'id de la transaction sélectionnée dans le tableau, ou 0 s'il n'y en a pas.
int TransactionsPage::selectedTransactionId() const
{
    // selectionModel() gère la sélection ; selectedRows() liste les lignes sélectionnées (un QModelIndex par ligne).
    const QModelIndexList selected = m_table->selectionModel()->selectedRows();
    // Rien de sélectionné : on renvoie 0 (valeur convenue pour « aucune »).
    if (selected.isEmpty())
        return 0;
    return selected.first().data(TransactionTableModel::IdRole).toInt(); // id caché dans la ligne
}

// Ajout d'une nouvelle transaction.
void TransactionsPage::addTransaction()
{
    // Impossible d'enregistrer une transaction sans compte : on prévient l'utilisateur.
    if (m_accounts.all().isEmpty()) {
        UiHelpers::info(this, QStringLiteral("Aucun compte"),
                        QStringLiteral("Créez d'abord un compte dans la page « Comptes »."));
        return;
    }
    // Fenêtre de saisie ; Operation() est une transaction vide. `this` en parent la centre sur la page.
    TransactionDialog dialog(Operation(), this);
    // exec() ouvre la fenêtre en mode bloquant et renvoie Accepted si l'utilisateur valide ; sinon on abandonne.
    if (dialog.exec() != QDialog::Accepted)
        return;
    // Le service enregistre la transaction et renvoie un message d'erreur (vide si tout s'est bien passé).
    const Operation created = dialog.transaction();
    const QString error = m_service.create(created);
    // En cas d'erreur, on l'affiche. Sinon le DataBus préviendra les pages du changement.
    if (!error.isEmpty()) {
        UiHelpers::warn(this, error);
        return;
    }
    showBudgetAlerts(created); // prévient si un plafond ou un budget est atteint
}

// Modification de la transaction sélectionnée.
void TransactionsPage::editSelected()
{
    // On récupère l'id de la ligne choisie.
    const int id = selectedTransactionId();
    // 0 = aucune sélection : on demande d'en choisir une.
    if (id == 0) {
        UiHelpers::info(this, QStringLiteral("Modifier"), QStringLiteral("Sélectionnez d'abord une opération."));
        return;
    }
    // On ouvre la fenêtre pré-remplie avec la transaction retrouvée grâce à son id.
    TransactionDialog dialog(m_service.find(id), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    // On enregistre les modifications ; edit() renvoie une éventuelle erreur.
    const Operation edited = dialog.transaction();
    const QString error = m_service.edit(edited);
    if (!error.isEmpty()) {
        UiHelpers::warn(this, error);
        return;
    }
    showBudgetAlerts(edited); // une modification peut aussi faire dépasser un budget
}

// Après l'enregistrement d'une DÉPENSE, avertit si un plafond de catégorie, le budget du compte
// ou le budget mensuel de l'utilisateur est atteint ou dépassé.
void TransactionsPage::showBudgetAlerts(const Operation& t)
{
    if (t.type != TransactionType::Expense)
        return; // les revenus ne consomment aucun budget
    // « Après enregistrement : reste du compte X » : budget restant du mois de la dépense (chapitre 3.1)
    const qint64 left = m_budgets.monthRemaining(t.accountId, t.date);
    m_note = QStringLiteral("Après enregistrement : reste du compte %1 : %2")
                 .arg(m_accounts.find(t.accountId).name, Utils::formatMoney(left));
    reload(); // affiche la note dans le résumé
    const QStringList alerts = m_budgets.alertsFor(t.accountId, t.categoryId, t.date);
    if (!alerts.isEmpty())
        UiHelpers::warn(this, QStringLiteral("Alerte budget\n\n") + alerts.join(QStringLiteral("\n")));
}

// Suppression de la transaction sélectionnée, après confirmation.
void TransactionsPage::deleteSelected()
{
    const int id = selectedTransactionId();
    if (id == 0) {
        UiHelpers::info(this, QStringLiteral("Supprimer"), QStringLiteral("Sélectionnez d'abord une opération."));
        return;
    }
    // confirm() affiche une question Oui/Non ; si l'utilisateur refuse, on sort sans rien supprimer.
    if (!UiHelpers::confirm(this, QStringLiteral("Supprimer la transaction"),
                            QStringLiteral("Voulez-vous vraiment supprimer cette opération ?"),
                            QStringLiteral("Supprimer")))
        return;
    // Suppression réelle dans la base.
    const QString error = m_service.remove(id);
    if (!error.isEmpty())
        UiHelpers::warn(this, error);
}

// Menu contextuel (clic droit) ; pos est la position du clic dans le tableau.
void TransactionsPage::showContextMenu(const QPoint& pos)
{
    // indexAt trouve la cellule située sous le clic.
    const QModelIndex index = m_table->indexAt(pos);
    // Si le clic est dans une zone vide du tableau, il n'y a pas de menu à afficher.
    if (!index.isValid())
        return;
    m_table->selectRow(index.row()); // le clic droit sélectionne la ligne
    // On récupère la transaction concernée : son type servira à proposer les bonnes catégories.
    const int id = selectedTransactionId();
    const Operation t = m_service.find(id);

    // QMenu créé sur la pile (pas de new) : il disparaît à la fin de la fonction, après exec().
    QMenu menu(this);
    // addAction(texte, objet, slot) : crée une entrée et la branche directement sur le slot indiqué.
    menu.addAction(QStringLiteral("Modifier"), this, &TransactionsPage::editSelected);

    // Sous-menu de catégorisation rapide : seules les catégories du bon type sont proposées
    // addMenu crée un sous-menu et renvoie son pointeur.
    QMenu* categoryMenu = menu.addMenu(QStringLiteral("Changer la catégorie"));
    // Pas d'entrée « Sans catégorie » : la catégorie est obligatoire.
    // On ne propose que les catégories du compte de l'opération (une catégorie appartient à un seul compte).
    const QList<Categorie> categories = m_catalog.categories(t.accountId);
    // Une entrée de menu par catégorie compatible, avec sa pastille de couleur.
    for (const Categorie& c : categories) {
        QAction* action = categoryMenu->addAction(Utils::colorIcon(QColor(c.color)), c.name);
        // Copie locale de l'id : la lambda ci-dessous la garde en mémoire (c changera à chaque tour de boucle).
        const int categoryId = c.id;
        // Quand on clique sur cette entrée (signal triggered), on applique la catégorie à la transaction.
        connect(action, &QAction::triggered, this, [this, id, categoryId]() { m_service.setCategory(id, categoryId); });
    }
    // Trait de séparation visuel dans le menu.
    menu.addSeparator();
    menu.addAction(QStringLiteral("Supprimer"), this, &TransactionsPage::deleteSelected);
    // mapToGlobal convertit la position du clic (relative au tableau) en position à l'écran ; exec() affiche le menu et attend le choix.
    menu.exec(m_table->viewport()->mapToGlobal(pos));
}

// Exporte en CSV les transactions actuellement affichées (même filtre que le tableau).
// Séparateur point-virgule et UTF-8 avec BOM, pour que Excel affiche bien les accents.
void TransactionsPage::exportCsv()
{
    // Boîte de dialogue « Enregistrer sous » : renvoie le chemin choisi (vide si annulé)
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Exporter les transactions"),
                                                      QStringLiteral("transactions.csv"),
                                                      QStringLiteral("Fichier CSV (*.csv)"));
    if (path.isEmpty())
        return; // l'utilisateur a annulé
    QSaveFile file(path); // écriture « tout ou rien » : le fichier n'existe qu'une fois terminé
    if (!file.open(QIODevice::WriteOnly)) {
        UiHelpers::warn(this, QStringLiteral("Impossible d'écrire le fichier."));
        return;
    }
    file.write("\xEF\xBB\xBF"); // BOM UTF-8 : signature qu'Excel reconnaît
    // Fonction locale : entoure un texte de guillemets si besoin (séparateur, guillemet, retour à la ligne)
    auto quote = [](QString v) -> QString {
        if (v.contains(QLatin1Char(';')) || v.contains(QLatin1Char('"')) || v.contains(QLatin1Char('\n'))) {
            v.replace(QLatin1Char('"'), QStringLiteral("\"\""));
            return QStringLiteral("\"") + v + QStringLiteral("\"");
        }
        return v;
    };
    file.write("Date;Libellé;Compte;Catégorie;Type;Montant;Description\n");
    const QList<Operation> rows = m_service.search(currentFilter()); // mêmes lignes que le tableau
    for (const Operation& o : rows) {
        const QString line = o.date.toString(QStringLiteral("dd/MM/yyyy")) + QLatin1Char(';') + quote(o.name)
                             + QLatin1Char(';') + quote(o.accountName) + QLatin1Char(';') + quote(o.categoryName)
                             + QLatin1Char(';') + (o.type == TransactionType::Expense ? QStringLiteral("Dépense") : QStringLiteral("Revenu"))
                             + QLatin1Char(';') + QString::number(o.amount) + QLatin1Char(';') + quote(o.description)
                             + QLatin1Char('\n');
        file.write(line.toUtf8());
    }
    if (!file.commit()) { // commit() remplace réellement le fichier
        UiHelpers::warn(this, QStringLiteral("Impossible d'enregistrer le fichier."));
        return;
    }
    UiHelpers::info(this, QStringLiteral("Export terminé"), QStringLiteral("%1 transaction(s) exportée(s).").arg(rows.size()));
}
