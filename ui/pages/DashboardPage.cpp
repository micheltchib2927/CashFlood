// Page d'accueil (tableau de bord). Tout ce qui s'affiche dépend du COMPTE ACTIF et de la PÉRIODE
// choisis dans la barre du haut (classe ViewContext). Formules : voir le chapitre 3.1 du cahier.
#include "ui/pages/DashboardPage.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include "core/DataBus.h"
#include "core/Utils.h"
#include "core/ViewContext.h"
#include "ui/UiHelpers.h"
#include "ui/widgets/Charts.h"
#include "ui/widgets/FinNote.h"
#include "ui/widgets/StatCard.h"

// Construit l'interface de la page.
DashboardPage::DashboardPage(QWidget* parent)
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
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    // --- Alertes de budget : une ligne par catégorie en alerte, ou « Aucune alerte » ---
    QVBoxLayout* alertBody = nullptr;
    QFrame* alertCard = UiHelpers::makeCard(QStringLiteral("Alertes de budget"), alertBody, this);
    m_alertLayout = new QVBoxLayout();
    m_alertLayout->setSpacing(4);
    alertBody->addLayout(m_alertLayout);
    auto* toBudgets = new QPushButton(QStringLiteral("Voir les budgets"), alertCard);
    toBudgets->setProperty("link", true);   // apparence de lien (voir le QSS)
    toBudgets->setFlat(true);
    toBudgets->setCursor(Qt::PointingHandCursor);
    alertBody->addWidget(toBudgets, 0, Qt::AlignLeft);
    alertCard->setObjectName(QStringLiteral("alertBanner")); // bandeau ambre FinNote (au lieu de la carte blanche)
    root->addWidget(alertCard);
    connect(toBudgets, &QPushButton::clicked, this, &DashboardPage::showBudgetsRequested);

    // --- Budget initial, consommé et restant (plus le solde) : des cartes d'indicateurs ---
    m_initialCard = new StatCard(QStringLiteral("Budget initial"), this);
    m_spentCard = new StatCard(QStringLiteral("Consommé"), this);
    m_spentCard->setTone(QStringLiteral("expense"));
    m_remainingCard = new StatCard(QStringLiteral("Budget restant"), this);
    m_balanceCard = new StatCard(QStringLiteral("Solde"), this);
    auto* stats = new QHBoxLayout();
    stats->setSpacing(16);
    stats->addWidget(m_initialCard);
    stats->addWidget(m_spentCard);
    stats->addWidget(m_remainingCard);
    stats->addWidget(m_balanceCard);
    root->addLayout(stats);

    // --- Graphique : une barre de dépenses (rouge) et une de revenus (verte) par mois ---
    QVBoxLayout* barBody = nullptr;
    QFrame* barCard = UiHelpers::makeCard(QStringLiteral("Dépenses et revenus par mois"), barBody, this);
    m_bars = new BarChartWidget(barCard);
    barBody->addWidget(m_bars, 1);

    // --- Consommation par compte : une barre par compte ---
    QVBoxLayout* usageBody = nullptr;
    QFrame* usageCard = UiHelpers::makeCard(QStringLiteral("Consommation par compte"), usageBody, this);
    m_usageLayout = new QVBoxLayout();
    m_usageLayout->setSpacing(8);
    usageBody->addLayout(m_usageLayout);
    usageBody->addStretch();

    auto* middle = new QHBoxLayout();
    middle->setSpacing(16);
    middle->addWidget(barCard, 3);
    middle->addWidget(usageCard, 2);
    root->addLayout(middle, 3);

    // --- Dernières opérations (3 à 5 lignes) avec le lien « Tout voir » ---
    QVBoxLayout* recentBody = nullptr;
    QFrame* recentCard = UiHelpers::makeCard(QStringLiteral("Dernières transactions"), recentBody, this);
    m_model = new TransactionTableModel(this);
    m_table = new QTableView(recentCard);
    m_table->setModel(m_model);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);   // simple affichage
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::ColAmount, QHeaderView::ResizeToContents);
    m_table->setMaximumHeight(200);
    recentBody->addWidget(m_table);
    auto* seeAll = new QPushButton(QStringLiteral("Tout voir"), recentCard);
    seeAll->setProperty("link", true);
    seeAll->setFlat(true);
    seeAll->setCursor(Qt::PointingHandCursor);
    recentBody->addWidget(seeAll, 0, Qt::AlignLeft);
    root->addWidget(recentCard, 2);
    connect(seeAll, &QPushButton::clicked, this, &DashboardPage::showTransactionsRequested);

    // La page se met à jour quand les données changent, ET quand on change de compte ou de période
    connect(&DataBus::instance(), &DataBus::dataChanged, this, &DashboardPage::refresh);
    connect(&ViewContext::instance(), &ViewContext::changed, this, &DashboardPage::refresh);
    refresh();
}

