/* Small, separate passes over the TAC list, easy to explain in a viva. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"
#include "opt.h"

#define MAX_MAP 256
#define MAX_INSTR 1024

typedef struct { char *name; char *value; } Map;
typedef struct { char *op, *a1, *a2, *result; } Expr;

static Map names[MAX_MAP];
static int name_count = 0;
static Expr exprs[128];
static int expr_count = 0;

static int stats[6];
static const char *stat_names[6] = {
    "constant folding",
    "constant propagation",
    "copy propagation",
    "common subexpression elimination",
    "dead code elimination",
    "loop-invariant code motion"
};

static char *opt_copy(const char *s)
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

static int same(const char *a, const char *b)
{
    return a != NULL && b != NULL && strcmp(a, b) == 0;
}

static int is_temp(const char *s)
{
    return s != NULL && s[0] == 't' && isdigit((unsigned char)s[1]);
}

static int is_number(const char *s)
{
    char *end;

    if (s == NULL || *s == '\0') return 0;
    strtod(s, &end);
    return *end == '\0';
}

static double number(const char *s)
{
    return strtod(s, NULL);
}

static void map_clear(void)
{
    name_count = 0;
}

static void map_put(const char *name, const char *value)
{
    if (name_count < MAX_MAP) {
        names[name_count].name = opt_copy(name);
        names[name_count].value = opt_copy(value);
        name_count++;
    }
}

static void replace_one(char **field, const char *old, const char *value)
{
    if (*field != NULL && same(*field, old)) {
        *field = opt_copy(value);
    }
}

/* Pass 1: evaluate an operation whose two operands are literals. */
static int fold_constants(Tac **list)
{
    Tac dummy, *cur;
    int changed = 0;

    memset(&dummy, 0, sizeof(dummy));
    dummy.next = *list;
    for (cur = dummy.next; cur != NULL; cur = cur->next) {
        double a, b, r = 0;
        char buf[64];
        int ok = 1;

        if (cur->kind != TAC_BINOP || !is_number(cur->arg1) || !is_number(cur->arg2)) {
            continue;
        }
        a = number(cur->arg1);
        b = number(cur->arg2);
        if (same(cur->op, "+")) r = a + b;
        else if (same(cur->op, "-")) r = a - b;
        else if (same(cur->op, "*")) r = a * b;
        else if (same(cur->op, "/")) { if (b == 0) ok = 0; else r = a / b; }
        else if (same(cur->op, "%")) { if (b == 0) ok = 0; else r = (int)a % (int)b; }
        else if (same(cur->op, "**")) { if (b == 2) r = a * a; else ok = 0; }
        else if (same(cur->op, "<")) r = a < b;
        else if (same(cur->op, ">")) r = a > b;
        else if (same(cur->op, "<=")) r = a <= b;
        else if (same(cur->op, ">=")) r = a >= b;
        else if (same(cur->op, "==")) r = a == b;
        else if (same(cur->op, "!=")) r = a != b;
        else ok = 0;
        if (!ok) continue;

        if (cur->op != NULL && strchr("<>=!", cur->op[0]) != NULL) {
            sprintf(buf, "%d", r != 0);
        } else {
            sprintf(buf, "%g", r);
        }
        cur->kind = TAC_ASSIGN;
        cur->op = NULL;
        cur->arg1 = opt_copy(buf);
        cur->arg2 = NULL;
        changed++;
    }
    *list = dummy.next;
    return changed;
}

/* Pass 2: replace a temp by the literal it was assigned. */
static int constant_propagation(Tac **list)
{
    Tac dummy, *cur;
    int i, changed = 0;

    memset(&dummy, 0, sizeof(dummy));
    dummy.next = *list;
    map_clear();
    for (cur = dummy.next; cur != NULL; cur = cur->next) {
        for (i = 0; i < name_count; i++) {
            char *before1 = cur->arg1;
            char *before2 = cur->arg2;
            replace_one(&cur->arg1, names[i].name, names[i].value);
            replace_one(&cur->arg2, names[i].name, names[i].value);
            if (cur->arg1 != before1) changed++;
            if (cur->arg2 != before2) changed++;
        }
        if (cur->kind == TAC_ASSIGN && is_temp(cur->result) && is_number(cur->arg1)) {
            map_put(cur->result, cur->arg1);
        }
    }
    *list = dummy.next;
    return changed;
}

/* Pass 3: remove t1 = t2 and use t2 directly afterwards. */
static int copy_propagation(Tac **list)
{
    Tac dummy, *prev, *cur;
    int i, changed = 0;

    memset(&dummy, 0, sizeof(dummy));
    dummy.next = *list;
    prev = &dummy;
    cur = dummy.next;
    map_clear();
    while (cur != NULL) {
        for (i = 0; i < name_count; i++) {
            replace_one(&cur->arg1, names[i].name, names[i].value);
            replace_one(&cur->arg2, names[i].name, names[i].value);
        }
        if (cur->kind == TAC_ASSIGN && is_temp(cur->result) &&
            cur->arg1 != NULL && !is_number(cur->arg1) &&
            !same(cur->result, cur->arg1)) {
            map_put(cur->result, cur->arg1);
            prev->next = cur->next;
            cur = prev->next;
            changed++;
            continue;
        }
        prev = cur;
        cur = cur->next;
    }
    *list = dummy.next;
    return changed;
}

