#include "topbar.h"
#include "ui_topbar.h"
#include "core/session.h"
#include "repositories/compterepository.h"
#include <QDebug>

TopBar::TopBar(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::TopBar)
{
    ui->setupUi(this);

    connect(&Session::instance(),
            &Session::connecte,
            this,
            [this] () {
        remplirComptes();
        remplirPeriodes();
    });

    connect(&Session::instance(), &Session::comptesModifies, this, [this] () {
        remplirComptes();   // sélectionne le compte actif de la Session
    });

    // La barre suit la Session (flèches de la page Comptes, suppression, restauration au lancement)
    connect(&Session::instance(), &Session::compteActifChange, this, [this](int id) {
        const int index = ui->compteSelection->findData(id);
        if (index >= 0 && index != ui->compteSelection->currentIndex()) {
            const QSignalBlocker blocage(ui->compteSelection);
            ui->compteSelection->setCurrentIndex(index);
        }
    });

    connect(ui->compteSelection,
            &QComboBox::currentTextChanged,
            this,
            [this]() {
        Session::instance().setCompteActif(ui->compteSelection->currentData().toInt());
    });

    connect( ui->periodeSelection,
             &QComboBox::currentTextChanged,
             this,
             [this](){
        Session::instance().setPeriode(ui->periodeSelection->currentData().toInt());
    });

    setAttribute(Qt::WA_StyledBackground, true);
}

TopBar::~TopBar()
{
    delete ui;
}

void TopBar::remplirComptes(){

    QList<Compte> comptes = CompteRepository().liste(Session::instance().utilisateurId());

    const QSignalBlocker bCompte(ui->compteSelection);
    ui->compteSelection->clear();
    ui->compteSelection->addItem("Tous les comptes", 0);
    for(Compte compte : comptes){
        ui->compteSelection->addItem(compte.nom, compte.id);
    }
    int index = ui->compteSelection->findData(Session::instance().compteActifId());
    ui->compteSelection->setCurrentIndex(index >= 0 ? index : 0);
}

void TopBar::remplirPeriodes(){
    const QSignalBlocker bPeriode(ui->periodeSelection);
    ui->periodeSelection->clear();
    ui->periodeSelection->addItem("1 mois",  1);
    ui->periodeSelection->addItem("3 mois",  3);
    ui->periodeSelection->addItem("6 mois",  6);
    ui->periodeSelection->addItem("12 mois", 12);
    ui->periodeSelection->setCurrentIndex(0);

    Session::instance().setPeriode(1);
}

void TopBar::setTitre(QString title){
    ui->pageTitleLabel->setText(title);
}

void TopBar::desactiverChangement(int page){
    if(page == 4 || page == 5){
        ui->periodeSelection->setDisabled(true);
        ui->compteSelection->setDisabled(true);
    }
    else{
        ui->periodeSelection->setDisabled(false);
        ui->compteSelection->setDisabled(false);
    }
}
