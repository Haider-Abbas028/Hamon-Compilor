/* Conservative TAC optimizer: only folds expressions whose evaluation is safe. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"
#include "opt.h"

#define MAX_INSTR 1024
#define MAX_BLOCKS MAX_INSTR

static int stats[6];
static const char *stat_names[6] = {
    "constant folding", "constant propagation", "copy propagation",
    "common subexpression elimination", "dead code elimination",
    "loop-invariant code motion"
};


static char *opt_copy(const char *s)
{
    char *p;
    if (!s) return NULL;
    p = (char *)malloc(strlen(s) + 1);
    if (!p) { fprintf(stderr, "Optimizer: out of memory.\n"); exit(2); }
    strcpy(p, s);
    return p;
}


static int same(const char *a, const char *b)
{
    return a && b && strcmp(a, b) == 0;
}


static int is_number(const char *s, double *out)
{
    char *end;
    double v;
    if (!s || !*s) return 0;
    errno = 0;
    v = strtod(s, &end);
    if (end == s || *end != '\0' || errno == ERANGE || !isfinite(v) || errno == EINVAL)
        return 0;
    if (out) *out = v;
    return 1;
}


/* Fold only operations with well-defined, finite results. */
static int fold_constants(Tac **list)
{
    Tac *t;
    int changed = 0;
    for (t = *list; t; t = t->next) {
        double a, b, r = 0.0;
        char buf[96];
        int ok = 1, is_cmp = 0;
        if (t->kind != TAC_BINOP || !is_number(t->arg1, &a) || !is_number(t->arg2, &b))
            continue;
        if (same(t->op, "+")) r = a + b;
        else if (same(t->op, "-")) r = a - b;
        else if (same(t->op, "*")) r = a * b;
        else if (same(t->op, "/")) { if (b == 0.0) ok = 0; else r = a / b; }
        else if (same(t->op, "%")) {
            /* The language's current VM uses integer remainder. Avoid unsafe casts. */
            if (b == 0.0 || trunc(a) != a || trunc(b) != b ||
                a < (double)INT_MIN || a >= (double)INT_MAX + 1.0 ||
                b < (double)INT_MIN || b >= (double)INT_MAX + 1.0 ||
                (a == (double)INT_MIN && b == -1.0)) {
                ok = 0;
            } else r = (double)((int)a % (int)b);
        }
        else if (same(t->op, "**")) {
            r = pow(a, b);
            if (!isfinite(r)) ok = 0;
        }
        else if (same(t->op, "<")) { r = a < b; is_cmp = 1; }
        else if (same(t->op, ">")) { r = a > b; is_cmp = 1; }
        else if (same(t->op, "<=")) { r = a <= b; is_cmp = 1; }
        else if (same(t->op, ">=")) { r = a >= b; is_cmp = 1; }
        else if (same(t->op, "==")) { r = a == b; is_cmp = 1; }
        else if (same(t->op, "!=")) { r = a != b; is_cmp = 1; }
        else ok = 0;
        if (!ok || (!is_cmp && !isfinite(r))) continue;
        if (is_cmp) snprintf(buf, sizeof(buf), "%d", r != 0.0);
        else snprintf(buf, sizeof(buf), "%.17g", r);
        t->kind = TAC_ASSIGN;
        t->op = NULL;
        t->arg1 = opt_copy(buf);
        t->arg2 = NULL;
        changed++;
    }
    return changed;
}


/* These passes are intentionally conservative and disabled until the TAC carries
   proper control-flow and alias/scope information. The former implementations
   could substitute stale values across assignments/branches or remove faulting
   array operations, changing program behavior. */
