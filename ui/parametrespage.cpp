#include "parametrespage.h"
#include "ui_parametrespage.h"
#include "services/budgetservice.h"
#include "core/hasher.h"
#include "services/recalculservice.h"
#include "reinitialiserdialog.h"
#include <QDebug>

ParametresPage::ParametresPage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ParametresPage)
{
    ui->setupUi(this);

    connect(&Session::instance(),
            &Session::connecte,
            this,
            [this]() {
        ui->budgetSpinBox->setValue(UtilisateurRepository().trouver(Session::instance().utilisateurId()).budgetMensuel);
    });

    ui->budgetSpinBox->setDisabled(true);
    for(QLineEdit *line : {ui->mdpActuelLine, ui->newMdpLine, ui->confirmMdpLine}){
        line->setDisabled(true);
    }

    ui->bugetWarningLabel->setVisible(false);
    ui->mdpActuelWarningLabel->setVisible(false);
    ui->newMdpWarningLabel->setVisible(false);
    ui->confirmMdpWarningLabel->setVisible(false);
    ui->modifMdpSuccessLabel->setVisible(false);
    ui->recalculSuccessLabel->setVisible(false);
    ui->reinitialisationSuccessLabel->setVisible(false);

    connect(ui->modifierBudgetButton,
            &QPushButton::clicked,
            this,
            [this]() {
       modifierBudget();
    });

    connect(ui->enregistrerBudgetButton,
            &QPushButton::clicked,
            this,
            [this]() {
       verifierNewBudget();
    });

    connect(ui->modifierMdpButton,
            &QPushButton::clicked,
            this,
            [this]() {
       modifierMdp();
    });

    connect(ui->enregistrerMdpButton,
            &QPushButton::clicked,
            this,
            [this]() {
       verifierMdpModification();
    });

    connect(ui->annulerMdpModifButton,
            &QPushButton::clicked,
            this,
            [this]() {
       annulerMdpModification();
    });

    connect(ui->recalculButton,
            &QPushButton::clicked,
            this,
            [this](){
       RecalculService::recalculerTout(Session::instance().utilisateurId());
       ui->recalculSuccessLabel->setVisible(true);
    });

    connect(ui->reinitialiserButton,
            &QPushButton::clicked,
            this,
            [this]() {
        ReinitialiserDialog dialog(this);
        dialog.exec();
    });
}

ParametresPage::~ParametresPage()
{
    delete ui;
}

void ParametresPage::rafraichir(){
    ui->budgetSpinBox->setDisabled(true);
    for(QLineEdit *line : {ui->mdpActuelLine, ui->newMdpLine, ui->confirmMdpLine}){
        line->setDisabled(true);
    }

    ui->bugetWarningLabel->setVisible(false);
    ui->mdpActuelWarningLabel->setVisible(false);
    ui->newMdpWarningLabel->setVisible(false);
    ui->confirmMdpWarningLabel->setVisible(false);
    ui->modifMdpSuccessLabel->setVisible(false);
    ui->recalculSuccessLabel->setVisible(false);
    ui->reinitialisationSuccessLabel->setVisible(false);
}

void ParametresPage::modifierBudget(){
    ui->budgetSpinBox->setDisabled(false);
}

void ParametresPage::verifierNewBudget(){

    if(!ui->budgetSpinBox->isEnabled()){
        return;
    }
    newBudget = ui->budgetSpinBox->value();
    if(newBudget < BudgetService::totalBudgetsComptes(Session::instance().utilisateurId())){
        ui->bugetWarningLabel->setVisible(true);
        ui->budgetSpinBox->setValue(UtilisateurRepository().trouver(Session::instance().utilisateurId()).budgetMensuel);
        ui->budgetSpinBox->setDisabled(true);
        return;
    }
    else{
        UtilisateurRepository().majBudgetMensuel(UtilisateurRepository().trouver(Session::instance().utilisateurId()), newBudget);
        qWarning() << UtilisateurRepository().trouver(Session::instance().utilisateurId()).budgetMensuel;
        ui->budgetSpinBox->setDisabled(true);
        ui->bugetWarningLabel->setVisible(false);
        return;
    }
}

void ParametresPage::modifierMdp(){
    ui->mdpActuelLine->setDisabled(false);
    ui->newMdpLine->setDisabled(false);
    ui->confirmMdpLine->setDisabled(false);
}

void ParametresPage::verifierMdpModification(){

    if(!ui->mdpActuelLine->isEnabled()){
        return;
    }

    Utilisateur user = UtilisateurRepository().trouver(Session::instance().utilisateurId());

    mdpActuel = ui->mdpActuelLine->text();
    newMdp = ui->newMdpLine->text();
    newMdpConfirmed = ui->confirmMdpLine->text();

    if(QString::fromLatin1(Hasher::hasher(mdpActuel)) != user.motDePasse){
        ui->mdpActuelWarningLabel->setVisible(true);
        return;
    }
    else if(newMdp.length() < 6){
        ui->newMdpWarningLabel->setVisible(true);

        ui->mdpActuelWarningLabel->setVisible(false);
        ui->confirmMdpWarningLabel->setVisible(false);
        ui->modifMdpSuccessLabel->setVisible(false);

        return;
    }
    else if(newMdpConfirmed != newMdp){
        ui->confirmMdpWarningLabel->setVisible(true);

        ui->mdpActuelWarningLabel->setVisible(false);
        ui->newMdpWarningLabel->setVisible(false);
        ui->modifMdpSuccessLabel->setVisible(false);

        return;
    }
    else{
        UtilisateurRepository().majMotDePasse(user, QString::fromLatin1(Hasher::hasher(newMdp)));
        qWarning() << "Mdp modifié avec succès";
        ui->modifMdpSuccessLabel->setVisible(true);

        ui->mdpActuelWarningLabel->setVisible(false);
        ui->newMdpWarningLabel->setVisible(false);
        ui->confirmMdpWarningLabel->setVisible(false);

        for(QLineEdit *line : {ui->mdpActuelLine, ui->newMdpLine, ui->confirmMdpLine}){
            line->setText("");
            line->setDisabled(true);
        }

        return;
    }
}

void ParametresPage::annulerMdpModification(){

    if(!ui->mdpActuelLine->isEnabled()){
        return;
    }

    for(QLineEdit *line : {ui->mdpActuelLine, ui->newMdpLine, ui->confirmMdpLine}){
        line->setText("");
        line->setDisabled(true);
    }

    ui->mdpActuelWarningLabel->setVisible(false);
    ui->newMdpWarningLabel->setVisible(false);
    ui->confirmMdpWarningLabel->setVisible(false);
    ui->modifMdpSuccessLabel->setVisible(false);
}
