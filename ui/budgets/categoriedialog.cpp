#include "categoriedialog.h"
#include "core/session.h"
#include "core/palette.h"
#include "core/format.h"
#include "repositories/categorierepository.h"
#include "repositories/compterepository.h"
#include "services/budgetservice.h"
#include "services/categorieservice.h"
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QScrollArea>
#include <QMouseEvent>
#include <QDebug>

CategorieDialog::CategorieDialog(Mode mode, int categorieId, QWidget* parent)
    : QDialog(parent)
    , m_mode(mode)
    , m_categorieId(categorieId)
{
    setWindowTitle(mode == Creation ? "Nouvelle catégorie" : "Modifier la catégorie");
    setModal(true);
    setMinimumWidth(420);
    setObjectName("CategorieDialog");

    setupUi();
    chargerComptes();

    if (mode == Modification && m_categorieId > 0) {
        chargerCategoriesExistantes();
    } else {
        // Création : présélectionner le compte actif
        int compteActifId = Session::instance().compteActifId();
        if (compteActifId > 0) {
            int index = m_comboCompte->findData(compteActifId);
            if (index >= 0) {
                m_comboCompte->setCurrentIndex(index);
            }
        } else if (m_comboCompte->count() > 0) {
            m_comboCompte->setCurrentIndex(0);
        }
        mettreAJourMaxPlafond();
    }

    connect(m_comboCompte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CategorieDialog::mettreAJourMaxPlafond);
    connect(m_btnEnregistrer, &QPushButton::clicked, this, &CategorieDialog::accept);
    connect(m_btnAnnuler, &QPushButton::clicked, this, &CategorieDialog::reject);
}

CategorieDialog::~CategorieDialog() {}

DonneesCategorie CategorieDialog::donneesCategorie() const
{
    DonneesCategorie d;
    d.id = m_categorieId;
    d.compteId = m_comboCompte->currentData().toInt();
    d.nom = m_editNom->text().trimmed();
    d.couleur = m_couleurSelectionnee;
    d.plafond = m_spinPlafond->value();
    d.seuilAlerte = m_spinSeuilAlerte->value();
    return d;
}

