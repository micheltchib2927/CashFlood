// TransactionService : la logique métier des transactions (revenus et dépenses).
// Il vérifie les données (compte, montant, date), appelle le dépôt m_repo pour lire ou écrire
// dans la base, et prévient toute l'application avec le DataBus après chaque changement.
// Il propose aussi la recherche filtrée et le calcul des totaux.
#include "services/TransactionService.h"

// DataBus : permet d'annoncer que les données ont changé
#include "core/DataBus.h"
#include "core/Utils.h"

// Contrôle une transaction ; renvoie un message d'erreur ou un QString vide.
// "const" à la fin : la fonction ne modifie pas le service ; "const Operation&" : pas de copie.
QString TransactionService::validate(const Operation& t) const
{
    // Un identifiant de compte à 0 (ou négatif) signifie qu'aucun compte n'est choisi
    if (t.accountId <= 0)
        return QStringLiteral("Veuillez choisir un compte.");
    // Le nom de l'opération (nom_operation) est obligatoire
    if (t.name.trimmed().isEmpty())
        return QStringLiteral("Le libellé est obligatoire.");
    if (t.name.trimmed().size() > 60)
        return QStringLiteral("Le libellé est trop long (60 caractères maximum).");
    // La catégorie est obligatoire et doit appartenir au même compte que l'opération
    if (t.categoryId <= 0)
        return QStringLiteral("Veuillez choisir une catégorie.");
    if (m_categories.find(t.categoryId).accountId != t.accountId)
        return QStringLiteral("Cette catégorie n'appartient pas au compte choisi.");
    // Le montant est toujours positif ; le type (revenu/dépense) donne le sens
    if (t.amount <= 0)
        return QStringLiteral("Le montant doit être supérieur à zéro.");
    // isValid() est faux pour une date impossible, par exemple le 31 février
    if (!t.date.isValid())
        return QStringLiteral("La date est invalide.");
    // R3 : une dépense ne peut pas dépasser le budget restant du mois (de la date de l'opération) du compte.
    // En modification, l'opération elle-même n'est pas comptée (t.id).
    if (t.type == TransactionType::Expense) {
        const qint64 remaining = m_budgets.monthRemaining(t.accountId, t.date, t.id);
        if (t.amount > remaining)
            return QStringLiteral("Dépense refusée : elle dépasse le budget restant du mois de ce compte (%1).")
                .arg(Utils::formatMoney(remaining > 0 ? remaining : 0));
    }
    return QString(); // aucune erreur
}

// Enregistre une nouvelle transaction
QString TransactionService::create(const Operation& t)
{
    // On valide d'abord les données
    const QString error = validate(t);
    if (!error.isEmpty())
        return error;
    // add() renvoie 0 si l'insertion a échoué
    if (m_repo.add(t) == 0)
        return QStringLiteral("Impossible d'enregistrer la transaction.");
    DataBus::instance().notifyDataChanged(); // toutes les pages se mettent à jour
    return QString();
}

// Modifie une transaction existante
QString TransactionService::edit(const Operation& t)
{
    // Même validation que pour la création
    const QString error = validate(t);
    if (!error.isEmpty())
        return error;
    // false = la mise à jour SQL a échoué
    if (!m_repo.update(t))
        return QStringLiteral("Impossible de modifier la transaction.");
    // On prévient les écrans
    DataBus::instance().notifyDataChanged();
    return QString();
}

// Supprime la transaction d'identifiant id
QString TransactionService::remove(int id)
{
    // false = la suppression a échoué
    if (!m_repo.remove(id))
        return QStringLiteral("Impossible de supprimer la transaction.");
    // Les soldes et les listes doivent être recalculés
    DataBus::instance().notifyDataChanged();
    return QString();
}

// Change uniquement la catégorie d'une transaction (pratique pour un classement rapide)
QString TransactionService::setCategory(int id, int categoryId)
{
    Operation t = m_repo.find(id); // on relit la transaction existante
    // find() renvoie une transaction vide (id à 0) quand elle n'existe pas
    if (t.id == 0)
        return QStringLiteral("Opération introuvable.");
    t.categoryId = categoryId;       // on change seulement la catégorie
    // La catégorie doit appartenir au compte de l'opération
    if (m_categories.find(categoryId).accountId != t.accountId)
        return QStringLiteral("Cette catégorie n'appartient pas au compte de l'opération.");
    // Le montant ne change pas : inutile de refaire le contrôle du budget (R3), on enregistre directement
    if (!m_repo.update(t))
        return QStringLiteral("Impossible de modifier l'opération.");
    DataBus::instance().notifyDataChanged();
    return QString();
}

// Lecture d'une transaction : simple relais vers le dépôt
Operation TransactionService::find(int id) const
{
    return m_repo.find(id);
}

// Recherche les transactions qui respectent un filtre (dates, compte, catégorie, texte...)
QList<Operation> TransactionService::search(const TransactionFilter& filter) const
{
    return m_repo.search(filter);
}

// Calcule les totaux (revenus, dépenses) des transactions qui respectent le filtre
Totals TransactionService::totals(const TransactionFilter& filter) const
{
    return m_repo.totals(filter);
}
