#include "motdepasseoubliepage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "services/authservice.h"

namespace {

void afficherMessage(QLabel* label, const QString& message)
{
    label->setText(message);
    label->setVisible(!message.isEmpty());
}

} // namespace

MotDePasseOubliePage::MotDePasseOubliePage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void MotDePasseOubliePage::setupUi()
{
    setObjectName("pageAuth");

    QVBoxLayout* racine = new QVBoxLayout(this);
    racine->setContentsMargins(24, 24, 24, 24);
    racine->addStretch();

    QHBoxLayout* ligneCentrale = new QHBoxLayout;
    ligneCentrale->addStretch();

    QFrame* carte = new QFrame(this);
    carte->setObjectName("carteAuth");
    carte->setFixedWidth(440);

    QVBoxLayout* contenu = new QVBoxLayout(carte);
    contenu->setContentsMargins(32, 32, 32, 32);
    contenu->setSpacing(10);

    QLabel* titre = new QLabel("Mot de passe oublié", carte);
    titre->setObjectName("titreAuth");
    contenu->addWidget(titre);

    m_etapes = new QStackedWidget(carte);
    m_etapes->addWidget(construireEtapeUn());
    m_etapes->addWidget(construireEtapeDeux());
    contenu->addWidget(m_etapes);

    ligneCentrale->addWidget(carte, 0, Qt::AlignCenter);
    ligneCentrale->addStretch();
    racine->addLayout(ligneCentrale);
    racine->addStretch();
}

QWidget* MotDePasseOubliePage::construireEtapeUn()
{
    QWidget* etape = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(etape);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->setSpacing(8);

    QLabel* sousTitre = new QLabel(
        "Étape 1 : confirmez votre identité avec votre repas préféré.", etape);
    sousTitre->setObjectName("sousTitreAuth");
    sousTitre->setWordWrap(true);
    layout->addWidget(sousTitre);

    QLabel* etiquetteNom = new QLabel("Nom d'utilisateur", etape);
    etiquetteNom->setObjectName("etiquetteAuth");
    layout->addWidget(etiquetteNom);

    m_nom = new QLineEdit(etape);
    m_nom->setObjectName("champAuth");
    layout->addWidget(m_nom);

    QLabel* etiquetteRepas = new QLabel("Quel est votre repas préféré ?", etape);
    etiquetteRepas->setObjectName("etiquetteAuth");
    layout->addWidget(etiquetteRepas);

    m_repas = new QLineEdit(etape);
    m_repas->setObjectName("champAuth");
    layout->addWidget(m_repas);

    m_erreurEtapeUn = new QLabel(etape);
    m_erreurEtapeUn->setObjectName("erreurAuth");
    m_erreurEtapeUn->setWordWrap(true);
    m_erreurEtapeUn->hide();
    layout->addWidget(m_erreurEtapeUn);

    QPushButton* btnVerifier = new QPushButton("Vérifier", etape);
    btnVerifier->setObjectName("btnAuthPrincipal");
    btnVerifier->setDefault(true);
    layout->addWidget(btnVerifier);

    QPushButton* btnRetour = new QPushButton("Retour à la connexion", etape);
    btnRetour->setObjectName("btnAuthSecondaire");
    btnRetour->setCursor(Qt::PointingHandCursor);
    layout->addWidget(btnRetour, 0, Qt::AlignHCenter);

    connect(btnVerifier, &QPushButton::clicked, this, &MotDePasseOubliePage::verifierIdentite);
    connect(m_repas, &QLineEdit::returnPressed, this, &MotDePasseOubliePage::verifierIdentite);
    connect(btnRetour, &QPushButton::clicked, this, &MotDePasseOubliePage::revenirConnexion);

    return etape;
}

