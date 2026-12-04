#include "protocole.h"
#include "transport.h"
#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int lire_hash(const char *s,uint32_t *h) {
    if(strlen(s)!=8) return 0;
    for(int k=0;k<8;k++) if(!isxdigit((unsigned char)s[k])) return 0;
    *h=(uint32_t)strtoul(s,NULL,16); return 1;
}
int message_lire(const char *s,Message *m) {
    char buf[MESSAGE_MAX],*v[16]; int n=0,x;
    if(strlen(s)>=sizeof buf || !*s) return 0;
    strcpy(buf,s); v[n++]=buf;
    for(char *p=buf;*p;p++) if(*p=='|') { if(n==16) return 0; *p=0; v[n++]=p+1; }
    if(n<7 || strcmp(v[0],"V1") || !*v[1] || strlen(v[1])>=TAILLE_SESSION) return 0;
    for(const char *p=v[1];*p;p++) if(!isalnum((unsigned char)*p) && *p!='_' && *p!='-') return 0;
    *m=(Message){0}; strcpy(m->session,v[1]);
    if(!config_nombre(v[2],1,MAX_PAIRS,&m->id) || !config_nombre(v[4],2,MAX_JOUEURS,&m->joueurs) || !config_nombre(v[5],2,MAX_PAIRS,&m->total) || !config_nombre(v[6],1,MAX_ALLUMETTES,&m->initial)) return 0;
    if(!strcmp(v[3],"QUIT") || !strcmp(v[3],"ERROR")) { m->type=!strcmp(v[3],"QUIT")?MSG_QUITTER:MSG_ERREUR; return n==7; }
    if(n<9 || !config_nombre(v[7],0,MAX_ALLUMETTES,&x)) return 0;
    m->tour=(unsigned)x;
    if(!strcmp(v[3],"STATE")) { m->type=MSG_ETAT; return n==9 && lire_hash(v[8],&m->hash); }
    if(!strcmp(v[3],"MOVE")) {
        m->type=MSG_COUP;
        return n==13 && m->tour>0 && config_nombre(v[8],1,3,&m->prise) && config_nombre(v[9],1,MAX_ALLUMETTES,&m->avant) && config_nombre(v[10],0,MAX_ALLUMETTES,&m->apres) && lire_hash(v[11],&m->precedent) && lire_hash(v[12],&m->hash);
    }
    return 0;
}
int message_ecrire(const Message *m,char *s,unsigned n) {
    const char *type=m->type==MSG_ETAT?"STATE":m->type==MSG_COUP?"MOVE":m->type==MSG_ERREUR?"ERROR":"QUIT";
    int r=snprintf(s,n,"V1|%s|%d|%s|%d|%d|%d",m->session,m->id,type,m->joueurs,m->total,m->initial);
    if(r<0 || (unsigned)r>=n) return 0;
    int k;
    if(m->type==MSG_COUP) k=snprintf(s+r,n-(unsigned)r,"|%u|%d|%d|%d|%08" PRIx32 "|%08" PRIx32 "\n",m->tour,m->prise,m->avant,m->apres,m->precedent,m->hash);
    else if(m->type==MSG_ETAT) k=snprintf(s+r,n-(unsigned)r,"|%u|%08" PRIx32 "\n",m->tour,m->hash);
    else k=snprintf(s+r,n-(unsigned)r,"\n");
    return k>=0 && (unsigned)k<n-(unsigned)r;
}
/* FNV-1a, encodage explicite independant de l'architecture. Non cryptographique. */
static uint32_t ajouter(uint32_t h,uint32_t x) { for(int k=0;k<4;k++) { h^=(x>>(8*k))&255u; h*=16777619u; } return h; }
uint32_t hash_initial(const Config *c) {
    uint32_t h=2166136261u; for(const unsigned char *p=(const unsigned char *)c->session;*p;p++) { h^=*p; h*=16777619u; }
    h=ajouter(h,(uint32_t)c->nombre); h=ajouter(h,(uint32_t)c->joueurs); return ajouter(h,(uint32_t)c->total);
}
uint32_t hash_coup(uint32_t h,const Jeu *j,int auteur,int prise) {
    h=ajouter(h,(uint32_t)auteur); h=ajouter(h,(uint32_t)prise); h=ajouter(h,j->tour);
    h=ajouter(h,(uint32_t)j->restantes); h=ajouter(h,(uint32_t)j->joueur); return ajouter(h,(uint32_t)j->gagnant);
}
