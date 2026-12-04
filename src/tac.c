/* TAC generator: walks the AST and emits a flat list of instructions. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"

static Tac *tac_head = NULL;
static Tac *tac_tail = NULL;
static int temp_no = 0;
static int label_no = 0;
static int instr_count = 0;

static char *break_stack[64];
static int break_top = 0;
static char *continue_stack[64];
static int continue_top = 0;

/* Keep a string that outlives the parser buffers. */
static char *tac_copy(const char *s)
{
    char *p;

    if (s == NULL) {
        return NULL;
    }
    p = (char *)malloc(strlen(s) + 1);
    if (p == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    strcpy(p, s);
    return p;
}

/* Append one instruction to the TAC list. */
static void emit(TacOp kind, const char *op, const char *result,
                 const char *arg1, const char *arg2)
{
    Tac *t = (Tac *)calloc(1, sizeof(Tac));
    if (t == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    t->kind = kind;
    t->op = tac_copy(op);
    t->result = tac_copy(result);
    t->arg1 = tac_copy(arg1);
    t->arg2 = tac_copy(arg2);
    if (tac_tail == NULL) {
        tac_head = t;
    } else {
        tac_tail->next = t;
    }
    tac_tail = t;
    instr_count++;
}

static char *new_temp(void)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "t%d", ++temp_no);
    return tac_copy(buf);
}

static char *new_label(void)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "L%d", ++label_no);
    return tac_copy(buf);
}

static char *expr(AstNode *n);
static void gen_stmt(AstNode *n);

/* Generate statements from a linked list. */
static void gen_list(AstNode *list)
{
    while (list != NULL) {
        gen_stmt(list);
        list = list->next;
    }
}

/* Store a value into an assignment target (variable or array element). */
static void store_target(AstNode *target, const char *value)
{
    if (target->kind == AST_ID) {
        emit(TAC_ASSIGN, NULL, target->text, value, NULL);
    } else if (target->kind == AST_INDEX) {
        char *name = expr(target->child[0]);
        char *index = expr(target->child[1]);
        emit(TAC_INDEX_STORE, NULL, value, name, index);
    }
}

/* Read the current value of an assignment target. */
static char *load_target(AstNode *target)
{
    if (target->kind == AST_ID) {
        return tac_copy(target->text);
    }
    if (target->kind == AST_INDEX) {
        char *name = expr(target->child[0]);
        char *index = expr(target->child[1]);
        char *t = new_temp();
        emit(TAC_INDEX_LOAD, NULL, t, name, index);
        return t;
    }
    return tac_copy("?");
}

