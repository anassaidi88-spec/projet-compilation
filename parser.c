#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "lexer.h"
#include "symtab.h"
#include "codegen.h"

static Token tokCourant;
static int adresseMemoire = 0;
static int compteurEtiquettes = 0; /* Compteur pour le if et le while */

static void avancer(void) {
    tokCourant = getNextToken();
}

static void match(int codeAttendu, const char *nomAttendu) {
    if (tokCourant.code == codeAttendu) {
        avancer();
    } else {
        fprintf(stderr, "Erreur syntaxique ligne %d : attendu '%s', trouvé '%s' (%s)\n",
                tokCourant.ligne, nomAttendu, tokCourant.lexeme, tokenName(tokCourant.code));
        exit(1);
    }
}

/* Prototypes */
static void parseDcl(void);
static Type parseType(void);
static void parseInstComposee(void);
static void parseInst(void);
static void parseListeInst(void);
static void parseI(void);
static Type parseExp(void);
static Type parseExpSimple(void);
static Type parseTerme(void);
static Type parseFacteur(void);

int parseProgramme(void) {
    adresseMemoire = 0;
    compteurEtiquettes = 0; /* Réinitialisation */
    avancer();

    match(TOK_PROGRAM, "program");
    match(TOK_ID, "identificateur");
    match(TOK_SEMI, ";");

    parseDcl();
    parseInstComposee();
    match(TOK_DOT, ".");

    /* On ajoute HALT à la fin du programme */
    genererCode("HALT", -1);

    if (tokCourant.code != TOK_EOF) {
        fprintf(stderr, "Erreur syntaxique ligne %d : fin de fichier attendue\n", tokCourant.ligne);
        return 1;
    }

    printf("\n[Analyse] Programme valide !\n");
    return 0;
}

static void parseDcl(void) {
    while (tokCourant.code == TOK_VAR) {
        avancer();
        int ids[MAX_IDS];
        int nbIdsLocaux = 0;

        if (tokCourant.code != TOK_ID) exit(1);
        ids[nbIdsLocaux++] = tokCourant.index;
        avancer();

        while (tokCourant.code == TOK_COMMA) {
            avancer();
            if (tokCourant.code != TOK_ID) exit(1);
            ids[nbIdsLocaux++] = tokCourant.index;
            avancer();
        }

        match(TOK_COLON, ":");
        Type typeVar = parseType();
        match(TOK_SEMI, ";");

        for (int i = 0; i < nbIdsLocaux; i++) {
            int idx = ids[i];
            if (tableSymboles[idx].declare) {
                fprintf(stderr, "Erreur semantique ligne %d : variable '%s' deja declaree\n",
                        tokCourant.ligne, nomId(idx));
                exit(1);
            }
            setTypeId(idx, typeVar, adresseMemoire++);
        }
    }
}

static Type parseType(void) {
    if (tokCourant.code == TOK_INTEGER) { avancer(); return TYPE_INTEGER; }
    else if (tokCourant.code == TOK_CHAR) { avancer(); return TYPE_CHAR; }
    exit(1);
}

static void parseInstComposee(void) {
    match(TOK_BEGIN, "begin");
    parseInst();
    match(TOK_END, "end");
}

static void parseInst(void) {
    if (tokCourant.code == TOK_ID || tokCourant.code == TOK_IF ||
        tokCourant.code == TOK_WHILE || tokCourant.code == TOK_READ ||
        tokCourant.code == TOK_READLN || tokCourant.code == TOK_WRITE ||
        tokCourant.code == TOK_WRITELN) {
        parseListeInst();
    }
}

static void parseListeInst(void) {
    parseI();
    while (tokCourant.code == TOK_SEMI) {
        avancer();
        if (tokCourant.code == TOK_END) break;
        parseI();
    }
}

static void parseI(void) {
    if (tokCourant.code == TOK_ID) {
        int idx = tokCourant.index;
        avancer();
        match(TOK_ASSIGN, ":=");
        Type typeExp = parseExpSimple();

        if (!tableSymboles[idx].declare) {
            fprintf(stderr, "Erreur semantique ligne %d : variable '%s' non declaree\n", tokCourant.ligne, nomId(idx));
            exit(1);
        }
        if (tableSymboles[idx].type != typeExp) {
            fprintf(stderr, "Erreur semantique ligne %d : incompatibilite de type\n", tokCourant.ligne);
            exit(1);
        }
        /* Génération : STO adresse */
        genererCode("STO", tableSymboles[idx].adresse);
    }
    else if (tokCourant.code == TOK_IF) {
        avancer();
        parseExp();
        match(TOK_THEN, "then");

        int etiqSinon = compteurEtiquettes++;
        int etiqFin = compteurEtiquettes++;

        genererCode("JZ", etiqSinon); /* AllerSiFaux */
        parseI();

        if (tokCourant.code == TOK_ELSE) {
            genererCode("JMP", etiqFin);
            avancer();
            genererCode("LABEL", etiqSinon);
            parseI();
            genererCode("LABEL", etiqFin);
        } else {
            genererCode("LABEL", etiqSinon);
        }
    }
    else if (tokCourant.code == TOK_WHILE) {
        avancer();

        int etiqTest = compteurEtiquettes++;
        int etiqSortie = compteurEtiquettes++;

        genererCode("LABEL", etiqTest);
        parseExp();
        match(TOK_DO, "do");

        genererCode("JZ", etiqSortie); /* AllerSiFaux */
        parseI();
        genererCode("JMP", etiqTest);  /* Allerà Test */
        genererCode("LABEL", etiqSortie);
    }
    else if (tokCourant.code == TOK_READ || tokCourant.code == TOK_READLN ||
             tokCourant.code == TOK_WRITE || tokCourant.code == TOK_WRITELN) {
        int op = tokCourant.code;
        avancer();
        match(TOK_LPAREN, "(");
        int idx = tokCourant.index;
        match(TOK_ID, "identificateur");
        match(TOK_RPAREN, ")");

        if (op == TOK_READ || op == TOK_READLN) genererCode("READ", tableSymboles[idx].adresse);
        else if (op == TOK_WRITE) genererCode("WRITE", tableSymboles[idx].adresse);
        else if (op == TOK_WRITELN) { genererCode("WRITE", tableSymboles[idx].adresse); genererCode("WRITELN", -1); }
    }
    else {
        fprintf(stderr, "Erreur syntaxique ligne %d : instruction attendue\n", tokCourant.ligne);
        exit(1);
    }
}

