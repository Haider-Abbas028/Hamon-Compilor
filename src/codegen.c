/* Hamon target code generator */
#include <math.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tac.h"
#include "codegen.h"

#define NREGS 6
#define MAX_SLOTS 256
#define MAX_INSTRUCTIONS 4096

typedef struct {
    char *name;
    int slot;
    int size;
} Var;

static Var vars[MAX_SLOTS];
static int var_count = 0;
static int total_slots = 0;

static char *reg_name[NREGS];
static int reg_dirty[NREGS];
static int next_reg = 0;

static Ins *code_head = NULL;
static Ins *code_tail = NULL;
static int ins_count = 0;
static int total_cost = 0;

static int codegen_failed = 0;

/* Error handling */
static void cg_error(const char *message)
{
    fprintf(stderr, "[Hamon Codegen Error] %s\n", message);
    codegen_failed = 1;
}

/* Copy string safely */
static char *cg_copy(const char *s)
{
    char *p;

    if (!s)
        return NULL;

    p = (char *)malloc(strlen(s) + 1);

    if (!p) {
        cg_error("Out of memory.");
        exit(2);
    }

    strcpy(p, s);
    return p;
}

/* Release an operand-owned string */
static void free_operand(Operand *o)
{
    if (!o)
        return;

    if (o->mode == M_LABEL || o->mode == M_STR)
        free(o->str);

    o->str = NULL;
}

/* Reset all code generator state */
static void reset_codegen(void)
{
    Ins *p;
    Ins *next;
    int i;

    for (p = code_head; p != NULL; p = next) {
        next = p->next;

        free_operand(&p->a);
        free_operand(&p->b);
        free_operand(&p->c);

        free(p->opname);
        free(p->text);
        free(p);
    }

    for (i = 0; i < var_count; i++)
        free(vars[i].name);

    for (i = 0; i < NREGS; i++) {
        free(reg_name[i]);
        reg_name[i] = NULL;
        reg_dirty[i] = 0;
    }

    memset(vars, 0, sizeof(vars));

    var_count = 0;
    total_slots = 0;
    next_reg = 0;

    code_head = NULL;
    code_tail = NULL;
    ins_count = 0;
    total_cost = 0;
    codegen_failed = 0;
}

/* Instruction cost */
static int cost_of(OpCode op)
{
    switch (op) {
    case OP_LOAD:
    case OP_STORE:
    case OP_ADD:
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
    case OP_MOD:
    case OP_POW:
    case OP_CMP:
    case OP_JMP:
    case OP_JZ:
    case OP_JNZ:
    case OP_PARAM:
    case OP_RET:
    case OP_PRINT:
    case OP_READ:
    case OP_LOADARG:
        return 1;

    case OP_CALL:
    case OP_LARR:
    case OP_SARR:
        return 2;

    case OP_LABEL:
    case OP_HALT:
        return 0;

    default:
        return 1;
    }
}

/* Strict numeric detection */
static int is_number(const char *s)
{
    char *end;
    double value;

    if (!s || !*s)
        return 0;

    errno = 0;
    value = strtod(s, &end);

    if (end == s || *end != '\0' || errno == ERANGE)
        return 0;

    (void)value;
    return 1;
}

/* String literal detection */
static int is_string(const char *s)
{
    size_t n;

    if (!s)
        return 0;

    n = strlen(s);

    return n >= 2 && s[0] == '"' && s[n - 1] == '"';
}

/* Register a name */
static int intern(const char *name)
{
    int i;

    if (!name || !*name)
        return -1;

    for (i = 0; i < var_count; i++) {
        if (strcmp(vars[i].name, name) == 0)
            return i;
    }

    if (var_count >= MAX_SLOTS) {
        cg_error("Too many variables or temporaries.");
        exit(2);
    }

    vars[var_count].name = cg_copy(name);
    vars[var_count].slot = -1;
    vars[var_count].size = 1;

    return var_count++;
}

/* Get memory slot */
static int mem_slot(const char *name)
{
    int i = intern(name);

    if (i < 0) {
        cg_error("Invalid variable name.");
        exit(2);
    }

    if (vars[i].slot < 0) {
        cg_error("Memory layout has not been initialized.");
        exit(2);
    }

    return vars[i].slot;
}

/* Empty operand */
static Operand blank(void)
{
    Operand o;

    memset(&o, 0, sizeof(o));
    o.mode = M_IMM;

    return o;
}

