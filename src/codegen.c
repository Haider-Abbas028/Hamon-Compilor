/* Target code generator: 6 registers, memory slots, jump patching, costs. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"
#include "codegen.h"

#define NREGS 6
#define MAX_SLOTS 256

typedef struct { char *name; int slot; int size; } Var;

static Var vars[MAX_SLOTS];
static int var_count = 0;
static char *reg_name[NREGS];       /* which TAC name is held in R0..R5 */
static int reg_dirty[NREGS];
static int next_reg = 0;
static Ins *code_head = NULL;
static Ins *code_tail = NULL;
static int ins_count = 0;
static int total_cost = 0;

/* Cost of each instruction, used by --asm. */
static int cost_of(OpCode op)
{
    switch (op) {
    case OP_LOAD: case OP_STORE: case OP_ADD: case OP_SUB: case OP_MUL:
    case OP_DIV: case OP_MOD: case OP_POW: case OP_CMP: case OP_JMP: case OP_JZ:
    case OP_JNZ: case OP_PARAM: case OP_RET: case OP_PRINT: case OP_READ:
    case OP_LOADARG: return 1;
    case OP_CALL: case OP_LARR: case OP_SARR: return 2;
    case OP_LABEL: case OP_HALT: return 0;
    default: return 1;
    }
}