/* Replace uses of a temp in all instructions after a given node. */
static void replace_rest(Tac *from, const char *old, const char *value)
{
    Tac *t;
    for (t = from; t != NULL; t = t->next) {
        replace_one(&t->arg1, old, value);
        replace_one(&t->arg2, old, value);
    }
}

/* Pass 4: reuse the result of an identical earlier expression. */
static int common_subexpression(Tac **list)
{
    Tac dummy, *prev, *cur;
    int i, changed = 0;

    memset(&dummy, 0, sizeof(dummy));
    dummy.next = *list;
    prev = &dummy;
    cur = dummy.next;
    expr_count = 0;
    while (cur != NULL) {
        int found = -1;
        if (cur->kind == TAC_BINOP || cur->kind == TAC_UNOP) {
            for (i = 0; i < expr_count; i++) {
                if (same(exprs[i].op, cur->op) && same(exprs[i].a1, cur->arg1) &&
                    same(exprs[i].a2, cur->arg2)) {
                    found = i;
                    break;
                }
            }
        }
        if (found >= 0) {
            replace_rest(cur->next, cur->result, exprs[found].result);
            prev->next = cur->next;
            cur = prev->next;
            changed++;
            continue;
        }
        if ((cur->kind == TAC_BINOP || cur->kind == TAC_UNOP) && expr_count < 128) {
            exprs[expr_count].op = opt_copy(cur->op);
            exprs[expr_count].a1 = opt_copy(cur->arg1);
            exprs[expr_count].a2 = opt_copy(cur->arg2);
            exprs[expr_count].result = opt_copy(cur->result);
            expr_count++;
        }
        prev = cur;
        cur = cur->next;
    }
    *list = dummy.next;
    return changed;
}

static int used_later(Tac *from, const char *name)
{
    Tac *t;
    for (t = from; t != NULL; t = t->next) {
        if (same(t->arg1, name) || same(t->arg2, name)) return 1;
    }
    return 0;
}

/* Pass 5: drop temp definitions whose value is never read. */
static int dead_code(Tac **list)
{
    int total = 0;
    int again;

    do {
        Tac dummy, *prev, *cur;
        again = 0;
        memset(&dummy, 0, sizeof(dummy));
        dummy.next = *list;
        prev = &dummy;
        cur = dummy.next;
        while (cur != NULL) {
            int pure = cur->kind == TAC_ASSIGN || cur->kind == TAC_BINOP ||
                       cur->kind == TAC_UNOP || cur->kind == TAC_INDEX_LOAD;
            if (pure && is_temp(cur->result) && !used_later(cur->next, cur->result)) {
                prev->next = cur->next;
                cur = prev->next;
                total++;
                again++;
                continue;
            }
            prev = cur;
            cur = cur->next;
        }
        *list = dummy.next;
    } while (again);
    return total;
}

/* An operand is invariant if it exists before the loop and is not changed in it. */
static int defined_before(Tac *head, Tac *label, const char *name)
{
    Tac *t;
    for (t = head; t != NULL && t != label; t = t->next) {
        if (same(t->result, name)) return 1;
    }
    return !is_temp(name);
}

static int modified_between(Tac **arr, int from, int to, const char *name)
{
    int k;
    for (k = from; k < to; k++) {
        if (same(arr[k]->result, name)) return 1;
    }
    return 0;
}

static int invariant_operand(Tac *head, Tac *label, Tac **arr, int i, int j,
                             const char *name)
{
    if (name == NULL) return 0;
    if (is_number(name)) return 1;
    if (!defined_before(head, label, name)) return 0;
    return !modified_between(arr, i, j, name);
}

/* Pass 6: hoist one invariant expression out of the first loop we find. */
static int loop_invariant_motion(Tac **list)
{
    Tac *arr[MAX_INSTR];
    int n = 0, i, j, k, moved = 0;
    Tac *t;

    for (t = *list; t != NULL && n < MAX_INSTR; t = t->next) {
        arr[n++] = t;
    }
    for (i = 0; i < n && !moved; i++) {
        if (arr[i]->kind != TAC_LABEL) continue;
        for (j = i + 1; j < n && !moved; j++) {
            if ((arr[j]->kind != TAC_GOTO && arr[j]->kind != TAC_IF_FALSE &&
                 arr[j]->kind != TAC_IF_TRUE) || !same(arr[j]->result, arr[i]->result)) {
                continue;
            }
            for (k = i + 1; k < j; k++) {
                if (arr[k]->kind == TAC_BINOP &&
                    invariant_operand(*list, arr[i], arr, i, j, arr[k]->arg1) &&
                    invariant_operand(*list, arr[i], arr, i, j, arr[k]->arg2)) {
                    Tac *prev = NULL;
                    Tac *p = *list;
                    while (p != NULL && p != arr[k]) {
                        prev = p;
                        p = p->next;
                    }
                    if (prev != NULL) {
                        prev->next = arr[k]->next;
                    } else {
                        *list = arr[k]->next;
                    }
                    /* Find the node just before the loop label. */
                    prev = NULL;
                    p = *list;
                    while (p != NULL && p != arr[i]) {
                        prev = p;
                        p = p->next;
                    }
                    arr[k]->next = arr[i];
                    if (prev == NULL) {
                        *list = arr[k];
                    } else {
                        prev->next = arr[k];
                    }
                    moved = 1;
                    break;
                }
            }
        }
    }
    return moved;
}

