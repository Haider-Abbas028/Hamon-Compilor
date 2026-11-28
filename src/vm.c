/* Virtual machine: 6 registers, memory slots, a value stack and call frames. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "codegen.h"
#include "vm.h"

#define MAX_CODE 4096
#define MAX_MEM 256
#define MAX_STACK 256
#define MAX_FRAMES 64
#define STEP_LIMIT 1000000

typedef struct { double num; char *str; int is_str; } Value;
typedef struct { int ret_pc, base, nargs; } Frame;

static Value regs[6], mem[MAX_MEM], stack[MAX_STACK], retval_value;
static Frame frames[MAX_FRAMES];

/* Resolve a source operand into a runtime value. */
static Value read_operand(Operand o)
{
    Value v;
    memset(&v, 0, sizeof(v));

    switch (o.mode) {
    case M_IMM: v.num = o.num; break;
    case M_REG: v = regs[o.reg]; break;
    case M_MEM: v = mem[o.slot]; break;
    case M_STR: case M_LABEL: v.is_str = 1; v.str = o.str; break;
    case M_RET: v = retval_value; break;
    }
    return v;
}

/* Write a value into a destination operand. */
static void write_operand(Operand o, Value v)
{
    if (o.mode == M_REG) regs[o.reg] = v;
    else if (o.mode == M_MEM && o.slot >= 0 && o.slot < MAX_MEM) mem[o.slot] = v;
}

static double number_of(Value v)
{
    return v.is_str ? 0 : v.num;
}

/* likho prints a string as text and a number without a trailing .0. */
static void print_value(Value v)
{
    if (v.is_str) {
        printf("%s\n", v.str);
    } else if (v.num == (double)(long)v.num && v.num > -1e15 && v.num < 1e15) {
        printf("%.0f\n", v.num);
    } else {
        printf("%g\n", v.num);
    }
}

static char *string_of(Value v)
{
    char *buf;

    if (v.is_str) return v.str;
    buf = (char *)malloc(64);
    if (buf == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }
    if (v.num == (double)(long)v.num) snprintf(buf, 64, "%.0f", v.num);
    else snprintf(buf, 64, "%g", v.num);
    return buf;
}

/* One comparison opcode handles all six relational operators. */
static double compare_values(const char *op, Value a, Value b)
{
    double x = number_of(a), y = number_of(b);

    if (a.is_str && b.is_str) {
        int c = strcmp(a.str, b.str);
        if (strcmp(op, "==") == 0) return c == 0;
        if (strcmp(op, "!=") == 0) return c != 0;
        if (strcmp(op, "<") == 0) return c < 0;
        if (strcmp(op, ">") == 0) return c > 0;
        if (strcmp(op, "<=") == 0) return c <= 0;
        if (strcmp(op, ">=") == 0) return c >= 0;
    }
    if (strcmp(op, "==") == 0) return x == y;
    if (strcmp(op, "!=") == 0) return x != y;
    if (strcmp(op, "<") == 0) return x < y;
    if (strcmp(op, ">") == 0) return x > y;
    if (strcmp(op, "<=") == 0) return x <= y;
    if (strcmp(op, ">=") == 0) return x >= y;
    if (strcmp(op, "aur") == 0) return x != 0 && y != 0;
    if (strcmp(op, "ya") == 0) return x != 0 || y != 0;
    return 0;
}

/* ADD also covers jumla concatenation (the only string operation). */
static Value add_values(Value a, Value b)
{
    Value r;
    memset(&r, 0, sizeof(r));

    if (a.is_str || b.is_str) {
        char *x = string_of(a);
        char *y = string_of(b);
        r.str = (char *)malloc(strlen(x) + strlen(y) + 1);
        if (r.str == NULL) {
            fprintf(stderr, "Out of memory.\n");
            exit(2);
        }
        strcpy(r.str, x);
        strcat(r.str, y);
        r.is_str = 1;
        return r;
    }
    r.num = number_of(a) + number_of(b);
    return r;
}

