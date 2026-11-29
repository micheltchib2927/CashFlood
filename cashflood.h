#ifndef CASHFLOOD_H
#define CASHFLOOD_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class CashFlood; }
QT_END_NAMESPACE

class CashFlood : public QMainWindow
{
    Q_OBJECT

public:
    CashFlood(QWidget *parent = nullptr);
    ~CashFlood();

public slots:
    void test();

private:
    Ui::CashFlood *ui;
};
#endif // CASHFLOOD_H
