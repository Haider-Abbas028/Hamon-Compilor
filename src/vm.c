#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

#include "codegen.h"
#include "vm.h"

#define MAX_CODE 4096
#define MAX_MEM 256
#define MAX_STACK 256
#define MAX_FRAMES 64
#define STEP_LIMIT 1000000
#define POW_LIMIT 100000

typedef struct {
    double num;
    char *str;
    int is_str;
} Value;

typedef struct {
    int ret_pc;
    int base;
    int nargs;
} Frame;

static Value regs[6];
static Value mem[MAX_MEM];
static Value stack[MAX_STACK];
static Value retval_value;
static Frame frames[MAX_FRAMES];

static int runtime_error(const char *msg)
{
    fprintf(stderr, "[Hamon Runtime Error] %s\n", msg);
    return 1;
}

static int runtime_error_index(const char *msg, double index)
{
    fprintf(stderr, "[Hamon Runtime Error] %s: %g\n", msg, index);
    return 1;
}

static void reset_vm(void)
{
    memset(regs, 0, sizeof(regs));
    memset(mem, 0, sizeof(mem));
    memset(stack, 0, sizeof(stack));
    memset(frames, 0, sizeof(frames));
    memset(&retval_value, 0, sizeof(retval_value));
}

static int read_operand(Operand o, Value *v)
{
    memset(v, 0, sizeof(*v));

    switch (o.mode) {
    case M_IMM:
        v->num = o.num;
        return 1;

    case M_REG:
        if (o.reg < 0 || o.reg >= 6)
            return 0;
        *v = regs[o.reg];
        return 1;

    case M_MEM:
        if (o.slot < 0 || o.slot >= MAX_MEM)
            return 0;
        *v = mem[o.slot];
        return 1;

    case M_STR:
    case M_LABEL:
        v->is_str = 1;
        v->str = o.str;
        return 1;

    case M_RET:
        *v = retval_value;
        return 1;

    default:
        return 0;
    }
}

static int write_operand(Operand o, Value v)
{
    switch (o.mode) {
    case M_REG:
        if (o.reg < 0 || o.reg >= 6)
            return 0;
        regs[o.reg] = v;
        return 1;

    case M_MEM:
        if (o.slot < 0 || o.slot >= MAX_MEM)
            return 0;
        mem[o.slot] = v;
        return 1;

    default:
        return 0;
    }
}

static double number_of(Value v)
{
    return v.is_str ? 0.0 : v.num;
}

static char *string_of(Value v)
{
    char *buf;

    if (v.is_str)
        return v.str ? v.str : "";

    buf = (char *)malloc(64);
    if (!buf)
        return NULL;

    if (isfinite(v.num) &&
        v.num >= -1e15 && v.num <= 1e15 &&
        v.num == trunc(v.num)) {
        snprintf(buf, 64, "%.0f", v.num);
    } else {
        snprintf(buf, 64, "%g", v.num);
    }

    return buf;
}

static void print_value(Value v, int end_line)
{
    if (v.is_str) {
        printf("%s", v.str ? v.str : "");
        fputs(end_line ? "\n" : " ", stdout);
        return;
    }

    if (isfinite(v.num) &&
        v.num >= -1e15 && v.num <= 1e15 &&
        v.num == trunc(v.num)) {
        printf("%.0f", v.num);
    } else {
        printf("%g", v.num);
    }

    fputs(end_line ? "\n" : " ", stdout);
}

static double compare_values(const char *op, Value a, Value b)
{
    double x = number_of(a);
    double y = number_of(b);

    if (a.is_str && b.is_str) {
        int c = strcmp(a.str ? a.str : "",
                       b.str ? b.str : "");

        if (!strcmp(op, "==")) return c == 0;
        if (!strcmp(op, "!=")) return c != 0;
        if (!strcmp(op, "<"))  return c < 0;
        if (!strcmp(op, ">"))  return c > 0;
        if (!strcmp(op, "<=")) return c <= 0;
        if (!strcmp(op, ">=")) return c >= 0;
    }

    if (!strcmp(op, "==")) return x == y;
    if (!strcmp(op, "!=")) return x != y;
    if (!strcmp(op, "<"))  return x < y;
    if (!strcmp(op, ">"))  return x > y;
    if (!strcmp(op, "<=")) return x <= y;
    if (!strcmp(op, ">=")) return x >= y;
    if (!strcmp(op, "aur")) return x != 0 && y != 0;
    if (!strcmp(op, "ya"))  return x != 0 || y != 0;

    return 0;
}

