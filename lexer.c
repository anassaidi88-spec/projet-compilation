#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "lexer.h"
#include "symtab.h"

/* ---- État interne du lexer ---- */
static FILE *src;
static const char *nomFichier;
static int  ligne = 1;
static int  c;

/* Table des mots clés */
typedef struct { const char *mot; int code; } MotCle;
static const MotCle motsCles[] = {
    {"program", TOK_PROGRAM}, {"var", TOK_VAR},
    {"integer", TOK_INTEGER}, {"char", TOK_CHAR},
    {"begin", TOK_BEGIN},     {"end", TOK_END},
    {"if", TOK_IF},           {"then", TOK_THEN},
    {"else", TOK_ELSE},       {"while", TOK_WHILE},
    {"do", TOK_DO},           {"read", TOK_READ},
    {"readln", TOK_READLN},   {"write", TOK_WRITE},
    {"writeln", TOK_WRITELN},
    {NULL, 0}
};

const char* tokenName(int code) {
    switch (code) {
        case TOK_EOF: return "EOF"; case TOK_ERR: return "ERREUR";
        case TOK_PROGRAM: return "program"; case TOK_VAR: return "var";
        case TOK_INTEGER: return "integer"; case TOK_CHAR: return "char";
        case TOK_BEGIN: return "begin"; case TOK_END: return "end";
        case TOK_IF: return "if"; case TOK_THEN: return "then";
        case TOK_ELSE: return "else"; case TOK_WHILE: return "while";
        case TOK_DO: return "do"; case TOK_READ: return "read";
        case TOK_READLN: return "readln"; case TOK_WRITE: return "write";
        case TOK_WRITELN: return "writeln";
        case TOK_SEMI: return ";"; case TOK_COLON: return ":";
        case TOK_COMMA: return ","; case TOK_DOT: return ".";
        case TOK_LPAREN: return "("; case TOK_RPAREN: return ")";
        case TOK_ASSIGN: return ":=";
        case TOK_EQ: return "="; case TOK_NE: return "<>";
        case TOK_LT: return "<"; case TOK_LE: return "<=";
        case TOK_GT: return ">"; case TOK_GE: return ">=";
        case TOK_PLUS: return "+"; case TOK_MINUS: return "-";
        case TOK_OR: return "||";
        case TOK_STAR: return "*"; case TOK_SLASH: return "/";
        case TOK_PERCENT: return "%"; case TOK_AND: return "&&";
        case TOK_ID: return "id"; case TOK_NB: return "nb";
        default: return "?";
    }
}

static void avancer(void) {
    c = fgetc(src);
    if (c == '\n') ligne++;
}

void initLexer(FILE *f, const char *nom) {
    src = f;
    nomFichier = nom;
    ligne = 1;
    avancer();
}

int getLigneCourante(void) { return ligne; }

static void sauterBlancs(void) {
    while (c == ' ' || c == '\t' || c == '\n' || c == '\r')
        avancer();
}

static int sauterCommentaire(void) {
    int ligneDebut = ligne;
    avancer();
    avancer();
    while (1) {
        if (c == EOF) {
            fprintf(stderr, "[ERREUR LEXICALE] Commentaire non fermé, ouvert ligne %d\n",
                    ligneDebut);
            return -1;
        }
        if (c == '*') {
            avancer();
            if (c == ')') { avancer(); return 0; }
        } else {
            avancer();
        }
    }
}

static void lireIdent(char *buf) {
    int i = 0;
    while (isalpha((unsigned char)c) || isdigit((unsigned char)c)) {
        if (i < 127) buf[i++] = (char)c;
        avancer();
    }
    buf[i] = '\0';
}

static void lireNombre(char *buf) {
    int i = 0;
    while (isdigit((unsigned char)c)) {
        if (i < 127) buf[i++] = (char)c;
        avancer();
    }
    buf[i] = '\0';
}

static Token tokenErreur(const char *msg, int lg) {
    Token t; t.code = TOK_ERR; t.ligne = lg; t.index = 0;
    snprintf(t.lexeme, sizeof(t.lexeme), "%s", msg);
    return t;
}

