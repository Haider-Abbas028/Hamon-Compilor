/* Three-address code (TAC) generation from a checked AST. */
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
    char *op;               /* operator text, when needed */
    char *result;           /* destination or label */
    char *arg1;
    char *arg2;
    struct Tac *next;
} Tac;

/* Build the TAC list for the whole program. */
void tac_generate(AstNode *root);

/* Print the list, one instruction per line. */
void tac_print(void);

/* Number of instructions produced. */
int tac_count(void);

/* Access the list so the optimizer can rewrite it in place. */
Tac *tac_first(void);
void tac_set_first(Tac *list);

#endif
