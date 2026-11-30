#include "session.h"
#include "repositories/compterepository.h"

Session& Session::instance(){
    static Session session;
    return session;
}

void Session::connecter(int userId){

    if(userId <= 0){
        return;
    }

    m_utilisateurId = userId;

    QList<Compte> comptes = CompteRepository().liste(userId);
    m_compteActifId = comptes.isEmpty() ? 0 : comptes.first().id;

    periodeActive = 1;

    emit connecte();
}

void Session::deconnecter(){

    m_utilisateurId = 0;
    m_compteActifId = 0;
    periodeActive = 1;

    emit deconnecte();
}

int Session::utilisateurId() const { return m_utilisateurId;}

bool Session::estConnecte() const { return m_utilisateurId != 0;}

int Session::compteActifId() const { return m_compteActifId;}

void Session::setCompteActif(int id){

    if (id < 0 || id == m_compteActifId) {
        return;
    }
    m_compteActifId = id;

    emit compteActifChange(id);
}

int Session::periodeMois() const { return periodeActive;}

void Session::setPeriode(int nbMois){
    if ((nbMois != 1 && nbMois != 3 &&
        nbMois != 6 && nbMois != 12) || nbMois == periodeActive) {
        return;
    }
    periodeActive = nbMois;

    emit periodeChange(nbMois);
}

void Session::notifierDonneesModifiees(){ emit donneesModifiees();}

void Session::notifierComptesModifies(){
    bool compteDisparu = false;

    if (m_utilisateurId != 0 && m_compteActifId != 0) {
        const QList<Compte> comptes = CompteRepository().liste(m_utilisateurId);
        compteDisparu = true;

        for (const Compte& compte : comptes) {
            if (compte.id == m_compteActifId) {
                compteDisparu = false;
                break;
            }
        }
    }

    if (compteDisparu) {
        m_compteActifId = 0;
    }

    emit comptesModifies();

    if (compteDisparu) {
        emit compteActifChange(m_compteActifId);
    }
}

void Session::demanderPage(int page){ emit navigationDemandee(page);}
