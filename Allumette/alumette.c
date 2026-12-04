#include "alumette.h"

int jeu_initialiser(Jeu *jeu, int nombre)
{
    return jeu_initialiser_multi(jeu, nombre, 2);
}

int jeu_initialiser_multi(Jeu *jeu, int nombre, int joueurs)
{
    if (!jeu || nombre < 1 || nombre > MAX_ALLUMETTES || joueurs < 2 || joueurs > MAX_JOUEURS)
        return 0;
    *jeu = (Jeu){.initial = nombre, .restantes = nombre, .joueur = 1, .joueurs = joueurs};
    return 1;
}

int jeu_coup_valide(const Jeu *jeu, int joueur, int prise)
{
    return jeu && !jeu->gagnant && jeu->restantes > 0 &&
           (joueur >= 1 && joueur <= jeu->joueurs) && joueur == jeu->joueur &&
           prise >= 1 && prise <= 3 && prise <= jeu->restantes;
}

int jeu_jouer(Jeu *jeu, int joueur, int prise)
{
    if (!jeu_coup_valide(jeu, joueur, prise))
        return 0;
    jeu->restantes -= prise;
    jeu->tour++;
    if (jeu->restantes == 0)
        jeu->gagnant = joueur;
    else
        jeu->joueur = joueur % jeu->joueurs + 1;
    return 1;
}
