// ============================================================================
//  TransactionRepository.cpp : requêtes SQL sur la table « operation ».
//  Toutes les requêtes passent par la table « compte » afin de ne renvoyer
//  que les opérations de l'utilisateur connecté (Session).
// ============================================================================
#include "database/TransactionRepository.h"

#include <QSqlQuery>
#include <QVariant>
#include "core/Session.h"
#include "core/Utils.h"
#include "database/DatabaseManager.h"

// Construit la partie « conditions » d'une requête à partir du filtre.
// Les valeurs sont renvoyées dans "values", dans le même ordre que les "?" (requête préparée).
static void buildWhere(const TransactionFilter& f, QStringList& conditions, QVariantList& values)
{
    // Condition de base : l'opération doit appartenir à un compte de l'utilisateur connecté
    conditions << QStringLiteral("c.id_utilisateur = ?");
    values << Session::instance().userId();
    if (!f.text.trimmed().isEmpty()) {
        // LIKE avec % : cherche le texte n'importe où dans le nom, la description, la catégorie ou le compte
        conditions << QStringLiteral("(o.nom_operation LIKE ? OR o.description LIKE ? OR g.nom LIKE ? OR c.nom LIKE ?)");
        const QString pattern = QLatin1Char('%') + f.text.trimmed() + QLatin1Char('%');
        values << pattern << pattern << pattern << pattern;
    }
    if (f.accountId > 0) {
        conditions << QStringLiteral("o.id_compte = ?");
        values << f.accountId;
    }
    if (f.categoryId > 0) {
        conditions << QStringLiteral("o.id_categorie = ?");
        values << f.categoryId;
    }
    if (f.tagId > 0) {
        // EXISTS : vrai si une ligne de liaison relie cette opération à l'étiquette choisie
        conditions << QStringLiteral("EXISTS (SELECT 1 FROM operation_etiquette x WHERE x.id_operation = o.id_operation AND x.id_etiquette = ?)");
        values << f.tagId;
    }
    if (f.typeFilter >= 0) {
        conditions << QStringLiteral("o.type = ?");
        values << f.typeFilter;
    }
    if (f.from.isValid()) {
        conditions << QStringLiteral("o.date_operation >= ?"); // les dates ISO se comparent comme du texte
        values << Utils::toDb(f.from);
    }
    if (f.to.isValid()) {
        conditions << QStringLiteral("o.date_operation <= ?");
        values << Utils::toDb(f.to);
    }
}

// Assemble les conditions avec « AND » derrière le mot WHERE.
static QString whereClause(const QStringList& conditions)
{
    return conditions.isEmpty() ? QString() : QStringLiteral(" WHERE ") + conditions.join(QStringLiteral(" AND "));
}

// Jointures communes à toutes les requêtes : opération + son compte + sa catégorie
static const char* kFromJoin =
    " FROM operation o JOIN compte c ON c.id_compte = o.id_compte "
    "JOIN categorie g ON g.id_categorie = o.id_categorie";

// Remplace les étiquettes d'une opération : on efface les anciennes liaisons puis on recrée les nouvelles.
bool TransactionRepository::saveTags(int transactionId, const QList<int>& tagIds)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM operation_etiquette WHERE id_operation = ?"));
    q.addBindValue(transactionId);
    if (!q.exec())
        return false;
    for (int tagId : tagIds) {
        // INSERT ... SELECT : on ne lie que les étiquettes qui appartiennent à l'utilisateur connecté
        q.prepare(QStringLiteral("INSERT OR IGNORE INTO operation_etiquette (id_operation, id_etiquette) "
                                 "SELECT ?, id_etiquette FROM etiquette WHERE id_etiquette = ? AND id_utilisateur = ?"));
        q.addBindValue(transactionId);
        q.addBindValue(tagId);
        q.addBindValue(Session::instance().userId());
        if (!q.exec())
            return false;
    }
    return true;
}

