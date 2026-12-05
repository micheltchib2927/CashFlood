#ifndef CLOTUREDIALOG_H
#define CLOTUREDIALOG_H

#include <QDialog>

// Fenêtre du chapitre 4.12 : trois boutons (Exporter…, Continuer sans
// exporter, Plus tard). Le service se charge d'écrire le CSV et de remettre
// les compteurs à zéro après la réponse.
class ClotureDialog : public QDialog
{
    Q_OBJECT

public:
    enum Choix {
        Exporter,
        Continuer,
        PlusTard
    };

    explicit ClotureDialog(const QString& libelleCompteurs, QWidget* parent = nullptr);

    Choix choix() const;

private:
    Choix m_choix = PlusTard;
};

#endif // CLOTUREDIALOG_H
