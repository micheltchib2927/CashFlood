// ============================================================================
//  CarteChiffre.h : une carte « titre + montant + sous-titre », réutilisée 3 fois sur l'Accueil
//  (budget initial, consommé, restant).  Aucune couleur n'est écrite ici (R17) : le ton de la
//  valeur est une propriété « ton » lue par style.qss.
// ============================================================================
#pragma once

#include <QFrame>   // QFrame : un cadre rectangulaire

class QLabel;       // déclaration anticipée : évite d'inclure <QLabel> dans l'en-tête

class CarteChiffre : public QFrame
{
    Q_OBJECT   // nécessaire pour que Qt gère les signaux/slots de la classe
public:
    // « titre » : texte du haut (ex. « Budget initial »).
    explicit CarteChiffre(const QString& titre, QWidget* parent = nullptr);

    void setMontant(int montant);                 // affiche le montant formaté (« 150 000 FCFA »)
    void setSousTitre(const QString& texte);      // petite ligne sous le montant (vide = masquée)
    // Ton de la valeur, lu par style.qss : « neutre », « depense » (rouge) ou « restant » (bleu).
    void setTon(const QString& ton);

private:
    QLabel* m_titre;       // titre de la carte
    QLabel* m_valeur;      // grand montant
    QLabel* m_sousTitre;   // petit texte complémentaire
};
