#include "comptedialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

CompteDialog::CompteDialog(QWidget* parent)
    : QDialog(parent)
{
    setObjectName("dialogueCompte");
    setWindowTitle("Compte");
    setModal(true);
    setMinimumWidth(380);

    QVBoxLayout* racine = new QVBoxLayout(this);
    racine->setContentsMargins(24, 24, 24, 24);
    racine->setSpacing(8);

    QLabel* titre = new QLabel("Nouveau compte", this);
    titre->setObjectName("titreDialogue");
    m_titre = titre;
    racine->addWidget(titre);

    QLabel* etiquetteNom = new QLabel("Nom du compte", this);
    etiquetteNom->setObjectName("etiquetteAuth");
    racine->addWidget(etiquetteNom);

    m_nom = new QLineEdit(this);
    m_nom->setObjectName("champAuth");
    m_nom->setMaxLength(60);
    m_nom->setPlaceholderText("Ex. Mobile Money, Épargne…");
    racine->addWidget(m_nom);

    QLabel* etiquetteBudget = new QLabel("Budget mensuel alloué (FCFA)", this);
    etiquetteBudget->setObjectName("etiquetteAuth");
    racine->addWidget(etiquetteBudget);

    m_budget = new QSpinBox(this);
    m_budget->setObjectName("champAuth");
    m_budget->setRange(0, 1000000000);
    m_budget->setSingleStep(5000);
    m_budget->setGroupSeparatorShown(true);
    m_budget->setValue(0);
    racine->addWidget(m_budget);

    m_erreur = new QLabel(this);
    m_erreur->setObjectName("erreurAuth");
    m_erreur->setWordWrap(true);
    m_erreur->hide();
    racine->addWidget(m_erreur);

    QHBoxLayout* boutons = new QHBoxLayout;
    boutons->addStretch();

    QPushButton* btnAnnuler = new QPushButton("Annuler", this);
    btnAnnuler->setObjectName("btnAuthSecondaire");
    btnAnnuler->setCursor(Qt::PointingHandCursor);
    boutons->addWidget(btnAnnuler);

    QPushButton* btnEnregistrer = new QPushButton("Enregistrer", this);
    btnEnregistrer->setObjectName("btnAuthPrincipal");
    btnEnregistrer->setDefault(true);
    boutons->addWidget(btnEnregistrer);

    racine->addLayout(boutons);

    connect(btnAnnuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(btnEnregistrer, &QPushButton::clicked, this, &QDialog::accept);
}

void CompteDialog::setValeurs(const QString& nom, int budgetMensuel)
{
    const QString titre = nom.isEmpty() ? "Nouveau compte" : "Modifier le compte";
    setWindowTitle(titre);
    m_titre->setText(titre);
    m_nom->setText(nom);
    m_budget->setValue(budgetMensuel);
    m_nom->setFocus();
    m_nom->selectAll();
}

void CompteDialog::afficherErreur(const QString& message)
{
    m_erreur->setText(message);
    m_erreur->setVisible(!message.isEmpty());
}

QString CompteDialog::nom() const
{
    return m_nom->text();
}

int CompteDialog::budget() const
{
    return m_budget->value();
}
