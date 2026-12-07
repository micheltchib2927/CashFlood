// ============================================================================
//  OperationService.h : toute la logique d'une transaction (ajout, modification, suppression).
//  Contrat 5.3 de la fiche Membre 4.  Les pages n'écrivent JAMAIS en base directement :
//  elles passent par ce service, qui contrôle, ouvre UNE transaction SQL (R12) et met à jour
//  les 4 compteurs de la catégorie avant de valider.
// ============================================================================
#pragma once

#include <QDate>     // date de l'opération
#include <QMap>      // dictionnaire champ -> message d'erreur
#include <QString>   // texte

// Données saisies dans le formulaire (voir le contrat de la fiche).
struct DonneesOperation
{
    int     id = 0;                 // 0 = nouvelle opération ; sinon identifiant de l'opération à modifier
    int     compteId = 0;           // compte choisi
    int     categorieId = 0;        // catégorie choisie (doit appartenir au compte)
    QString type;                   // « depense » ou « revenu » (sans accent)
    int     montant = 0;            // entier en FCFA, strictement positif (R2)
    QDate   date;                   // date de l'opération
    QString libelle;                // nom de l'opération (obligatoire, 60 caractères maximum)
    QString description;            // texte libre (facultatif)
};

class OperationService
{
public:
    // Longueur maximale du libellé (cahier 4.8).
    static const int LIBELLE_MAX = 60;

    // Ajoute une opération. Renvoie un dictionnaire « champ -> message ».
    // Dictionnaire VIDE = succès. Clés possibles : date, libelle, compte, categorie, type, montant, general.
    static QMap<QString, QString> ajouter(const DonneesOperation& d);

    // Modifie une opération existante (d.id > 0). Même format de réponse.
    static QMap<QString, QString> modifier(const DonneesOperation& d);

    // Supprime une opération. Renvoie un texte vide si tout va bien, sinon le message d'erreur.
    // (La demande de confirmation, règle R10, est faite par la page avant d'appeler cette fonction.)
    static QString supprimer(int operationId);

    // Contrôles du formulaire (cahier 4.8). « operationIdExclue » = l'opération en cours de
    // modification (0 pour un ajout) : elle est retirée du calcul du reste du mois (règle R3).
    static QMap<QString, QString> valider(const DonneesOperation& d, int operationIdExclue);
};