/* Immediate operand */
static Operand op_imm(double n)
{
    Operand o = blank();

    o.mode = M_IMM;
    o.num = n;

    return o;
}

/* Register operand */
static Operand op_reg(int r)
{
    Operand o = blank();

    o.mode = M_REG;
    o.reg = r;

    return o;
}

/* Memory operand */
static Operand op_mem(int slot)
{
    Operand o = blank();

    o.mode = M_MEM;
    o.slot = slot;

    return o;
}

/* Label operand */
static Operand op_label(const char *s)
{
    Operand o = blank();

    o.mode = M_LABEL;
    o.str = cg_copy(s);

    return o;
}

/* String operand */
static Operand op_string(const char *s)
{
    Operand o = blank();
    size_t n;

    if (!is_string(s)) {
        cg_error("Invalid string literal.");
        exit(2);
    }

    n = strlen(s);

    o.mode = M_STR;
    o.str = (char *)malloc(n - 1);

    if (!o.str) {
        cg_error("Out of memory.");
        exit(2);
    }

    memcpy(o.str, s + 1, n - 2);
    o.str[n - 2] = '\0';

    return o;
}

/* Return value operand */
static Operand op_retval(void)
{
    Operand o = blank();

    o.mode = M_RET;

    return o;
}

/* Format operand */
static void operand_text(Operand o, char *buf, size_t n)
{
    switch (o.mode) {
    case M_IMM:
        snprintf(buf, n, "%g", o.num);
        break;

    case M_REG:
        snprintf(buf, n, "R%d", o.reg);
        break;

    case M_MEM:
        snprintf(buf, n, "M[%d]", o.slot);
        break;

    case M_LABEL:
        snprintf(buf, n, "%s", o.str ? o.str : "<invalid>");
        break;

    case M_STR:
        snprintf(buf, n, "\"%s\"", o.str ? o.str : "");
        break;

    case M_RET:
        snprintf(buf, n, "RETVAL");
        break;

    default:
        snprintf(buf, n, "<invalid operand>");
        break;
    }
}

/* Format instruction */
static void format_ins(Ins *ins)
{
    char a[64], b[64], c[64];
    char buf[256];

    operand_text(ins->a, a, sizeof(a));
    operand_text(ins->b, b, sizeof(b));
    operand_text(ins->c, c, sizeof(c));

    switch (ins->op) {
    case OP_LOAD:
        snprintf(buf, sizeof(buf), "LOAD %s, %s", c, a);
        break;
    case OP_STORE:
        snprintf(buf, sizeof(buf), "STORE %s, %s", c, a);
        break;
    case OP_ADD:
        snprintf(buf, sizeof(buf), "ADD %s, %s, %s", c, a, b);
        break;
    case OP_SUB:
        snprintf(buf, sizeof(buf), "SUB %s, %s, %s", c, a, b);
        break;
    case OP_MUL:
        snprintf(buf, sizeof(buf), "MUL %s, %s, %s", c, a, b);
        break;
    case OP_DIV:
        snprintf(buf, sizeof(buf), "DIV %s, %s, %s", c, a, b);
        break;
    case OP_MOD:
        snprintf(buf, sizeof(buf), "MOD %s, %s, %s", c, a, b);
        break;
    case OP_POW:
        snprintf(buf, sizeof(buf), "POW %s, %s, %s", c, a, b);
        break;
    case OP_CMP:
        snprintf(buf, sizeof(buf), "CMP %s, %s, %s -> %s",
                 ins->opname ? ins->opname : "?",
                 a, b, c);
        break;
    case OP_JMP:
        snprintf(buf, sizeof(buf), "JMP %s", a);
        break;
    case OP_JZ:
        snprintf(buf, sizeof(buf), "JZ %s, %s", a, b);
        break;
    case OP_JNZ:
        snprintf(buf, sizeof(buf), "JNZ %s, %s", a, b);
        break;
    case OP_PARAM:
        snprintf(buf, sizeof(buf), "PARAM %s", a);
        break;
    case OP_CALL:
        snprintf(buf, sizeof(buf), "CALL %s, %s", a, b);
        break;
    case OP_RET:
        snprintf(buf, sizeof(buf), "RET %s",
                 ins->b.num != 0 ? a : "");
        break;
    case OP_PRINT:
        snprintf(buf, sizeof(buf), "PRINT %s", a);
        break;
    case OP_READ:
        snprintf(buf, sizeof(buf), "READ %s", c);
        break;
    case OP_LARR:
        snprintf(buf, sizeof(buf), "LARR %s, %s, %s", c, a, b);
        break;
    case OP_SARR:
        snprintf(buf, sizeof(buf), "SARR %s, %s, %s", a, b, c);
        break;
    case OP_LOADARG:
        snprintf(buf, sizeof(buf), "LOADARG %s, %s", c, a);
        break;
    case OP_LABEL:
        snprintf(buf, sizeof(buf), "LABEL %s", a);
        break;
    case OP_HALT:
        snprintf(buf, sizeof(buf), "HALT");
        break;
    default:
        snprintf(buf, sizeof(buf), "UNKNOWN");
        break;
    }

    ins->text = cg_copy(buf);
}

