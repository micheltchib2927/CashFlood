#ifndef COMPTESPAGE_H
#define COMPTESPAGE_H

#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;

// T8 — Page de gestion des comptes : liste par position, création,
// modification, suppression et réorganisation (↑ ↓).
class ComptesPage : public QWidget
{
    Q_OBJECT

public:
    explicit ComptesPage(QWidget* parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void creerCompte();
    void modifierCompte(int compteId);
    void supprimerCompte(int compteId);
    void monterCompte(int compteId);
    void descendreCompte(int compteId);

private:
    void setupUi();
    void mettreAJourResume();

    QTableWidget* m_table = nullptr;
    QLabel* m_resume = nullptr;
    QPushButton* m_btnNouveau = nullptr;
};

#endif // COMPTESPAGE_H
