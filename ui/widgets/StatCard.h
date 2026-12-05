// ============================================================================
//  StatCard.h : petite carte d'indicateur (titre + grande valeur + sous-titre),
//  utilisée sur le tableau de bord (solde total, revenus du mois, etc.).
// ============================================================================
#pragma once

#include <QFrame>

class QLabel;

class StatCard : public QFrame
{
    Q_OBJECT
public:
    explicit StatCard(const QString& title, QWidget* parent = nullptr);

    void setValue(const QString& text);       // grande valeur affichée
    void setSubtitle(const QString& text);    // petit texte sous la valeur
    // Ton de la valeur : "neutral", "income" (vert) ou "expense" (rouge)
    void setTone(const QString& tone);

private:
    QLabel* m_title;
    QLabel* m_value;
    QLabel* m_subtitle;
};
