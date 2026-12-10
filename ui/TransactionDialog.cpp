// ============================================================================
//  TransactionDialog.cpp : voir TransactionDialog.h
// ============================================================================
#include "ui/TransactionDialog.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <QVariant>
#include <QVBoxLayout>
#include "core/format.h"
#include "core/session.h"
#include "models/categories.h"
#include "models/compte.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "services/budgetservice.h"
#include "core/periode.h"

namespace {

// Petite pastille ronde de la couleur d'une catégorie (la couleur est une donnée de la base).
QIcon pastille(const QString& couleur)
{
    QPixmap image(12, 12);
    image.fill(Qt::transparent);                       // fond transparent
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(couleur));                       // couleur issue de la base
    p.drawEllipse(0, 0, 11, 11);
    return QIcon(image);
}

} // namespace (fonctions privées à ce fichier)

TransactionDialog::TransactionDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Nouvelle transaction"));
    construire();
    chargerComptes();
    // Compte actif présélectionné (0 = « Tous les comptes » : on garde alors le premier compte).
    const int actif = Session::instance().compteActifId();
    if (actif > 0) {
        const int position = m_compte->findData(actif);
        if (position >= 0)
            m_compte->setCurrentIndex(position);
    }
    remplirCategories();
    majApercu();
}

TransactionDialog::TransactionDialog(const Operation& aModifier, QWidget* parent)
    : QDialog(parent), m_id(aModifier.id)
{
    setWindowTitle(QStringLiteral("Modifier la transaction"));
    construire();
    chargerComptes();
    prereplir(aModifier);
    majApercu();
}

void TransactionDialog::construire()
{
    setObjectName(QStringLiteral("dialogueTransaction"));
    setMinimumWidth(460);
    setModal(true);   // bloque la fenêtre principale tant que le formulaire est ouvert

    QVBoxLayout* colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(24, 20, 24, 20);
    colonne->setSpacing(6);

    // --- Type : deux boutons radio (un seul peut être coché) ---
    m_depense = new QRadioButton(QStringLiteral("Dépense"), this);
    m_revenu = new QRadioButton(QStringLiteral("Revenu"), this);
    m_depense->setChecked(true);   // la plupart des saisies sont des dépenses
    QWidget* ligneType = new QWidget(this);
    QHBoxLayout* disposeType = new QHBoxLayout(ligneType);
    disposeType->setContentsMargins(0, 0, 0, 0);
    disposeType->addWidget(m_depense);
    disposeType->addWidget(m_revenu);
    disposeType->addStretch();
    ajouterChamp(colonne, QStringLiteral("Type"), ligneType, QStringLiteral("type"));

    // --- Date : aujourd'hui par défaut, calendrier déroulant ---
    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    // Dates autorisées : du premier jour de la période en cours (barre du haut) à aujourd'hui
    int nbMoisPeriode = Session::instance().periodeMois();
    if (nbMoisPeriode <= 0)
        nbMoisPeriode = 1;
    m_date->setDateRange(Periode::debut(nbMoisPeriode), QDate::currentDate());
    ajouterChamp(colonne, QStringLiteral("Date"), m_date, QStringLiteral("date"));

    // --- Libellé : 60 caractères maximum (cahier 4.8) ---
    m_libelle = new QLineEdit(this);
    m_libelle->setMaxLength(OperationService::LIBELLE_MAX);
    m_libelle->setPlaceholderText(QStringLiteral("Ex. Marché Dantokpa"));
    ajouterChamp(colonne, QStringLiteral("Libellé"), m_libelle, QStringLiteral("libelle"));

    // --- Compte et catégorie (la liste des catégories dépend du compte) ---
    m_compte = new QComboBox(this);
    ajouterChamp(colonne, QStringLiteral("Compte"), m_compte, QStringLiteral("compte"));
    m_categorie = new QComboBox(this);
    ajouterChamp(colonne, QStringLiteral("Catégorie"), m_categorie, QStringLiteral("categorie"));

    // --- Montant : entier en FCFA ; le QSpinBox interdit déjà les lettres et les décimales (R2) ---
    m_montant = new QSpinBox(this);
    m_montant->setRange(0, 999999999);
    m_montant->setSingleStep(500);
    m_montant->setSuffix(QStringLiteral(" FCFA"));
    m_montant->setGroupSeparatorShown(true);   // 150 000 au lieu de 150000
    ajouterChamp(colonne, QStringLiteral("Montant"), m_montant, QStringLiteral("montant"));

    // --- Aperçu du reste du compte après enregistrement ---
    m_apercu = new QLabel(this);
    m_apercu->setObjectName(QStringLiteral("apercuReste"));
    colonne->addWidget(m_apercu);

    // --- Description facultative ---
    m_description = new QPlainTextEdit(this);
    m_description->setFixedHeight(64);
    m_description->setPlaceholderText(QStringLiteral("Facultatif"));
    ajouterChamp(colonne, QStringLiteral("Description"), m_description, QStringLiteral("description"));

    // --- Erreur générale (ex. échec de l'enregistrement) ---
    m_erreurGenerale = new QLabel(this);
    m_erreurGenerale->setObjectName(QStringLiteral("erreurChamp"));
    m_erreurGenerale->setWordWrap(true);
    m_erreurGenerale->hide();
    colonne->addWidget(m_erreurGenerale);

    // --- Boutons ---
    QPushButton* annuler = new QPushButton(QStringLiteral("Annuler"), this);
    QPushButton* valider = new QPushButton(QStringLiteral("Enregistrer"), this);
    valider->setProperty("principal", true);   // bouton mis en avant par style.qss
    valider->setDefault(true);                 // la touche Entrée le déclenche
    QHBoxLayout* boutons = new QHBoxLayout();
    boutons->addStretch();
    boutons->addWidget(annuler);
    boutons->addWidget(valider);
    colonne->addSpacing(8);
    colonne->addLayout(boutons);

    // --- Connexions : quand un champ change, l'aperçu se met à jour ---
    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(valider, &QPushButton::clicked, this, &TransactionDialog::enregistrer);
    connect(m_compte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        remplirCategories();   // un autre compte = d'autres catégories
        majApercu();
    });
    connect(m_date, &QDateEdit::dateChanged, this, [this](const QDate&) { majApercu(); });
    connect(m_montant, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { majApercu(); });
    connect(m_depense, &QRadioButton::toggled, this, [this](bool) { majApercu(); });
}

