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

static void print_line(void)
{
    puts("============================================================");
}

static void print_section(const char *title)
{
    printf("\n[%s]\n", title);
    puts("------------------------------------------------------------");
}

static void print_status(const char *name, const char *status)
{
    printf("  %-22s : %s\n", name, status);
}

static void print_usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s file.hm [--ast] [--symtab] "
            "[--tac] [--opt] [--asm] [--run]\n",
            program);
}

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
    int lex_errors;
    int syntax_errors;
    int i;

    if (argc < 2) {
        print_usage(argv[0]);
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
            print_usage(argv[0]);
            return 2;
        }
    }

    print_line();
    puts("                 HAMON PROGRAMMING LANGUAGE");
    puts("                       COMPILER v1.0");
    print_line();
    printf("  Source file : %s\n", argv[1]);

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror(argv[1]);
        return 2;
    }

    ok = yyparse();
    lex_errors = hamon_lex_errors();
    syntax_errors = hamon_syntax_errors();

    if (ok != 0 || lex_errors != 0 || syntax_errors != 0) {
        print_section("SOURCE ANALYSIS");
        print_status("Lexical analysis",
                     lex_errors == 0 ? "SUCCESS" : "FAILED");
        print_status("Syntax analysis",
                     syntax_errors == 0 && ok == 0 ? "SUCCESS" : "FAILED");
        fprintf(stderr,
                "\n  Parsing failed: %d syntax error(s), "
                "%d lexical error(s).\n",
                syntax_errors, lex_errors);
        fclose(yyin);
        return 1;
    }

    fclose(yyin);

    print_section("SOURCE ANALYSIS");
    print_status("Lexical analysis", "SUCCESS");
    print_status("Syntax analysis", "SUCCESS");

    ok = semantic_check(hamon_ast_root);

    if (show_ast) {
        print_section("ABSTRACT SYNTAX TREE");
        ast_print(hamon_ast_root, 0);
    }

    if (show_symtab) {
        print_section("SYMBOL TABLE");
        symtab_print();
    }

    if (!ok) {
        print_status("Semantic analysis", "FAILED");
        fprintf(stderr, "\n  Semantic analysis failed: %d error(s).\n",
                semantic_errors());
        return 1;
    }

    print_status("Semantic analysis", "SUCCESS");

    if (show_tac || show_opt || show_asm || show_run)
        tac_generate(hamon_ast_root);

    if (show_tac) {
        print_section("THREE-ADDRESS CODE");
        tac_print();
    }

    if (show_opt) {
        print_section("OPTIMIZATION");
        puts("TAC before optimization:");
        tac_print();

        opt_run();
        optimized = 1;

        puts("\nTAC after optimization:");
        tac_print();

        puts("\nOptimization statistics:");
        opt_print_stats();
        opt_print_blocks();
        opt_print_cfg();
    }

    if (show_asm || show_run) {
        if (!optimized)
            opt_run();

        codegen_run();

        if (show_asm) {
            print_section("GENERATED TARGET CODE");
            codegen_print();
        }

        if (show_run) {
            int vm_ok;

            print_section("PROGRAM OUTPUT");
            vm_ok = vm_run();
            puts("------------------------------------------------------------");

            if (vm_ok != 0) {
                print_status("Execution", "FAILED");
                fprintf(stderr, "\n  Program execution failed.\n");
                return 1;
            }

            print_status("Execution", "SUCCESS");
        }
    }

    print_section("COMPILATION SUMMARY");
    print_status("Source analysis", "SUCCESS");
    print_status("Semantic analysis", "SUCCESS");
    if (show_run)
        print_status("Program execution", "SUCCESS");
    else
        print_status("Program execution", "NOT REQUESTED");

    print_line();
    puts("                 COMPILATION COMPLETED");
    print_line();

    return 0;
}
