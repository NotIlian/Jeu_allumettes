#ifndef ENVIRONNEMENT_H
#define ENVIRONNEMENT_H
#include <stdint.h>
typedef enum { SYS_LINUX, SYS_WSL1, SYS_WSL2 } Systeme;
typedef struct {
    Systeme systeme;
    int nat;             /* WSL 2 isole derriere Windows (mode reseau par defaut) */
    uint32_t passerelle; /* IPv4 de Windows vue de WSL en NAT (ordre reseau), sinon 0 */
    char distribution[64];
    char libelle[128];   /* texte ASCII pour l'affichage */
} Environnement;
/* Detecte le systeme au premier appel, puis renvoie toujours le meme resultat. */
const Environnement *environnement(void);
/* Nom et IPv4 a donner aux joueurs d'un autre PC (ceux de Windows sous WSL). Vide si inconnus. */
const char *adresse_locale(void);
/* Sous WSL, ouvre le port dans Windows en arriere-plan si ce n'est pas deja fait.
   Tout le reseau local est autorise, car l'IP des autres PC peut changer.
   pairs_udp : "IP:PORT,IP:PORT" pour lancer aussi le relais UDP (WSL 2 NAT), sinon "".
   demander=0 : ne jamais afficher la demande d'accord de Windows.
   Renvoie 0 en cas d'echec du lancement. */
int preparer_windows(int port,const char *pairs_udp,int demander);
/* Fonctions pures, separees pour etre testees sans changer de machine. */
Systeme systeme_depuis_noyau(const char *osrelease,int variable_wsl);
int distribution_depuis_ligne(const char *ligne,char *nom,unsigned taille);
uint32_t passerelle_depuis_ligne(const char *ligne);
#endif