static int constant_propagation(Tac **list) { (void)list; return 0; }
static int copy_propagation(Tac **list) { (void)list; return 0; }
static int common_subexpression(Tac **list) { (void)list; return 0; }
static int dead_code(Tac **list) { (void)list; return 0; }
static int loop_invariant_motion(Tac **list) { (void)list; return 0; }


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
    for (i = 0; i < 6; i++) printf("  %-30s %d\n", stat_names[i], stats[i]);
    printf("Note: only safe constant folding is enabled; other passes are conservatively disabled.\n");
}


static int to_array(Tac **arr, int max)
{
    int n = 0;
    Tac *t;
    for (t = tac_first(); t && n < max; t = t->next) arr[n++] = t;
    if (t) fprintf(stderr, "Optimizer warning: TAC exceeds analysis limit (%d).\n", max);
    return n;
}


static int label_index(Tac **arr, int n, const char *label)
{
    int i;
    for (i = 0; i < n; i++)
        if (arr[i]->kind == TAC_LABEL && same(arr[i]->result, label)) return i;
    return -1;
}


static void find_leaders(Tac **arr, int n, int *leader)
{
    int i;
    memset(leader, 0, (size_t)n * sizeof(*leader));
    if (!n) return;
    leader[0] = 1;
    for (i = 0; i < n; i++) {
        if (arr[i]->kind == TAC_LABEL) leader[i] = 1;
        if (arr[i]->kind == TAC_GOTO || arr[i]->kind == TAC_IF_FALSE || arr[i]->kind == TAC_IF_TRUE) {
            int target = label_index(arr, n, arr[i]->result);
            if (target >= 0) leader[target] = 1;
            if (i + 1 < n) leader[i + 1] = 1;
        }
        if (arr[i]->kind == TAC_RETURN && i + 1 < n) leader[i + 1] = 1;
    }
}


static int make_blocks(Tac **arr, int n, int *leader, int *starts)
{
    int i, count = 0;
    find_leaders(arr, n, leader);
    for (i = 0; i < n; i++) if (leader[i]) starts[count++] = i;
    return count;
}


void opt_print_blocks(void)
{
    Tac *arr[MAX_INSTR];
    int leader[MAX_INSTR], starts[MAX_BLOCKS];
    int n = to_array(arr, MAX_INSTR);
    int count, b;
    count = make_blocks(arr, n, leader, starts);
    printf("=== Basic Blocks ===\n");
    for (b = 0; b < count; b++) {
        int from = starts[b], to = (b + 1 < count) ? starts[b + 1] : n;
        printf("B%d: [%d..%d)\n", b, from, to);
    }
}


void opt_print_cfg(void)
{
    Tac *arr[MAX_INSTR];
    int leader[MAX_INSTR], starts[MAX_BLOCKS], block_of[MAX_INSTR];
    int n = to_array(arr, MAX_INSTR), count, i, b;
    if (n == 0) return;
    count = make_blocks(arr, n, leader, starts);
    for (i = 0; i < n; i++) block_of[i] = -1;
    for (b = 0; b < count; b++) {
        int end = (b + 1 < count) ? starts[b + 1] : n;
        for (i = starts[b]; i < end; i++) block_of[i] = b;
    }
    printf("=== Control Flow Graph ===\n");
    for (b = 0; b < count; b++) {
        int end = (b + 1 < count) ? starts[b + 1] : n;
        int last = end - 1;
        printf("B%d ->", b);
        if (last >= 0 && arr[last]->kind == TAC_RETURN) {
            printf(" exit");
        } else if (last >= 0 && (arr[last]->kind == TAC_GOTO || arr[last]->kind == TAC_IF_FALSE || arr[last]->kind == TAC_IF_TRUE)) {
            int target = label_index(arr, n, arr[last]->result);
            if (target >= 0 && block_of[target] >= 0) printf(" B%d", block_of[target]);
            else printf(" [unresolved target]");
            if (arr[last]->kind != TAC_GOTO && b + 1 < count) printf(" B%d", b + 1);
        } else if (b + 1 < count) printf(" B%d", b + 1);
        else printf(" exit");
        putchar('\n');
    }
}
