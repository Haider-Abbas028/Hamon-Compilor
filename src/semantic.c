/* Semantic walk: types, scopes, calls, returns and loop control. */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "ast.h"
#include "symtab.h"
#include "semantic.h"

static int error_count = 0;
static int loop_depth = 0;
static int switch_depth = 0;
static int function_depth = 0;
static Type current_return = TYPE_KHALI;

/* Print an error in the exact format required by the spec. */
static void sem_error(int line, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "[Semantic Error] Line %d: ", line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, ".\n");
    error_count++;
}

static int is_numeric(Type t)
{
    return t == TYPE_ADAD || t == TYPE_ASHARIYA;
}

static int is_condition(Type t)
{
    return t == TYPE_FAISLA || t == TYPE_ADAD;
}

/* adad -> ashariya widening is the only implicit conversion. */
static int assignable(Type target, Type source)
{
    if (target == source) return 1;
    if (target == TYPE_ASHARIYA && source == TYPE_ADAD) return 1;
    return 0;
}

static Type promoted(Type a, Type b)
{
    if (a == TYPE_ASHARIYA || b == TYPE_ASHARIYA) return TYPE_ASHARIYA;
    return TYPE_ADAD;
}

static int is_lvalue(AstNode *n)
{
    return n != NULL && (n->kind == AST_ID || n->kind == AST_INDEX);
}

static Type check_expr(AstNode *n);
static void check_stmt(AstNode *n);

/* Check every statement in a linked list. */
static void check_list(AstNode *list)
{
    while (list != NULL) {
        check_stmt(list);
        list = list->next;
    }
}

/* Check a condition and complain if it is not faisla or adad. */
static void check_condition(AstNode *n)
{
    Type t = check_expr(n);
    if (t != TYPE_ERROR && !is_condition(t)) {
        sem_error(n->line, "condition must be faisla or adad, got %s", type_name(t));
    }
}

