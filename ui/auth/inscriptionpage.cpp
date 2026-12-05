#include "inscriptionpage.h"

#include <QColor>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

#include "core/palette.h"
#include "services/authservice.h"

namespace {

QLabel* creerErreur(QWidget* parent)
{
    QLabel* label = new QLabel(parent);
    label->setObjectName("erreurChampAuth");
    label->setWordWrap(true);
    label->hide();
    return label;
}

void afficherMessage(QLabel* label, const QString& message)
{
    label->setText(message);
    label->setVisible(!message.isEmpty());
}

} // namespace

InscriptionPage::InscriptionPage(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void InscriptionPage::setupUi()
{
    setObjectName("pageAuth");

    QVBoxLayout* racine = new QVBoxLayout(this);
    racine->setContentsMargins(24, 24, 24, 24);

    QScrollArea* defilement = new QScrollArea(this);
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);

    QWidget* zone = new QWidget(defilement);
    QVBoxLayout* zoneLayout = new QVBoxLayout(zone);
    zoneLayout->setContentsMargins(0, 0, 0, 0);
    zoneLayout->addStretch();

    QHBoxLayout* ligneCentrale = new QHBoxLayout;
    ligneCentrale->addStretch();

    QFrame* carte = new QFrame(zone);
    carte->setObjectName("carteAuth");
    carte->setFixedWidth(460);

    QVBoxLayout* contenu = new QVBoxLayout(carte);
    contenu->setContentsMargins(32, 32, 32, 32);
    contenu->setSpacing(8);

    QLabel* titre = new QLabel("Créer un compte", carte);
    titre->setObjectName("titreAuth");
    contenu->addWidget(titre);

    QLabel* sousTitre = new QLabel(
        "Votre budget mensuel sera entièrement attribué à ce premier compte. "
        "Vous pourrez le répartir ensuite.", carte);
    sousTitre->setObjectName("sousTitreAuth");
    sousTitre->setWordWrap(true);
    contenu->addWidget(sousTitre);
    contenu->addSpacing(10);

    QLabel* etiquetteNom = new QLabel("Nom d'utilisateur", carte);
    etiquetteNom->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteNom);

    m_nom = new QLineEdit(carte);
    m_nom->setObjectName("champAuth");
    m_nom->setPlaceholderText("3 à 30 caractères");
    m_nom->setMaxLength(30);
    contenu->addWidget(m_nom);
    m_erreurNom = creerErreur(carte);
    contenu->addWidget(m_erreurNom);

    QLabel* etiquetteMdp = new QLabel("Mot de passe", carte);
    etiquetteMdp->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteMdp);

    m_motDePasse = new QLineEdit(carte);
    m_motDePasse->setObjectName("champAuth");
    m_motDePasse->setEchoMode(QLineEdit::Password);
    m_motDePasse->setPlaceholderText("6 caractères minimum");
    contenu->addWidget(m_motDePasse);
    m_erreurMotDePasse = creerErreur(carte);
    contenu->addWidget(m_erreurMotDePasse);

    QLabel* etiquetteCompte = new QLabel("Nom du premier compte", carte);
    etiquetteCompte->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteCompte);

    m_nomCompte = new QLineEdit(carte);
    m_nomCompte->setObjectName("champAuth");
    m_nomCompte->setPlaceholderText("Ex. Mobile Money, Portefeuille…");
    contenu->addWidget(m_nomCompte);
    m_erreurNomCompte = creerErreur(carte);
    contenu->addWidget(m_erreurNomCompte);

    QLabel* etiquetteBudget = new QLabel("Budget mensuel (FCFA)", carte);
    etiquetteBudget->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteBudget);

    m_budget = new QSpinBox(carte);
    m_budget->setObjectName("champAuth");
    m_budget->setRange(0, 1000000000);
    m_budget->setSingleStep(5000);
    m_budget->setGroupSeparatorShown(true);
    m_budget->setValue(150000);
    contenu->addWidget(m_budget);
    m_erreurBudget = creerErreur(carte);
    contenu->addWidget(m_erreurBudget);

    QLabel* etiquetteCouleur = new QLabel("Couleur du compte", carte);
    etiquetteCouleur->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteCouleur);

    m_couleur = new QComboBox(carte);
    m_couleur->setObjectName("champAuth");
    const QStringList couleurs = Palette::couleurs();
    for (const QString& couleur : couleurs) {
        QPixmap pastille(18, 18);
        pastille.fill(QColor(couleur));
        m_couleur->addItem(QIcon(pastille), "Couleur " + QString::number(m_couleur->count() + 1), couleur);
    }
    contenu->addWidget(m_couleur);
    m_erreurCouleur = creerErreur(carte);
    contenu->addWidget(m_erreurCouleur);

    QLabel* etiquetteRepas = new QLabel("Quel est votre repas préféré ?", carte);
    etiquetteRepas->setObjectName("etiquetteAuth");
    contenu->addWidget(etiquetteRepas);

    m_repas = new QLineEdit(carte);
    m_repas->setObjectName("champAuth");
    m_repas->setPlaceholderText("Il servira à récupérer votre mot de passe");
    contenu->addWidget(m_repas);
    m_erreurRepas = creerErreur(carte);
    contenu->addWidget(m_erreurRepas);

    m_erreurGenerale = new QLabel(carte);
    m_erreurGenerale->setObjectName("erreurAuth");
    m_erreurGenerale->setWordWrap(true);
    m_erreurGenerale->hide();
    contenu->addWidget(m_erreurGenerale);

    QPushButton* btnInscrire = new QPushButton("S'inscrire", carte);
    btnInscrire->setObjectName("btnAuthPrincipal");
    btnInscrire->setDefault(true);
    contenu->addWidget(btnInscrire);

    QHBoxLayout* ligneRetour = new QHBoxLayout;
    ligneRetour->addStretch();
    QLabel* texteRetour = new QLabel("Déjà inscrit ?", carte);
    texteRetour->setObjectName("texteAuth");
    ligneRetour->addWidget(texteRetour);

    QPushButton* btnRetour = new QPushButton("Se connecter", carte);
    btnRetour->setObjectName("lienAuth");
    btnRetour->setCursor(Qt::PointingHandCursor);
    ligneRetour->addWidget(btnRetour);
    ligneRetour->addStretch();
    contenu->addLayout(ligneRetour);

    ligneCentrale->addWidget(carte, 0, Qt::AlignCenter);
    ligneCentrale->addStretch();
    zoneLayout->addLayout(ligneCentrale);
    zoneLayout->addStretch();

    defilement->setWidget(zone);
    racine->addWidget(defilement);

    connect(btnInscrire, &QPushButton::clicked, this, &InscriptionPage::sInscrire);
    connect(btnRetour, &QPushButton::clicked, this, &InscriptionPage::revenirConnexion);
    connect(m_motDePasse, &QLineEdit::returnPressed, this, &InscriptionPage::sInscrire);
    connect(m_repas, &QLineEdit::returnPressed, this, &InscriptionPage::sInscrire);
}

