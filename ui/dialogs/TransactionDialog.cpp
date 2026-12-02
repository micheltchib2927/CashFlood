// ============================================================================
//  TransactionDialog.cpp : fenêtre de saisie d'une opération financière.
//  Quand on change de compte, la liste des catégories est remplacée par celles
//  de ce compte (chaque catégorie appartient à un seul compte).
// ============================================================================
#include "ui/dialogs/TransactionDialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>
#include "services/AccountService.h"
#include "ui/UiHelpers.h"
#include "ui/widgets/FinNote.h"
#include "ui/dialogs/CategoryDialog.h"

// Construit la fenêtre.
TransactionDialog::TransactionDialog(const Operation& initial, QWidget* parent)
    : QDialog(parent), m_initial(initial)
{
    setWindowTitle(initial.id == 0 ? QStringLiteral("Nouvelle opération") : QStringLiteral("Modifier l'opération"));
    setMinimumWidth(460);
    // Charte FinNote : fond crème, champs arrondis, bouton principal indigo
    setObjectName(QStringLiteral("finnotePage"));
    setStyleSheet(FinNote::pageStyle());

    // Choix du type : deux boutons radio (un seul peut être coché à la fois)
    m_expense = new QRadioButton(QStringLiteral("Dépense"), this);
    m_income = new QRadioButton(QStringLiteral("Revenu"), this);
    (initial.type == TransactionType::Income ? m_income : m_expense)->setChecked(true);
    auto* typeRow = new QHBoxLayout();
    typeRow->addWidget(m_expense);
    typeRow->addWidget(m_income);
    typeRow->addStretch();

    // Nom de l'opération (obligatoire)
    m_name = new QLineEdit(initial.name, this);
    m_name->setPlaceholderText(QStringLiteral("Ex : Marché de la semaine"));
    m_name->setMaxLength(60); // libellé : 60 caractères maximum (cahier, page Transactions)

    // Montant (toujours positif) et date
    m_amount = UiHelpers::moneySpinBox(this);
    m_amount->setValue(int(initial.amount));
    m_date = new QDateEdit(initial.date.isValid() ? initial.date : QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    // Liste des comptes de l'utilisateur ; chaque entrée garde l'identifiant du compte en donnée cachée
    m_account = new QComboBox(this);
    AccountService accounts;
    const QList<Compte> accountList = accounts.all();
    for (const Compte& a : accountList)
        m_account->addItem(a.name, a.id);
    if (initial.accountId > 0)
        m_account->setCurrentIndex(m_account->findData(initial.accountId));

    // Liste des catégories (remplie plus bas selon le compte) + bouton « + » pour en créer une
    m_category = new QComboBox(this);
    m_category->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* addCategory = new QToolButton(this);
    addCategory->setText(QStringLiteral("+"));
    addCategory->setToolTip(QStringLiteral("Nouvelle catégorie dans ce compte"));
    auto* categoryRow = new QHBoxLayout();
    categoryRow->addWidget(m_category);
    categoryRow->addWidget(addCategory);

    // Étiquettes : une liste de cases à cocher
    m_tags = new QListWidget(this);
    m_tags->setMaximumHeight(96);
    const QList<Tag> tags = m_catalog.tags();
    for (const Tag& tag : tags) {
        auto* item = new QListWidgetItem(Utils::colorIcon(QColor(tag.color)), tag.name, m_tags);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(initial.tagIds.contains(tag.id) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, tag.id);
    }

    // Description facultative
    m_description = new QLineEdit(initial.description, this);
    m_description->setPlaceholderText(QStringLiteral("Détails (facultatif)"));

    // Formulaire : une ligne par champ
    auto* form = new QFormLayout();
    form->addRow(QStringLiteral("Type"), typeRow);
    form->addRow(QStringLiteral("Libellé"), m_name);
    form->addRow(QStringLiteral("Montant"), m_amount);
    form->addRow(QStringLiteral("Date"), m_date);
    form->addRow(QStringLiteral("Compte"), m_account);
    form->addRow(QStringLiteral("Catégorie"), categoryRow);
    if (m_tags->count() > 0) // on n'affiche les étiquettes que s'il en existe
        form->addRow(QStringLiteral("Étiquettes"), m_tags);
    form->addRow(QStringLiteral("Description"), m_description);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 16);
    layout->setSpacing(16);
    layout->addLayout(form);
    layout->addWidget(UiHelpers::buttonBox(this));

    reloadCategories(initial.categoryId); // première remplissage de la liste des catégories
    // Changer de compte recharge les catégories (celles de l'ancien compte n'existent pas dans le nouveau)
    connect(m_account, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { reloadCategories(0); });
    connect(addCategory, &QToolButton::clicked, this, &TransactionDialog::createCategory);
}

