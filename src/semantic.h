
#ifndef HAMON_SEMANTIC_H
#define HAMON_SEMANTIC_H

#include "ast.h"

int semantic_check(AstNode *root);
int semantic_errors(void);

#endif
