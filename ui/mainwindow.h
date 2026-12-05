#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

namespace Ui {
    class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    QString getTitrePage(int page);
    void afficherPage(int page);

private:
    Ui::MainWindow* ui;

};

#endif // MAINWINDOW_H