/* Infer the type of an expression and report errors inside it. */
static Type check_expr(AstNode *n)
{
    Type left, right;

    if (n == NULL) {
        return TYPE_ERROR;
    }

    switch (n->kind) {
    case AST_INT:
        return TYPE_ADAD;
    case AST_FLOAT:
        return TYPE_ASHARIYA;
    case AST_CHAR:
        return TYPE_HARF;
    case AST_STRING:
        return TYPE_JUMLA;
    case AST_BOOL:
        return TYPE_FAISLA;

    case AST_ID: {
        Symbol *s = symtab_lookup(n->text);
        if (s == NULL) {
            sem_error(n->line, "undeclared variable '%s'", n->text);
            return TYPE_ERROR;
        }
        if (s->kind == KIND_FUNC) {
            sem_error(n->line, "'%s' is a function, not a variable", n->text);
            return TYPE_ERROR;
        }
        return s->type;
    }

    case AST_INDEX: {
        Symbol *s;
        Type index_type = check_expr(n->child[1]);
        if (index_type != TYPE_ERROR && index_type != TYPE_ADAD) {
            sem_error(n->line, "array index must be adad, got %s", type_name(index_type));
        }
        if (n->child[0] == NULL || n->child[1] == NULL) {
            sem_error(n->line, "malformed array access");
            return TYPE_ERROR;
        }
        if (n->child[0]->kind != AST_ID) {
            sem_error(n->line, "indexing needs an array name");
            return TYPE_ERROR;
        }
        s = symtab_lookup(n->child[0]->text);
        if (s == NULL) {
            sem_error(n->line, "undeclared array '%s'", n->child[0]->text);
            return TYPE_ERROR;
        }
        if (s->kind != KIND_ARRAY) {
            sem_error(n->line, "'%s' is not an array", n->child[0]->text);
            return TYPE_ERROR;
        }
        if (n->child[1]->kind == AST_INT &&
            (n->child[1]->ival < 0 || n->child[1]->ival >= s->size)) {
            sem_error(n->line, "array index %d out of bounds (size %d)",
                      n->child[1]->ival, s->size);
        }
        return s->type;
    }

    case AST_BINOP:
        left = check_expr(n->child[0]);
        right = check_expr(n->child[1]);
        if (left == TYPE_ERROR || right == TYPE_ERROR) {
            return TYPE_ERROR;
        }
        if (strcmp(n->text, "+") == 0 && left == TYPE_JUMLA && right == TYPE_JUMLA) {
            return TYPE_JUMLA;           /* string concatenation */
        }
        if (strcmp(n->text, "aur") == 0 || strcmp(n->text, "ya") == 0) {
            if (!is_condition(left) || !is_condition(right)) {
                sem_error(n->line, "operator '%s' needs faisla or adad operands", n->text);
                return TYPE_ERROR;
            }
            return TYPE_FAISLA;
        }
        if (strcmp(n->text, "<") == 0 || strcmp(n->text, ">") == 0 ||
            strcmp(n->text, "<=") == 0 || strcmp(n->text, ">=") == 0 ||
            strcmp(n->text, "==") == 0 || strcmp(n->text, "!=") == 0) {
            if (!(is_numeric(left) && is_numeric(right)) && left != right) {
                sem_error(n->line, "cannot compare %s with %s",
                          type_name(left), type_name(right));
                return TYPE_ERROR;
            }
            return TYPE_FAISLA;
        }
        if (!is_numeric(left) || !is_numeric(right)) {
            sem_error(n->line, "operator '%s' needs adad or ashariya operands", n->text);
            return TYPE_ERROR;
        }
        return promoted(left, right);

    case AST_UNOP:
        left = check_expr(n->child[0]);
        if (left == TYPE_ERROR) {
            return TYPE_ERROR;
        }
        if (strcmp(n->text, "na") == 0) {
            if (!is_condition(left)) {
                sem_error(n->line, "'na' needs faisla or adad operand");
                return TYPE_ERROR;
            }
            return TYPE_FAISLA;
        }
        if (strcmp(n->text, "++") == 0 || strcmp(n->text, "--") == 0 ||
            strcmp(n->text, "post++") == 0 || strcmp(n->text, "post--") == 0) {
            if (!is_lvalue(n->child[0])) {
                sem_error(n->line, "increment/decrement needs an lvalue");
                return TYPE_ERROR;
            }
        }
        if (!is_numeric(left)) {
            sem_error(n->line, "operator '%s' needs adad or ashariya operand", n->text);
            return TYPE_ERROR;
        }
        return left;

    case AST_ASSIGN: {
        AstNode *target = n->child[0];
        Type target_type, value_type;
        if (!is_lvalue(target)) {
            sem_error(n->line, "invalid assignment target");
            return TYPE_ERROR;
        }
        target_type = check_expr(target);
        value_type = check_expr(n->child[1]);
        if (target_type == TYPE_ERROR || value_type == TYPE_ERROR) {
            return TYPE_ERROR;
        }
        if (strcmp(n->text, "=") != 0 && !is_numeric(target_type)) {
            sem_error(n->line, "operator '%s' needs a numeric target", n->text);
            return TYPE_ERROR;
        }
        if (!assignable(target_type, value_type)) {
            sem_error(n->line, "type mismatch in assignment: cannot assign %s to %s",
                      type_name(value_type), type_name(target_type));
            return TYPE_ERROR;
        }
        return target_type;
    }

    case AST_CALL: {
        Symbol *f = symtab_lookup(n->text);
        AstNode *arg;
        int count = 0, i = 0;
        if (f == NULL) {
            sem_error(n->line, "undeclared function '%s'", n->text);
            return TYPE_ERROR;
        }
        if (f->kind != KIND_FUNC) {
            sem_error(n->line, "'%s' is not a function", n->text);
            return TYPE_ERROR;
        }
        for (arg = n->child[0]; arg != NULL; arg = arg->next) {
            Type arg_type = check_expr(arg);
            if (i < f->nparams && arg_type != TYPE_ERROR &&
                !assignable(f->params[i], arg_type)) {
                sem_error(arg->line, "argument %d of '%s' expects %s, got %s",
                          i + 1, n->text, type_name(f->params[i]), type_name(arg_type));
            }
            i++;
            count++;
        }
        if (count != f->nparams) {
            sem_error(n->line, "function '%s' expects %d argument(s), got %d",
                      n->text, f->nparams, count);
        }
        return f->type;
    }

    default:
        return TYPE_ERROR;
    }
}

