#ifndef PROTOCOLE_H
#define PROTOCOLE_H
#include "config.h"
#include <stdint.h>
typedef enum { MSG_ETAT, MSG_COUP, MSG_QUITTER, MSG_ERREUR } TypeMessage;
typedef struct {
    TypeMessage type; char session[TAILLE_SESSION]; int id,joueurs,total,initial;
    unsigned tour; int prise,avant,apres; uint32_t hash,precedent;
} Message;
int message_lire(const char *s,Message *m);
int message_ecrire(const Message *m,char *s,unsigned n);
uint32_t hash_initial(const Config *c);
uint32_t hash_coup(uint32_t h,const Jeu *j,int auteur,int prise);
#endif