void TransactionDialog::ajouterChamp(QVBoxLayout* colonne, const QString& titre, QWidget* champ, const QString& cle)
{
    QLabel* etiquette = new QLabel(titre, this);        // titre du champ
    etiquette->setObjectName(QStringLiteral("etiquetteChamp"));
    QLabel* erreur = new QLabel(this);                  // message d'erreur, masqué tant qu'il est vide
    erreur->setObjectName(QStringLiteral("erreurChamp"));
    erreur->setWordWrap(true);
    erreur->hide();
    m_erreurs.insert(cle, erreur);                      // retrouvé plus tard grâce à la clé du champ
    colonne->addWidget(etiquette);
    colonne->addWidget(champ);
    colonne->addWidget(erreur);
}

void TransactionDialog::chargerComptes()
{
    // Les comptes de l'utilisateur connecté, triés par position (R13 : le dépôt filtre par utilisateur).
    const QList<Compte> comptes = CompteRepository().liste(Session::instance().utilisateurId());
    const QSignalBlocker bloque(m_compte);   // évite de déclencher remplirCategories() pendant le remplissage
    m_compte->clear();
    for (const Compte& c : comptes)
        m_compte->addItem(c.nom, c.id);      // texte affiché + identifiant caché
}

void TransactionDialog::remplirCategories()
{
    const int compteId = m_compte->currentData().toInt();
    const int categorieAvant = m_categorie->currentData().toInt();   // pour garder le choix si possible
    m_categorie->clear();
    const QList<Categorie> categories = CategorieRepository().listeParCompte(compteId);
    for (const Categorie& cat : categories)
        m_categorie->addItem(pastille(cat.couleur), cat.nom, cat.id);
    const int position = m_categorie->findData(categorieAvant);
    if (position >= 0)
        m_categorie->setCurrentIndex(position);
}