// Type actuellement choisi.
TransactionType TransactionDialog::currentType() const
{
    return m_income->isChecked() ? TransactionType::Income : TransactionType::Expense;
}

// Remplit la liste des catégories avec celles du compte choisi.
void TransactionDialog::reloadCategories(int selectedId)
{
    m_category->clear();
    const int accountId = m_account->currentData().toInt();
    const QList<Categorie> categories = m_catalog.categories(accountId);
    for (const Categorie& c : categories)
        m_category->addItem(Utils::colorIcon(QColor(c.color)), c.name, c.id);
    // On sélectionne la catégorie demandée si elle est dans la liste, sinon la première
    const int index = m_category->findData(selectedId);
    m_category->setCurrentIndex(index >= 0 ? index : 0);
}

// Crée une catégorie dans le compte choisi sans quitter la fenêtre.
void TransactionDialog::createCategory()
{
    const int accountId = m_account->currentData().toInt();
    if (accountId <= 0) {
        UiHelpers::warn(this, QStringLiteral("Choisissez d'abord un compte."));
        return;
    }
    // On passe en paramètre le seul compte choisi : la catégorie sera créée dedans
    Categorie blank;
    blank.accountId = accountId;
    AccountService accounts;
    CategoryDialog dialog(blank, { accounts.find(accountId) }, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const Categorie c = dialog.category();
    const QString error = m_catalog.createCategory(c);
    if (!error.isEmpty()) {
        UiHelpers::warn(this, error);
        return;
    }
    reloadCategories(0);
    const int index = m_category->findText(c.name); // on sélectionne la catégorie qu'on vient de créer
    if (index >= 0)
        m_category->setCurrentIndex(index);
}

// Opération saisie : on part de l'opération initiale pour garder son identifiant.
Operation TransactionDialog::transaction() const
{
    Operation t = m_initial;
    t.type = currentType();
    t.name = m_name->text().trimmed();
    t.amount = m_amount->value();
    t.date = m_date->date();
    t.accountId = m_account->currentData().toInt();
    t.categoryId = m_category->currentData().toInt(); // identifiant caché dans la liste
    t.description = m_description->text().trimmed();
    t.tagIds.clear();
    for (int i = 0; i < m_tags->count(); ++i) {
        const QListWidgetItem* item = m_tags->item(i);
        if (item->checkState() == Qt::Checked)
            t.tagIds.append(item->data(Qt::UserRole).toInt());
    }
    return t;
}

// Contrôles avant fermeture.
void TransactionDialog::accept()
{
    if (m_account->count() == 0) {
        UiHelpers::warn(this, QStringLiteral("Créez d'abord un compte dans la page « Comptes »."));
        return;
    }
    if (m_name->text().trimmed().isEmpty()) {
        UiHelpers::warn(this, QStringLiteral("Le nom de l'opération est obligatoire."));
        return;
    }
    if (m_category->count() == 0 || m_category->currentData().toInt() <= 0) {
        UiHelpers::warn(this, QStringLiteral("Choisissez une catégorie (le bouton + en crée une)."));
        return;
    }
    if (m_amount->value() <= 0) {
        UiHelpers::warn(this, QStringLiteral("Le montant doit être supérieur à zéro."));
        return;
    }
    QDialog::accept();
}