/* Turn an expression into a temp (or a plain name/literal) and return it. */
static char *expr(AstNode *n)
{
    char buf[64];

    if (n == NULL) {
        return tac_copy("?");
    }

    switch (n->kind) {
    case AST_ID:
        return tac_copy(n->text);
    case AST_INT:
        snprintf(buf, sizeof(buf), "%d", n->ival);
        return tac_copy(buf);
    case AST_FLOAT:
        snprintf(buf, sizeof(buf), "%.17g", n->fval);
        return tac_copy(buf);
    case AST_CHAR:
        snprintf(buf, sizeof(buf), "'%c'", n->cval);
        return tac_copy(buf);
    case AST_STRING:
        sprintf(buf, "\"%s\"", n->text);
        return tac_copy(buf);
    case AST_BOOL:
        return tac_copy(n->ival ? "1" : "0");

    case AST_BINOP: {
        char *left = expr(n->child[0]);
        char *right = expr(n->child[1]);
        char *t = new_temp();
        emit(TAC_BINOP, n->text, t, left, right);
        return t;
    }

    case AST_UNOP: {
        char *value;
        char *t;
        char opbuf[8];

        if (strcmp(n->text, "++") == 0 || strcmp(n->text, "--") == 0 ||
            strcmp(n->text, "post++") == 0 || strcmp(n->text, "post--") == 0) {
            char *old = load_target(n->child[0]);
            opbuf[0] = n->text[strlen(n->text) - 1];  /* '+' or '-' */
            opbuf[1] = '\0';
            t = new_temp();
            emit(TAC_BINOP, opbuf, t, old, "1");
            store_target(n->child[0], t);
            return (n->text[0] == 'p') ? old : t;     /* postfix returns old value */
        }
        value = expr(n->child[0]);
        t = new_temp();
        emit(TAC_UNOP, n->text, t, value, NULL);
        return t;
    }

    case AST_ASSIGN: {
        AstNode *target = n->child[0];
        char *value;

        if (strcmp(n->text, "=") != 0) {
            char opbuf[2];
            char *old;
            char *t = new_temp();
            opbuf[0] = n->text[0];
            opbuf[1] = '\0';
            old = load_target(target);
            value = expr(n->child[1]);
            emit(TAC_BINOP, opbuf, t, old, value);
            value = t;
        } else {
            value = expr(n->child[1]);
        }
        store_target(target, value);
        return value;
    }

    case AST_INDEX: {
        char *name = expr(n->child[0]);
        char *index = expr(n->child[1]);
        char *t = new_temp();
        emit(TAC_INDEX_LOAD, NULL, t, name, index);
        return t;
    }

    case AST_CALL: {
        AstNode *arg;
        char countbuf[16];
        char *t;
        int count = 0;

        for (arg = n->child[0]; arg != NULL; arg = arg->next) {
            emit(TAC_PARAM, NULL, NULL, expr(arg), NULL);
            count++;
        }
        sprintf(countbuf, "%d", count);
        t = new_temp();
        emit(TAC_CALL, NULL, t, n->text, countbuf);
        return t;
    }

    default:
        return tac_copy("?");
    }
}