Token getNextToken(void) {
    Token t; t.code = TOK_EOF; t.lexeme[0] = '\0'; t.ligne = ligne; t.index = 0;

    while (1) {
        sauterBlancs();

        if (c == EOF) {
            t.code = TOK_EOF; t.ligne = ligne;
            strcpy(t.lexeme, "EOF");
            return t;
        }

        if (c == '(') {
            avancer();
            if (c == '*') {
                if (sauterCommentaire() < 0)
                    return tokenErreur("commentaire non ferme", ligne);
                continue;
            } else {
                t.code = TOK_LPAREN; strcpy(t.lexeme, "("); t.ligne = ligne;
                return t;
            }
        }

        if (isalpha((unsigned char)c)) {
            char buf[128];
            int lg = ligne;
            int i;
            lireIdent(buf);
            for (i = 0; motsCles[i].mot; i++) {
                if (strcmp(motsCles[i].mot, buf) == 0) {
                    t.code = motsCles[i].code;
                    strcpy(t.lexeme, buf);
                    t.ligne = lg;
                    return t;
                }
            }
            {
                int idx = insererId(buf);
                if (idx < 0) return tokenErreur("table ids pleine", lg);
                t.code = TOK_ID; strcpy(t.lexeme, buf);
                t.ligne = lg; t.index = idx;
            }
            return t;
        }

        if (isdigit((unsigned char)c)) {
            char buf[128]; int lg = ligne;
            lireNombre(buf);
            t.code = TOK_NB; strcpy(t.lexeme, buf);
            t.ligne = lg; t.index = atoi(buf);
            return t;
        }

        {
            int lg = ligne;
            switch (c) {
                case ';': avancer(); t.code = TOK_SEMI;    strcpy(t.lexeme,";");  t.ligne=lg; return t;
                case ',': avancer(); t.code = TOK_COMMA;   strcpy(t.lexeme,","); t.ligne=lg; return t;
                case '.': avancer(); t.code = TOK_DOT;     strcpy(t.lexeme,".");  t.ligne=lg; return t;
                case ')': avancer(); t.code = TOK_RPAREN;  strcpy(t.lexeme,")");  t.ligne=lg; return t;

                case ':':
                    avancer();
                    if (c == '=') { avancer(); t.code = TOK_ASSIGN; strcpy(t.lexeme,":="); }
                    else          { t.code = TOK_COLON;  strcpy(t.lexeme,":"); }
                    t.ligne = lg; return t;

                case '=': avancer(); t.code = TOK_EQ;  strcpy(t.lexeme,"=");  t.ligne=lg; return t;

                case '<':
                    avancer();
                    if (c == '=')      { avancer(); t.code = TOK_LE; strcpy(t.lexeme,"<="); }
                    else if (c == '>') { avancer(); t.code = TOK_NE; strcpy(t.lexeme,"<>"); }
                    else               { t.code = TOK_LT; strcpy(t.lexeme,"<"); }
                    t.ligne = lg; return t;

                case '>':
                    avancer();
                    if (c == '=') { avancer(); t.code = TOK_GE; strcpy(t.lexeme,">="); }
                    else          { t.code = TOK_GT; strcpy(t.lexeme,">"); }
                    t.ligne = lg; return t;

                case '+': avancer(); t.code = TOK_PLUS;  strcpy(t.lexeme,"+");  t.ligne=lg; return t;
                case '-': avancer(); t.code = TOK_MINUS; strcpy(t.lexeme,"-"); t.ligne=lg; return t;

                case '*': avancer(); t.code = TOK_STAR;    strcpy(t.lexeme,"*"); t.ligne=lg; return t;
                case '/': avancer(); t.code = TOK_SLASH;   strcpy(t.lexeme,"/"); t.ligne=lg; return t;
                case '%': avancer(); t.code = TOK_PERCENT; strcpy(t.lexeme,"%"); t.ligne=lg; return t;

                case '|':
                    avancer();
                    if (c == '|') { avancer(); t.code = TOK_OR; strcpy(t.lexeme,"||"); t.ligne=lg; return t; }
                    return tokenErreur("caractere '|' seul invalide", lg);

                case '&':
                    avancer();
                    if (c == '&') { avancer(); t.code = TOK_AND; strcpy(t.lexeme,"&&"); t.ligne=lg; return t; }
                    return tokenErreur("caractere '&' seul invalide", lg);

                default: {
                    char msg[64];
                    if (isprint((unsigned char)c))
                        snprintf(msg, sizeof(msg), "caractere inattendu '%c'", c);
                    else
                        snprintf(msg, sizeof(msg), "caractere inattendu (code %d)", c);
                    avancer();
                    return tokenErreur(msg, lg);
                }
            }
        }
    }
}
