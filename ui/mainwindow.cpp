#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "navbar.h"
#include "topbar.h"
#include "session.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->racine->setCurrentWidget(ui->pageConnexion);
    ui->pagesStack->setCurrentIndex(0);

    connect(ui->pageConnexion,
            &ConnexionPage::allerInscription,
            this,
            [this](){
        ui->racine->setCurrentWidget(ui->pageInscription);
    });

    connect(ui->pageConnexion,
            &ConnexionPage::allerMotDePasseOublie,
            this,
            [this](){
        ui->racine->setCurrentWidget(ui->pageMdpOublie);
    });

    connect(ui->pageInscription,
            &InscriptionPage::retourConnexion,
            this,
            [this](){
        ui->racine->setCurrentWidget(ui->pageConnexion);
    });

    connect(ui->pageMdpOublie,
            &MotDePasseOubliePage::retourConnexion,
            this,
            [this](){
        ui->racine->setCurrentWidget(ui->pageConnexion);
    });

     connect(&Session::instance(),
             &Session::connecte,
             this,
             [this]() {
        ui->racine->setCurrentWidget(ui->coque);
        ui->pageBudgets->rafraichir();
        ui->pageObjectifs->rafraichir();
        ui->pageComptes->rafraichir();
        ui->pageParametres->rafraichir();
        ui->pageAccueil->rafraichir();
        ui->pageTransactions->rafraichir();
     });

     connect(&Session::instance(),
             &Session::donneesModifiees,
             this,
             [this]() {
        ui->pageBudgets->rafraichir();
        ui->pageObjectifs->rafraichir();
        ui->pageComptes->rafraichir();
        ui->pageParametres->rafraichir();
        ui->pageAccueil->rafraichir();
        ui->pageTransactions->rafraichir();
     });

     connect(ui->navBar,
             &NavBar::decoDemandee,
             this,
             [this]() {
         Session::instance().deconnecter();
        //afficher la page de connexion sur cette ligne
     });

    connect(&Session::instance(),
            &Session::navigationDemandee,
            this,
            [this](int page) {
        afficherPage(page);
    });

    connect(ui->navBar,
            &NavBar::pageDemandee,
            this,
            [this](int page) {
        afficherPage(page);
    });

    connect(ui->navBar,
            &NavBar::decoDemandee,
            this,
            [this]() {
        ui->racine->setCurrentWidget(ui->pageConnexion);
    });

}

MainWindow::~MainWindow(){
    delete ui;
}

QString MainWindow::getTitrePage(int page)
{
    switch (page) {
    case Dashboard:    return "Dashboard";
    case Transactions: return "Transactions";
    case Budgets:      return "Budgets et Catégories";
    case Objectifs:    return "Objectifs";
    case Comptes:      return "Comptes";
    case Parametres:   return "Paramètres";
    default:           return QString();
    }
}

void MainWindow::afficherPage(int page){
    ui->pagesStack->setCurrentIndex(page);
    ui->topBar->setTitre(getTitrePage(page));
    ui->navBar->setButtonActive(page);
    ui->topBar->desactiverChangement(page);
}
