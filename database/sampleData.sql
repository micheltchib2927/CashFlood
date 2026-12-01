INSERT INTO utilisateur (nom_utilisateur, mot_de_passe, repas_prefere, budget_mensuel,
derniere_cloture)
VALUES ('demo', 'HASH_A_GENERER_PAR_LE_CODE', 'HASH_A_GENERER_PAR_LE_CODE', 300000, '2026-11-26');

INSERT INTO compte (utilisateur_id, nom, couleur, budget_mensuel, position)
VALUES
(1, 'Mobile Money', '#E8A53B', 150000, 1),
(1, 'Épargne', '#5BB3D6', 85000, 2),
(1, 'Portefeuille', '#B79AF0', 65000, 3);

INSERT INTO categorie (compte_id, nom, couleur, plafond, seuil_alerte,
consommation_mensuelle, consommation_trimestrielle,
consommation_semestrielle, consommation_annuelle)
VALUES
(1, 'Factures', '#7B4FCF', 80000, 80, 43000, 73000, 73000, 73000),
(1, 'Alimentation', '#B83A32', 50000, 80, 18500, 40500, 40500, 40500),
(1, 'Autres', '#6B7280', 20000, 80, 5000, 5000, 5000, 5000),
(3, 'Alimentation', '#B83A32', 30000, 80, 11700, 23700, 23700, 23700),
(3, 'Transport', '#E8A53B', 20000, 80, 18000, 18000, 18000, 18000),
(3, 'Loisirs', '#4B5BD6', 15000, 80, 6000, 6000, 6000, 6000),
(2, 'Épargne', '#2E8BB5', 85000, 80, 20000, 20000, 20000, 20000);

INSERT INTO operation (compte_id, categorie_id, type, montant, date_operation, nom_operation)
VALUES
(1, 2, 'depense', 18500, '2026-11-24', 'Marché Dantokpa'),
(2, 7, 'depense', 20000, '2026-11-23', 'Épargne fonds d''urgence'),
(3, 5, 'depense', 2500, '2026-11-21', 'Zémidjan'),
(3, 5, 'depense', 12000, '2026-11-20', 'Trajet Porto-Novo'),
(1, 1, 'depense', 15000, '2026-11-19', 'Facture internet'),
(3, 6, 'depense', 6000, '2026-11-18', 'Cinéma'),
(1, 1, 'depense', 28000, '2026-11-16', 'Électricité SBEE'),
(3, 4, 'depense', 9500, '2026-11-14', 'Restaurant'),
(1, 3, 'depense', 5000, '2026-11-12', 'Recharge crédit'),
(3, 5, 'depense', 3500, '2026-11-10', 'Taxi'),
(3, 4, 'depense', 2200, '2026-11-08', 'Pain & lait'),
(1, 2, 'depense', 22000, '2026-10-05', 'Marché octobre'),
(1, 1, 'depense', 30000, '2026-10-15', 'Facture électricité octobre'),
(3, 4, 'depense', 12000, '2026-10-20', 'Courses octobre'),
(1, 3, 'revenu', 20000, '2026-10-30', 'Remboursement ami');

INSERT INTO objectif (utilisateur_id, nom, montant_cible, echeance, montant_cotise)
VALUES
(1, 'Fonds d''urgence', 500000, '2027-03-31', 340000),
(1, 'Voyage à Ouidah', 200000, '2027-06-30', 70000),
(1, 'Nouvel ordinateur', 350000, NULL, 315000);