void CategorieDialog::setupUi()
{
    QVBoxLayout* layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(20, 20, 20, 20);
    layoutPrincipal->setSpacing(16);

    // --- Formulaire ---
    QFormLayout* formLayout = new QFormLayout();
    formLayout->setLabelAlignment(Qt::AlignLeft);
    formLayout->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
    formLayout->setHorizontalSpacing(16);
    formLayout->setVerticalSpacing(16);
    formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Nom
    m_editNom = new QLineEdit(this);
    m_editNom->setObjectName("editNomCategorie");
    m_editNom->setPlaceholderText("Ex: Courses, Transport, Loisirs...");

    m_labelErreurNom = new QLabel(this);
    m_labelErreurNom->setObjectName("labelErreurNom");
    m_labelErreurNom->setStyleSheet("color: #E53E3E; font-size: 11px; margin-top: 2px;");
    m_labelErreurNom->hide();

    QVBoxLayout* layoutNom = new QVBoxLayout();
    layoutNom->setSpacing(2);
    layoutNom->setContentsMargins(0, 0, 0, 0);
    layoutNom->addWidget(m_editNom);
    layoutNom->addWidget(m_labelErreurNom);

    formLayout->addRow(new QLabel("Nom", this), layoutNom);

    // Couleur - pastilles cliquables
    QLabel* labelCouleur = new QLabel("Couleur", this);

    m_conteneurCouleurs = new QWidget(this);
    m_conteneurCouleurs->setObjectName("conteneurCouleurs");
    QHBoxLayout* layoutCouleurs = new QHBoxLayout(m_conteneurCouleurs);
    layoutCouleurs->setContentsMargins(0, 0, 0, 0);
    layoutCouleurs->setSpacing(8);

    QStringList couleurs = Palette::couleurs();
    QString couleurDefaut = Palette::defaut();

    for (const QString& couleur : couleurs) {
        QLabel* pastille = new QLabel(m_conteneurCouleurs);
        pastille->setObjectName("pastilleCouleurChoix");
        pastille->setFixedSize(28, 28);
        pastille->setCursor(Qt::PointingHandCursor);
        pastille->setAlignment(Qt::AlignCenter);
        pastille->setProperty("couleur", couleur);
        pastille->setProperty("selectionnee", couleur == couleurDefaut);

        QColor c(couleur);
        QString style = QString("background-color: %1; border-radius: 14px; border: 2px solid %2;")
                            .arg(c.name())
                            .arg(couleur == couleurDefaut ? "#2D3748" : "transparent");
        pastille->setStyleSheet(style);

        pastille->installEventFilter(this);

        layoutCouleurs->addWidget(pastille);

        if (couleur == couleurDefaut) {
            m_couleurSelectionnee = couleur;
        }
    }
    layoutCouleurs->addStretch();

    m_labelErreurCouleur = new QLabel(this);
    m_labelErreurCouleur->setObjectName("labelErreurCouleur");
    m_labelErreurCouleur->setStyleSheet("color: #E53E3E; font-size: 11px; margin-top: 2px;");
    m_labelErreurCouleur->hide();

    QVBoxLayout* layoutCouleurComplet = new QVBoxLayout();
    layoutCouleurComplet->setSpacing(2);
    layoutCouleurComplet->setContentsMargins(0, 0, 0, 0);
    layoutCouleurComplet->addWidget(m_conteneurCouleurs);
    layoutCouleurComplet->addWidget(m_labelErreurCouleur);

    formLayout->addRow(labelCouleur, layoutCouleurComplet);

    // Plafond
    m_spinPlafond = new QSpinBox(this);
    m_spinPlafond->setObjectName("spinPlafond");
    m_spinPlafond->setRange(1, 999999999);
    m_spinPlafond->setSuffix(" FCFA");
    m_spinPlafond->setGroupSeparatorShown(true);

    m_labelMaxPlafond = new QLabel(this);
    m_labelMaxPlafond->setObjectName("labelMaxPlafond");
    m_labelMaxPlafond->setStyleSheet("color: #718096; font-size: 11px;");

    m_labelErreurPlafond = new QLabel(this);
    m_labelErreurPlafond->setObjectName("labelErreurPlafond");
    m_labelErreurPlafond->setStyleSheet("color: #E53E3E; font-size: 11px; margin-top: 2px;");
    m_labelErreurPlafond->hide();

    QVBoxLayout* layoutPlafond = new QVBoxLayout();
    layoutPlafond->setSpacing(2);
    layoutPlafond->setContentsMargins(0, 0, 0, 0);
    layoutPlafond->addWidget(m_spinPlafond);
    layoutPlafond->addWidget(m_labelMaxPlafond);
    layoutPlafond->addWidget(m_labelErreurPlafond);

    formLayout->addRow(new QLabel("Plafond mensuel (FCFA)", this), layoutPlafond);

    // Compte
    m_comboCompte = new QComboBox(this);
    m_comboCompte->setObjectName("comboCompteCategorie");

    m_labelErreurCompte = new QLabel(this);
    m_labelErreurCompte->setObjectName("labelErreurCompte");
    m_labelErreurCompte->setStyleSheet("color: #E53E3E; font-size: 11px; margin-top: 2px;");
    m_labelErreurCompte->hide();

    QVBoxLayout* layoutCompte = new QVBoxLayout();
    layoutCompte->setSpacing(2);
    layoutCompte->setContentsMargins(0, 0, 0, 0);
    layoutCompte->addWidget(m_comboCompte);
    layoutCompte->addWidget(m_labelErreurCompte);

    formLayout->addRow(new QLabel("Compte", this), layoutCompte);

    // Seuil d'alerte
    m_spinSeuilAlerte = new QSpinBox(this);
    m_spinSeuilAlerte->setObjectName("spinSeuilAlerte");
    m_spinSeuilAlerte->setRange(1, 100);
    m_spinSeuilAlerte->setSuffix(" %");
    m_spinSeuilAlerte->setValue(80);

    m_labelErreurSeuil = new QLabel(this);
    m_labelErreurSeuil->setObjectName("labelErreurSeuil");
    m_labelErreurSeuil->setStyleSheet("color: #E53E3E; font-size: 11px; margin-top: 2px;");
    m_labelErreurSeuil->hide();

    QVBoxLayout* layoutSeuil = new QVBoxLayout();
    layoutSeuil->setSpacing(2);
    layoutSeuil->setContentsMargins(0, 0, 0, 0);
    layoutSeuil->addWidget(m_spinSeuilAlerte);
    layoutSeuil->addWidget(m_labelErreurSeuil);

    formLayout->addRow(new QLabel("Seuil d'alerte (%)", this), layoutSeuil);

    layoutPrincipal->addLayout(formLayout);
    layoutPrincipal->addStretch();

    // --- Boutons ---
    QHBoxLayout* layoutBoutons = new QHBoxLayout();
    layoutBoutons->setSpacing(8);
    layoutBoutons->addStretch();

    m_btnAnnuler = new QPushButton("Annuler", this);
    m_btnAnnuler->setObjectName("btnAnnuler");
    m_btnAnnuler->setCursor(Qt::PointingHandCursor);

    m_btnEnregistrer = new QPushButton(m_mode == Creation ? "Créer" : "Enregistrer", this);
    m_btnEnregistrer->setObjectName("btnEnregistrer");
    m_btnEnregistrer->setCursor(Qt::PointingHandCursor);
    m_btnEnregistrer->setDefault(true);

    layoutBoutons->addWidget(m_btnAnnuler);
    layoutBoutons->addWidget(m_btnEnregistrer);

    layoutPrincipal->addLayout(layoutBoutons);
}

