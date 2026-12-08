#include <stdio.h>
#include "codegen.h"

#define MAX_CODE 2048

typedef struct {
    char instruction[32];
    int argument;
    int aArgument;
} Instruction;

static Instruction codeGenere[MAX_CODE];
static int nbInstructions = 0;

void genererCode(const char *instruction, int argument) {
    if (nbInstructions >= MAX_CODE) return;

    snprintf(codeGenere[nbInstructions].instruction, sizeof(codeGenere[nbInstructions].instruction), "%s", instruction);

    if (argument != -1) {
        codeGenere[nbInstructions].argument = argument;
        codeGenere[nbInstructions].aArgument = 1;
    } else {
        codeGenere[nbInstructions].aArgument = 0;
    }
    nbInstructions++;
}

void afficherCode(void) {
    int i;
    printf("\n===== CODE INTERMEDIAIRE (Machine a Pile) =====\n");
    for (i = 0; i < nbInstructions; i++) {
        if (codeGenere[i].aArgument) {
            printf("%03d : %-8s %d\n", i, codeGenere[i].instruction, codeGenere[i].argument);
        } else {
            printf("%03d : %-8s\n", i, codeGenere[i].instruction);
        }
    }
    printf("===============================================\n");
}