static int add_values(Value a, Value b, Value *r)
{
    memset(r, 0, sizeof(*r));

    if (a.is_str || b.is_str) {
        char *x = string_of(a);
        char *y = string_of(b);
        size_t nx, ny;

        if (!x || !y) {
            if (!a.is_str) free(x);
            if (!b.is_str) free(y);
            return 0;
        }

        nx = strlen(x);
        ny = strlen(y);

        if (nx > (size_t)-1 - ny - 1) {
            if (!a.is_str) free(x);
            if (!b.is_str) free(y);
            return 0;
        }

        r->str = (char *)malloc(nx + ny + 1);

        if (!r->str) {
            if (!a.is_str) free(x);
            if (!b.is_str) free(y);
            return 0;
        }

        memcpy(r->str, x, nx);
        memcpy(r->str + nx, y, ny);
        r->str[nx + ny] = '\0';
        r->is_str = 1;

        if (!a.is_str) free(x);
        if (!b.is_str) free(y);

        return 1;
    }

    r->num = a.num + b.num;

    return isfinite(r->num);
}

static int valid_integer(double v)
{
    return isfinite(v) && v == trunc(v);
}

static int modulo_values(double a, double b, double *out)
{
    long x, y;

    if (!valid_integer(a) || !valid_integer(b))
        return 0;

    if (a < (double)LONG_MIN || a >= (double)LONG_MAX ||
        b < (double)LONG_MIN || b >= (double)LONG_MAX)
        return 0;

    x = (long)a;
    y = (long)b;

    if (y == 0)
        return 0;

    if (x == LONG_MIN && y == -1)
        return 0;

    *out = (double)(x % y);
    return 1;
}

static int power_values(double base, double exp, double *out)
{
    long e, i;
    double result = 1.0;
    int negative;

    if (!isfinite(base) || !isfinite(exp))
        return 0;

    if (!valid_integer(exp))
        return 0;

    if (exp > POW_LIMIT || exp < -POW_LIMIT)
        return 0;

    e = (long)exp;
    negative = e < 0;

    if (negative)
        e = -e;

    for (i = 0; i < e; i++) {
        result *= base;

        if (!isfinite(result))
            return 0;
    }

    if (negative) {
        if (result == 0)
            return 0;

        result = 1.0 / result;
    }

    if (!isfinite(result))
        return 0;

    *out = result;
    return 1;
}

