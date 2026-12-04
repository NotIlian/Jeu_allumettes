#include "Allumette/alumette.h"
#include "IHM/ihm.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>

static int mode_console(void)
{
    Jeu jeu;
    int nombre = 10, prise, c;
    printf("Combien d'allumettes (1-%d) ? ", MAX_ALLUMETTES);
    if (scanf("%d", &nombre) != 1 || !jeu_initialiser(&jeu, nombre))
    {
        jeu_initialiser(&jeu, 10);
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }
    while (!jeu.gagnant)
    {
        printf("\nIl reste %d allumette(s).\n", jeu.restantes);
        for (int k = 0; k < jeu.restantes; k++)
            printf("| ");
        printf("\nJoueur %d, combien prenez-vous (1, 2 ou 3) ? ", jeu.joueur);
        if (scanf("%d", &prise) != 1)
        {
            if (feof(stdin))
                return 0;
            while ((c = getchar()) != '\n' && c != EOF)
            {
            }
            puts("Entrez un entier.");
            continue;
        }
        if (!jeu_jouer(&jeu, jeu.joueur, prise))
            puts("Prise invalide.");
    }
    printf("Joueur %d a gagne !\n", jeu.gagnant);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--console") == 0)
        return mode_console();
    if (argc == 2 && strcmp(argv[1], "--help") == 0)
    {
        printf("Usage : %s [--console | --help]\n", argv[0]);
        return 0;
    }
    if (argc != 1)
    {
        fprintf(stderr, "Option inconnue. Utilisez --help.\n");
        return 1;
    }
    Jeu jeu;
    jeu_initialiser(&jeu, 10);
    IHM *ihm = ihm_ouvrir();
    if (!ihm)
    {
        fprintf(stderr, "Impossible d'ouvrir X11. Utilisez --console ou activez WSLg/X11.\n");
        return 1;
    }
    char statut[80] = "Deux joueurs sur ce PC";
    VueIHM vue = {.jeu = &jeu, .joueur_local = 0, .autoriser_coup = 1, .autoriser_rejouer = 1, .statut = statut};
    int fd = ihm_fd(ihm), code = 0, fini = 0;
    ihm_afficher(ihm, &vue);
    /* Les futures sockets P2P seront ajoutees a cet ensemble de descripteurs. */
    if (fd < 0 || fd >= FD_SETSIZE)
    {
        ihm_fermer(ihm);
        return 1;
    }
    while (!fini)
    {
        while (!fini && ihm_evenements_en_attente(ihm))
        {
            ActionIHM a = ihm_evenement(ihm, &vue);
            if (a.type == IHM_QUITTER)
                fini = 1;
            else if (a.type == IHM_PRENDRE)
            {
                int joueur = jeu.joueur;
                if (jeu_jouer(&jeu, joueur, a.valeur))
                {
                    snprintf(statut, sizeof statut, "J%d a pris %d batonnet(s)", joueur, a.valeur);
                    ihm_afficher(ihm, &vue);
                }
            }
            else if (a.type == IHM_REJOUER && jeu_initialiser(&jeu, a.valeur))
            {
                snprintf(statut, sizeof statut, "Nouvelle partie locale");
                ihm_afficher(ihm, &vue);
            }
        }
        if (fini)
            break;
        fd_set lecture;
        FD_ZERO(&lecture);
        FD_SET(fd, &lecture);
        if (select(fd + 1, &lecture, NULL, NULL, NULL) < 0)
        {
            if (errno == EINTR)
                continue;
            perror("select");
            code = 1;
            break;
        }
    }
    ihm_fermer(ihm);
    return code;
}
