#ifndef TOKENS_H
#define TOKENS_H

/* Codes des tokens */
enum {
    TOK_EOF      = 0,
    TOK_ERR      = -1,

    /* Mots clés */
    TOK_PROGRAM  = 1,
    TOK_VAR      = 2,
    TOK_INTEGER  = 3,
    TOK_CHAR     = 4,
    TOK_BEGIN    = 5,
    TOK_END      = 6,
    TOK_IF       = 7,
    TOK_THEN     = 8,
    TOK_ELSE     = 9,
    TOK_WHILE    = 10,
    TOK_DO       = 11,
    TOK_READ     = 12,
    TOK_READLN   = 13,
    TOK_WRITE    = 14,
    TOK_WRITELN  = 15,

    /* Ponctuations */
    TOK_SEMI     = 20,
    TOK_COLON    = 21,
    TOK_COMMA    = 22,
    TOK_DOT      = 23,
    TOK_LPAREN   = 24,
    TOK_RPAREN   = 25,
    TOK_ASSIGN   = 26,

    /* oprel */
    TOK_EQ       = 30,
    TOK_NE       = 31,
    TOK_LT       = 32,
    TOK_LE       = 33,
    TOK_GT       = 34,
    TOK_GE       = 35,

    /* opadd */
    TOK_PLUS     = 40,
    TOK_MINUS    = 41,
    TOK_OR       = 42,

    /* opmul */
    TOK_STAR     = 50,
    TOK_SLASH    = 51,
    TOK_PERCENT  = 52,
    TOK_AND      = 53,

    /* Génériques */
    TOK_ID       = 60,
    TOK_NB       = 61
};

/* Token renvoyé par le lexer */
typedef struct {
    int  code;
    char lexeme[128];
    int  ligne;
    int  index;   /* pour TOK_ID : indice table id ; pour TOK_NB : valeur */
} Token;

/* Nom lisible d'un code (pour debug) */
const char* tokenName(int code);

#endif
