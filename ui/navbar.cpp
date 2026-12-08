#include "navbar.h"
#include "ui_navbar.h"
#include <QList>
#include <QStyle>

NavBar::NavBar(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::NavBar)
{
    ui->setupUi(this);

    for(QPushButton *bouton : findChildren<QPushButton*>()){
        bouton->setCursor(Qt::PointingHandCursor);
    }

    connect( ui->deconnexionButton,
             &QPushButton::clicked,
             this,
             [this]() {
        emit decoDemandee();
    });

    connect( ui->dashboardButton,
             &QPushButton::clicked,
             this,
             [this] (){
        emit pageDemandee(Dashboard);
    });

    connect( ui->transactionsButton,
             &QPushButton::clicked,
             this,
             [this] (){
        emit pageDemandee(Transactions);
    });

    connect( ui->budgetsButton,
             &QPushButton::clicked,
             this,
             [this] (){
        emit pageDemandee(Budgets);
    });

    connect( ui->objectifsButton,
             &QPushButton::clicked,
             this,
             [this] (){
        emit pageDemandee(Objectifs);
    });

    connect( ui->comptesButton,
             &QPushButton::clicked,
             this,
             [this] (){
        emit pageDemandee(Comptes);
    });

    connect( ui->parametresButton,
             &QPushButton::clicked,
             this,
             [this] (){
        emit pageDemandee(Parametres);
    });

    setAttribute(Qt::WA_StyledBackground, true);
}

void NavBar::setButtonActive(int page){
    QList<QPushButton*> boutons = { ui->dashboardButton, ui->transactionsButton, ui->budgetsButton, ui->objectifsButton, ui->comptesButton, ui->parametresButton };

    for (int i = 0; i < boutons.size(); ++i) {
        boutons.at(i)->setProperty("actif", i == page);
        boutons.at(i)->style()->unpolish(boutons.at(i));
        boutons.at(i)->style()->polish(boutons.at(i));
    }
}

NavBar::~NavBar()
{
    delete ui;
}