void opt_run(void)
{
    Tac *list = tac_first();

    memset(stats, 0, sizeof(stats));
    stats[0] = fold_constants(&list);
    stats[1] = constant_propagation(&list);
    stats[2] = copy_propagation(&list);
    stats[3] = common_subexpression(&list);
    stats[4] = dead_code(&list);
    stats[5] = loop_invariant_motion(&list);
    tac_set_first(list);
}

void opt_print_stats(void)
{
    int i;
    printf("=== Optimization counts ===\n");
    for (i = 0; i < 6; i++) {
        printf("  %-30s %d\n", stat_names[i], stats[i]);
    }
}

/* Put the TAC list into an array for block analysis. */
static int to_array(Tac **arr, int max)
{
    int n = 0;
    Tac *t;
    for (t = tac_first(); t != NULL && n < max; t = t->next) {
        arr[n++] = t;
    }
    return n;
}

static int label_index(Tac **arr, int n, const char *label)
{
    int i;
    for (i = 0; i < n; i++) {
        if (arr[i]->kind == TAC_LABEL && same(arr[i]->result, label)) return i;
    }
    return -1;
}

/* Find leaders: first instruction, labels, jump targets and post-jump code. */
static void find_leaders(Tac **arr, int n, int *leader)
{
    int i;
    memset(leader, 0, MAX_INSTR * sizeof(int));
    if (n == 0) return;
    leader[0] = 1;
    for (i = 0; i < n; i++) {
        if (arr[i]->kind == TAC_LABEL) leader[i] = 1;
        if (arr[i]->kind == TAC_GOTO || arr[i]->kind == TAC_IF_FALSE ||
            arr[i]->kind == TAC_IF_TRUE) {
            int target = label_index(arr, n, arr[i]->result);
            if (target >= 0) leader[target] = 1;
            if (i + 1 < n) leader[i + 1] = 1;
        }
        if (arr[i]->kind == TAC_RETURN && i + 1 < n) leader[i + 1] = 1;
    }
}

void opt_print_blocks(void)
{
    Tac *arr[MAX_INSTR];
    int leader[MAX_INSTR];
    int n = to_array(arr, MAX_INSTR);
    int start[128], count = 0;
    int i, b;

    find_leaders(arr, n, leader);
    for (i = 0; i < n && count < 128; i++) {
        if (leader[i]) start[count++] = i;
    }
    printf("=== Basic Blocks ===\n");
    for (b = 0; b < count; b++) {
        int from = start[b];
        int to = (b + 1 < count) ? start[b + 1] : n;
        printf("B%d: [%d..%d)\n", b, from, to);
    }
}

void opt_print_cfg(void)
{
    Tac *arr[MAX_INSTR];
    int leader[MAX_INSTR];
    int n = to_array(arr, MAX_INSTR);
    int start[128], block_of[MAX_INSTR];
    int count = 0, i, b;

    if (n == 0) return;
    find_leaders(arr, n, leader);
    for (i = 0; i < n && count < 128; i++) {
        if (leader[i]) start[count++] = i;
    }
    for (i = 0; i < n; i++) block_of[i] = -1;
    for (b = 0; b < count; b++) {
        for (i = start[b]; i < (b + 1 < count ? start[b + 1] : n); i++) {
            block_of[i] = b;
        }
    }
    printf("=== Control Flow Graph ===\n");
    for (b = 0; b < count; b++) {
        int last = (b + 1 < count ? start[b + 1] : n) - 1;
        printf("B%d ->", b);
        if (last >= 0 && arr[last]->kind == TAC_RETURN) {
            printf(" exit");
        } else if (last >= 0 && (arr[last]->kind == TAC_GOTO ||
                                 arr[last]->kind == TAC_IF_FALSE ||
                                 arr[last]->kind == TAC_IF_TRUE)) {
            int target = label_index(arr, n, arr[last]->result);
            if (target >= 0 && block_of[target] >= 0) printf(" B%d", block_of[target]);
            if (arr[last]->kind != TAC_GOTO && b + 1 < count) printf(" B%d", b + 1);
        } else if (b + 1 < count) {
            printf(" B%d", b + 1);
        } else {
            printf(" exit");
        }
        putchar('\n');
    }
}
