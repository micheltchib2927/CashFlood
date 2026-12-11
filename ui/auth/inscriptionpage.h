#ifndef INSCRIPTIONPAGE_H
#define INSCRIPTIONPAGE_H

#include <QMap>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

// Formulaire d'inscription à 6 champs (T2).
class InscriptionPage : public QWidget
{
    Q_OBJECT

public:
    explicit InscriptionPage(QWidget* parent = nullptr);

signals:
    void connexionReussie();
    void retourConnexion(QString message);

private slots:
    void sInscrire();
    void revenirConnexion();

private:
    void setupUi();
    void afficherErreurs(const QMap<QString, QString>& erreurs);
    void masquerErreurs();
    void choisirCouleur(int index);

    QLineEdit* m_nom = nullptr;
    QLineEdit* m_motDePasse = nullptr;
    QLineEdit* m_nomCompte = nullptr;
    QSpinBox* m_budget = nullptr;
    QComboBox* m_couleur = nullptr;
    QLineEdit* m_repas = nullptr;

    QLabel* m_erreurNom = nullptr;
    QLabel* m_erreurMotDePasse = nullptr;
    QLabel* m_erreurNomCompte = nullptr;
    QLabel* m_erreurBudget = nullptr;
    QLabel* m_erreurCouleur = nullptr;
    QLabel* m_erreurRepas = nullptr;
    QLabel* m_erreurGenerale = nullptr;
};

#endif // INSCRIPTIONPAGE_H
