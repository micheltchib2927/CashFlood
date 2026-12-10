#ifndef PARAMETRESPAGE_H
#define PARAMETRESPAGE_H

#include <QWidget>
#include "repositories/utilisateurrepository.h"
#include "core/session.h"

namespace Ui {
class ParametresPage;
}

class ParametresPage : public QWidget
{
    Q_OBJECT

public:
    explicit ParametresPage(QWidget *parent = nullptr);
    ~ParametresPage();
    void rafraichir();
    void modifierBudget();
    void verifierNewBudget();
    void modifierMdp();
    void verifierMdpModification();
    void annulerMdpModification();
    void recalculerCompteurs();
    void reinitialiserDonnees();

private:
    Ui::ParametresPage *ui;
    int newBudget;
    QString mdpActuel;
    QString newMdp;
    QString newMdpConfirmed;
};

#endif // PARAMETRESPAGE_H