/* Generate TAC for one statement. */
static void gen_stmt(AstNode *n)
{
    char *cond;
    char *skip;
    char *end;
    AstNode *p;
    int i;

    if (n == NULL || n->kind == AST_EMPTY) {
        return;
    }

    switch (n->kind) {
    case AST_VAR_DECL:
        if (n->child[1] != NULL) {
            emit(TAC_ASSIGN, NULL, n->text, expr(n->child[1]), NULL);
        }
        break;

    case AST_ARRAY_DECL:
        if (n->child[2] != NULL) {
            i = 0;
            for (p = n->child[2]; p != NULL; p = p->next) {
                char idx[32];
                sprintf(idx, "%d", i++);
                emit(TAC_INDEX_STORE, NULL, expr(p), n->text, idx);
            }
        }
        break;

    case AST_EXPR_STMT:
        expr(n->child[0]);
        break;

    case AST_PRINT:
        for (p = n->child[0]; p != NULL; p = p->next) {
            /*
             * arg2 = "0": another argument follows; separate with a space.
             * arg2 = "1": final argument; finish the print statement with newline.
             */
            emit(TAC_PRINT, NULL, NULL, expr(p),
                 p->next != NULL ? "0" : "1");
        }
        break;

    case AST_INPUT:
        emit(TAC_READ, NULL, NULL, n->child[0]->text, NULL);
        break;

    case AST_RETURN:
        emit(TAC_RETURN, NULL, NULL,
             n->child[0] == NULL ? NULL : expr(n->child[0]), NULL);
        break;

    case AST_BLOCK:
        gen_list(n->child[0]);
        break;

    case AST_IF:
        cond = expr(n->child[0]);
        skip = new_label();
        end = new_label();
        emit(TAC_IF_FALSE, NULL, skip, cond, NULL);
        gen_stmt(n->child[1]);
        emit(TAC_GOTO, NULL, end, NULL, NULL);
        emit(TAC_LABEL, NULL, skip, NULL, NULL);
        if (n->child[2] != NULL) {
            gen_stmt(n->child[2]);
        }
        emit(TAC_LABEL, NULL, end, NULL, NULL);
        break;

    case AST_WHILE: {
        char *top = new_label();
        end = new_label();
        emit(TAC_LABEL, NULL, top, NULL, NULL);
        cond = expr(n->child[0]);
        emit(TAC_IF_FALSE, NULL, end, cond, NULL);
        if (break_top >= 64 || continue_top >= 64) {
            fprintf(stderr, "TAC error: loop nesting limit exceeded.\n");
            exit(2);
        }
        break_stack[break_top++] = end;
        continue_stack[continue_top++] = top;
        gen_stmt(n->child[1]);
        break_top--;
        continue_top--;
        emit(TAC_GOTO, NULL, top, NULL, NULL);
        emit(TAC_LABEL, NULL, end, NULL, NULL);
        break;
    }

    case AST_DO: {
        char *top = new_label();
        char *cond_label = new_label();
        end = new_label();
        emit(TAC_LABEL, NULL, top, NULL, NULL);
        if (break_top >= 64 || continue_top >= 64) {
            fprintf(stderr, "TAC error: loop nesting limit exceeded.\n");
            exit(2);
        }
        break_stack[break_top++] = end;
        continue_stack[continue_top++] = cond_label;
        gen_stmt(n->child[0]);
        break_top--;
        continue_top--;
        emit(TAC_LABEL, NULL, cond_label, NULL, NULL);
        cond = expr(n->child[1]);
        emit(TAC_IF_FALSE, NULL, end, cond, NULL);
        emit(TAC_GOTO, NULL, top, NULL, NULL);
        emit(TAC_LABEL, NULL, end, NULL, NULL);
        break;
    }

    case AST_FOR: {
        char *top = new_label();
        char *step = new_label();
        end = new_label();
        if (n->child[0] != NULL) {
            if (n->child[0]->kind == AST_VAR_DECL) {
                gen_stmt(n->child[0]);
            } else {
                expr(n->child[0]);
            }
        }
        emit(TAC_LABEL, NULL, top, NULL, NULL);
        if (n->child[1] != NULL) {
            cond = expr(n->child[1]);
            emit(TAC_IF_FALSE, NULL, end, cond, NULL);
        }
        if (break_top >= 64 || continue_top >= 64) {
            fprintf(stderr, "TAC error: loop nesting limit exceeded.\n");
            exit(2);
        }
        break_stack[break_top++] = end;
        continue_stack[continue_top++] = step;  /* agla must still run the step */
        gen_stmt(n->child[3]);
        break_top--;
        continue_top--;
        emit(TAC_LABEL, NULL, step, NULL, NULL);
        if (n->child[2] != NULL) {
            expr(n->child[2]);
        }
        emit(TAC_GOTO, NULL, top, NULL, NULL);
        emit(TAC_LABEL, NULL, end, NULL, NULL);
        break;
    }

    case AST_SWITCH: {
        char *value = expr(n->child[0]);
        char *labels[64];
        char *default_label = new_label();
        int ncases = 0;
        end = new_label();

        for (p = n->child[1]; p != NULL; p = p->next) {
            if (ncases >= 64) {
                fprintf(stderr, "TAC error: switch supports at most 64 cases.\n");
                exit(2);
            }
            char *cmp = new_temp();
            char *case_value = expr(p->child[0]);
            labels[ncases++] = new_label();
            emit(TAC_BINOP, "==", cmp, value, case_value);
            emit(TAC_IF_TRUE, NULL, labels[ncases - 1], cmp, NULL);
        }
        emit(TAC_GOTO, NULL, n->child[2] == NULL ? end : default_label, NULL, NULL);

        if (break_top >= 64) {
            fprintf(stderr, "TAC error: break nesting limit exceeded.\n");
            exit(2);
        }
        break_stack[break_top++] = end;
        i = 0;
        for (p = n->child[1]; p != NULL; p = p->next) {
            emit(TAC_LABEL, NULL, labels[i++], NULL, NULL);
            gen_list(p->child[1]);

            /*
             * Hamon switch cases do not fall through.
             * After a matched case finishes, jump past the remaining cases
             * and the default block. An explicit ruko still jumps to the
             * same end label.
             */
            emit(TAC_GOTO, NULL, end, NULL, NULL);
        }
        break_top--;
        emit(TAC_LABEL, NULL, default_label, NULL, NULL);
        if (n->child[2] != NULL) {
            gen_list(n->child[2]->child[0]);
        }
        emit(TAC_LABEL, NULL, end, NULL, NULL);
        break;
    }

    case AST_BREAK:
        if (break_top > 0) {
            emit(TAC_GOTO, NULL, break_stack[break_top - 1], NULL, NULL);
        }
        break;

    case AST_CONTINUE:
        if (continue_top > 0) {
            emit(TAC_GOTO, NULL, continue_stack[continue_top - 1], NULL, NULL);
        }
        break;

    case AST_KOHLI:
        emit(TAC_PRINT, NULL, NULL, "\"Virat Kohli: King of the Chase!\"", NULL);
        break;

    case AST_FUNC:
        emit(TAC_FUNC_START, NULL, n->text, NULL, NULL);
        for (p = n->child[1]; p != NULL; p = p->next) {
            emit(TAC_FUNC_PARAM, NULL, p->text, NULL, NULL);
        }
        gen_stmt(n->child[2]);
        emit(TAC_FUNC_END, NULL, n->text, NULL, NULL);
        break;

    default:
        break;
    }
}

