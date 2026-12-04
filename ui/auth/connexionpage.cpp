#include "connexionpage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "services/authservice.h"
#include "services/clotureservice.h"

ConnexionPage::ConnexionPage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void ConnexionPage::setupUi()
{
    setObjectName("pageAuth");

    QVBoxLayout* racine = new QVBoxLayout(this);
    racine->setContentsMargins(24, 24, 24, 24);
    racine->addStretch();

    QHBoxLayout* ligneCentrale = new QHBoxLayout;
    ligneCentrale->addStretch();

    QFrame* carte = new QFrame(this);
    carte->setObjectName("carteAuth");
    carte->setFixedWidth(420);

    QVBoxLayout* contenu = new QVBoxLayout(carte);
    contenu->setContentsMargins(32, 32, 32, 32);
    contenu->setSpacing(10);

    QLabel* titre = new QLabel("Ca$hfl00d", carte);
    titre->setObjectName("titreAuth");
    contenu->addWidget(titre);

    QLabel* sousTitre = new QLabel("Connectez-vous pour retrouver vos comptes et vos budgets.", carte);
    sousTitre->setObjectName("sousTitreAuth");
    sousTitre->setWordWrap(true);
    contenu->addWidget(sousTitre);
    contenu->addSpacing(12);

    QLabel* etiquetteNom = new QLabel("Nom d'utilisateur", carte);
    etiquetteNom->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteNom);

    m_nom = new QLineEdit(carte);
    m_nom->setObjectName("champAuth");
    m_nom->setPlaceholderText("Votre nom d'utilisateur");
    contenu->addWidget(m_nom);

    QLabel* etiquetteMdp = new QLabel("Mot de passe", carte);
    etiquetteMdp->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteMdp);

    m_motDePasse = new QLineEdit(carte);
    m_motDePasse->setObjectName("champAuth");
    m_motDePasse->setEchoMode(QLineEdit::Password);
    m_motDePasse->setPlaceholderText("Votre mot de passe");
    contenu->addWidget(m_motDePasse);

    m_erreur = new QLabel(carte);
    m_erreur->setObjectName("erreurAuth");
    m_erreur->setWordWrap(true);
    m_erreur->hide();
    contenu->addWidget(m_erreur);

    m_btnConnexion = new QPushButton("Se connecter", carte);
    m_btnConnexion->setObjectName("btnAuthPrincipal");
    m_btnConnexion->setDefault(true);
    contenu->addWidget(m_btnConnexion);

    QPushButton* btnOublie = new QPushButton("Mot de passe oublié", carte);
    btnOublie->setObjectName("btnAuthSecondaire");
    btnOublie->setCursor(Qt::PointingHandCursor);
    contenu->addWidget(btnOublie, 0, Qt::AlignHCenter);

    QHBoxLayout* ligneInscription = new QHBoxLayout;
    ligneInscription->addStretch();
    QLabel* texteInscription = new QLabel("Pas encore de compte ?", carte);
    texteInscription->setObjectName("texteAuth");
    ligneInscription->addWidget(texteInscription);

    QPushButton* btnInscription = new QPushButton("Créer un compte", carte);
    btnInscription->setObjectName("lienAuth");
    btnInscription->setCursor(Qt::PointingHandCursor);
    ligneInscription->addWidget(btnInscription);
    ligneInscription->addStretch();
    contenu->addLayout(ligneInscription);

    ligneCentrale->addWidget(carte, 0, Qt::AlignCenter);
    ligneCentrale->addStretch();
    racine->addLayout(ligneCentrale);
    racine->addStretch();

    connect(m_btnConnexion, &QPushButton::clicked, this, &ConnexionPage::seConnecter);
    connect(m_nom, &QLineEdit::returnPressed, this, &ConnexionPage::seConnecter);
    connect(m_motDePasse, &QLineEdit::returnPressed, this, &ConnexionPage::seConnecter);
    connect(btnOublie, &QPushButton::clicked, this, &ConnexionPage::allerMotDePasseOublie);
    connect(btnInscription, &QPushButton::clicked, this, &ConnexionPage::allerInscription);
}

void ConnexionPage::seConnecter()
{
    masquerErreur();

    if (m_nom->text().trimmed().isEmpty() || m_motDePasse->text().isEmpty()) {
        afficherErreur("Renseignez votre nom d'utilisateur et votre mot de passe.");
        return;
    }

    if (!AuthService::connecter(m_nom->text(), m_motDePasse->text())) {
        afficherErreur("Nom d'utilisateur ou mot de passe incorrect.");
        m_motDePasse->clear();
        m_motDePasse->setFocus();
        return;
    }

    // La fenêtre de clôture s'ouvre s'il y a une période terminée à solder.
    ClotureService::verifierALaConnexion(this);

    m_motDePasse->clear();
    emit connexionReussie();
}

void ConnexionPage::afficherErreur(const QString& message)
{
    m_erreur->setText(message);
    m_erreur->show();
}

void ConnexionPage::masquerErreur()
{
    m_erreur->clear();
    m_erreur->hide();
}
