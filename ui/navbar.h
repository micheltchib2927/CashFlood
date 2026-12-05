#ifndef NAVBAR_H
#define NAVBAR_H

#include <QWidget>

namespace Ui {
    class NavBar;
}

enum Page { Dashboard, Transactions, Budgets, Objectifs, Comptes, Parametres };

class NavBar : public QWidget
{
    Q_OBJECT

public:
    explicit NavBar(QWidget *parent = nullptr);
    ~NavBar();

public slots:
    void setButtonActive(int page);

private:
    Ui::NavBar *ui;

signals:
    void pageDemandee(int page);
    void decoDemandee();
};

#endif // NAVBAR_H
