#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>
#include "tokens.h"

void  initLexer(FILE *f, const char *nomFichier);
Token getNextToken(void);
int   getLigneCourante(void);

#endif
