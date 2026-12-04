#include "alumette.h"

int jeu_initialiser(Jeu *jeu, int nombre)
{
    if (!jeu || nombre < 1 || nombre > MAX_ALLUMETTES)
        return 0;
    *jeu = (Jeu){.initial = nombre, .restantes = nombre, .joueur = 1};
    return 1;
}

int jeu_coup_valide(const Jeu *jeu, int joueur, int prise)
{
    return jeu && !jeu->gagnant && jeu->restantes > 0 &&
           (joueur == 1 || joueur == 2) && joueur == jeu->joueur &&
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
        jeu->joueur = (joueur == 1) ? 2 : 1;
    return 1;
}
