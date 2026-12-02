// TransactionTableModel.cpp : modèle de données du tableau des transactions.
// Un "modèle" Qt fournit les données à une vue (QTableView) sans s'occuper de l'affichage.
// Ici, chaque ligne est une transaction et chaque colonne un champ (date, compte, montant...).
// Le modèle décide aussi des couleurs, des icônes, de l'alignement et du tri.
#include "models/TransactionTableModel.h"

// QBrush et QColor : pinceau et couleur, utilisés pour colorer le texte des montants.
#include <QBrush>
#include <QColor>
// QLocale : sert à formater les dates en français.
#include <QLocale>
#include "core/Utils.h"
#include "ui/widgets/FinNote.h" // couleurs FinNote des montants

// Constructeur : QAbstractTableModel est la classe de base Qt pour les modèles en forme de tableau.
TransactionTableModel::TransactionTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

// Remplace toutes les données du modèle par une nouvelle liste de transactions.
void TransactionTableModel::setTransactions(const QList<Operation>& transactions)
{
    beginResetModel();              // prévient les vues : "tout va changer"
    // On remplace la liste interne (copie de la liste reçue).
    m_transactions = transactions;
    endResetModel();                // les vues se redessinent
}

// Renvoie la transaction d'une ligne donnée (pour que la page sache laquelle est sélectionnée).
const Operation& TransactionTableModel::transactionAt(int row) const
{
    // "static" : cette transaction vide est créée une seule fois et reste en mémoire,
    // ce qui permet de renvoyer une référence sans risque.
    static const Operation empty; // valeur renvoyée si la ligne n'existe pas
    // Si la ligne est valide, on renvoie la vraie transaction, sinon la transaction vide.
    return (row >= 0 && row < m_transactions.size()) ? m_transactions.at(row) : empty;
}

// Nombre de lignes du tableau. Qt appelle cette fonction pour savoir combien de lignes afficher.
int TransactionTableModel::rowCount(const QModelIndex& parent) const
{
    // Un QModelIndex désigne une cellule. Un "parent" valide signifierait un tableau imbriqué
    // (comme un arbre) ; un tableau simple n'en a pas, donc on renvoie 0 dans ce cas.
    return parent.isValid() ? 0 : m_transactions.size(); // une ligne par transaction
}

// Nombre de colonnes (ColumnCount est la dernière valeur de l'énumération des colonnes).
int TransactionTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

// Fonction centrale : pour une cellule (index) et un rôle, renvoie la donnée à utiliser.
// Un "rôle" indique l'usage de la donnée : texte affiché, couleur, icône, alignement, valeur de tri...
// Qt appelle data() plusieurs fois par cellule, une fois pour chaque rôle.
QVariant TransactionTableModel::data(const QModelIndex& index, int role) const
{
    // Si la cellule n'existe pas, on renvoie un QVariant vide (QVariant peut contenir n'importe quel type).
    if (!index.isValid() || index.row() >= m_transactions.size())
        return QVariant();
    // La transaction de la ligne demandée.
    const Operation& t = m_transactions.at(index.row());
    // Montant signé : négatif pour une dépense, positif pour un revenu
    const qint64 signedAmount = t.type == TransactionType::Expense ? -t.amount : t.amount;

    // IdRole est un rôle personnalisé : il permet de récupérer l'identifiant de la transaction.
    if (role == IdRole)
        return t.id;

    if (role == SortRole) { // valeur utilisée par le tri des colonnes
        // On renvoie une valeur adaptée au tri : les textes en minuscules pour un tri insensible à la casse,
        // les vraies dates et les nombres pour un tri chronologique ou numérique correct.
        switch (index.column()) {
        case ColDate:        return t.date;
        case ColAccount:     return t.accountName.toLower();
        case ColCategory:    return t.categoryName.toLower();
        case ColDescription: return t.name.toLower();
        // join assemble la liste des étiquettes en un seul texte séparé par des virgules.
        case ColTags:        return t.tagNames.join(QLatin1Char(',')).toLower();
        case ColAmount:      return signedAmount;
        }
    }

    // Qt::DisplayRole est le rôle standard : le texte affiché dans la cellule.
    if (role == Qt::DisplayRole) { // texte affiché
        switch (index.column()) {
        // La date au format français jour/mois/année.
        case ColDate:        return QLocale(QLocale::French).toString(t.date, QStringLiteral("dd/MM/yyyy"));
        case ColAccount:     return t.accountName;
        // Si la catégorie est vide, on affiche un texte par défaut.
        case ColCategory:    return t.categoryName.isEmpty() ? QStringLiteral("Sans catégorie") : t.categoryName;
        case ColDescription: return t.name;
        // Les étiquettes sont séparées par une virgule et un espace.
        case ColTags:        return t.tagNames.join(QStringLiteral(", "));
        case ColAmount:
            // Un "+" devant les revenus pour les distinguer d'un coup d'œil
            // Les dépenses ont déjà un "-" grâce au montant négatif.
            return (signedAmount > 0 ? QStringLiteral("+") : QString()) + Utils::formatMoney(signedAmount);
        }
    }

    // Qt::DecorationRole : l'icône affichée à gauche du texte, uniquement pour la colonne catégorie.
    if (role == Qt::DecorationRole && index.column() == ColCategory && !t.categoryColor.isEmpty())
        return Utils::colorIcon(QColor(t.categoryColor)); // pastille de la couleur de la catégorie

    // Qt::ForegroundRole : la couleur du texte. On colore seulement la colonne du montant.
    if (role == Qt::ForegroundRole && index.column() == ColAmount) // vert pour un revenu, rouge pour une dépense
        // Les codes "#RRGGBB" sont des couleurs en hexadécimal ; QBrush enveloppe la couleur pour Qt.
        return QBrush(t.type == TransactionType::Income ? FinNote::income() : FinNote::danger());

    // Qt::TextAlignmentRole : l'alignement du texte dans la cellule.
    if (role == Qt::TextAlignmentRole && index.column() == ColAmount)
        // L'opérateur | combine deux options : à droite et centré verticalement.
        return int(Qt::AlignRight | Qt::AlignVCenter); // montants alignés à droite

    // Pour tous les autres rôles, on ne fournit rien : la vue utilisera sa valeur par défaut.
    return QVariant();
}

// Renvoie les titres des colonnes (l'en-tête du tableau).
QVariant TransactionTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    // On ne s'occupe que de l'en-tête horizontal (les titres) et seulement de son texte.
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QVariant();
    // "section" est le numéro de la colonne.
    switch (section) {
    case ColDate:        return QStringLiteral("Date");
    case ColAccount:     return QStringLiteral("Compte");
    case ColCategory:    return QStringLiteral("Catégorie");
    case ColDescription: return QStringLiteral("Opération");
    case ColTags:        return QStringLiteral("Étiquettes");
    case ColAmount:      return QStringLiteral("Montant");
    }
    return QVariant();
}