int vm_run(void)
{
    Ins *code[MAX_CODE];
    Ins *p;
    int n = 0, pc = 0, steps = 0, sp = 0, fsp = 0;

    for (p = codegen_first(); p != NULL && n < MAX_CODE; p = p->next) {
        code[n++] = p;
    }

    while (pc >= 0 && pc < n && steps++ < STEP_LIMIT) {
        Ins *x = code[pc];
        Value a = read_operand(x->a);
        Value b = read_operand(x->b);
        Value r;
        double av = number_of(a), bv = number_of(b);

        switch (x->op) {
        case OP_LOAD:
            write_operand(x->c, a);
            pc++;
            break;
        case OP_STORE:
            write_operand(x->c, a);
            pc++;
            break;
        case OP_ADD:
            write_operand(x->c, add_values(a, b));
            pc++;
            break;
        case OP_SUB:
            r.num = av - bv;
            write_operand(x->c, r);
            pc++;
            break;
        case OP_MUL:
            r.num = av * bv;
            write_operand(x->c, r);
            pc++;
            break;
        case OP_DIV:
            r.num = bv == 0 ? 0 : av / bv;
            write_operand(x->c, r);
            pc++;
            break;
        case OP_MOD:
            r.num = bv == 0 ? 0 : (double)((long)av % (long)bv);
            write_operand(x->c, r);
            pc++;
            break;
        case OP_POW: {
            int e = (int)bv, i;
            r.num = 1;
            for (i = 0; i < e; i++) r.num *= av;
            write_operand(x->c, r);
            pc++;
            break;
        }
        case OP_CMP:
            r.num = compare_values(x->opname, a, b);
            write_operand(x->c, r);
            pc++;
            break;
        case OP_JMP:
            pc = x->a.target;
            break;
        case OP_JZ:
            pc = av == 0 ? x->b.target : pc + 1;
            break;
        case OP_JNZ:
            pc = av != 0 ? x->b.target : pc + 1;
            break;
        case OP_PARAM:
            if (sp < MAX_STACK) stack[sp++] = a;
            pc++;
            break;
        case OP_CALL:
            if (fsp < MAX_FRAMES) {
                frames[fsp].ret_pc = pc + 1;
                frames[fsp].base = sp - (int)x->b.num;
                if (frames[fsp].base < 0) frames[fsp].base = 0;
                frames[fsp].nargs = (int)x->b.num;
                fsp++;
                pc = x->a.target;
            } else {
                pc++;
            }
            break;
        case OP_LOADARG:
            if (fsp > 0) {
                int at = frames[fsp - 1].base + (int)x->a.num;
                if (at >= 0 && at < MAX_STACK) write_operand(x->c, stack[at]);
            }
            pc++;
            break;
        case OP_RET:
            if (x->b.num != 0) retval_value = read_operand(x->a);
            if (fsp > 0) {
                fsp--;
                sp = frames[fsp].base;
                pc = frames[fsp].ret_pc;
            } else {
                pc = n;
            }
            break;
        case OP_PRINT:
            print_value(a);
            pc++;
            break;
        case OP_READ: {
            double d = 0;
            if (scanf("%lf", &d) != 1) d = 0;
            r.num = d;
            write_operand(x->c, r);
            pc++;
            break;
        }
        case OP_LARR: {
            /* x->a is the array's base slot, x->b is the index. */
            int at = x->a.slot + (int)bv;
            if (at >= 0 && at < MAX_MEM) write_operand(x->c, mem[at]);
            pc++;
            break;
        }
        case OP_SARR: {
            int at = x->a.slot + (int)bv;
            if (at >= 0 && at < MAX_MEM) mem[at] = read_operand(x->c);
            pc++;
            break;
        }
        case OP_LABEL:
            pc++;
            break;
        case OP_HALT:
            return 0;
        }
    }

    if (steps >= STEP_LIMIT) {
        fprintf(stderr, "[VM Error] Step limit reached (possible infinite loop).\n");
        return 1;
    }
    return 0;
}
