#ifndef ALUMETTE_H
#define ALUMETTE_H

/* Etat commun a tous les pairs. Aucun detail graphique ou reseau. */
#define MAX_ALLUMETTES 60
#define MAX_JOUEURS 8

typedef struct {
    int initial;
    int restantes;
    int joueur;       /* joueur dont c'est le tour */
    int joueurs;      /* nombre de joueurs, hors spectateurs */
    int gagnant;      /* 0 tant que la partie n'est pas terminee */
    unsigned int tour; /* 0 au debut, increment apres chaque coup */
} Jeu;

int jeu_initialiser(Jeu *jeu, int nombre);
int jeu_initialiser_multi(Jeu *jeu, int nombre, int joueurs);
int jeu_coup_valide(const Jeu *jeu, int joueur, int prise);
int jeu_jouer(Jeu *jeu, int joueur, int prise);
#endif