void CategorieDialog::chargerComptes()
{
    CompteRepository compteRepo;
    QList<Compte> comptes = compteRepo.liste(Session::instance().utilisateurId());

    m_comboCompte->clear();
    for (const Compte& c : comptes) {
        m_comboCompte->addItem(c.nom, c.id);
    }

    // En modification, on désactive le champ compte
    if (m_mode == Modification) {
        m_comboCompte->setEnabled(false);
    }
}

void CategorieDialog::chargerCategoriesExistantes()
{
    CategorieRepository catRepo;
    Categorie cat = catRepo.trouver(m_categorieId);

    if (cat.id == 0) {
        return;
    }

    m_editNom->setText(cat.nom);
    m_couleurSelectionnee = cat.couleur;
    m_spinPlafond->setValue(cat.plafond);
    m_spinSeuilAlerte->setValue(cat.seuilAlerte);

    // Mettre à jour l'affichage des pastilles
    QList<QLabel*> pastilles = m_conteneurCouleurs->findChildren<QLabel*>();
    for (QLabel* pastille : pastilles) {
        QString couleur = pastille->property("couleur").toString();
        bool selected = (couleur == cat.couleur);
        pastille->setProperty("selectionnee", selected);
        QColor c(couleur);
        QString style = QString("background-color: %1; border-radius: 14px; border: 2px solid %2;")
                            .arg(c.name())
                            .arg(selected ? "#2D3748" : "transparent");
        pastille->setStyleSheet(style);
    }

    // Sélectionner le bon compte dans la combo
    int index = m_comboCompte->findData(cat.compteId);
    if (index >= 0) {
        m_comboCompte->setCurrentIndex(index);
    }

    mettreAJourMaxPlafond();
}