void TransactionDialog::prereplir(const Operation& op)
{
    // Le compte d'abord (cela recharge les catégories), puis la catégorie.
    const int positionCompte = m_compte->findData(op.compteId);
    if (positionCompte >= 0)
        m_compte->setCurrentIndex(positionCompte);
    remplirCategories();
    const int positionCategorie = m_categorie->findData(op.categorieId);
    if (positionCategorie >= 0)
        m_categorie->setCurrentIndex(positionCategorie);

    (op.type == QLatin1String("revenu") ? m_revenu : m_depense)->setChecked(true);
    // Une ancienne opération reste modifiable : on élargit la plage jusqu'à sa date,
    // sinon Qt changerait sa date en silence.
    if (op.dateOperation < m_date->minimumDate())
        m_date->setMinimumDate(op.dateOperation);
    if (op.dateOperation > m_date->maximumDate())
        m_date->setMaximumDate(op.dateOperation);
    m_date->setDate(op.dateOperation);
    m_libelle->setText(op.nomOperation);
    m_montant->setValue(op.montant);
    m_description->setPlainText(op.description);
}

DonneesOperation TransactionDialog::lireFormulaire() const
{
    DonneesOperation d;
    d.id = m_id;
    d.compteId = m_compte->currentData().toInt();
    d.categorieId = m_categorie->currentData().toInt();   // 0 si la liste est vide
    d.type = m_revenu->isChecked() ? QStringLiteral("revenu") : QStringLiteral("depense");
    d.montant = m_montant->value();
    d.date = m_date->date();
    d.libelle = m_libelle->text();
    d.description = m_description->toPlainText();
    return d;
}

void TransactionDialog::majApercu()
{
    const int compteId = m_compte->currentData().toInt();
    if (compteId <= 0) {                 // aucun compte : rien à calculer
        m_apercu->clear();
        return;
    }
    // Reste du mois du compte à la date saisie ; en modification, on exclut l'opération elle-même.
    const int restant = BudgetService::restantDuMois(compteId, m_date->date(), m_id);
    // Dépense : le reste diminue du montant saisi ; revenu : il augmente.
    const int apres = m_revenu->isChecked() ? restant + m_montant->value() : restant - m_montant->value();
    m_apercu->setText(QStringLiteral("Après enregistrement : reste du compte %1 : %2")
                          .arg(m_compte->currentText(), Format::montant(apres)));
    // Propriété « alerte » lue par style.qss quand le reste devient négatif (dépense refusée).
    m_apercu->setProperty("alerte", apres < 0);
    m_apercu->style()->unpolish(m_apercu);
    m_apercu->style()->polish(m_apercu);
}

void TransactionDialog::effacerErreurs()
{
    for (QLabel* zone : m_erreurs)
        zone->hide();
    m_erreurGenerale->hide();
}

void TransactionDialog::afficherErreurs(const QMap<QString, QString>& erreurs)
{
    for (auto it = erreurs.constBegin(); it != erreurs.constEnd(); ++it) {
        QLabel* zone = m_erreurs.value(it.key(), nullptr);   // la zone du champ concerné
        if (zone == nullptr)
            zone = m_erreurGenerale;                          // clé inconnue (ex. « general ») : message général
        zone->setText(it.value());
        zone->show();
    }
}

void TransactionDialog::enregistrer()
{
    effacerErreurs();   // on repart d'un formulaire sans message
    const DonneesOperation d = lireFormulaire();
    // Le service contrôle, enregistre en UNE transaction et met à jour les compteurs.
    const QMap<QString, QString> erreurs = (m_id == 0) ? OperationService::ajouter(d)
                                                       : OperationService::modifier(d);
    if (!erreurs.isEmpty()) {
        afficherErreurs(erreurs);   // le formulaire reste ouvert, avec les messages à côté des champs
        return;
    }
    accept();   // succès : le formulaire se ferme
}
