#include "cloturedialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ClotureDialog::ClotureDialog(const QString& libelleCompteurs, QWidget* parent)
    : QDialog(parent)
{
    setObjectName("dialogueCloture");
    setWindowTitle("Clôture de période");
    setModal(true);
    setMinimumWidth(460);

    QVBoxLayout* racine = new QVBoxLayout(this);
    racine->setContentsMargins(28, 28, 28, 24);
    racine->setSpacing(12);

    QLabel* titre = new QLabel("La période est terminée", this);
    titre->setObjectName("titreDialogue");
    racine->addWidget(titre);

    QLabel* message = new QLabel(
        "La période (mois, trimestre, semestre ou année) est terminée. "
        "Exporter vos consommations avant leur remise à zéro ?",
        this);
    message->setObjectName("texteAuth");
    message->setWordWrap(true);
    racine->addWidget(message);

    QLabel* compteurs = new QLabel(
        QString("Compteurs concernés : %1.").arg(libelleCompteurs), this);
    compteurs->setObjectName("sousTitreAuth");
    compteurs->setWordWrap(true);
    racine->addWidget(compteurs);

    QLabel* avertissement = new QLabel(
        "Aucune donnée n'est effacée avant votre réponse.", this);
    avertissement->setObjectName("texteAuth");
    avertissement->setWordWrap(true);
    racine->addWidget(avertissement);

    racine->addSpacing(6);

    QPushButton* btnExporter = new QPushButton("Exporter…", this);
    btnExporter->setObjectName("btnAuthPrincipal");
    btnExporter->setCursor(Qt::PointingHandCursor);
    btnExporter->setDefault(true);
    racine->addWidget(btnExporter);

    QHBoxLayout* secondaires = new QHBoxLayout;
    QPushButton* btnContinuer = new QPushButton("Continuer sans exporter", this);
    btnContinuer->setObjectName("btnAuthSecondaire");
    btnContinuer->setCursor(Qt::PointingHandCursor);
    secondaires->addWidget(btnContinuer);

    QPushButton* btnPlusTard = new QPushButton("Plus tard", this);
    btnPlusTard->setObjectName("btnAuthSecondaire");
    btnPlusTard->setCursor(Qt::PointingHandCursor);
    secondaires->addWidget(btnPlusTard);

    racine->addLayout(secondaires);

    connect(btnExporter, &QPushButton::clicked, this, [this]() {
        m_choix = Exporter;
        accept();
    });
    connect(btnContinuer, &QPushButton::clicked, this, [this]() {
        m_choix = Continuer;
        accept();
    });
    connect(btnPlusTard, &QPushButton::clicked, this, [this]() {
        m_choix = PlusTard;
        accept();
    });
}

ClotureDialog::Choix ClotureDialog::choix() const
{
    return m_choix;
}
