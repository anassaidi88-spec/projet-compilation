#ifndef SYMTAB_H
#define SYMTAB_H

#define MAX_IDS 1024
#define MAX_NOM 64

/* Types possibles */
typedef enum { TYPE_NONE = 0, TYPE_INTEGER, TYPE_CHAR, TYPE_BOOL } Type;

/* Entrée de la table des identificateurs (remplie par le lexer) */
typedef struct {
    char nom[MAX_NOM];
    int  utilise;
} EntreeId;

/* Entrée de la table des symboles (complétée par le parser) */
typedef struct {
    char nom[MAX_NOM];
    Type type;
    int  declare;
    int  adresse;
} EntreeSymbole;

extern EntreeId      tableIds[MAX_IDS];
extern int           nbIds;
extern EntreeSymbole tableSymboles[MAX_IDS];

void initTables(void);
int  rechercherId(const char *nom);
int  insererId(const char *nom);
const char* nomId(int index);
void afficherTableIds(void);
void afficherTableSymboles(void);

/* NOUVEAU : fonctions pour la sémantique */
Type getTypeId(int index);
void setTypeId(int index, Type t, int adresse);
const char* typeName(Type t);

#endif
