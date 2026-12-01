
#include <stdio.h>
#include <string.h>

#include "ast.h"
#include "semantic.h"
#include "symtab.h"
#include "tac.h"
#include "opt.h"
#include "codegen.h"
#include "vm.h"

extern FILE *yyin;
extern int yyparse(void);
extern int hamon_lex_errors(void);
extern int hamon_syntax_errors(void);

int main(int argc, char **argv)
{
    int show_ast = 0;
    int show_symtab = 0;
    int show_tac = 0;
    int show_opt = 0;
    int show_asm = 0;
    int show_run = 0;
    int optimized = 0;
    int ok;
    int i;

    if (argc < 2) {
        fprintf(stderr,
                "Usage: %s file.hm [--ast] [--symtab] "
                "[--tac] [--opt] [--asm] [--run]\n",
                argv[0]);
        return 2;
    }

    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--ast") == 0)
            show_ast = 1;
        else if (strcmp(argv[i], "--symtab") == 0)
            show_symtab = 1;
        else if (strcmp(argv[i], "--tac") == 0)
            show_tac = 1;
        else if (strcmp(argv[i], "--opt") == 0)
            show_opt = 1;
        else if (strcmp(argv[i], "--asm") == 0)
            show_asm = 1;
        else if (strcmp(argv[i], "--run") == 0)
            show_run = 1;
        else {
            fprintf(stderr, "Unknown flag: %s\n", argv[i]);
            return 2;
        }
    }

    yyin = fopen(argv[1], "r");

    if (yyin == NULL) {
        perror(argv[1]);
        return 2;
    }

    ok = yyparse();

    if (ok != 0 || hamon_lex_errors() != 0 ||
        hamon_syntax_errors() != 0) {
        fprintf(stderr,
                "Parsing failed: %d syntax error(s), "
                "%d lexical error(s).\n",
                hamon_syntax_errors(), hamon_lex_errors());
        fclose(yyin);
        return 1;
    }

    fclose(yyin);

    printf("Parsing successful: %s\n", argv[1]);

    ok = semantic_check(hamon_ast_root);

    if (show_ast) {
        printf("=== AST ===\n");
        ast_print(hamon_ast_root, 0);
    }

    if (show_symtab)
        symtab_print();

    if (!ok) {
        fprintf(stderr, "Semantic analysis failed: %d error(s).\n",
                semantic_errors());
        return 1;
    }

    if (show_tac || show_opt || show_asm || show_run)
        tac_generate(hamon_ast_root);

    if (show_tac)
        tac_print();

    if (show_opt) {
        printf("=== TAC before optimization ===\n");
        tac_print();

        opt_run();
        optimized = 1;

        printf("=== TAC after optimization ===\n");
        tac_print();

        opt_print_stats();
        opt_print_blocks();
        opt_print_cfg();
    }

    if (show_asm || show_run) {
        if (!optimized)
            opt_run();

        codegen_run();

        if (show_asm)
            codegen_print();

        if (show_run) {
            int vm_ok;

            printf("=== Program output ===\n");
            vm_ok = vm_run();

            if (vm_ok != 0) {
                fprintf(stderr, "Execution failed.\n");
                return 1;
            }
        }
    }

    printf("Semantic analysis successful.\n");
    return 0;
}