// Recharge tout ce que la page affiche.
void DashboardPage::refresh()
{
    const int accountId = ViewContext::instance().accountId(); // 0 = « Tous les comptes »
    const int months = ViewContext::instance().months();
    const QDate today = QDate::currentDate();

    // --- Alertes : catégories dont le dépensé du mois atteint le seuil (règle R5) ---
    UiHelpers::clearLayout(m_alertLayout);
    const QList<CategoryAlert> alerts = m_budgets.categoryAlerts(accountId, today);
    if (alerts.isEmpty()) {
        auto* none = new QLabel(QStringLiteral("Aucune alerte."), this);
        none->setObjectName(QStringLiteral("mutedLabel"));
        m_alertLayout->addWidget(none);
    }
    for (const CategoryAlert& a : alerts) {
        // En vue « Tous les comptes », on précise le nom du compte à côté de la catégorie
        QString name = a.categoryName;
        if (accountId == 0)
            name += QStringLiteral(" (") + a.accountName + QStringLiteral(")");
        const QString rest = a.remaining >= 0 ? QStringLiteral("reste %1").arg(Utils::formatMoney(a.remaining))
                                               : QStringLiteral("dépassé de %1").arg(Utils::formatMoney(-a.remaining));
        auto* line = new QLabel(QStringLiteral("⚠ %1 : %2 % du plafond atteint, %3").arg(name).arg(a.percent).arg(rest), this);
        m_alertLayout->addWidget(line);
    }

    // --- Cartes : initial = budget mensuel x N ; consommé = dépenses ; restant = initial - dépenses + revenus ---
    const PeriodSummary s = m_budgets.summary(accountId, months, today);
    const QString periodText = QStringLiteral("%1 mois").arg(months);
    m_initialCard->setValue(Utils::formatMoney(s.initial));
    m_initialCard->setSubtitle(periodText);
    m_spentCard->setValue(Utils::formatMoney(s.spent));
    m_spentCard->setSubtitle(QStringLiteral("Revenus : ") + Utils::formatMoney(s.income));
    m_remainingCard->setValue(Utils::formatMoney(s.remaining()));
    m_remainingCard->setTone(s.remaining() < 0 ? QStringLiteral("expense") : QStringLiteral("income"));
    m_remainingCard->setSubtitle(periodText);
    // Solde : somme des opérations du compte actif, ou de tous les comptes
    const qint64 balance = accountId > 0 ? m_accounts.balanceOf(accountId) : m_accounts.totalBalance();
    m_balanceCard->setValue(Utils::formatMoney(balance));
    m_balanceCard->setTone(balance < 0 ? QStringLiteral("expense") : QStringLiteral("neutral"));
    m_balanceCard->setSubtitle(accountId > 0 ? QStringLiteral("Compte actif") : QStringLiteral("Somme de vos comptes"));

    // --- Graphique : 12 mois au maximum ---
    QList<MonthlyPoint> points;
    const QList<MonthBar> bars = m_budgets.monthlyBars(accountId, months, today);
    for (const MonthBar& b : bars) {
        MonthlyPoint p;
        p.label = b.label;
        p.income = b.income;
        p.expense = b.expense;
        points.append(p);
    }
    m_bars->setData(points);

    // --- Consommation par compte : consommé sur alloué, avec la couleur du compte ---
    UiHelpers::clearLayout(m_usageLayout);
    const QList<AccountUsage> usages = m_budgets.accountUsages(months, today);
    for (const AccountUsage& u : usages) {
        auto* title = new QLabel(u.name + QStringLiteral("  —  ") + Utils::formatMoney(u.spent) + QStringLiteral(" / ")
                                     + Utils::formatMoney(u.allocated), this);
        auto* bar = new QProgressBar(this);
        bar->setTextVisible(false);
        bar->setFixedHeight(10); // fine barre comme sur la maquette
        bar->setRange(0, 100);
        const int percent = u.allocated > 0 ? int(double(u.spent) * 100.0 / double(u.allocated)) : 0;
        bar->setValue(percent > 100 ? 100 : percent); // la barre s'arrête à 100 %
        // La barre prend la couleur du compte
        // Couleur FinNote : indigo normalement, ambre dès 80 %, rouge au dépassement
        const QColor chunk = percent > 100 ? FinNote::danger() : (percent >= 80 ? FinNote::amber() : FinNote::primary());
        bar->setStyleSheet(QStringLiteral("QProgressBar::chunk { background: %1; border-radius: 5px; }").arg(FinNote::css(chunk)));
        m_usageLayout->addWidget(title);
        m_usageLayout->addWidget(bar);
    }

    // --- Dernières opérations du compte actif (5 lignes) ---
    TransactionFilter filter;
    filter.accountId = accountId;
    filter.limit = 5;
    m_model->setTransactions(m_transactions.search(filter));
}
