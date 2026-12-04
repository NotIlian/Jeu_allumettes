#include "Allumette/alumette.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    Jeu j;
    assert(!jeu_initialiser(&j,0));
    assert(!jeu_initialiser(&j,61));
    assert(jeu_initialiser(&j,5));
    assert(!jeu_jouer(&j,2,1));
    assert(!jeu_jouer(&j,1,0));
    assert(!jeu_jouer(&j,1,4));
    assert(j.restantes==5 && j.tour==0);
    assert(jeu_jouer(&j,1,3));
    assert(j.restantes==2 && j.joueur==2 && j.tour==1);
    assert(!jeu_jouer(&j,2,3));
    assert(jeu_jouer(&j,2,2));
    assert(j.gagnant==2 && j.restantes==0 && j.tour==2);
    assert(!jeu_jouer(&j,2,1));
    assert(jeu_initialiser(&j,60));
    for(int k=0;k<20;k++) assert(jeu_jouer(&j,j.joueur,3));
    assert(j.gagnant==2 && j.tour==20);
    assert(jeu_initialiser_multi(&j, 6, 3));
    assert(jeu_jouer(&j, 1, 1));
    assert(jeu_jouer(&j, 2, 2));
    assert(j.joueur == 3);
    assert(jeu_jouer(&j, 3, 3));
    assert(j.gagnant == 3);
    puts("Tous les tests du jeu sont passes.");
    return 0;
}