static Type parseExp(void) {
    Type t1 = parseExpSimple();
    if (tokCourant.code == TOK_EQ || tokCourant.code == TOK_NE ||
        tokCourant.code == TOK_LT || tokCourant.code == TOK_LE ||
        tokCourant.code == TOK_GT || tokCourant.code == TOK_GE) {
        int op = tokCourant.code;
        avancer();
        Type t2 = parseExpSimple();

        if (t1 != t2) {
            fprintf(stderr, "Erreur semantique ligne %d : comparaison entre types differents\n", tokCourant.ligne);
            exit(1);
        }

        if (op == TOK_EQ) genererCode("EQ", -1);
        else if (op == TOK_NE) genererCode("NE", -1);
        else if (op == TOK_LT) genererCode("LT", -1);
        else if (op == TOK_LE) genererCode("LE", -1);
        else if (op == TOK_GT) genererCode("GT", -1);
        else if (op == TOK_GE) genererCode("GE", -1);

        return TYPE_BOOL;
    }
    return t1;
}

static Type parseExpSimple(void) {
    Type t1 = parseTerme();
    while (tokCourant.code == TOK_PLUS || tokCourant.code == TOK_MINUS || tokCourant.code == TOK_OR) {
        int op = tokCourant.code;
        avancer();
        Type t2 = parseTerme();

        if (op == TOK_OR) {
            if (t1 != TYPE_BOOL || t2 != TYPE_BOOL) {
                fprintf(stderr, "Erreur semantique ligne %d : '||' necessite des booleens\n", tokCourant.ligne);
                exit(1);
            }
            t1 = TYPE_BOOL;
        } else {
            if (t1 != TYPE_INTEGER || t2 != TYPE_INTEGER) {
                fprintf(stderr, "Erreur semantique ligne %d : operation arithmetique necessite des entiers\n", tokCourant.ligne);
                exit(1);
            }
            t1 = TYPE_INTEGER;
        }

        if (op == TOK_PLUS) genererCode("ADD", -1);
        else if (op == TOK_MINUS) genererCode("SUB", -1);
        else if (op == TOK_OR) genererCode("OR", -1);
    }
    return t1;
}

static Type parseTerme(void) {
    Type t1 = parseFacteur();
    while (tokCourant.code == TOK_STAR || tokCourant.code == TOK_SLASH ||
           tokCourant.code == TOK_PERCENT || tokCourant.code == TOK_AND) {
        int op = tokCourant.code;
        avancer();
        Type t2 = parseFacteur();

        if (op == TOK_AND) {
            if (t1 != TYPE_BOOL || t2 != TYPE_BOOL) {
                fprintf(stderr, "Erreur semantique ligne %d : '&&' necessite des booleens\n", tokCourant.ligne);
                exit(1);
            }
            t1 = TYPE_BOOL;
        } else {
            if (t1 != TYPE_INTEGER || t2 != TYPE_INTEGER) {
                fprintf(stderr, "Erreur semantique ligne %d : operation arithmetique necessite des entiers\n", tokCourant.ligne);
                exit(1);
            }
            t1 = TYPE_INTEGER;
        }

        if (op == TOK_STAR) genererCode("MUL", -1);
        else if (op == TOK_SLASH) genererCode("DIV", -1);
        else if (op == TOK_PERCENT) genererCode("MOD", -1);
        else if (op == TOK_AND) genererCode("AND", -1);
    }
    return t1;
}

static Type parseFacteur(void) {
    if (tokCourant.code == TOK_ID) {
        int idx = tokCourant.index;
        if (!tableSymboles[idx].declare) {
            fprintf(stderr, "Erreur semantique ligne %d : variable '%s' non declaree\n", tokCourant.ligne, nomId(idx));
            exit(1);
        }
        Type t = tableSymboles[idx].type;
        genererCode("LDV", tableSymboles[idx].adresse); /* LDV = Load Value */
        avancer();
        return t;
    } else if (tokCourant.code == TOK_NB) {
        genererCode("LDI", tokCourant.index); /* LDI = Load Immediate */
        avancer();
        return TYPE_INTEGER;
    } else if (tokCourant.code == TOK_LPAREN) {
        avancer();
        Type t = parseExpSimple();
        match(TOK_RPAREN, ")");
        return t;
    }

    fprintf(stderr, "Erreur syntaxique ligne %d : facteur attendu\n", tokCourant.ligne);
    exit(1);
}
