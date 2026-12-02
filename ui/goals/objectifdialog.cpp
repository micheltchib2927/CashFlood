#include "objectifdialog.h"
#include "services/objectifservice.h"
#include "repositories/objectifrepository.h"
#include "models/objectif.h"
#include <QLineEdit>
#include <QSpinBox>
#include <QDateEdit>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDate>

ObjectifDialog::ObjectifDialog(QWidget* parent)
    : QDialog(parent)
    , m_objectifId(0)
    , m_modeModification(false)
{
    setupUi();
}

ObjectifDialog::ObjectifDialog(int objectifId, QWidget* parent)
    : QDialog(parent)
    , m_objectifId(objectifId)
    , m_modeModification(true)
{
    setupUi();
    remplirDepuisObjectif();
}

QLabel* ObjectifDialog::nouveauLabelErreur(const QString& nomObjet)
{
    QLabel* label = new QLabel(this);
    label->setObjectName(nomObjet);
    label->setWordWrap(true);
    label->hide();
    return label;
}

void ObjectifDialog::setupUi()
{
    setObjectName("ObjectifDialog");
    setWindowTitle(m_modeModification ? "Modifier l'objectif" : "Nouvel objectif");
    setModal(true);
    setMinimumWidth(440);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(6);

    // Libellé
    layout->addWidget(new QLabel("Libellé", this));
    m_editNom = new QLineEdit(this);
    m_editNom->setObjectName("editNomObjectif");
    layout->addWidget(m_editNom);
    m_erreurNom = nouveauLabelErreur("labelErreurNomObjectif");
    layout->addWidget(m_erreurNom);

    // Montant visé
    layout->addWidget(new QLabel("Montant visé (FCFA)", this));
    m_spinCible = new QSpinBox(this);
    m_spinCible->setObjectName("spinCibleObjectif");
    m_spinCible->setRange(1, 1000000000);
    m_spinCible->setSingleStep(1000);
    m_spinCible->setSuffix(" FCFA");
    layout->addWidget(m_spinCible);
    m_erreurCible = nouveauLabelErreur("labelErreurCibleObjectif");
    layout->addWidget(m_erreurCible);

    // Échéance
    layout->addWidget(new QLabel("Échéance", this));
    m_checkSansEcheance = new QCheckBox("Pas d'échéance", this);
    m_checkSansEcheance->setObjectName("checkSansEcheance");
    layout->addWidget(m_checkSansEcheance);

    m_dateEcheance = new QDateEdit(this);
    m_dateEcheance->setObjectName("dateEcheanceObjectif");
    m_dateEcheance->setCalendarPopup(true);
    m_dateEcheance->setDisplayFormat("dd/MM/yyyy");
    m_dateEcheance->setMinimumDate(QDate::currentDate().addDays(1));
    m_dateEcheance->setDate(QDate::currentDate().addMonths(1));
    layout->addWidget(m_dateEcheance);
    m_erreurEcheance = nouveauLabelErreur("labelErreurEcheanceObjectif");
    layout->addWidget(m_erreurEcheance);

    connect(m_checkSansEcheance, &QCheckBox::toggled, this, [this](bool coche) {
        m_dateEcheance->setEnabled(!coche);
    });

    // Montant déjà accumulé
    layout->addWidget(new QLabel("Montant déjà accumulé (FCFA)", this));
    m_spinCotise = new QSpinBox(this);
    m_spinCotise->setObjectName("spinCotiseObjectif");
    m_spinCotise->setRange(0, 1000000000);
    m_spinCotise->setSingleStep(1000);
    m_spinCotise->setSuffix(" FCFA");
    m_spinCotise->setEnabled(!m_modeModification);   // lecture seule en modification
    layout->addWidget(m_spinCotise);
    m_erreurCotise = nouveauLabelErreur("labelErreurCotiseObjectif");
    layout->addWidget(m_erreurCotise);

    // Erreur générale (base de données, etc.)
    m_erreurGenerale = nouveauLabelErreur("labelErreurGeneraleObjectif");
    layout->addWidget(m_erreurGenerale);

    // Boutons
    QHBoxLayout* layoutBoutons = new QHBoxLayout();
    layoutBoutons->addStretch();

    m_btnAnnuler = new QPushButton("Annuler", this);
    m_btnAnnuler->setObjectName("btnAnnulerObjectif");
    layoutBoutons->addWidget(m_btnAnnuler);

    m_btnEnregistrer = new QPushButton(m_modeModification ? "Enregistrer" : "Créer", this);
    m_btnEnregistrer->setObjectName("btnEnregistrerObjectif");
    m_btnEnregistrer->setDefault(true);
    layoutBoutons->addWidget(m_btnEnregistrer);

    layout->addSpacing(8);
    layout->addLayout(layoutBoutons);

    connect(m_btnAnnuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnEnregistrer, &QPushButton::clicked, this, &ObjectifDialog::accept);
}

void ObjectifDialog::remplirDepuisObjectif()
{
    ObjectifRepository repo;
    Objectif o = repo.trouver(m_objectifId);

    if (o.id == 0) {
        m_erreurGenerale->setText("Objectif introuvable.");
        m_erreurGenerale->show();
        m_btnEnregistrer->setEnabled(false);
        return;
    }

    m_editNom->setText(o.nom);
    m_spinCible->setValue(o.montantCible);
    m_spinCotise->setValue(o.montantCotise);

    if (o.echeance.isValid()) {
        m_checkSansEcheance->setChecked(false);
        m_dateEcheance->setDate(o.echeance);
        m_dateEcheance->setEnabled(true);
    } else {
        m_checkSansEcheance->setChecked(true);
        m_dateEcheance->setEnabled(false);
    }
}

void ObjectifDialog::cacherErreurs()
{
    QList<QLabel*> labels;
    labels << m_erreurNom << m_erreurCible << m_erreurEcheance
           << m_erreurCotise << m_erreurGenerale;
    for (QLabel* label : labels) {
        label->clear();
        label->hide();
    }
}

void ObjectifDialog::afficherErreurs(const QMap<QString, QString>& erreurs)
{
    for (auto it = erreurs.constBegin(); it != erreurs.constEnd(); ++it) {
        QLabel* cible = m_erreurGenerale;
        if (it.key() == "nom") cible = m_erreurNom;
        else if (it.key() == "montantCible") cible = m_erreurCible;
        else if (it.key() == "echeance") cible = m_erreurEcheance;
        else if (it.key() == "montantCotise") cible = m_erreurCotise;

        cible->setText(it.value());
        cible->show();
    }
}

void ObjectifDialog::accept()
{
    cacherErreurs();

    DonneesObjectif d;
    d.id = m_objectifId;
    d.nom = m_editNom->text().trimmed();
    d.montantCible = m_spinCible->value();
    d.echeance = m_checkSansEcheance->isChecked() ? QDate() : m_dateEcheance->date();
    d.montantCotise = m_spinCotise->value();

    QMap<QString, QString> erreurs = m_modeModification
            ? ObjectifService::modifier(d)
            : ObjectifService::creer(d);

    if (!erreurs.isEmpty()) {
        afficherErreurs(erreurs);
        return;   // le dialogue reste ouvert
    }

    QDialog::accept();
}
