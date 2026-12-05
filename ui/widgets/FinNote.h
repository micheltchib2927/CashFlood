// ============================================================================
//  FinNote.h : palette de couleurs de l'équipe (charte « FinNote – Design Qt Desktop »)
//  et feuille de style (QSS) commune aux pages du Membre 4 (Accueil + Transactions).
//  Fichier autonome : il ne dépend d'aucun fichier QSS global des autres membres.
//  Les valeurs « clair » viennent du PDF de design ; les valeurs « sombre » en sont dérivées.
// ============================================================================
#pragma once

#include <QColor>
#include <QString>
#include "services/ThemeManager.h"   // ThemeManager::isDark() : thème clair ou sombre

namespace FinNote {

// Petite fonction utilitaire : renvoie la couleur claire ou la couleur sombre selon le thème actif.
inline QColor pick(const char* light, const char* dark)
{
    return QColor(QString::fromLatin1(ThemeManager::isDark() ? dark : light));
}

// --- Couleurs de la charte (nom : clair / sombre) ---
inline QColor background()  { return pick("#F6F3EE", "#14172A"); } // fond principal de la page
inline QColor card()        { return pick("#FFFFFF", "#1E2238"); } // fond des cartes
inline QColor border()      { return pick("#E3DED6", "#2E3454"); } // contour des cartes
inline QColor tableHeader() { return pick("#FAF7F0", "#252A45"); } // fond de l'en-tête de tableau
inline QColor track()       { return pick("#EBE7DE", "#2E3454"); } // rail des barres de progression
inline QColor text()        { return pick("#202430", "#ECEEF8"); } // texte principal
inline QColor muted()       { return pick("#626972", "#9DA3C0"); } // texte secondaire
inline QColor primary()     { return pick("#4C5AD4", "#6F7CF0"); } // boutons principaux, liens
inline QColor danger()      { return pick("#B33A31", "#F08A80"); } // dépenses, dépassements
inline QColor info()        { return pick("#1F5F85", "#6CB8E0"); } // « reste », valeurs en bleu
inline QColor amber()       { return pick("#E8A33C", "#EBB35E"); } // avertissement, consommation élevée
inline QColor bannerBg()    { return pick("#FBEBCA", "#3A2F14"); } // fond du bandeau d'alerte
inline QColor bannerBorder(){ return pick("#E9C582", "#6B5420"); } // contour du bandeau d'alerte
inline QColor bannerText()  { return pick("#5C3B00", "#F3D9A0"); } // texte du bandeau d'alerte
inline QColor income()      { return pick("#1F7A5A", "#6FD0A8"); } // revenus (vert sobre, pour les montants positifs)

// Transforme une couleur en texte « #RRGGBB » utilisable dans un QSS.
inline QString css(const QColor& c) { return c.name(QColor::HexRgb); }

// Feuille de style commune : cartes, titres, boutons, champs, tableaux, bandeau d'alerte, liens.
inline QString pageStyle()
{
    return QStringLiteral(
        // Fond de la page
        "QWidget#finnotePage { background: %1; }"
        // Cartes blanches arrondies avec fin contour
        "QFrame#card { background: %2; border: 1px solid %3; border-radius: 12px; }"
        "QLabel#sectionTitle { color: %5; font-size: 14px; font-weight: 600; background: transparent; border: none; }"
        "QLabel#cardTitle { color: %6; font-size: 12px; background: transparent; border: none; }"
        "QLabel#cardValue { color: %5; font-size: 22px; font-weight: 700; background: transparent; border: none; }"
        "QLabel#cardValue[tone=\"expense\"] { color: %7; }"
        "QLabel#cardValue[tone=\"income\"]  { color: %8; }"
        "QLabel#cardSubtitle, QLabel#mutedLabel, QLabel#pageSubtitle { color: %6; background: transparent; border: none; }"
        "QLabel#pageTitle { color: %5; font-size: 22px; font-weight: 700; background: transparent; }"
        // Bandeau d'alerte ambre
        "QFrame#alertBanner { background: %9; border: 1px solid %10; border-radius: 10px; }"
        "QFrame#alertBanner QLabel { color: %11; background: transparent; border: none; }"
        // Boutons-liens (« Voir les budgets », « Tout voir »)
        "QPushButton[link=\"true\"] { color: %4; background: transparent; border: none; font-weight: 600; padding: 2px 0; }"
        "QPushButton[link=\"true\"]:hover { text-decoration: underline; }"
        "QFrame#alertBanner QPushButton[link=\"true\"] { color: %11; }"
        // Bouton principal (indigo) et boutons secondaires (contour)
        "QPushButton[primary=\"true\"] { background: %4; color: #FFFFFF; border: none; border-radius: 8px; padding: 8px 16px; font-weight: 600; }"
        "QPushButton[primary=\"true\"]:hover { background: %12; }"
        "QPushButton { background: %2; color: %5; border: 1px solid %3; border-radius: 8px; padding: 8px 14px; }"
        "QPushButton:hover { background: %13; }"
        "QPushButton[danger=\"true\"] { color: %7; border: 1px solid %7; }"
        // Champs de saisie et listes déroulantes
        "QLineEdit, QComboBox, QDateEdit { background: %2; color: %5; border: 1px solid %3; border-radius: 8px; padding: 6px 10px; }"
        "QLineEdit:focus, QComboBox:focus, QDateEdit:focus { border: 1px solid %4; }"
        "QComboBox QAbstractItemView { background: %2; color: %5; selection-background-color: %13; selection-color: %5; }"
        "QCheckBox { color: %5; background: transparent; }"
        // Tableaux : en-tête crème, lignes fines, sélection discrète
        "QTableView { background: %2; alternate-background-color: %13; color: %5; border: none; gridline-color: %3;"
        " selection-background-color: %13; selection-color: %5; }"
        "QTableView::item { padding: 6px 8px; border-bottom: 1px solid %3; }"
        "QHeaderView::section { background: %13; color: %6; border: none; border-bottom: 1px solid %3; padding: 8px; font-weight: 600; }"
        // Barres de progression (la couleur de la partie remplie est fixée dans le code)
        "QProgressBar { background: %14; border: none; border-radius: 5px; }"
    )
    .arg(css(background()))     // %1
    .arg(css(card()))           // %2
    .arg(css(border()))         // %3
    .arg(css(primary()))        // %4
    .arg(css(text()))           // %5
    .arg(css(muted()))          // %6
    .arg(css(danger()))         // %7
    .arg(css(info()))           // %8
    .arg(css(bannerBg()))       // %9
    .arg(css(bannerBorder()))   // %10
    .arg(css(bannerText()))     // %11
    .arg(css(primary().darker(115))) // %12 : indigo plus foncé au survol
    .arg(css(tableHeader()))    // %13
    .arg(css(track()));         // %14
}

} // namespace FinNote
