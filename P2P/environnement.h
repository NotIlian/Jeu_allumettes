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
/* Fonctions pures, separees pour etre testees sans changer de machine. */
Systeme systeme_depuis_noyau(const char *osrelease,int variable_wsl);
int distribution_depuis_ligne(const char *ligne,char *nom,unsigned taille);
uint32_t passerelle_depuis_ligne(const char *ligne);
#endif