// Ajoute une opération et ses étiquettes. Renvoie son identifiant (0 = échec).
int TransactionRepository::add(const Operation& t)
{
    QSqlQuery q(DatabaseManager::instance().database());
    // INSERT ... SELECT : refuse silencieusement un compte qui n'est pas à l'utilisateur connecté
    q.prepare(QStringLiteral("INSERT INTO operation (id_compte, id_categorie, type, montant, date_operation, "
                             "nom_operation, description, id_recurrence) "
                             "SELECT id_compte, ?, ?, ?, ?, ?, ?, ? FROM compte WHERE id_compte = ? AND id_utilisateur = ?"));
    q.addBindValue(t.categoryId);
    q.addBindValue(static_cast<int>(t.type)); // 0 = dépense, 1 = revenu
    q.addBindValue(t.amount);
    q.addBindValue(Utils::toDb(t.date));
    q.addBindValue(t.name);
    q.addBindValue(t.description);
    // Sans règle récurrente on enregistre NULL (valeur vide de SQL)
    q.addBindValue(t.recurringId > 0 ? QVariant(t.recurringId) : QVariant(QVariant::Int));
    q.addBindValue(t.accountId);
    q.addBindValue(Session::instance().userId());
    if (!q.exec() || q.numRowsAffected() < 1)
        return 0;
    const int id = q.lastInsertId().toInt();
    saveTags(id, t.tagIds);
    return id;
}

// Modifie une opération existante.
bool TransactionRepository::update(const Operation& t)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("UPDATE operation SET id_compte = ?, id_categorie = ?, type = ?, montant = ?, "
                             "date_operation = ?, nom_operation = ?, description = ? "
                             "WHERE id_operation = ? AND id_compte IN (SELECT id_compte FROM compte WHERE id_utilisateur = ?)"));
    q.addBindValue(t.accountId);
    q.addBindValue(t.categoryId);
    q.addBindValue(static_cast<int>(t.type));
    q.addBindValue(t.amount);
    q.addBindValue(Utils::toDb(t.date));
    q.addBindValue(t.name);
    q.addBindValue(t.description);
    q.addBindValue(t.id);
    q.addBindValue(Session::instance().userId());
    if (!q.exec())
        return false;
    return saveTags(t.id, t.tagIds);
}

// Supprime une opération (ses liaisons d'étiquettes partent en cascade).
bool TransactionRepository::remove(int id)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM operation WHERE id_operation = ? "
                             "AND id_compte IN (SELECT id_compte FROM compte WHERE id_utilisateur = ?)"));
    q.addBindValue(id);
    q.addBindValue(Session::instance().userId());
    return q.exec();
}

// Requête de lecture complète d'une opération (avec noms du compte, de la catégorie et des étiquettes).
// Les 13 colonnes sont lues dans cet ordre par readOperation().
static const char* kSelectOperations =
    "SELECT o.id_operation, o.id_compte, o.id_categorie, o.montant, o.type, o.date_operation, o.nom_operation, "
    "COALESCE(o.description, ''), COALESCE(o.id_recurrence, 0), c.nom, g.nom, g.couleur, "
    // GROUP_CONCAT regroupe les noms d'étiquettes dans un seul texte séparé par « | »
    "(SELECT GROUP_CONCAT(e.nom, '|') FROM operation_etiquette oe JOIN etiquette e ON e.id_etiquette = oe.id_etiquette "
    " WHERE oe.id_operation = o.id_operation), "
    // et les identifiants d'étiquettes dans un texte séparé par des virgules
    "(SELECT GROUP_CONCAT(oe.id_etiquette, ',') FROM operation_etiquette oe WHERE oe.id_operation = o.id_operation)"
    " FROM operation o JOIN compte c ON c.id_compte = o.id_compte JOIN categorie g ON g.id_categorie = o.id_categorie";

