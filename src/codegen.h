/* Target instruction set and code generator for Hamon. */
#ifndef HAMON_CODEGEN_H
#define HAMON_CODEGEN_H

typedef enum {
    OP_LOAD, OP_STORE, OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_POW, OP_CMP,
    OP_JMP, OP_JZ, OP_JNZ, OP_PARAM, OP_CALL, OP_RET, OP_PRINT, OP_READ,
    OP_LARR, OP_SARR, OP_LOADARG, OP_LABEL, OP_HALT
} OpCode;

typedef enum { M_IMM, M_REG, M_MEM, M_LABEL, M_STR, M_RET } Mode;

typedef struct {
    Mode mode;
    double num;
    int reg;
    int slot;
    int target;             /* patched jump/call destination */
    char *str;              /* label or string literal */
} Operand;

typedef struct Ins {
    OpCode op;
    Operand a, b, c;
    int cost;
    char *opname;           /* operator for CMP (==, <, ...) */
    char *text;
    struct Ins *next;
} Ins;

/* Translate the current TAC list into target instructions. */
void codegen_run(void);

/* Print instructions with their individual and total cost. */
void codegen_print(void);

int codegen_total_cost(void);
Ins *codegen_first(void);
int codegen_count(void);
int codegen_slot_count(void);

#endif
