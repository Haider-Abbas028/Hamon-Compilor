/* Symbol table: a stack of scopes, kept alive for the --symtab dump. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

static Scope *current_scope = NULL;
static Scope *all_scopes = NULL;

/* Copy a name into memory that lives until the compiler exits. */
static char *sym_copy(const char *s)
{
    char *p = (char *)malloc(strlen(s) + 1);
    if (p == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    strcpy(p, s);
    return p;
}

void symtab_init(void)
{
    current_scope = NULL;
    all_scopes = NULL;
    symtab_push();
}

void symtab_push(void)
{
    Scope *s = (Scope *)calloc(1, sizeof(Scope));
    if (s == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    s->level = current_scope == NULL ? 0 : current_scope->level + 1;
    s->parent = current_scope;
    s->next = all_scopes;
    all_scopes = s;
    current_scope = s;
}

void symtab_pop(void)
{
    if (current_scope != NULL) {
        current_scope = current_scope->parent;
    }
}

int symtab_level(void)
{
    return current_scope == NULL ? 0 : current_scope->level;
}

Symbol *symtab_lookup_local(const char *name)
{
    Symbol *p;

    if (current_scope == NULL) {
        return NULL;
    }
    for (p = current_scope->symbols; p != NULL; p = p->next) {
        if (strcmp(p->name, name) == 0) {
            return p;
        }
    }
    return NULL;
}

Symbol *symtab_lookup(const char *name)
{
    Scope *s;

    for (s = current_scope; s != NULL; s = s->parent) {
        Symbol *p;
        for (p = s->symbols; p != NULL; p = p->next) {
            if (strcmp(p->name, name) == 0) {
                return p;
            }
        }
    }
    return NULL;
}

Symbol *symtab_insert(const char *name, Type type, SymKind kind, int line)
{
    Symbol *s;

    if (symtab_lookup_local(name) != NULL) {
        return NULL;
    }
    s = (Symbol *)calloc(1, sizeof(Symbol));
    if (s == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    s->name = sym_copy(name);
    s->type = type;
    s->kind = kind;
    s->scope = symtab_level();
    s->line = line;
    s->next = current_scope->symbols;
    current_scope->symbols = s;
    return s;
}

static const char *kind_name(SymKind kind)
{
    if (kind == KIND_ARRAY) return "array";
    if (kind == KIND_FUNC) return "function";
    return "variable";
}

void symtab_print(void)
{
    Scope *s;
    Symbol *p;

    printf("=== Symbol Table ===\n");
    for (s = all_scopes; s != NULL; s = s->next) {
        printf("Scope %d:\n", s->level);
        for (p = s->symbols; p != NULL; p = p->next) {
            printf("  %-12s %-9s %-8s line %d",
                   p->name, type_name(p->type), kind_name(p->kind), p->line);
            if (p->kind == KIND_ARRAY) {
                printf(" size %d", p->size);
            }
            if (p->kind == KIND_FUNC) {
                int i;
                printf(" params %d (", p->nparams);
                for (i = 0; i < p->nparams; i++) {
                    printf("%s%s", i == 0 ? "" : ", ", type_name(p->params[i]));
                }
                printf(")");
            }
            putchar('\n');
        }
    }
}

Type type_from_string(const char *s)
{
    if (strcmp(s, "adad") == 0) return TYPE_ADAD;
    if (strcmp(s, "ashariya") == 0) return TYPE_ASHARIYA;
    if (strcmp(s, "harf") == 0) return TYPE_HARF;
    if (strcmp(s, "jumla") == 0) return TYPE_JUMLA;
    if (strcmp(s, "faisla") == 0) return TYPE_FAISLA;
    if (strcmp(s, "khali") == 0) return TYPE_KHALI;
    return TYPE_ERROR;
}

const char *type_name(Type t)
{
    switch (t) {
    case TYPE_ADAD: return "adad";
    case TYPE_ASHARIYA: return "ashariya";
    case TYPE_HARF: return "harf";
    case TYPE_JUMLA: return "jumla";
    case TYPE_FAISLA: return "faisla";
    case TYPE_KHALI: return "khali";
    default: return "unknown";
    }
}