/* Emit instruction */
static void emit(OpCode op, Operand a, Operand b,
                Operand c, const char *opname)
{
    Ins *x;

    if (ins_count >= MAX_INSTRUCTIONS) {
        cg_error("Generated instruction limit exceeded.");
        exit(2);
    }

    x = (Ins *)calloc(1, sizeof(Ins));

    if (!x) {
        cg_error("Out of memory.");
        exit(2);
    }

    x->op = op;
    x->a = a;
    x->b = b;
    x->c = c;
    x->opname = cg_copy(opname);
    x->cost = cost_of(op);

    format_ins(x);

    if (!code_tail)
        code_head = x;
    else
        code_tail->next = x;

    code_tail = x;

    ins_count++;
    total_cost += x->cost;
}

/* Spill register */
static void spill(int r)
{
    if (r < 0 || r >= NREGS)
        return;

    if (!reg_name[r])
        return;

    if (reg_dirty[r]) {
        emit(OP_STORE,
             op_reg(r),
             blank(),
             op_mem(mem_slot(reg_name[r])),
             NULL);
    }

    free(reg_name[r]);
    reg_name[r] = NULL;
    reg_dirty[r] = 0;
}

/* Allocate register for result */
static Operand assign_reg(const char *name)
{
    int r;

    if (!name)
        return op_imm(0);

    for (r = 0; r < NREGS; r++) {
        if (reg_name[r] && strcmp(reg_name[r], name) == 0) {
            free(reg_name[r]);
            reg_name[r] = NULL;
            reg_dirty[r] = 0;
        }
    }

    r = next_reg++ % NREGS;
    spill(r);

    reg_name[r] = cg_copy(name);
    reg_dirty[r] = 1;

    return op_reg(r);
}

/* Operand from TAC */
static Operand operand_of(const char *s)
{
    int i, r;

    if (!s)
        return op_imm(0);

    if (is_number(s))
        return op_imm(strtod(s, NULL));

    if (is_string(s))
        return op_string(s);

    i = intern(s);

    if (i < 0)
        return op_imm(0);

    for (r = 0; r < NREGS; r++) {
        if (reg_name[r] && strcmp(reg_name[r], s) == 0)
            return op_reg(r);
    }

    r = next_reg++ % NREGS;
    spill(r);

    emit(OP_LOAD,
         op_mem(mem_slot(s)),
         blank(),
         op_reg(r),
         NULL);

    reg_name[r] = cg_copy(s);
    reg_dirty[r] = 0;

    return op_reg(r);
}

/* Flush all registers */
static void clear_regs(void)
{
    int i;

    for (i = 0; i < NREGS; i++) {
        if (reg_name[i] && reg_dirty[i]) {
            emit(OP_STORE,
                 op_reg(i),
                 blank(),
                 op_mem(mem_slot(reg_name[i])),
                 NULL);
        }

        free(reg_name[i]);
        reg_name[i] = NULL;
        reg_dirty[i] = 0;
    }
}