QWidget* MotDePasseOubliePage::construireEtapeDeux()
{
    QWidget* etape = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(etape);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->setSpacing(8);

    QLabel* sousTitre = new QLabel(
        "Étape 2 : choisissez un nouveau mot de passe.", etape);
    sousTitre->setObjectName("sousTitreAuth");
    sousTitre->setWordWrap(true);
    layout->addWidget(sousTitre);

    QLabel* etiquetteNouveau = new QLabel("Nouveau mot de passe", etape);
    etiquetteNouveau->setObjectName("etiquetteAuth");
    layout->addWidget(etiquetteNouveau);

    m_nouveau = new QLineEdit(etape);
    m_nouveau->setObjectName("champAuth");
    m_nouveau->setEchoMode(QLineEdit::Password);
    m_nouveau->setPlaceholderText("6 caractères minimum");
    layout->addWidget(m_nouveau);

    QLabel* etiquetteConfirmation = new QLabel("Confirmer le mot de passe", etape);
    etiquetteConfirmation->setObjectName("etiquetteAuth");
    layout->addWidget(etiquetteConfirmation);

    m_confirmation = new QLineEdit(etape);
    m_confirmation->setObjectName("champAuth");
    m_confirmation->setEchoMode(QLineEdit::Password);
    layout->addWidget(m_confirmation);

    m_erreurEtapeDeux = new QLabel(etape);
    m_erreurEtapeDeux->setObjectName("erreurAuth");
    m_erreurEtapeDeux->setWordWrap(true);
    m_erreurEtapeDeux->hide();
    layout->addWidget(m_erreurEtapeDeux);

    QPushButton* btnEnregistrer = new QPushButton("Enregistrer", etape);
    btnEnregistrer->setObjectName("btnAuthPrincipal");
    btnEnregistrer->setDefault(true);
    layout->addWidget(btnEnregistrer);

    QPushButton* btnRetour = new QPushButton("Retour à la connexion", etape);
    btnRetour->setObjectName("btnAuthSecondaire");
    btnRetour->setCursor(Qt::PointingHandCursor);
    layout->addWidget(btnRetour, 0, Qt::AlignHCenter);

    connect(btnEnregistrer, &QPushButton::clicked,
            this, &MotDePasseOubliePage::enregistrerNouveauMotDePasse);
    connect(m_confirmation, &QLineEdit::returnPressed,
            this, &MotDePasseOubliePage::enregistrerNouveauMotDePasse);
    connect(btnRetour, &QPushButton::clicked, this, &MotDePasseOubliePage::revenirConnexion);

    return etape;
}

void MotDePasseOubliePage::verifierIdentite()
{
    afficherMessage(m_erreurEtapeUn, QString());

    if (!AuthService::verifierRepas(m_nom->text(), m_repas->text())) {
        // Message générique : ni le nom ni le repas ne sont désignés.
        afficherMessage(m_erreurEtapeUn,
                        "Nom d'utilisateur ou repas préféré incorrect.");
        return;
    }

    m_nomVerifie = m_nom->text().trimmed();
    m_nouveau->clear();
    m_confirmation->clear();
    afficherMessage(m_erreurEtapeDeux, QString());
    m_etapes->setCurrentIndex(1);
    m_nouveau->setFocus();
}

void MotDePasseOubliePage::enregistrerNouveauMotDePasse()
{
    afficherMessage(m_erreurEtapeDeux, QString());

    const QMap<QString, QString> erreurs = AuthService::reinitialiserMotDePasse(
        m_nomVerifie, m_nouveau->text(), m_confirmation->text());

    if (erreurs.contains("general")) {
        afficherMessage(m_erreurEtapeDeux, erreurs.value("general"));
        return;
    }

    QString message;
    if (erreurs.contains("motDePasse")) {
        message = erreurs.value("motDePasse");
    } else if (erreurs.contains("confirmation")) {
        message = erreurs.value("confirmation");
    }

    if (!message.isEmpty()) {
        afficherMessage(m_erreurEtapeDeux, message);
        return;
    }

    m_nom->clear();
    m_repas->clear();
    m_nouveau->clear();
    m_confirmation->clear();
    m_etapes->setCurrentIndex(0);

    emit retourConnexion("Mot de passe modifié. Connectez-vous avec votre nouveau mot de passe.");
}

void MotDePasseOubliePage::revenirConnexion()
{
    emit retourConnexion(QString());
}