/* Check a declaration or statement node. */
static void check_stmt(AstNode *n)
{
    Type type;
    Symbol *s;
    AstNode *p;

    if (n == NULL || n->kind == AST_EMPTY) {
        return;
    }

    switch (n->kind) {
    case AST_FUNC: {
        Type return_type = n->child[0] == NULL ? TYPE_ERROR : type_from_string(n->child[0]->text);
        Type previous_return = current_return;
        int duplicate = symtab_lookup_local(n->text) != NULL;
        int param_count = 0;

        if (duplicate) {
            sem_error(n->line, "redeclaration of '%s'", n->text);
        } else {
            s = symtab_insert(n->text, return_type, KIND_FUNC, n->line);
        }
        /* Do not modify a previous declaration's signature on a duplicate. */
        if (!duplicate && s != NULL) {
            s->nparams = 0;
        }
        symtab_push();
        for (p = n->child[1]; p != NULL; p = p->next) {
            Type ptype = p->child[0] == NULL ? TYPE_ERROR : type_from_string(p->child[0]->text);
            if (symtab_lookup_local(p->text) != NULL) {
                sem_error(p->line, "redeclaration of parameter '%s'", p->text);
            } else {
                symtab_insert(p->text, ptype, KIND_VAR, p->line);
            }
            param_count++;
            if (!duplicate && s != NULL) {
                if (s->nparams < 8) {
                    s->params[s->nparams++] = ptype;
                } else if (param_count == 9) {
                    sem_error(p->line, "function '%s' exceeds maximum of 8 parameters", n->text);
                }
            }
        }
        current_return = return_type;
        function_depth++;
        check_stmt(n->child[2]);
        function_depth--;
        current_return = previous_return;
        symtab_pop();
        break;
    }

    case AST_VAR_DECL:
        type = type_from_string(n->child[0]->text);
        if (symtab_lookup_local(n->text) != NULL) {
            sem_error(n->line, "redeclaration of '%s' in the same scope", n->text);
        } else {
            symtab_insert(n->text, type, KIND_VAR, n->line);
        }
        if (n->child[1] != NULL) {
            Type init = check_expr(n->child[1]);
            if (init != TYPE_ERROR && !assignable(type, init)) {
                sem_error(n->line, "type mismatch: cannot assign %s to %s '%s'",
                          type_name(init), type_name(type), n->text);
            }
        }
        break;

    case AST_ARRAY_DECL: {
        int count = 0;
        if (n->child[1]->kind != AST_INT || n->child[1]->ival <= 0) {
            sem_error(n->line, "array size must be a positive constant");
        }
        type = type_from_string(n->child[0]->text);
        if (symtab_lookup_local(n->text) != NULL) {
            sem_error(n->line, "redeclaration of '%s' in the same scope", n->text);
        } else {
            s = symtab_insert(n->text, type, KIND_ARRAY, n->line);
            if (s != NULL) {
                s->size = n->child[1]->ival;
            }
        }
        for (p = n->child[2]; p != NULL; p = p->next) {
            Type item = check_expr(p);
            if (item != TYPE_ERROR && !assignable(type, item)) {
                sem_error(p->line, "array element type mismatch: %s in %s array",
                          type_name(item), type_name(type));
            }
            count++;
        }
        if (n->child[2] != NULL && count > n->child[1]->ival) {
            sem_error(n->line, "too many array initializers (%d for size %d)",
                      count, n->child[1]->ival);
        }
        break;
    }

    case AST_BLOCK:
        symtab_push();
        check_list(n->child[0]);
        symtab_pop();
        break;

    case AST_IF:
        check_condition(n->child[0]);
        check_stmt(n->child[1]);
        check_stmt(n->child[2]);
        break;

    case AST_WHILE:
        check_condition(n->child[0]);
        loop_depth++;
        check_stmt(n->child[1]);
        loop_depth--;
        break;

    case AST_DO:
        loop_depth++;
        check_stmt(n->child[0]);
        loop_depth--;
        check_condition(n->child[1]);
        break;

    case AST_FOR:
        symtab_push();
        if (n->child[0] != NULL) {
            if (n->child[0]->kind == AST_VAR_DECL) {
                check_stmt(n->child[0]);
            } else {
                check_expr(n->child[0]);
            }
        }
        if (n->child[1] != NULL) {
            check_condition(n->child[1]);
        }
        if (n->child[2] != NULL) {
            check_expr(n->child[2]);
        }
        loop_depth++;
        check_stmt(n->child[3]);
        loop_depth--;
        symtab_pop();
        break;

    case AST_SWITCH:
        type = check_expr(n->child[0]);
        if (type != TYPE_ERROR && !is_numeric(type)) {
            sem_error(n->line, "chunao needs an adad or ashariya expression");
        }
        switch_depth++;
        for (p = n->child[1]; p != NULL; p = p->next) {
            Type case_type = check_expr(p->child[0]);
            if (case_type != TYPE_ERROR && type != TYPE_ERROR &&
                !assignable(type, case_type)) {
                sem_error(p->line, "case type %s does not match switch type %s",
                          type_name(case_type), type_name(type));
            }
            check_list(p->child[1]);
        }
        if (n->child[2] != NULL) {
            check_list(n->child[2]->child[0]);
        }
        switch_depth--;
        break;

    case AST_RETURN:
        if (function_depth == 0) {
            sem_error(n->line, "return used outside function");
            if (n->child[0] != NULL) check_expr(n->child[0]);
            break;
        }
        if (current_return == TYPE_KHALI) {
            if (n->child[0] != NULL) {
                sem_error(n->line, "khali function cannot return a value");
            }
        } else if (n->child[0] == NULL) {
            sem_error(n->line, "function must return a %s value", type_name(current_return));
        } else {
            Type got = check_expr(n->child[0]);
            if (got != TYPE_ERROR && !assignable(current_return, got)) {
                sem_error(n->line, "return type mismatch: expected %s, got %s",
                          type_name(current_return), type_name(got));
            }
        }
        break;

    case AST_BREAK:
        if (loop_depth == 0 && switch_depth == 0) {
            sem_error(n->line, "ruko used outside loop or chunao");
        }
        break;

    case AST_CONTINUE:
        if (loop_depth == 0) {
            sem_error(n->line, "agla used outside loop");
        }
        break;

    case AST_PRINT:
        for (p = n->child[0]; p != NULL; p = p->next) {
            check_expr(p);
        }
        break;

    case AST_INPUT:
        s = symtab_lookup(n->child[0]->text);
        if (s == NULL) {
            sem_error(n->line, "undeclared variable '%s'", n->child[0]->text);
        } else if (s->kind != KIND_VAR) {
            sem_error(n->line, "pucho needs a variable, got %s", n->child[0]->text);
        }
        break;

    case AST_EXPR_STMT:
        check_expr(n->child[0]);
        break;

    default:
        break;
    }
}

int semantic_check(AstNode *root)
{
    error_count = 0;
    loop_depth = 0;
    switch_depth = 0;
    function_depth = 0;
    current_return = TYPE_KHALI;
    symtab_init();
    check_list(root);
    return error_count == 0;
}

int semantic_errors(void)
{
    return error_count;
}
