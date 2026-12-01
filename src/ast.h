
#ifndef HAMON_AST_H
#define HAMON_AST_H

typedef enum {
    /* Expressions */
    AST_ID, AST_INT, AST_FLOAT, AST_CHAR, AST_STRING, AST_BOOL,
    AST_BINOP, AST_UNOP, AST_ASSIGN, AST_CALL, AST_INDEX,

    /* Statements */
    AST_VAR_DECL, AST_ARRAY_DECL, AST_BLOCK, AST_IF, AST_WHILE, AST_DO,
    AST_FOR, AST_SWITCH, AST_CASE, AST_RETURN, AST_PRINT, AST_INPUT,
    AST_BREAK, AST_CONTINUE, AST_KOHLI, AST_EXPR_STMT, AST_EMPTY,

    /* Declarations */
    AST_FUNC, AST_PARAM, AST_TYPE
} AstKind;

typedef struct AstNode {
    AstKind kind;
    int line;

    struct AstNode *child[4];
    struct AstNode *next;

    char *text;
    int ival;
    double fval;
    char cval;
} AstNode;

typedef union {
    AstNode *node;
    int ival;
    double fval;
    char cval;
    char *str;
} HamonValue;

extern AstNode *hamon_ast_root;

/* Node constructors */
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

/* Linked-list support for AST nodes */
void ast_append(AstNode **list, AstNode *item);

/* AST visualization */
void ast_print(AstNode *node, int depth);

#endif
