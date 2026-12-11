CREATE TABLE utilisateur (
    id INTEGER PRIMARY KEY,
    nom_utilisateur TEXT NOT NULL UNIQUE,
    mot_de_passe TEXT NOT NULL,
    repas_prefere TEXT NOT NULL,
    budget_mensuel INTEGER NOT NULL CHECK (budget_mensuel > 0),
    derniere_cloture TEXT NOT NULL
);

CREATE TABLE compte (
    id INTEGER PRIMARY KEY,
    utilisateur_id INTEGER NOT NULL REFERENCES utilisateur(id) ON DELETE CASCADE,
    nom TEXT NOT NULL,
    couleur TEXT NOT NULL DEFAULT '#888888',
    budget_mensuel INTEGER NOT NULL CHECK (budget_mensuel > 0),
    position INTEGER NOT NULL,
    UNIQUE (utilisateur_id, nom)
);

CREATE TABLE categorie (
    id INTEGER PRIMARY KEY,
    compte_id INTEGER NOT NULL REFERENCES compte(id) ON DELETE CASCADE,
    nom TEXT NOT NULL,
    couleur TEXT NOT NULL DEFAULT '#888888',
    plafond INTEGER NOT NULL CHECK (plafond > 0),
    seuil_alerte INTEGER NOT NULL DEFAULT 80 CHECK (seuil_alerte BETWEEN 1 AND 100),
    consommation_mensuelle INTEGER NOT NULL DEFAULT 0 CHECK (consommation_mensuelle >= 0),
    consommation_trimestrielle INTEGER NOT NULL DEFAULT 0 CHECK (consommation_trimestrielle >= 0),
    consommation_semestrielle INTEGER NOT NULL DEFAULT 0 CHECK (consommation_semestrielle >= 0),
    consommation_annuelle INTEGER NOT NULL DEFAULT 0 CHECK (consommation_annuelle >= 0),
    UNIQUE (compte_id, nom)
);

CREATE TABLE operation (
    id INTEGER PRIMARY KEY,
    compte_id INTEGER NOT NULL REFERENCES compte(id) ON DELETE CASCADE,
    categorie_id INTEGER NOT NULL REFERENCES categorie(id) ON DELETE CASCADE,
    type TEXT NOT NULL CHECK (type IN ('revenu','depense')),
    montant INTEGER NOT NULL CHECK (montant > 0),
    date_operation TEXT NOT NULL,
    nom_operation TEXT NOT NULL,
    description TEXT
);

CREATE TABLE objectif (
    id INTEGER PRIMARY KEY,
    utilisateur_id INTEGER NOT NULL REFERENCES utilisateur(id) ON DELETE CASCADE,
    nom TEXT NOT NULL,
    montant_cible INTEGER NOT NULL CHECK (montant_cible > 0),
    echeance TEXT,
    montant_cotise INTEGER NOT NULL DEFAULT 0 CHECK (montant_cotise >= 0)
);

CREATE INDEX idx_operation_compte_date ON operation(compte_id, date_operation);
CREATE INDEX idx_operation_categorie ON operation(categorie_id);
CREATE INDEX idx_categorie_compte ON categorie(compte_id);

CREATE TRIGGER operation_meme_compte_ajout BEFORE INSERT ON operation
WHEN (SELECT compte_id FROM categorie WHERE id = NEW.categorie_id) <> NEW.compte_id
BEGIN SELECT RAISE(ABORT, 'La catégorie n''appartient pas à ce compte'); END;

CREATE TRIGGER operation_meme_compte_modif BEFORE UPDATE ON operation
WHEN (SELECT compte_id FROM categorie WHERE id = NEW.categorie_id) <> NEW.compte_id
BEGIN SELECT RAISE(ABORT, 'La catégorie n''appartient pas à ce compte'); END;