/* Determine array allocation requirements */
static void prescan(Tac *list)
{
    Tac *t;

    for (t = list; t; t = t->next) {
        switch (t->kind) {
        case TAC_ASSIGN:
            intern(t->result);
            intern(t->arg1);
            break;

        case TAC_BINOP:
        case TAC_UNOP:
            intern(t->result);
            intern(t->arg1);
            intern(t->arg2);
            break;

        case TAC_INDEX_LOAD:
            intern(t->result);
            intern(t->arg1);
            break;

        case TAC_INDEX_STORE:
            intern(t->arg1);
            break;

        case TAC_PARAM:
        case TAC_READ:
        case TAC_PRINT:
        case TAC_RETURN:
            intern(t->arg1);
            break;

        case TAC_FUNC_PARAM:
            intern(t->result);
            break;

        case TAC_CALL:
            /*
             * Function-call results are assigned to temporaries after the
             * call. They must receive memory slots during prescan, before
             * register spilling or flushing can access them.
             */
            intern(t->result);
            break;

        default:
            break;
        }

        if ((t->kind == TAC_INDEX_LOAD ||
             t->kind == TAC_INDEX_STORE) &&
             is_number(t->arg2)) {

            double d = strtod(t->arg2, NULL);
            int v;

            if (!isfinite(d) || d < 0 || d != trunc(d)) {
                cg_error("Invalid constant array index.");
                exit(2);
            }

            if (d >= MAX_SLOTS) {
                cg_error("Array index exceeds memory capacity.");
                exit(2);
            }

            v = intern(t->arg1);

            if (v >= 0 && d + 1 > vars[v].size)
                vars[v].size = (int)d + 1;
        }
    }

    /* Allocate memory slots */
    {
        int i;
        int at = 0;

        for (i = 0; i < var_count; i++) {
            if (vars[i].size < 1)
                vars[i].size = 1;

            if (vars[i].size > MAX_SLOTS - at) {
                cg_error("Memory slot capacity exceeded.");
                exit(2);
            }

            vars[i].slot = at;
            at += vars[i].size;
        }

        total_slots = at;
    }
}

/* Arithmetic operator */
static OpCode arith_op(const char *s)
{
    if (!s) return OP_CMP;

    if (!strcmp(s, "+"))  return OP_ADD;
    if (!strcmp(s, "-"))  return OP_SUB;
    if (!strcmp(s, "*"))  return OP_MUL;
    if (!strcmp(s, "/"))  return OP_DIV;
    if (!strcmp(s, "%"))  return OP_MOD;
    if (!strcmp(s, "**")) return OP_POW;

    return OP_CMP;
}

/* Concatenate string literals safely */
static Operand concat_strings(const char *a, const char *b)
{
    Operand o = blank();
    size_t la, lb, content_a, content_b, total;

    if (!is_string(a) || !is_string(b)) {
        cg_error("Invalid string concatenation.");
        exit(2);
    }

    la = strlen(a);
    lb = strlen(b);

    content_a = la - 2;
    content_b = lb - 2;

    if (content_a > (size_t)-1 - content_b - 1) {
        cg_error("String concatenation size overflow.");
        exit(2);
    }

    total = content_a + content_b + 1;

    o.mode = M_STR;
    o.str = (char *)malloc(total);

    if (!o.str) {
        cg_error("Out of memory.");
        exit(2);
    }

    memcpy(o.str, a + 1, content_a);
    memcpy(o.str + content_a, b + 1, content_b);
    o.str[content_a + content_b] = '\0';

    return o;
}

