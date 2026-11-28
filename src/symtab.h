/* Scoped symbol table for the semantic phase. */
#ifndef HAMON_SYMTAB_H
#define HAMON_SYMTAB_H

typedef enum {
    TYPE_ADAD,
    TYPE_ASHARIYA,
    TYPE_HARF,
    TYPE_JUMLA,
    TYPE_FAISLA,
    TYPE_KHALI,
    TYPE_ERROR
} Type;

typedef enum {
    KIND_VAR,
    KIND_ARRAY,
    KIND_FUNC
} SymKind;

typedef struct Symbol {
    char *name;
    Type type;              /* element type for arrays, return type for functions */
    SymKind kind;
    int scope;
    int line;
    int size;               /* array size */
    int nparams;            /* function parameter count */
    Type params[8];         /* function parameter types */
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    int level;
    Symbol *symbols;
    struct Scope *parent;
    struct Scope *next;     /* keeps all scopes for printing */
} Scope;

/* Start with an empty global scope. */
void symtab_init(void);

/* Enter a nested scope / return to the parent scope. */
void symtab_push(void);
void symtab_pop(void);
int symtab_level(void);

/* Insert in the current scope; returns NULL if already declared here. */
Symbol *symtab_insert(const char *name, Type type, SymKind kind, int line);

/* Lookup in the current scope only, or in all enclosing scopes. */
Symbol *symtab_lookup_local(const char *name);
Symbol *symtab_lookup(const char *name);

/* Print every scope with its symbols, for the --symtab flag. */
void symtab_print(void);

/* Convert a spec keyword to a Type and back to a printable name. */
Type type_from_string(const char *s);
const char *type_name(Type t);

#endif
