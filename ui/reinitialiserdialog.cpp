#include "reinitialiserdialog.h"
#include "ui_reinitialiserdialog.h"
#include "repositories/utilisateurrepository.h"
#include <QMessageBox>
#include "core/session.h"

ReinitialiserDialog::ReinitialiserDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ReinitialiserDialog)
{
    ui->setupUi(this);

    connect(ui->reinitialiserButton,
            &QPushButton::clicked,
            this,
            [this]() {
        if (!UtilisateurRepository().reinitialiserDonnees(Session::instance().utilisateurId())) {
                QMessageBox::warning(this, "Erreur", "La réinitialisation a échoué.");
                return;
        }
        Session::instance().notifierDonneesModifiees();
        accept();
    });
}

ReinitialiserDialog::~ReinitialiserDialog()
{
    delete ui;
}
