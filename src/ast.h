/* Simple AST: one node type with up to four children and one value field. */
#ifndef HAMON_AST_H
#define HAMON_AST_H

typedef enum {
    /* expressions */
    AST_ID, AST_INT, AST_FLOAT, AST_CHAR, AST_STRING, AST_BOOL,
    AST_BINOP, AST_UNOP, AST_ASSIGN, AST_CALL, AST_INDEX,
    /* statements */
    AST_VAR_DECL, AST_ARRAY_DECL, AST_BLOCK, AST_IF, AST_WHILE, AST_DO,
    AST_FOR, AST_SWITCH, AST_CASE, AST_RETURN, AST_PRINT, AST_INPUT,
    AST_BREAK, AST_CONTINUE, AST_KOHLI, AST_EXPR_STMT, AST_EMPTY,
    /* declarations */
    AST_FUNC, AST_PARAM, AST_TYPE
} AstKind;

typedef struct AstNode {
    AstKind kind;
    int line;
    struct AstNode *child[4];   /* four are needed for dohrao (init,cond,step,body) */
    struct AstNode *next;       /* links items of a list */
    char *text;                 /* name, operator, type name or literal text */
    int ival;                   /* integer / bool value */
    double fval;                /* float value */
    char cval;                  /* char value */
} AstNode;

/* Shared semantic value type for Bison and Flex. */
typedef union {
    AstNode *node;
    int ival;
    double fval;
    char cval;
    char *str;
} HamonValue;

/* Root of the program AST, filled by the program rule. */
extern AstNode *hamon_ast_root;

/* Constructors. */
AstNode *ast_make(AstKind kind, int line,
                  AstNode *a, AstNode *b, AstNode *c, AstNode *d);
AstNode *ast_make_text(AstKind kind, const char *text, int line,
                       AstNode *a, AstNode *b, AstNode *c, AstNode *d);
AstNode *ast_id(const char *name, int line);
AstNode *ast_string(const char *text, int line);
AstNode *ast_int(int v, int line);
AstNode *ast_float(double v, int line);
AstNode *ast_char(char c, int line);
AstNode *ast_bool(int v, int line);

/* Append an item to a linked list of statements, parameters or expressions. */
void ast_append(AstNode **list, AstNode *item);

/* Print the tree in an indented form, for viva demos. */
void ast_print(AstNode *node, int depth);

#endif
