#include "transport.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#define ENTETE_MAX 24 /* "255.255.255.255:65535\n" */
/* Sous WSL 2 NAT, windows/relais_udp.ps1 transmet les datagrammes des autres PC.
   Une ligne "IP:PORT" precede alors le message : destinataire a l'aller, source au retour. */
static void vers_relais(Transport *t,const char *s,size_t n) {
    struct sockaddr_in r={.sin_family=AF_INET,.sin_port=htons(t->config.port),.sin_addr.s_addr=t->relais};
    sendto(t->fd,s,n,0,(struct sockaddr *)&r,sizeof r);
}
static int est_local(const struct sockaddr_in *a) { return ntohl(a->sin_addr.s_addr)>>24==127; }
void udp_envoyer(Transport *t,int id,const char *s) {
    const struct sockaddr_in *a=&t->adresses[id-1];
    if(t->relais && !est_local(a)) {
        char buf[ENTETE_MAX+MESSAGE_MAX];
        int n=snprintf(buf,sizeof buf,"%s:%d\n%s",t->config.pairs[id-1].ip,t->config.pairs[id-1].port,s);
        if(n>0 && n<(int)sizeof buf) vers_relais(t,buf,(size_t)n);
        return;
    }
    sendto(t->fd,s,strlen(s),0,(const struct sockaddr *)a,sizeof *a);
}
void udp_fermer(Transport *t) { if(t->relais) vers_relais(t,"FIN\n",4); }
/* Retire l'entete du relais et remplace a par la vraie source. Renvoie sa longueur, 0 si invalide. */
static size_t lire_entete(const char *buf,size_t n,struct sockaddr_in *a) {
    const char *fin=memchr(buf,'\n',n<ENTETE_MAX?n:ENTETE_MAX); char e[ENTETE_MAX+1]; int port;
    if(!fin) return 0;
    size_t l=(size_t)(fin-buf); memcpy(e,buf,l); e[l]=0;
    char *sep=strchr(e,':'); if(!sep) return 0;
    *sep++=0;
    if(!config_nombre(sep,1,65535,&port) || inet_pton(AF_INET,e,&a->sin_addr)!=1) return 0;
    a->sin_port=htons(port); return l+1;
}
void udp_tick(Transport *t,Reception cb,void *ctx) {
    /* Limite par iteration pour ne pas affamer X11. */
    for(int k=0;k<128;k++) {
        char tampon[ENTETE_MAX+MESSAGE_MAX+1],*buf=tampon; struct sockaddr_in a; socklen_t len=sizeof a;
        ssize_t n=recvfrom(t->fd,tampon,sizeof tampon-1,0,(struct sockaddr *)&a,&len);
        if(n<0) break;
        if(t->relais && a.sin_addr.s_addr==t->relais && ntohs(a.sin_port)==t->config.port) {
            size_t l=lire_entete(tampon,(size_t)n,&a); if(!l) continue;
            buf+=l; n-=(ssize_t)l;
        }
        if(n<2 || n>=MESSAGE_MAX || buf[n-1]!='\n' || memchr(buf,'\0',(size_t)n) || memchr(buf,'\n',(size_t)n-1)) continue;
        buf[n-1]=0; cb(ctx,buf,a.sin_addr.s_addr,ntohs(a.sin_port));
    }
}
