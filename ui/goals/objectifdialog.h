#ifndef OBJECTIFDIALOG_H
#define OBJECTIFDIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>

class QLineEdit;
class QSpinBox;
class QDateEdit;
class QCheckBox;
class QLabel;
class QPushButton;
class QVBoxLayout;

class ObjectifDialog : public QDialog
{
    Q_OBJECT

public:
    // Création
    explicit ObjectifDialog(QWidget* parent = nullptr);
    // Modification
    explicit ObjectifDialog(int objectifId, QWidget* parent = nullptr);

    void accept() override;

private:
    void setupUi();
    void remplirDepuisObjectif();
    void cacherErreurs();
    void afficherErreurs(const QMap<QString, QString>& erreurs);
    QLabel* nouveauLabelErreur(const QString& nomObjet);

    int m_objectifId = 0;
    bool m_modeModification = false;

    QLineEdit* m_editNom = nullptr;
    QSpinBox* m_spinCible = nullptr;
    QCheckBox* m_checkSansEcheance = nullptr;
    QDateEdit* m_dateEcheance = nullptr;
    QSpinBox* m_spinCotise = nullptr;

    QLabel* m_erreurNom = nullptr;
    QLabel* m_erreurCible = nullptr;
    QLabel* m_erreurEcheance = nullptr;
    QLabel* m_erreurCotise = nullptr;
    QLabel* m_erreurGenerale = nullptr;

    QPushButton* m_btnEnregistrer = nullptr;
    QPushButton* m_btnAnnuler = nullptr;
};

#endif // OBJECTIFDIALOG_H