/* Generate one TAC instruction */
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

        if (is_string(t->arg1) &&
            is_string(t->arg2) &&
            t->op && !strcmp(t->op, "+")) {
            emit(OP_LOAD,
                 concat_strings(t->arg1, t->arg2),
                 blank(),
                 dst,
                 NULL);
        } else {
            a = operand_of(t->arg1);
            b = operand_of(t->arg2);

            emit(arith_op(t->op),
                 a, b, dst,
                 arith_op(t->op) == OP_CMP ? t->op : NULL);
        }
        break;

    case TAC_UNOP:
        dst = assign_reg(t->result);
        a = operand_of(t->arg1);

        if (t->op && !strcmp(t->op, "-")) {
            emit(OP_SUB, op_imm(0), a, dst, NULL);
        } else if (t->op && !strcmp(t->op, "na")) {
            emit(OP_CMP, op_imm(0), a, dst, "==");
        } else {
            emit(OP_LOAD, a, blank(), dst, NULL);
        }
        break;

    case TAC_INDEX_LOAD:
        dst = assign_reg(t->result);
        emit(OP_LARR, op_mem(mem_slot(t->arg1)),
             operand_of(t->arg2), dst, NULL);
        break;

    case TAC_INDEX_STORE:
        emit(OP_SARR, op_mem(mem_slot(t->arg1)),
             operand_of(t->arg2), operand_of(t->result), NULL);
        break;

    case TAC_PARAM:
        emit(OP_PARAM, operand_of(t->arg1), blank(), blank(), NULL);
        break;

    case TAC_CALL:
        clear_regs();
        emit(OP_CALL,
             op_label(t->arg1),
             op_imm(strtod(t->arg2 ? t->arg2 : "0", NULL)),
             blank(),
             NULL);

        if (t->result) {
            dst = assign_reg(t->result);
            emit(OP_LOAD, op_retval(), blank(), dst, NULL);
        }
        break;

    case TAC_RETURN:
        if (!t->arg1)
            emit(OP_RET, blank(), op_imm(0), blank(), NULL);
        else
            emit(OP_RET, operand_of(t->arg1), op_imm(1), blank(), NULL);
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
        emit(OP_JZ, operand_of(t->arg1),
             op_label(t->result), blank(), NULL);
        break;

    case TAC_IF_TRUE:
        clear_regs();
        emit(OP_JNZ, operand_of(t->arg1),
             op_label(t->result), blank(), NULL);
        break;

    case TAC_PRINT:
        /*
         * b = 0: print a space after this argument.
         * b = 1: print a newline after this argument.
         * An absent marker defaults to ending the line.
         */
        emit(OP_PRINT, operand_of(t->arg1),
             op_imm(t->arg2 && strcmp(t->arg2, "0") == 0 ? 0 : 1),
             blank(), NULL);
        break;

    case TAC_READ:
        emit(OP_READ, blank(), blank(),
             op_mem(mem_slot(t->arg1)), NULL);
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

    default:
        break;
    }
}

/* Resolve labels */
static int patch_operand(Ins *list, Operand *o)
{
    Ins *p;
    int i = 0;

    if (o->mode != M_LABEL)
        return 1;

    for (p = list; p; p = p->next, i++) {
        if (p->op == OP_LABEL &&
            p->a.str && o->str &&
            !strcmp(p->a.str, o->str)) {
            o->target = i;
            return 1;
        }
    }

    fprintf(stderr,
        "[Hamon Codegen Error] Unresolved label: %s\n",
        o->str ? o->str : "<null>");

    codegen_failed = 1;
    return 0;
}

/* Generate target code */
void codegen_run(void)
{
    Tac *t;
    Ins *p;
    int param_idx = 0;
    int in_func = 0;

    reset_codegen();

    prescan(tac_first());

    if (codegen_failed)
        return;

    /* Skip function definitions and jump to main. */
    emit(OP_JMP, op_label("__main__"), blank(), blank(), NULL);

    for (t = tac_first(); t; t = t->next) {
        if (t->kind == TAC_FUNC_START)
            in_func = 1;

        if (in_func)
            gen_one(t, &param_idx);

        if (t->kind == TAC_FUNC_END)
            in_func = 0;
    }

    clear_regs();

    emit(OP_LABEL, op_label("__main__"), blank(), blank(), NULL);

    in_func = 0;
    param_idx = 0;

    for (t = tac_first(); t; t = t->next) {
        if (t->kind == TAC_FUNC_START)
            in_func = 1;

        if (!in_func)
            gen_one(t, &param_idx);

        if (t->kind == TAC_FUNC_END)
            in_func = 0;
    }

    clear_regs();
    emit(OP_HALT, blank(), blank(), blank(), NULL);

    for (p = code_head; p; p = p->next) {
        if (!patch_operand(code_head, &p->a) ||
            !patch_operand(code_head, &p->b) ||
            !patch_operand(code_head, &p->c)) {
            codegen_failed = 1;
        }
    }
}

/* Print generated code */
void codegen_print(void)
{
    Ins *p;
    int i = 0;

    if (codegen_failed) {
        fprintf(stderr, "Target code generation failed.\n");
        return;
    }

    printf("=== Target Code (6 registers) ===\n");

    for (p = code_head; p; p = p->next, i++) {
        printf("%4d  %-42s ; cost %d\n",
               i, p->text ? p->text : "", p->cost);
    }

    printf("Total cost: %d instructions units for %d instructions.\n",
           total_cost, ins_count);
}

int codegen_total_cost(void)
{
    return total_cost;
}

Ins *codegen_first(void)
{
    return code_head;
}

int codegen_count(void)
{
    return ins_count;
}

int codegen_slot_count(void)
{
    return total_slots;
}