// Construit une Operation à partir de la ligne courante de kSelectOperations.
static Operation readOperation(const QSqlQuery& q)
{
    Operation t;
    t.id = q.value(0).toInt();
    t.accountId = q.value(1).toInt();
    t.categoryId = q.value(2).toInt();
    t.amount = q.value(3).toLongLong();
    t.type = q.value(4).toInt() == 1 ? TransactionType::Income : TransactionType::Expense;
    t.date = Utils::fromDb(q.value(5).toString());
    t.name = q.value(6).toString();
    t.description = q.value(7).toString();
    t.recurringId = q.value(8).toInt();
    t.accountName = q.value(9).toString();
    t.categoryName = q.value(10).toString();
    t.categoryColor = q.value(11).toString();
    const QString names = q.value(12).toString();
    if (!names.isEmpty())
        t.tagNames = names.split(QLatin1Char('|'));
    const QString ids = q.value(13).toString();
    if (!ids.isEmpty()) {
        const QStringList parts = ids.split(QLatin1Char(','));
        for (const QString& p : parts)
            t.tagIds.append(p.toInt());
    }
    return t;
}

// Cherche une opération par son identifiant.
Operation TransactionRepository::find(int id) const
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QString::fromLatin1(kSelectOperations) + QStringLiteral(" WHERE o.id_operation = ? AND c.id_utilisateur = ?"));
    q.addBindValue(id);
    q.addBindValue(Session::instance().userId());
    if (q.exec() && q.next())
        return readOperation(q);
    return Operation(); // opération vide (id = 0) si introuvable
}

// Recherche les opérations correspondant au filtre, les plus récentes d'abord.
QList<Operation> TransactionRepository::search(const TransactionFilter& filter) const
{
    QStringList conditions;
    QVariantList values;
    buildWhere(filter, conditions, values);
    QString sql = QString::fromLatin1(kSelectOperations) + whereClause(conditions)
                  + QStringLiteral(" ORDER BY o.date_operation DESC, o.id_operation DESC");
    if (filter.limit > 0)
        sql += QStringLiteral(" LIMIT %1").arg(filter.limit); // nombre maximal de lignes
    QList<Operation> list;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(sql);
    for (const QVariant& v : values)
        q.addBindValue(v); // chaque valeur remplace un "?" dans l'ordre
    if (q.exec()) {
        while (q.next())
            list.append(readOperation(q));
    }
    return list;
}

// Calcule les totaux de revenus et de dépenses pour un filtre.
Totals TransactionRepository::totals(const TransactionFilter& filter) const
{
    QStringList conditions;
    QVariantList values;
    buildWhere(filter, conditions, values);
    Totals result;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("SELECT o.type, COALESCE(SUM(o.montant), 0)") + QString::fromLatin1(kFromJoin)
              + whereClause(conditions) + QStringLiteral(" GROUP BY o.type")); // une ligne par type
    for (const QVariant& v : values)
        q.addBindValue(v);
    if (q.exec()) {
        while (q.next()) {
            if (q.value(0).toInt() == 1)
                result.income = q.value(1).toLongLong();
            else
                result.expense = q.value(1).toLongLong();
        }
    }
    return result;
}

// Total des dépenses d'une période, éventuellement pour un seul compte et/ou une seule catégorie.
qint64 TransactionRepository::spent(int accountId, int categoryId, const QDate& from, const QDate& to) const
{
    QString sql = QStringLiteral("SELECT COALESCE(SUM(o.montant), 0)") + QString::fromLatin1(kFromJoin)
                  + QStringLiteral(" WHERE c.id_utilisateur = ? AND o.type = 0 AND o.date_operation >= ? AND o.date_operation <= ?");
    if (accountId > 0)
        sql += QStringLiteral(" AND o.id_compte = ?");
    if (categoryId > 0)
        sql += QStringLiteral(" AND o.id_categorie = ?");
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(sql);
    q.addBindValue(Session::instance().userId());
    q.addBindValue(Utils::toDb(from));
    q.addBindValue(Utils::toDb(to));
    if (accountId > 0)
        q.addBindValue(accountId);
    if (categoryId > 0)
        q.addBindValue(categoryId);
    if (q.exec() && q.next())
        return q.value(0).toLongLong();
    return 0;
}

