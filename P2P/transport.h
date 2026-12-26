#ifndef TRANSPORT_H
#define TRANSPORT_H
#include "config.h"
#include <stdint.h>
#include <stddef.h>
#include <sys/select.h>
#define MESSAGE_MAX 256
#define FILE_TCP 8192
#define ENTRANTS_MAX (MAX_PAIRS*3)
typedef struct { int fd, connexion; size_t longueur, envoye; char file[FILE_TCP]; uint64_t prochain; } SortieTCP;
typedef struct { int fd; size_t longueur; char ligne[MESSAGE_MAX]; uint32_t ip; } EntreeTCP;
#include <netinet/in.h>
typedef struct {
    Config config; int fd; struct sockaddr_in adresses[MAX_PAIRS];
    SortieTCP sorties[MAX_PAIRS]; EntreeTCP entrees[ENTRANTS_MAX];
    uint32_t relais; /* sous WSL 2 NAT : IPv4 de Windows, qui relaie les echanges ; sinon 0 */
} Transport;
typedef void (*Reception)(void *,const char *,uint32_t,unsigned);
int transport_ouvrir(Transport *t,const Config *c);
void transport_fermer(Transport *t);
void transport_envoyer(Transport *t,int id,const char *message);
void transport_tick(Transport *t,uint64_t now,Reception cb,void *ctx);
void transport_select(const Transport *t,fd_set *fds,int *max);
uint64_t temps_ms(void);
/* Fonctions internes partagees par TCP et UDP. */
int socket_nonbloquante(int type);
int nonbloquant(int fd);
void tcp_tick(Transport *,uint64_t,Reception,void *);
void tcp_envoyer(Transport *,int,const char *);
void udp_tick(Transport *,Reception,void *);
void udp_envoyer(Transport *,int,const char *);
void udp_fermer(Transport *);
#endif
