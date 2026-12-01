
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
    Type type;
    SymKind kind;
    int scope;
    int line;
    int size;
    int nparams;
    Type params[8];
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    int level;
    Symbol *symbols;
    struct Scope *parent;
    struct Scope *next;
} Scope;

void symtab_init(void);

void symtab_push(void);
void symtab_pop(void);
int symtab_level(void);

Symbol *symtab_insert(const char *name, Type type, SymKind kind, int line);

Symbol *symtab_lookup_local(const char *name);
Symbol *symtab_lookup(const char *name);

void symtab_print(void);

Type type_from_string(const char *s);
const char *type_name(Type t);

#endif