// Totaux par catégorie pour un type d'opération (données du camembert).
// Les catégories de même nom (une par compte) sont regroupées en une seule part.
QList<ChartItem> TransactionRepository::totalsByCategory(TransactionType type, const QDate& from, const QDate& to) const
{
    QList<ChartItem> items;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("SELECT g.nom, MIN(g.couleur), SUM(o.montant)") + QString::fromLatin1(kFromJoin)
              + QStringLiteral(" WHERE c.id_utilisateur = ? AND o.type = ? AND o.date_operation >= ? AND o.date_operation <= ? "
                               "GROUP BY g.nom COLLATE NOCASE ORDER BY SUM(o.montant) DESC"));
    q.addBindValue(Session::instance().userId());
    q.addBindValue(static_cast<int>(type));
    q.addBindValue(Utils::toDb(from));
    q.addBindValue(Utils::toDb(to));
    if (q.exec()) {
        while (q.next()) {
            ChartItem item;
            item.label = q.value(0).toString();
            item.color = QColor(q.value(1).toString());
            item.value = q.value(2).toLongLong();
            items.append(item);
        }
    }
    return items;
}

// Totaux revenus / dépenses regroupés par mois (clé "AAAA-MM") : données du graphique en barres.
QMap<QString, Totals> TransactionRepository::totalsByMonth(const QDate& from, const QDate& to, int accountId) const
{
    QMap<QString, Totals> result;
    QSqlQuery q(DatabaseManager::instance().database());
    // substr(date, 1, 7) garde les 7 premiers caractères de "2026-11-23", soit "2026-11"
    q.prepare(QStringLiteral("SELECT substr(o.date_operation, 1, 7), o.type, SUM(o.montant)")
              + QString::fromLatin1(kFromJoin)
              + QStringLiteral(" WHERE c.id_utilisateur = ? AND o.date_operation >= ? AND o.date_operation <= ? ")
              + (accountId > 0 ? QStringLiteral(" AND o.id_compte = ? ") : QString()) // filtre facultatif par compte
              + QStringLiteral("GROUP BY substr(o.date_operation, 1, 7), o.type"));
    q.addBindValue(Session::instance().userId());
    q.addBindValue(Utils::toDb(from));
    q.addBindValue(Utils::toDb(to));
    if (accountId > 0)
        q.addBindValue(accountId);
    if (q.exec()) {
        while (q.next()) {
            Totals& totals = result[q.value(0).toString()]; // crée l'entrée du mois si elle n'existe pas
            if (q.value(1).toInt() == 1)
                totals.income = q.value(2).toLongLong();
            else
                totals.expense = q.value(2).toLongLong();
        }
    }
    return result;
}

// Variation nette (revenus - dépenses) de chaque jour : sert à tracer l'évolution du solde.
QMap<QDate, qint64> TransactionRepository::netByDay(const QDate& from, const QDate& to) const
{
    QMap<QDate, qint64> result;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("SELECT o.date_operation, SUM(CASE WHEN o.type = 1 THEN o.montant ELSE -o.montant END)")
              + QString::fromLatin1(kFromJoin)
              + QStringLiteral(" WHERE c.id_utilisateur = ? AND o.date_operation >= ? AND o.date_operation <= ? "
                               "GROUP BY o.date_operation ORDER BY o.date_operation"));
    q.addBindValue(Session::instance().userId());
    q.addBindValue(Utils::toDb(from));
    q.addBindValue(Utils::toDb(to));
    if (q.exec()) {
        while (q.next())
            result.insert(Utils::fromDb(q.value(0).toString()), q.value(1).toLongLong());
    }
    return result;
}
