#ifndef OBJECTIFSPAGE_H
#define OBJECTIFSPAGE_H

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>

class QLabel;
class QPushButton;
class QFrame;
class QHBoxLayout;

class ObjectifsPage : public QWidget
{
    Q_OBJECT

public:
    explicit ObjectifsPage(QWidget* parent = nullptr);

public slots:
    void rafraichir();

private slots:
    void ouvrirDialogCreation();

private:
    void setupUi();
    void chargerObjectifs();
    void viderListeObjectifs();

    QLabel* m_labelVide = nullptr;
    QPushButton* m_btnAjouterObjectif = nullptr;
    QScrollArea* m_scrollObjectifs = nullptr;
    QWidget* m_conteneurObjectifs = nullptr;
    QGridLayout* m_layoutObjectifs = nullptr;
    QFrame* m_carteObjectifs = nullptr;
};

#endif // OBJECTIFSPAGE_H