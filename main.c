#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "symtab.h"
#include "parser.h"
#include "codegen.h" /* NOUVEAU */

int main(int argc, char **argv) {
    const char *nomFichier;
    FILE *f;
    int resultat;

    if (argc >= 2) {
        nomFichier = argv[1];
    } else {
        nomFichier = "tests/test_erreur_sem.pas";
    }

    f = fopen(nomFichier, "r");
    if (!f) {
        fprintf(stderr, "Impossible d'ouvrir le fichier : %s\n", nomFichier);
        return 1;
    }

    initTables();
    initLexer(f, nomFichier);

    printf("--- Debut de l'analyse ---\n");
    resultat = parseProgramme();

    afficherTableIds();
    afficherTableSymboles();

    if (resultat == 0) {
        afficherCode(); /* NOUVEAU : Affiche le code intermédiaire */
        printf("\nSucces : Le programme est correct.\n");
    }

    fclose(f);
    printf("\nAppuyez sur Entree pour quitter...\n");
    getchar();
    return resultat;
}
