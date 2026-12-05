#ifndef COMPTEDIALOG_H
#define COMPTEDIALOG_H

#include <QDialog>

class QLabel;
class QLineEdit;
class QSpinBox;

// Formulaire nom + budget alloué. La couleur est attribuée automatiquement
// par Palette::suivante (pas de champ couleur ici, cf. fiche T8).
class CompteDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CompteDialog(QWidget* parent = nullptr);

    void setValeurs(const QString& nom, int budgetMensuel);
    void afficherErreur(const QString& message);

    QString nom() const;
    int budget() const;

private:
    QLineEdit* m_nom = nullptr;
    QSpinBox* m_budget = nullptr;
    QLabel* m_titre = nullptr;
    QLabel* m_erreur = nullptr;
};

#endif // COMPTEDIALOG_H