/* Copy a string so it survives after TAC rewriting. */
static char *cg_copy(const char *s)
{
    char *p;

    if (s == NULL) return NULL;
    p = (char *)malloc(strlen(s) + 1);
    if (p == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    strcpy(p, s);
    return p;
}

static int is_number(const char *s)
{
    char *end;

    if (s == NULL || *s == '\0') return 0;
    strtod(s, &end);
    return *end == '\0';
}

static int is_string(const char *s)
{
    size_t n = s == NULL ? 0 : strlen(s);
    return n >= 2 && s[0] == '"' && s[n - 1] == '"';
}

/* Every variable/temp gets one home memory slot; arrays reserve a range. */
static int intern(const char *name)
{
    int i;

    if (name == NULL) return -1;
    for (i = 0; i < var_count; i++) {
        if (strcmp(vars[i].name, name) == 0) return i;
    }
    if (var_count >= MAX_SLOTS) {
        fprintf(stderr, "Too many variables.\n");
        exit(2);
    }
    vars[var_count].name = cg_copy(name);
    vars[var_count].slot = var_count;
    vars[var_count].size = 1;
    return var_count++;
}

/* Convert a name to its real memory slot (arrays reserve a whole range). */
static int mem_slot(const char *name)
{
    return vars[intern(name)].slot;
}

static Operand blank(void)
{
    Operand o;
    memset(&o, 0, sizeof(o));
    o.mode = M_IMM;
    return o;
}

static Operand op_imm(double n)
{
    Operand o = blank();
    o.num = n;
    return o;
}

static Operand op_reg(int r)
{
    Operand o = blank();
    o.mode = M_REG;
    o.reg = r;
    return o;
}

static Operand op_mem(int slot)
{
    Operand o = blank();
    o.mode = M_MEM;
    o.slot = slot;
    return o;
}

static Operand op_label(const char *s)
{
    Operand o = blank();
    o.mode = M_LABEL;
    o.str = cg_copy(s);
    return o;
}

static Operand op_string(const char *s)
{
    Operand o = blank();
    size_t n = strlen(s);
    o.mode = M_STR;
    o.str = (char *)malloc(n);
    if (o.str == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    memcpy(o.str, s + 1, n - 2);
    o.str[n - 2] = '\0';
    return o;
}

static Operand op_retval(void)
{
    Operand o = blank();
    o.mode = M_RET;
    return o;
}

/* Print one operand in a short assembly-like form. */
static void operand_text(Operand o, char *buf, size_t n)
{
    switch (o.mode) {
    case M_IMM:
        if (o.num == (double)(long)o.num) snprintf(buf, n, "%ld", (long)o.num);
        else snprintf(buf, n, "%g", o.num);
        break;
    case M_REG: snprintf(buf, n, "R%d", o.reg); break;
    case M_MEM: snprintf(buf, n, "M[%d]", o.slot); break;
    case M_LABEL: snprintf(buf, n, "%s", o.str); break;
    case M_STR: snprintf(buf, n, "\"%s\"", o.str); break;
    case M_RET: snprintf(buf, n, "RETVAL"); break;
    }
}

/* Human-readable line for --asm. */
static void format_ins(Ins *ins)
{
    char a[64], b[64], c[64];
    char buf[256];

    operand_text(ins->a, a, sizeof(a));
    operand_text(ins->b, b, sizeof(b));
    operand_text(ins->c, c, sizeof(c));

    switch (ins->op) {
    case OP_LOAD:   snprintf(buf, sizeof(buf), "LOAD %s, %s", c, a); break;
    case OP_STORE:  snprintf(buf, sizeof(buf), "STORE %s, %s", c, a); break;
    case OP_ADD:    snprintf(buf, sizeof(buf), "ADD %s, %s, %s", c, a, b); break;
    case OP_SUB:    snprintf(buf, sizeof(buf), "SUB %s, %s, %s", c, a, b); break;
    case OP_MUL:    snprintf(buf, sizeof(buf), "MUL %s, %s, %s", c, a, b); break;
    case OP_DIV:    snprintf(buf, sizeof(buf), "DIV %s, %s, %s", c, a, b); break;
    case OP_MOD:    snprintf(buf, sizeof(buf), "MOD %s, %s, %s", c, a, b); break;
    case OP_POW:    snprintf(buf, sizeof(buf), "POW %s, %s, %s", c, a, b); break;
    case OP_CMP:    snprintf(buf, sizeof(buf), "CMP %s, %s, %s -> %s",
                            ins->opname, a, b, c); break;
    case OP_JMP:    snprintf(buf, sizeof(buf), "JMP %s", a); break;
    case OP_JZ:     snprintf(buf, sizeof(buf), "JZ %s, %s", a, b); break;
    case OP_JNZ:    snprintf(buf, sizeof(buf), "JNZ %s, %s", a, b); break;
    case OP_PARAM:  snprintf(buf, sizeof(buf), "PARAM %s", a); break;
    case OP_CALL:   snprintf(buf, sizeof(buf), "CALL %s, %s", a, b); break;
    case OP_RET:
        if (ins->b.num != 0) snprintf(buf, sizeof(buf), "RET %s", a);
        else snprintf(buf, sizeof(buf), "RET");
        break;
    case OP_PRINT:  snprintf(buf, sizeof(buf), "PRINT %s", a); break;
    case OP_READ:   snprintf(buf, sizeof(buf), "READ %s", c); break;
    case OP_LARR:   snprintf(buf, sizeof(buf), "LARR %s, %s, %s", c, a, b); break;
    case OP_SARR:   snprintf(buf, sizeof(buf), "SARR %s, %s, %s", a, b, c); break;
    case OP_LOADARG: snprintf(buf, sizeof(buf), "LOADARG %s, %s", c, a); break;
    case OP_LABEL:  snprintf(buf, sizeof(buf), "LABEL %s", a); break;
    case OP_HALT:   snprintf(buf, sizeof(buf), "HALT"); break;
    }
    ins->text = cg_copy(buf);
}

/* Append one target instruction. */
static void emit(OpCode op, Operand a, Operand b, Operand c, const char *opname)
{
    Ins *x = (Ins *)calloc(1, sizeof(Ins));
    if (x == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    x->op = op;
    x->a = a;
    x->b = b;
    x->c = c;
    x->opname = cg_copy(opname);
    x->cost = cost_of(op);
    format_ins(x);
    if (code_tail == NULL) code_head = x;
    else code_tail->next = x;
    code_tail = x;
    ins_count++;
    total_cost += x->cost;
}

/* Evict a register: write it back first if it changed. */
static void spill(int r)
{
    if (reg_name[r] != NULL) {
        if (reg_dirty[r]) {
            emit(OP_STORE, op_reg(r), blank(),
                 op_mem(mem_slot(reg_name[r])), NULL);
        }
        reg_name[r] = NULL;
        reg_dirty[r] = 0;
    }
}

/* Remember that a name now lives in a register. */
static Operand assign_reg(const char *name)
{
    int r;

    for (r = 0; r < NREGS; r++) {
        if (reg_name[r] != NULL && strcmp(reg_name[r], name) == 0) {
            reg_name[r] = NULL;      /* old value is replaced */
            reg_dirty[r] = 0;
        }
    }
    r = next_reg++ % NREGS;
    spill(r);
    reg_name[r] = cg_copy(name);
    reg_dirty[r] = 1;
    return op_reg(r);
}

/* Get an operand for a TAC name (literal, memory or register). */
static Operand operand_of(const char *s)
{
    int i;

    if (s == NULL) return op_imm(0);
    if (is_number(s)) return op_imm(strtod(s, NULL));
    if (is_string(s)) return op_string(s);
    intern(s);
    for (i = 0; i < NREGS; i++) {
        if (reg_name[i] != NULL && strcmp(reg_name[i], s) == 0) {
            return op_reg(i);
        }
    }
    i = next_reg++ % NREGS;
    spill(i);
    emit(OP_LOAD, op_mem(mem_slot(s)), blank(), op_reg(i), NULL);
    reg_name[i] = cg_copy(s);
    reg_dirty[i] = 0;
    return op_reg(i);
}

/* Write all changed registers to memory and forget their names.
   Forgetting matters in loops: the same instruction runs again with fresh loads. */
static void clear_regs(void)
{
    int i;
    for (i = 0; i < NREGS; i++) {
        if (reg_dirty[i]) {
            emit(OP_STORE, op_reg(i), blank(),
                 op_mem(mem_slot(reg_name[i])), NULL);
        }
        reg_name[i] = NULL;
        reg_dirty[i] = 0;
    }
}

/* First pass: assign slots, and reserve enough room for each array. */
static void prescan(Tac *list)
{
    Tac *t;

    for (t = list; t != NULL; t = t->next) {
        switch (t->kind) {
        case TAC_ASSIGN:
            intern(t->result); intern(t->arg1); break;
        case TAC_BINOP: case TAC_UNOP:
            intern(t->result); intern(t->arg1); intern(t->arg2); break;
        case TAC_INDEX_LOAD:
            intern(t->result); intern(t->arg1); break;
        case TAC_INDEX_STORE:
            intern(t->arg1); break;
        case TAC_PARAM: case TAC_READ: case TAC_PRINT: case TAC_RETURN:
            intern(t->arg1); break;
        case TAC_FUNC_PARAM:
            intern(t->result); break;
        default: break;
        }
        if ((t->kind == TAC_INDEX_LOAD || t->kind == TAC_INDEX_STORE) &&
            is_number(t->arg2)) {
            int idx = (int)strtod(t->arg2, NULL);
            int v = intern(t->arg1);
            if (idx + 1 > vars[v].size) vars[v].size = idx + 1;
        }
    }
    /* Now that every array size is known, hand out non-overlapping slots. */
    {
        int i, at = 0;
        for (i = 0; i < var_count; i++) {
            vars[i].slot = at;
            at += vars[i].size;
        }
        if (at > MAX_SLOTS) {
            fprintf(stderr, "Not enough memory slots.\n");
            exit(2);
        }
    }
}

/* Turn TAC arithmetic into one of the five arithmetic opcodes. */
static OpCode arith_op(const char *s)
{
    if (strcmp(s, "+") == 0) return OP_ADD;
    if (strcmp(s, "-") == 0) return OP_SUB;
    if (strcmp(s, "*") == 0) return OP_MUL;
    if (strcmp(s, "/") == 0) return OP_DIV;
    if (strcmp(s, "%") == 0) return OP_MOD;
    if (strcmp(s, "**") == 0) return OP_POW;
    return OP_CMP;
}

/* Concatenate two string literals at compile time. */
static Operand concat_strings(const char *a, const char *b)
{
    Operand o = blank();
    size_t n = strlen(a) + strlen(b) - 2;
    o.mode = M_STR;
    o.str = (char *)malloc(n);
    if (o.str == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    memcpy(o.str, a + 1, strlen(a) - 2);
    memcpy(o.str + strlen(a) - 2, b + 1, strlen(b) - 2);
    o.str[n - 2] = '\0';
    return o;
}

/* Translate one TAC instruction; param_idx counts function parameters. */
static void gen_one(Tac *t, int *param_idx)
{
    Operand a, b, dst;

    switch (t->kind) {
    case TAC_ASSIGN:
        dst = assign_reg(t->result);
        emit(OP_LOAD, operand_of(t->arg1), blank(), dst, NULL);
        break;

    case TAC_BINOP:
        dst = assign_reg(t->result);
        if (is_string(t->arg1) && is_string(t->arg2) && strcmp(t->op, "+") == 0) {
            emit(OP_LOAD, concat_strings(t->arg1, t->arg2), blank(), dst, NULL);
        } else {
            a = operand_of(t->arg1);
            b = operand_of(t->arg2);
            emit(arith_op(t->op), a, b, dst,
                 arith_op(t->op) == OP_CMP ? t->op : NULL);
        }
        break;

    case TAC_UNOP:
        dst = assign_reg(t->result);
        a = operand_of(t->arg1);
        if (strcmp(t->op, "-") == 0) {
            emit(OP_SUB, op_imm(0), a, dst, NULL);
        } else if (strcmp(t->op, "na") == 0) {
            emit(OP_CMP, op_imm(0), a, dst, "==");
        } else {
            emit(OP_LOAD, a, blank(), dst, NULL);
        }
        break;

    case TAC_INDEX_LOAD:
        dst = assign_reg(t->result);
        emit(OP_LARR, op_mem(mem_slot(t->arg1)), operand_of(t->arg2), dst, NULL);
        break;

    case TAC_INDEX_STORE:
        emit(OP_SARR, op_mem(mem_slot(t->arg1)), operand_of(t->arg2),
             operand_of(t->result), NULL);
        break;

    case TAC_PARAM:
        emit(OP_PARAM, operand_of(t->arg1), blank(), blank(), NULL);
        break;

    case TAC_CALL:
        clear_regs();
        emit(OP_CALL, op_label(t->arg1), op_imm(strtod(t->arg2, NULL)),
             blank(), NULL);
        dst = assign_reg(t->result);
        emit(OP_LOAD, op_retval(), blank(), dst, NULL);
        break;

    case TAC_RETURN:
        if (t->arg1 == NULL) {
            emit(OP_RET, blank(), op_imm(0), blank(), NULL);
        } else {
            emit(OP_RET, operand_of(t->arg1), op_imm(1), blank(), NULL);
        }
        break;

    case TAC_LABEL:
        clear_regs();
        emit(OP_LABEL, op_label(t->result), blank(), blank(), NULL);
        break;

    case TAC_GOTO:
        clear_regs();
        emit(OP_JMP, op_label(t->result), blank(), blank(), NULL);
        break;

    case TAC_IF_FALSE:
        clear_regs();
        emit(OP_JZ, operand_of(t->arg1), op_label(t->result), blank(), NULL);
        break;

    case TAC_IF_TRUE:
        clear_regs();
        emit(OP_JNZ, operand_of(t->arg1), op_label(t->result), blank(), NULL);
        break;

    case TAC_PRINT:
        emit(OP_PRINT, operand_of(t->arg1), blank(), blank(), NULL);
        break;

    case TAC_READ:
        emit(OP_READ, blank(), blank(), op_mem(mem_slot(t->arg1)), NULL);
        break;

    case TAC_FUNC_START:
        clear_regs();
        intern(t->result);
        *param_idx = 0;
        emit(OP_LABEL, op_label(t->result), blank(), blank(), NULL);
        break;

    case TAC_FUNC_PARAM:
        emit(OP_LOADARG, op_imm((*param_idx)++), blank(),
             assign_reg(t->result), NULL);
        break;

    case TAC_FUNC_END:
        clear_regs();
        emit(OP_RET, blank(), op_imm(0), blank(), NULL);
        break;
    }
}

/* Replace label operands by real instruction indexes. */
static void patch_operand(Ins *list, Operand *o)
{
    Ins *p;
    int i = 0;

    if (o->mode != M_LABEL) return;
    for (p = list; p != NULL; p = p->next, i++) {
        if (p->op == OP_LABEL && p->a.str != NULL &&
            strcmp(p->a.str, o->str) == 0) {
            o->target = i;
            return;
        }
    }
    o->target = ins_count - 1;       /* otherwise stop at HALT */
}

void codegen_run(void)
{
    Tac *t;
    Ins *p;
    int param_idx = 0;
    int in_func = 0;

    prescan(tac_first());

    /* Jump over function bodies; main code is emitted after them. */
    emit(OP_JMP, op_label("__main__"), blank(), blank(), NULL);
    for (t = tac_first(); t != NULL; t = t->next) {
        if (t->kind == TAC_FUNC_START) in_func = 1;
        if (in_func) gen_one(t, &param_idx);
        if (t->kind == TAC_FUNC_END) in_func = 0;
    }
    clear_regs();

    emit(OP_LABEL, op_label("__main__"), blank(), blank(), NULL);
    for (t = tac_first(); t != NULL; t = t->next) {
        if (t->kind == TAC_FUNC_START) in_func = 1;
        if (!in_func) gen_one(t, &param_idx);
        if (t->kind == TAC_FUNC_END) in_func = 0;
    }
    clear_regs();
    emit(OP_HALT, blank(), blank(), blank(), NULL);

    for (p = code_head; p != NULL; p = p->next) {
        patch_operand(code_head, &p->a);
        patch_operand(code_head, &p->b);
        patch_operand(code_head, &p->c);
    }
}

void codegen_print(void)
{
    Ins *p;
    int i = 0;

    printf("=== Target Code (6 registers) ===\n");
    for (p = code_head; p != NULL; p = p->next, i++) {
        printf("%4d  %-42s ; cost %d\n", i, p->text, p->cost);
    }
    printf("Total cost: %d instructions units for %d instructions.\n",
           total_cost, ins_count);
}

int codegen_total_cost(void) { return total_cost; }
Ins *codegen_first(void) { return code_head; }
int codegen_count(void) { return ins_count; }
int codegen_slot_count(void) { return var_count; }
