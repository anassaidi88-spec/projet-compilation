#include <stdio.h>
#include <string.h>
#include "symtab.h"

EntreeId      tableIds[MAX_IDS];
int           nbIds = 0;
EntreeSymbole tableSymboles[MAX_IDS];

void initTables(void) {
    nbIds = 0;
    memset(tableIds, 0, sizeof(tableIds));
    memset(tableSymboles, 0, sizeof(tableSymboles));
}

int rechercherId(const char *nom) {
    int i;
    for (i = 0; i < nbIds; i++)
        if (tableIds[i].utilise && strcmp(tableIds[i].nom, nom) == 0)
            return i;
    return -1;
}

int insererId(const char *nom) {
    int i = rechercherId(nom);
    if (i >= 0) return i;
    if (nbIds >= MAX_IDS) {
        fprintf(stderr, "Erreur: table des identificateurs pleine\n");
        return -1;
    }
    strncpy(tableIds[nbIds].nom, nom, MAX_NOM - 1);
    tableIds[nbIds].nom[MAX_NOM - 1] = '\0';
    tableIds[nbIds].utilise = 1;

    strncpy(tableSymboles[nbIds].nom, nom, MAX_NOM - 1);
    tableSymboles[nbIds].nom[MAX_NOM - 1] = '\0';
    tableSymboles[nbIds].type = TYPE_NONE;
    tableSymboles[nbIds].declare = 0;
    tableSymboles[nbIds].adresse = -1;

    return nbIds++;
}

const char* nomId(int index) {
    if (index < 0 || index >= nbIds) return "?";
    return tableIds[index].nom;
}

void afficherTableIds(void) {
    int i;
    printf("\n===== TABLE DES IDENTIFICATEURS =====\n");
    printf("%-5s %-20s\n", "Idx", "Nom");
    for (i = 0; i < nbIds; i++)
        printf("%-5d %-20s\n", i, tableIds[i].nom);
}

void afficherTableSymboles(void) {
    static const char *tn[] = {"NONE", "INTEGER", "CHAR", "BOOL"};
    int i;
    printf("\n===== TABLE DES SYMBOLES =====\n");
    printf("%-5s %-20s %-10s %-8s %-8s\n", "Idx", "Nom", "Type", "Declare", "Adresse");
    for (i = 0; i < nbIds; i++) {
        printf("%-5d %-20s %-10s %-8d %-8d\n",
               i, tableSymboles[i].nom,
               tn[tableSymboles[i].type],
               tableSymboles[i].declare,
               tableSymboles[i].adresse);
    }
}

/* --- Nouvelles fonctions pour la sémantique --- */

Type getTypeId(int index) {
    if (index < 0 || index >= nbIds) return TYPE_NONE;
    return tableSymboles[index].type;
}

void setTypeId(int index, Type t, int adresse) {
    if (index < 0 || index >= nbIds) return;
    tableSymboles[index].type = t;
    tableSymboles[index].declare = 1;
    tableSymboles[index].adresse = adresse;
}

const char* typeName(Type t) {
    switch(t) {
        case TYPE_INTEGER: return "INTEGER";
        case TYPE_CHAR:    return "CHAR";
        case TYPE_BOOL:    return "BOOL";
        default:           return "NONE";
    }
}
