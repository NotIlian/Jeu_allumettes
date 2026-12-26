#include "p2p.h"
#include <stdio.h>
#include <string.h>
#define PERIODE 250u
#define TIMEOUT 3500u
static Message base(const P2P *p,TypeMessage type) {
    Message m={.type=type,.id=p->config.id,.joueurs=p->config.joueurs,.total=p->config.total,.initial=p->config.nombre}; strcpy(m.session,p->config.session); return m;
}
static void envoyer(P2P *p,int id,const Message *m) { char s[MESSAGE_MAX]; if(message_ecrire(m,s,sizeof s)) transport_envoyer(&p->transport,id,s); }
static void diffuser(P2P *p,const Message *m) { for(int id=1;id<=p->config.total;id++) envoyer(p,id,m); }
static void etat(P2P *p) { Message m=base(p,MSG_ETAT); m.tour=p->jeu->tour; m.hash=p->hashes[m.tour]; diffuser(p,&m); }
static void arret(P2P *p,const char *s,int id) { if(!p->erreur) { p->erreur=1; snprintf(p->raison,sizeof p->raison,"%s (pair %d)",s,id); fprintf(stderr,"P2P: %s\n",p->raison); } }
static void refuser(P2P *p,const char *s,int id) { p->refusees++; if(p->refusees<=20) fprintf(stderr,"P2P: message refuse (%s, pair %d)\n",s,id); }
static void verifier(P2P *p) {
    for(int k=0;k<p->config.total;k++) {
        if(k+1==p->config.id) continue;
        const Pair *q=&p->pairs[k];
        if(q->connu && q->tour<=p->jeu->tour && q->hash!=p->hashes[q->tour]) arret(p,"Divergence d'etat",k+1);
    }
}
static void recevoir(void *ctx,const char *s,uint32_t ip,unsigned port) {
    P2P *p=ctx; Message m;
    if(p->erreur) return;
    if(!message_lire(s,&m)) { refuser(p,"format",0); return; }
    if(strcmp(m.session,p->config.session) || m.id==p->config.id || m.id>p->config.total) return;
    const struct sockaddr_in *a=&p->transport.adresses[m.id-1];
    /* Sous WSL 2 NAT, Windows relaie les connexions TCP : l'IP d'origine est perdue.
       Le relais UDP, lui, transmet la vraie source, controlee normalement. */
    int relaye=p->config.mode==MODE_TCP && p->transport.relais && ip==p->transport.relais;
    if((ip!=a->sin_addr.s_addr && !relaye) || (p->config.mode==MODE_UDP && port!=(unsigned)p->config.pairs[m.id-1].port)) { refuser(p,"adresse source",m.id); return; }
    if(m.joueurs!=p->config.joueurs || m.total!=p->config.total || m.initial!=p->config.nombre) { arret(p,"Configuration differente",m.id); return; }
    if(m.type==MSG_ERREUR) { arret(p,"Erreur signalee par un pair",m.id); return; }
    if(m.type==MSG_QUITTER) { arret(p,"Pair a quitte",m.id); return; }
    Pair *q=&p->pairs[m.id-1];
    if(m.type==MSG_ETAT) {
        if(m.tour>(unsigned)p->jeu->initial) { refuser(p,"tour impossible",m.id); return; }
        if(m.tour<=p->jeu->tour && m.hash!=p->hashes[m.tour]) { arret(p,"Divergence d'etat",m.id); return; }
        if(q->connu && m.tour<q->tour) return; /* Etat UDP ancien : ne pas revenir en arriere. */
        if(q->connu && m.tour==q->tour && q->hash!=m.hash) { arret(p,"Etats contradictoires",m.id); return; }
        *q=(Pair){.connu=1,.tour=m.tour,.hash=m.hash,.derniere_vue=temps_ms()}; verifier(p); return;
    }
    if(m.tour<=p->jeu->tour) {
        const Message *h=&p->historique[m.tour];
        if(h->id==m.id && h->prise==m.prise && h->avant==m.avant && h->apres==m.apres && h->precedent==m.precedent && h->hash==m.hash) etat(p);
        else refuser(p,"ancien coup contradictoire",m.id);
        return;
    }
    if(m.tour!=p->jeu->tour+1) return; /* Coup futur : retransmis par son auteur. */
    Jeu copie=*p->jeu;
    if(m.avant!=copie.restantes || m.precedent!=p->hashes[copie.tour] || !jeu_jouer(&copie,m.id,m.prise) || m.apres!=copie.restantes || m.hash!=hash_coup(m.precedent,&copie,m.id,m.prise)) { refuser(p,"coup invalide",m.id); return; }
    *p->jeu=copie; p->historique[m.tour]=m; p->hashes[m.tour]=m.hash;
    verifier(p); etat(p);
}
int p2p_ouvrir(P2P *p,const Config *c,Jeu *jeu) {
    char e[120]; if(c->mode==MODE_LOCAL || !config_valide(c,e,sizeof e)) return 0;
    memset(p,0,sizeof *p); p->config=*c; p->jeu=jeu;
    if(!jeu_initialiser_multi(jeu,c->nombre,c->joueurs)) return 0;
    p->hashes[0]=hash_initial(c); return transport_ouvrir(&p->transport,c);
}
void p2p_fermer(P2P *p) { Message m=base(p,MSG_QUITTER); diffuser(p,&m); transport_tick(&p->transport,temps_ms(),recevoir,p); transport_fermer(&p->transport); }
int p2p_synchronise(const P2P *p) {
    if(p->erreur) return 0;
    uint64_t now=temps_ms();
    for(int k=0;k<p->config.total;k++) {
        if(k+1==p->config.id) continue;
        const Pair *q=&p->pairs[k];
        if(!q->connu || now-q->derniere_vue>TIMEOUT || q->tour!=p->jeu->tour || q->hash!=p->hashes[p->jeu->tour]) return 0;
    }
    return 1;
}
int p2p_peut_jouer(const P2P *p) { return p2p_synchronise(p) && !p->jeu->gagnant && p->config.id==p->jeu->joueur; }
int p2p_jouer(P2P *p,int prise) {
    if(!p2p_peut_jouer(p)) return 0;
    Message m=base(p,MSG_COUP); m.prise=prise; m.avant=p->jeu->restantes; m.precedent=p->hashes[p->jeu->tour];
    if(!jeu_jouer(p->jeu,m.id,prise)) return 0;
    m.tour=p->jeu->tour; m.apres=p->jeu->restantes; m.hash=hash_coup(m.precedent,p->jeu,m.id,prise);
    p->historique[m.tour]=m; p->hashes[m.tour]=m.hash;
    diffuser(p,&m); etat(p); return 1;
}
void p2p_tick(P2P *p) {
    uint64_t now=temps_ms(); transport_tick(&p->transport,now,recevoir,p);
    if(now<p->prochain) return;
    p->prochain=now+PERIODE;
    if(p->erreur) { Message m=base(p,MSG_ERREUR); diffuser(p,&m); return; }
    etat(p);
    /* Chaque auteur retransmet son plus ancien coup non confirme par chaque pair. */
    for(int k=0;k<p->config.total;k++) {
        if(k+1==p->config.id) continue;
        Pair *q=&p->pairs[k]; unsigned debut=q->connu?q->tour+1:1;
        for(unsigned n=debut;n<=p->jeu->tour;n++) if(p->historique[n].id==p->config.id) { envoyer(p,k+1,&p->historique[n]); break; }
    }
}
void p2p_statut(const P2P *p,char *s,unsigned n) {
    if(p->erreur) { snprintf(s,n,"%s",p->raison); return; }
    int connectes=0; uint64_t now=temps_ms();
    for(int k=0;k<p->config.total;k++) if(k+1!=p->config.id && p->pairs[k].connu && now-p->pairs[k].derniere_vue<=TIMEOUT) connectes++;
    if(connectes<p->config.total-1) snprintf(s,n,"Attente pairs : %d/%d",connectes,p->config.total-1);
    else if(!p2p_synchronise(p)) snprintf(s,n,"Synchronisation du tour %u...",p->jeu->tour);
    else if(p->jeu->gagnant) snprintf(s,n,"Partie terminee, etats identiques");
    else if(p2p_peut_jouer(p)) snprintf(s,n,"Synchronise - a vous de jouer");
    else snprintf(s,n,"Synchronise - attente J%d",p->jeu->joueur);
}
