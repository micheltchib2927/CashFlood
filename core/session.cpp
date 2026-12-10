#include "session.h"
#include "repositories/compterepository.h"
#include <QSettings>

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

    // Dernier compte choisi (conservé entre deux lancements) ; 0 = « Tous les comptes »
    QSettings reglages("CashFlood", "CashFlood");
    const QString cle = QString("compteActif/%1").arg(userId);
    if (!comptes.isEmpty() && reglages.contains(cle)) {
        const int sauve = reglages.value(cle).toInt();
        bool existe = (sauve == 0);
        for (const Compte& c : comptes) {
            if (c.id == sauve) { existe = true; break; }
        }
        if (existe)
            m_compteActifId = sauve;   // compte supprimé entre-temps : on garde la position 1
    }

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
    if (m_utilisateurId != 0) {
        QSettings reglages("CashFlood", "CashFlood");
        reglages.setValue(QString("compteActif/%1").arg(m_utilisateurId), id);
    }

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
