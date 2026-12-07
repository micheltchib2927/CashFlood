// ============================================================================
//  ResultatRepo.h : petit utilitaire du Membre 4 (en-tête seul, aucun .cpp).
//  Les dépôts du Membre 1 (OperationRepository, CategorieRepository...) peuvent renvoyer
//  un bool, un identifiant entier ou rien (void) selon son choix. Cette fonction unique
//  « appeler » accepte les trois cas et répond toujours par vrai (succès) ou faux (échec).
//  Elle évite donc de dépendre du type exact de retour et protège la compilation.
// ============================================================================
#pragma once

#include <type_traits>   // std::enable_if, std::is_same, std::decay : outils de choix à la compilation

namespace ResultatRepo {

// Cas 1 : la fonction renvoie un bool -> on le rend tel quel.
template <class T>
typename std::enable_if<std::is_same<T, bool>::value, bool>::type interpreter(const T& valeur)
{
    return valeur;   // vrai = succès
}

// Cas 2 : la fonction renvoie un nombre (identifiant créé, nombre de lignes modifiées...).
// Un nombre strictement positif signifie « ça a marché » ; 0 ou négatif = échec.
template <class T>
typename std::enable_if<!std::is_same<T, bool>::value && std::is_arithmetic<T>::value, bool>::type
interpreter(const T& valeur)
{
    return valeur > 0;
}

// Aiguilleur : le cas général (la fonction renvoie une valeur) passe par interpreter().
template <class R>
struct Lanceur
{
    template <class F>
    static bool aller(F& fonction) { return interpreter(fonction()); }
};

// Cas particulier : la fonction ne renvoie rien (void). On l'appelle et on considère que c'est réussi.
template <>
struct Lanceur<void>
{
    template <class F>
    static bool aller(F& fonction) { fonction(); return true; }
};

// Fonction publique : appeler([&]() { return OperationRepository::ajouter(op); })
template <class F>
bool appeler(F fonction)
{
    // decay retire const/référence du type renvoyé ; decay<void> reste void.
    return Lanceur<typename std::decay<decltype(fonction())>::type>::aller(fonction);
}

} // namespace ResultatRepo