static void free_tac_list(Tac *list)
{
    while (list != NULL) {
        Tac *next = list->next;
        free(list->op);
        free(list->result);
        free(list->arg1);
        free(list->arg2);
        free(list);
        list = next;
    }
}

void tac_generate(AstNode *root)
{
    /* Free the previous generated list if this API is used more than once. */
    free_tac_list(tac_head);
    tac_head = NULL;
    tac_tail = NULL;
    temp_no = 0;
    label_no = 0;
    instr_count = 0;
    break_top = 0;
    continue_top = 0;
    gen_list(root);
}

void tac_print(void)
{
    Tac *t;

    printf("=== Three Address Code ===\n");
    for (t = tac_head; t != NULL; t = t->next) {
        switch (t->kind) {
        case TAC_ASSIGN:
            printf("%s = %s\n", t->result, t->arg1);
            break;
        case TAC_BINOP:
            printf("%s = %s %s %s\n", t->result, t->arg1, t->op, t->arg2);
            break;
        case TAC_UNOP:
            if (strcmp(t->op, "post++") == 0 || strcmp(t->op, "post--") == 0) {
                printf("%s = %s %s\n", t->result, t->arg1, t->op + 4);
            } else {
                printf("%s = %s %s\n", t->result, t->op, t->arg1);
            }
            break;
        case TAC_IF_FALSE:
            printf("ifFalse %s goto %s\n", t->arg1, t->result);
            break;
        case TAC_IF_TRUE:
            printf("ifTrue %s goto %s\n", t->arg1, t->result);
            break;
        case TAC_GOTO:
            printf("goto %s\n", t->result);
            break;
        case TAC_LABEL:
            printf("%s:\n", t->result);
            break;
        case TAC_PARAM:
            printf("param %s\n", t->arg1);
            break;
        case TAC_CALL:
            printf("%s = call %s, %s\n", t->result, t->arg1, t->arg2);
            break;
        case TAC_RETURN:
            if (t->arg1 == NULL) {
                printf("return\n");
            } else {
                printf("return %s\n", t->arg1);
            }
            break;
        case TAC_INDEX_LOAD:
            printf("%s = %s[%s]\n", t->result, t->arg1, t->arg2);
            break;
        case TAC_INDEX_STORE:
            printf("%s[%s] = %s\n", t->arg1, t->arg2, t->result);
            break;
        case TAC_PRINT:
            printf("print %s\n", t->arg1);
            break;
        case TAC_READ:
            printf("read %s\n", t->arg1);
            break;
        case TAC_FUNC_START:
            printf("func %s:\n", t->result);
            break;
        case TAC_FUNC_PARAM:
            printf("func param %s\n", t->result);
            break;
        case TAC_FUNC_END:
            printf("end func %s\n", t->result);
            break;
        }
    }
}

int tac_count(void)
{
    return instr_count;
}

Tac *tac_first(void)
{
    return tac_head;
}

void tac_set_first(Tac *list)
{
    tac_head = list;
    tac_tail = NULL;
    if (list != NULL) {
        while (list->next != NULL) {
            list = list->next;
        }
    }
    tac_tail = list;
    instr_count = 0;
    for (list = tac_head; list != NULL; list = list->next) {
        instr_count++;
    }
}