int vm_run(void)
{
    Ins *code[MAX_CODE];
    Ins *p;
    int n = 0;
    int pc = 0;
    int steps = 0;
    int sp = 0;
    int fsp = 0;

    reset_vm();

    for (p = codegen_first(); p != NULL; p = p->next) {
        if (n >= MAX_CODE)
            return runtime_error("Generated code exceeds VM capacity.");
        code[n++] = p;
    }

    if (n == 0)
        return runtime_error("No instructions generated.");

    while (steps < STEP_LIMIT) {
        Ins *x;
        Value a, b, r;
        double av, bv;

        if (pc < 0 || pc >= n)
            return runtime_error("Invalid program counter.");

        x = code[pc];
        memset(&r, 0, sizeof(r));

        if (!read_operand(x->a, &a) ||
            !read_operand(x->b, &b))
            return runtime_error("Invalid instruction operand.");

        av = number_of(a);
        bv = number_of(b);

        steps++;

        switch (x->op) {
        case OP_LOAD:
        case OP_STORE:
            if (!write_operand(x->c, a))
                return runtime_error("Invalid STORE destination.");
            pc++;
            break;

        case OP_ADD:
            if (!add_values(a, b, &r))
                return runtime_error("Addition overflow or allocation failure.");
            if (!write_operand(x->c, r))
                return runtime_error("Invalid ADD destination.");
            pc++;
            break;

        case OP_SUB:
            r.num = av - bv;
            if (!isfinite(r.num))
                return runtime_error("Subtraction overflow.");
            if (!write_operand(x->c, r))
                return runtime_error("Invalid SUB destination.");
            pc++;
            break;

        case OP_MUL:
            r.num = av * bv;
            if (!isfinite(r.num))
                return runtime_error("Multiplication overflow.");
            if (!write_operand(x->c, r))
                return runtime_error("Invalid MUL destination.");
            pc++;
            break;

        case OP_DIV:
            if (bv == 0.0)
                return runtime_error("Division by zero.");
            r.num = av / bv;
            if (!isfinite(r.num))
                return runtime_error("Division overflow.");
            if (!write_operand(x->c, r))
                return runtime_error("Invalid DIV destination.");
            pc++;
            break;

        case OP_MOD:
            if (bv == 0.0)
                return runtime_error("Modulo by zero.");
            if (!modulo_values(av, bv, &r.num))
                return runtime_error("Modulo requires valid integer operands.");
            if (!write_operand(x->c, r))
                return runtime_error("Invalid MOD destination.");
            pc++;
            break;

        case OP_POW:
            if (!power_values(av, bv, &r.num))
                return runtime_error("Invalid exponent or power overflow.");
            if (!write_operand(x->c, r))
                return runtime_error("Invalid POW destination.");
            pc++;
            break;

        case OP_CMP:
            r.num = compare_values(x->opname, a, b);
            if (!write_operand(x->c, r))
                return runtime_error("Invalid CMP destination.");
            pc++;
            break;

        case OP_JMP:
            if (x->a.target < 0 || x->a.target >= n)
                return runtime_error("Invalid jump destination.");
            pc = x->a.target;
            break;

        case OP_JZ:
            if (av == 0) {
                if (x->b.target < 0 || x->b.target >= n)
                    return runtime_error("Invalid JZ destination.");
                pc = x->b.target;
            } else {
                pc++;
            }
            break;

        case OP_JNZ:
            if (av != 0) {
                if (x->b.target < 0 || x->b.target >= n)
                    return runtime_error("Invalid JNZ destination.");
                pc = x->b.target;
            } else {
                pc++;
            }
            break;

        case OP_PARAM:
            if (sp >= MAX_STACK)
                return runtime_error("Argument stack overflow.");
            stack[sp++] = a;
            pc++;
            break;

        case OP_CALL: {
            int nargs;

            if (!valid_integer(x->b.num) ||
                x->b.num < 0 || x->b.num > MAX_STACK)
                return runtime_error("Invalid CALL argument count.");

            nargs = (int)x->b.num;

            if (nargs > sp)
                return runtime_error("Not enough arguments for CALL.");

            if (fsp >= MAX_FRAMES)
                return runtime_error("Maximum call depth exceeded.");

            if (x->a.target < 0 || x->a.target >= n)
                return runtime_error("Invalid CALL destination.");

            frames[fsp].ret_pc = pc + 1;
            frames[fsp].base = sp - nargs;
            frames[fsp].nargs = nargs;

            fsp++;
            pc = x->a.target;
            break;
        }

        case OP_LOADARG:
            if (fsp <= 0)
                return runtime_error("LOADARG outside function.");

            if (!valid_integer(x->a.num) ||
                x->a.num < 0 ||
                x->a.num >= frames[fsp - 1].nargs)
                return runtime_error("Invalid function argument index.");

            if (!write_operand(
                    x->c,
                    stack[frames[fsp - 1].base + (int)x->a.num]))
                return runtime_error("Invalid LOADARG destination.");

            pc++;
            break;

        case OP_RET:
            if (x->b.num != 0)
                retval_value = a;

            if (fsp > 0) {
                fsp--;
                sp = frames[fsp].base;
                pc = frames[fsp].ret_pc;
            } else {
                return 0;
            }
            break;

        case OP_PRINT:
            print_value(a, x->b.num != 0.0);
            pc++;
            break;

        case OP_READ: {
            double input;

            printf("> ");
            fflush(stdout);

            if (scanf("%lf", &input) != 1)
                return runtime_error("Invalid numeric input.");

            if (!isfinite(input))
                return runtime_error("Input must be finite.");

            r.num = input;

            if (!write_operand(x->c, r))
                return runtime_error("Invalid READ destination.");

            pc++;
            break;
        }

        case OP_LARR: {
            int index, at;

            if (!valid_integer(bv))
                return runtime_error("Array index must be an integer.");

            if (bv < INT_MIN || bv > INT_MAX)
                return runtime_error_index("Invalid array index", bv);

            index = (int)bv;

            if (index < 0)
                return runtime_error_index("Negative array index", bv);

            if (x->a.slot < 0 || x->a.slot >= MAX_MEM)
                return runtime_error("Invalid array base address.");

            at = x->a.slot + index;

            if (at < x->a.slot || at >= MAX_MEM)
                return runtime_error_index("Array read outside VM memory", bv);

            if (!write_operand(x->c, mem[at]))
                return runtime_error("Invalid array-load destination.");

            pc++;
            break;
        }

        case OP_SARR: {
            int index, at;

            if (!valid_integer(bv))
                return runtime_error("Array index must be an integer.");

            if (bv < INT_MIN || bv > INT_MAX)
                return runtime_error_index("Invalid array index", bv);

            index = (int)bv;

            if (index < 0)
                return runtime_error_index("Negative array index", bv);

            if (x->a.slot < 0 || x->a.slot >= MAX_MEM)
                return runtime_error("Invalid array base address.");

            at = x->a.slot + index;

            if (at < x->a.slot || at >= MAX_MEM)
                return runtime_error_index("Array write outside VM memory", bv);

            if (!read_operand(x->c, &r))
                return runtime_error("Invalid array-store value.");

            mem[at] = r;
            pc++;
            break;
        }

        case OP_LABEL:
            pc++;
            break;

        case OP_HALT:
            return 0;

        default:
            return runtime_error("Unknown instruction.");
        }
    }

    if (steps >= STEP_LIMIT)
        return runtime_error("Execution limit exceeded (possible infinite loop).");

    return runtime_error("Unexpected VM termination.");
}