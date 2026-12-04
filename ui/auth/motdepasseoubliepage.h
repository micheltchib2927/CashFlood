#ifndef MOTDEPASSEOUBLIEPAGE_H
#define MOTDEPASSEOUBLIEPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QStackedWidget;

// Récupération du mot de passe en deux étapes (T2).
class MotDePasseOubliePage : public QWidget
{
    Q_OBJECT

public:
    explicit MotDePasseOubliePage(QWidget* parent = nullptr);

signals:
    void retourConnexion(QString message);

private slots:
    void verifierIdentite();
    void enregistrerNouveauMotDePasse();
    void revenirConnexion();

private:
    void setupUi();
    QWidget* construireEtapeUn();
    QWidget* construireEtapeDeux();

    QStackedWidget* m_etapes = nullptr;

    QLineEdit* m_nom = nullptr;
    QLineEdit* m_repas = nullptr;
    QLabel* m_erreurEtapeUn = nullptr;

    QLineEdit* m_nouveau = nullptr;
    QLineEdit* m_confirmation = nullptr;
    QLabel* m_erreurEtapeDeux = nullptr;

    QString m_nomVerifie;
};

#endif // MOTDEPASSEOUBLIEPAGE_H
