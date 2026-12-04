#include <stdio.h>

int main(void)
{
    int allumettes = 10;
    int joueur = 1;
    int prise;
    int c;

    printf("Jeu des allumettes\n");

    printf("Combien d'allumettes dans la partie ? ");

    if (scanf("%d", &allumettes) != 1 || allumettes <= 0)
    {
        printf("Nombre d'allumettes invalide. Initialisation a 10 par defaut.\n");
        allumettes = 10;
    }

    while (allumettes > 0)
    {
        printf("\nIl reste %d allumette(s).\n", allumettes);

        for (int i = 0; i < allumettes; i++)
        {
            printf("| ");
        }

        printf("\n");

        printf("Joueur %d, combien prenez-vous (1, 2 ou 3) ? ",
               joueur);

        if (scanf("%d", &prise) != 1)
        {
            if (feof(stdin))
                return 0;

            printf("Veuillez entrer un nombre entier.\n");

            while ((c = getchar()) != '\n' && c != EOF);

            continue;
        }

        if (prise < 1 || prise > 3)
        {
            printf("Vous devez prendre 1, 2 ou 3 allumettes.\n");
            continue;
        }

        if (prise > allumettes)
        {
            printf("Il ne reste pas assez d'allumettes.\n");
            continue;
        }

        allumettes -= prise;

        if (allumettes == 0)
        {
            printf("\nJoueur %d a pris la derniere allumette "
                   "et a gagne !\n", joueur);
            printf("\n\n\n\nprogram ended successfully\n\n");

            return 0;
        }

        joueur = (joueur == 1) ? 2 : 1;
    }


    return 0;
}