/* Semantic analysis entry point and error count. */
#ifndef HAMON_SEMANTIC_H
#define HAMON_SEMANTIC_H

#include "ast.h"

/* Walk the AST and return 1 when no semantic errors were found. */
int semantic_check(AstNode *root);

/* Number of semantic errors reported by the last check. */
int semantic_errors(void);

#endif
