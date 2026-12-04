#ifndef ALUMETTE_H
#define ALUMETTE_H

/* Etat commun a tous les pairs. Aucun detail graphique ou reseau. */
#define MAX_ALLUMETTES 60

typedef struct {
    int initial;
    int restantes;
    int joueur;       /* 1 ou 2 : joueur dont c'est le tour */
    int gagnant;      /* 0 tant que la partie n'est pas terminee */
    unsigned int tour; /* 0 au debut, increment apres chaque coup */
} Jeu;

int jeu_initialiser(Jeu *jeu, int nombre);
int jeu_coup_valide(const Jeu *jeu, int joueur, int prise);
int jeu_jouer(Jeu *jeu, int joueur, int prise);
#endif
