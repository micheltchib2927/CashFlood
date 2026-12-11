#ifndef REINITIALISERDIALOG_H
#define REINITIALISERDIALOG_H

#include <QDialog>

namespace Ui {
class ReinitialiserDialog;
}

class ReinitialiserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReinitialiserDialog(QWidget *parent = nullptr);
    ~ReinitialiserDialog();

private:
    Ui::ReinitialiserDialog *ui;
};

#endif // REINITIALISERDIALOG_H
