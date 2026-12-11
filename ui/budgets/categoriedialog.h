#ifndef CATEGORIEDIALOG_H
#define CATEGORIEDIALOG_H

#include <QDialog>
#include <QMap>
#include "models/categories.h"
#include "services/categorieservice.h"

class QLineEdit;
class QSpinBox;
class QComboBox;
class QLabel;
class QPushButton;
class QWidget;
class QHBoxLayout;
class QVBoxLayout;

class CategorieDialog : public QDialog
{
    Q_OBJECT

public:
    enum Mode { Creation, Modification };

    explicit CategorieDialog(Mode mode, int categorieId = 0, QWidget* parent = nullptr);
    ~CategorieDialog() override;

    DonneesCategorie donneesCategorie() const;
    void accept() override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setupUi();
    void chargerComptes();
    void chargerCategoriesExistantes(); // pour pré-remplir en modification
    void mettreAJourMaxPlafond();
    void afficherErreurs(const QMap<QString, QString>& erreurs);
    void cacherTousMessagesErreur();

    Mode m_mode;
    int m_categorieId = 0;

    // Champs
    QLineEdit* m_editNom = nullptr;
    QLabel* m_labelErreurNom = nullptr;

    QWidget* m_conteneurCouleurs = nullptr;
    QLabel* m_labelErreurCouleur = nullptr;
    QString m_couleurSelectionnee;

    QSpinBox* m_spinPlafond = nullptr;
    QLabel* m_labelMaxPlafond = nullptr;
    QLabel* m_labelErreurPlafond = nullptr;

    QComboBox* m_comboCompte = nullptr;
    QLabel* m_labelErreurCompte = nullptr;

    QSpinBox* m_spinSeuilAlerte = nullptr;
    QLabel* m_labelErreurSeuil = nullptr;

    // Boutons
    QPushButton* m_btnEnregistrer = nullptr;
    QPushButton* m_btnAnnuler = nullptr;
};

#endif // CATEGORIEDIALOG_H
