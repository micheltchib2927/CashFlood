// ============================================================================
//  CompteurService.h : mise à jour des 4 compteurs de consommation d'une catégorie
//  (mensuel, trimestriel, semestriel, annuel).  Règle R18 de la fiche Membre 4, contrat 5.2.
//  Ce service ne s'occupe QUE des compteurs.  Il ne commence ni ne termine jamais de
//  transaction SQL : c'est OperationService (l'appelant) qui ouvre et ferme la transaction (R12).
// ============================================================================
#pragma once

#include <QDate>             // QDate : une date calendaire
#include "models/Operation.h" // struct Operation du Membre 1 (champs : id, compteId, categorieId, type, montant, dateOperation...)

class CompteurService
{
public:
    // Ajoute « delta » (positif ou négatif) aux compteurs de la catégorie dont la période en cours
    // contient la date de l'opération. À appeler DANS une transaction déjà ouverte.
    // Renvoie false si la catégorie est introuvable, si un compteur deviendrait négatif,
    // ou si l'écriture en base échoue (l'appelant doit alors annuler la transaction).
    static bool appliquerDelta(int categorieId, const QDate& dateOperation, int delta,
                               const QDate& aujourdhui = QDate::currentDate());

    // Après l'ajout d'une opération : delta = +montant (uniquement si c'est une dépense).
    static bool apresAjout(const Operation& op);

    // Après la suppression d'une opération : delta = -montant (uniquement si c'est une dépense).
    static bool apresSuppression(const Operation& op);

    // Après la modification : retrait de l'ancienne valeur (dans l'ancienne catégorie),
    // puis ajout de la nouvelle valeur (dans la nouvelle catégorie, qui peut être la même).
    static bool apresModification(const Operation& ancienne, const Operation& nouvelle);
};
