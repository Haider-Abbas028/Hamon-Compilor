/* AST construction and a small indented-tree printer. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

AstNode *hamon_ast_root = NULL;

/* Copy a string into memory that lives as long as the compiler runs. */
static char *ast_copy(const char *s)
{
    char *p = (char *)malloc(strlen(s) + 1);
    if (p == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    strcpy(p, s);
    return p;
}

/* Create a node and attach up to four children. */
AstNode *ast_make(AstKind kind, int line,
                  AstNode *a, AstNode *b, AstNode *c, AstNode *d)
{
    AstNode *n = (AstNode *)calloc(1, sizeof(AstNode));
    if (n == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    n->kind = kind;
    n->line = line;
    n->child[0] = a;
    n->child[1] = b;
    n->child[2] = c;
    n->child[3] = d;
    return n;
}

/* Create a node that also carries a name, operator or literal text. */
AstNode *ast_make_text(AstKind kind, const char *text, int line,
                       AstNode *a, AstNode *b, AstNode *c, AstNode *d)
{
    AstNode *n = ast_make(kind, line, a, b, c, d);
    n->text = ast_copy(text);
    return n;
}

AstNode *ast_id(const char *name, int line)
{
    return ast_make_text(AST_ID, name, line, NULL, NULL, NULL, NULL);
}

AstNode *ast_string(const char *text, int line)
{
    AstNode *n = ast_make_text(AST_STRING, text, line, NULL, NULL, NULL, NULL);
    return n;
}

AstNode *ast_int(int v, int line)
{
    AstNode *n = ast_make(AST_INT, line, NULL, NULL, NULL, NULL);
    n->ival = v;
    return n;
}

AstNode *ast_float(double v, int line)
{
    AstNode *n = ast_make(AST_FLOAT, line, NULL, NULL, NULL, NULL);
    n->fval = v;
    return n;
}

AstNode *ast_char(char c, int line)
{
    AstNode *n = ast_make(AST_CHAR, line, NULL, NULL, NULL, NULL);
    n->cval = c;
    return n;
}

AstNode *ast_bool(int v, int line)
{
    AstNode *n = ast_make(AST_BOOL, line, NULL, NULL, NULL, NULL);
    n->ival = v;
    return n;
}

/* Append to the end of a linked list, keeping the head pointer stable. */
void ast_append(AstNode **list, AstNode *item)
{
    AstNode *p;

    if (item == NULL) {
        return;
    }
    if (*list == NULL) {
        *list = item;
        return;
    }
    for (p = *list; p->next != NULL; p = p->next) {
        /* walk to the last item */
    }
    p->next = item;
}

/* Human-readable names for every node kind. */
static const char *kind_name(AstKind kind)
{
    switch (kind) {
    case AST_ID: return "ID";
    case AST_INT: return "INT";
    case AST_FLOAT: return "FLOAT";
    case AST_CHAR: return "CHAR";
    case AST_STRING: return "STRING";
    case AST_BOOL: return "BOOL";
    case AST_BINOP: return "BINOP";
    case AST_UNOP: return "UNOP";
    case AST_ASSIGN: return "ASSIGN";
    case AST_CALL: return "CALL";
    case AST_INDEX: return "INDEX";
    case AST_VAR_DECL: return "VAR_DECL";
    case AST_ARRAY_DECL: return "ARRAY_DECL";
    case AST_BLOCK: return "BLOCK";
    case AST_IF: return "IF";
    case AST_WHILE: return "WHILE";
    case AST_DO: return "DO";
    case AST_FOR: return "FOR";
    case AST_SWITCH: return "SWITCH";
    case AST_CASE: return "CASE";
    case AST_RETURN: return "RETURN";
    case AST_PRINT: return "PRINT";
    case AST_INPUT: return "INPUT";
    case AST_BREAK: return "BREAK";
    case AST_CONTINUE: return "CONTINUE";
    case AST_KOHLI: return "KOHLI";
    case AST_EXPR_STMT: return "EXPR_STMT";
    case AST_EMPTY: return "EMPTY";
    case AST_FUNC: return "FUNC";
    case AST_PARAM: return "PARAM";
    case AST_TYPE: return "TYPE";
    default: return "UNKNOWN";
    }
}

/* Recursively print a node, its children and the next list item. */
void ast_print(AstNode *node, int depth)
{
    int i;

    while (node != NULL) {
        for (i = 0; i < depth; i++) {
            putchar(' ');
        }
        printf("%s", kind_name(node->kind));
        if (node->text != NULL) {
            printf(" '%s'", node->text);
        }
        if (node->kind == AST_INT || node->kind == AST_BOOL) {
            printf(" = %d", node->ival);
        } else if (node->kind == AST_FLOAT) {
            printf(" = %g", node->fval);
        } else if (node->kind == AST_CHAR) {
            printf(" = '%c'", node->cval);
        }
        printf(" [line %d]\n", node->line);

        for (i = 0; i < 4; i++) {
            if (node->child[i] != NULL) {
                ast_print(node->child[i], depth + 2);
            }
        }
        node = node->next;
    }
}
