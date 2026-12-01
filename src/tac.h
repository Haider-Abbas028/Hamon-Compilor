
#ifndef HAMON_TAC_H
#define HAMON_TAC_H

#include "ast.h"

typedef enum {
    TAC_ASSIGN,
    TAC_BINOP,
    TAC_UNOP,
    TAC_IF_FALSE,
    TAC_IF_TRUE,
    TAC_GOTO,
    TAC_LABEL,
    TAC_PARAM,
    TAC_CALL,
    TAC_RETURN,
    TAC_INDEX_LOAD,
    TAC_INDEX_STORE,
    TAC_PRINT,
    TAC_READ,
    TAC_FUNC_START,
    TAC_FUNC_PARAM,
    TAC_FUNC_END
} TacOp;

typedef struct Tac {
    TacOp kind;
    char *op;
    char *result;
    char *arg1;
    char *arg2;
    struct Tac *next;
} Tac;

void tac_generate(AstNode *root);
void tac_print(void);
int tac_count(void);

Tac *tac_first(void);
void tac_set_first(Tac *list);

#endif
