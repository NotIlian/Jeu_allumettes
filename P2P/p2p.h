#ifndef P2P_H
#define P2P_H
#include "pair.h"
#include "transport.h"
typedef struct {
    Config config; Transport transport; Jeu *jeu; Pair pairs[MAX_PAIRS];
    Message historique[MAX_ALLUMETTES+1]; uint32_t hashes[MAX_ALLUMETTES+1];
    uint64_t prochain; int erreur, refusees; char raison[120];
} P2P;
int p2p_ouvrir(P2P *p,const Config *c,Jeu *jeu);
void p2p_fermer(P2P *p);
void p2p_tick(P2P *p);
int p2p_synchronise(const P2P *p);
int p2p_peut_jouer(const P2P *p);
int p2p_jouer(P2P *p,int prise);
void p2p_statut(const P2P *p,char *s,unsigned n);
#endif