void InscriptionPage::sInscrire()
{
    masquerErreurs();

    DonneesInscription donnees;
    donnees.nomUtilisateur = m_nom->text();
    donnees.motDePasse = m_motDePasse->text();
    donnees.nomCompte = m_nomCompte->text();
    donnees.budgetMensuel = m_budget->value();
    donnees.couleur = m_couleur->currentData().toString();
    donnees.repasPrefere = m_repas->text();

    const QMap<QString, QString> erreurs = AuthService::inscrire(donnees);
    if (!erreurs.isEmpty()) {
        afficherErreurs(erreurs);
        return;
    }

    m_motDePasse->clear();
    emit connexionReussie();
}

void InscriptionPage::afficherErreurs(const QMap<QString, QString>& erreurs)
{
    if (erreurs.contains("nomUtilisateur")) {
        afficherMessage(m_erreurNom, erreurs.value("nomUtilisateur"));
    }
    if (erreurs.contains("motDePasse")) {
        afficherMessage(m_erreurMotDePasse, erreurs.value("motDePasse"));
    }
    if (erreurs.contains("nomCompte")) {
        afficherMessage(m_erreurNomCompte, erreurs.value("nomCompte"));
    }
    if (erreurs.contains("budgetMensuel")) {
        afficherMessage(m_erreurBudget, erreurs.value("budgetMensuel"));
    }
    if (erreurs.contains("couleur")) {
        afficherMessage(m_erreurCouleur, erreurs.value("couleur"));
    }
    if (erreurs.contains("repasPrefere")) {
        afficherMessage(m_erreurRepas, erreurs.value("repasPrefere"));
    }
    if (erreurs.contains("general")) {
        afficherMessage(m_erreurGenerale, erreurs.value("general"));
    }
}

void InscriptionPage::masquerErreurs()
{
    afficherMessage(m_erreurNom, QString());
    afficherMessage(m_erreurMotDePasse, QString());
    afficherMessage(m_erreurNomCompte, QString());
    afficherMessage(m_erreurBudget, QString());
    afficherMessage(m_erreurCouleur, QString());
    afficherMessage(m_erreurRepas, QString());
    afficherMessage(m_erreurGenerale, QString());
}

void InscriptionPage::choisirCouleur(int index)
{
    if (index >= 0) {
        m_couleur->setCurrentIndex(index);
    }
}

void InscriptionPage::revenirConnexion()
{
    emit retourConnexion(QString());
}