void CategorieDialog::mettreAJourMaxPlafond()
{
    if (m_mode != Creation) {
        m_labelMaxPlafond->clear();
        m_spinPlafond->setEnabled(true);
        m_btnEnregistrer->setEnabled(true);
        return;
    }

    int compteId = m_comboCompte->currentData().toInt();
    if (compteId <= 0) {
        m_labelMaxPlafond->clear();
        m_spinPlafond->setEnabled(true);
        m_btnEnregistrer->setEnabled(true);
        return;
    }

    int maxPlafond = BudgetService::restantAAllouer(compteId, 0);
    if (maxPlafond > 0) {
        m_labelMaxPlafond->setText(QString("Maximum autorisé : %1").arg(Format::montant(maxPlafond)));
        // S'assurer que le maximum n'est jamais inférieur au minimum
        m_spinPlafond->setMaximum(qMax(maxPlafond, m_spinPlafond->minimum()));
        m_spinPlafond->setEnabled(true);
        m_btnEnregistrer->setEnabled(true);
    } else {
        m_labelMaxPlafond->setText("Aucun budget disponible : réduis un plafond existant ou augmente le budget du compte.");
        m_spinPlafond->setEnabled(false);
        m_btnEnregistrer->setEnabled(false);
    }
}

bool CategorieDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        QLabel* pastille = qobject_cast<QLabel*>(watched);
        if (pastille && pastille->property("couleur").isValid()) {
            QString couleur = pastille->property("couleur").toString();

            // Désélectionner toutes les pastilles
            QList<QLabel*> pastilles = m_conteneurCouleurs->findChildren<QLabel*>();
            for (QLabel* p : pastilles) {
                p->setProperty("selectionnee", false);
                QColor c(p->property("couleur").toString());
                QString style = QString("background-color: %1; border-radius: 14px; border: 2px solid transparent;")
                                    .arg(c.name());
                p->setStyleSheet(style);
            }

            // Sélectionner la pastille cliquée
            pastille->setProperty("selectionnee", true);
            QColor c(couleur);
            QString style = QString("background-color: %1; border-radius: 14px; border: 2px solid #2D3748;")
                                .arg(c.name());
            pastille->setStyleSheet(style);

            m_couleurSelectionnee = couleur;
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void CategorieDialog::accept()
{
    cacherTousMessagesErreur();

    DonneesCategorie d = donneesCategorie();
    QMap<QString, QString> erreurs;

    if (m_mode == Creation) {
        erreurs = CategorieService::creer(d);
    } else {
        erreurs = CategorieService::modifier(d);
    }

    if (!erreurs.isEmpty()) {
        afficherErreurs(erreurs);
        return; // Dialogue reste ouvert
    }

    QDialog::accept();
}

void CategorieDialog::afficherErreurs(const QMap<QString, QString>& erreurs)
{
    if (erreurs.contains("nom")) {
        m_labelErreurNom->setText(erreurs["nom"]);
        m_labelErreurNom->show();
    }
    if (erreurs.contains("couleur")) {
        m_labelErreurCouleur->setText(erreurs["couleur"]);
        m_labelErreurCouleur->show();
    }
    if (erreurs.contains("plafond")) {
        m_labelErreurPlafond->setText(erreurs["plafond"]);
        m_labelErreurPlafond->show();
    }
    if (erreurs.contains("compteId")) {
        m_labelErreurCompte->setText(erreurs["compteId"]);
        m_labelErreurCompte->show();
    }
    if (erreurs.contains("seuilAlerte")) {
        m_labelErreurSeuil->setText(erreurs["seuilAlerte"]);
        m_labelErreurSeuil->show();
    }
}

void CategorieDialog::cacherTousMessagesErreur()
{
    m_labelErreurNom->hide();
    m_labelErreurCouleur->hide();
    m_labelErreurPlafond->hide();
    m_labelErreurCompte->hide();
    m_labelErreurSeuil->hide();
}