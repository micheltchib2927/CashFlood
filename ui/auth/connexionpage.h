#ifndef CONNEXIONPAGE_H
#define CONNEXIONPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

// Page d'entrée de l'application (T2).
class ConnexionPage : public QWidget
{
    Q_OBJECT

public:
    explicit ConnexionPage(QWidget* parent = nullptr);

signals:
    void connexionReussie();
    void allerInscription();
    void allerMotDePasseOublie();

private slots:
    void seConnecter();
    void afficherErreur(const QString& message);

private:
    void setupUi();
    void masquerErreur();

    QLineEdit* m_nom = nullptr;
    QLineEdit* m_motDePasse = nullptr;
    QLabel* m_erreur = nullptr;
    QPushButton* m_btnConnexion = nullptr;
};

#endif // CONNEXIONPAGE_H
