#include "cashflood.h"
#include "ui_cashflood.h"

CashFlood::CashFlood(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::CashFlood)
{
    ui->setupUi(this);
}

CashFlood::~CashFlood()
{
    delete ui;
}

