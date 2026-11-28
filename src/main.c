/* Driver: parse a .hm file and optionally print the AST (--ast). */
#include <stdio.h>
#include <string.h>
#include "ast.h"

extern FILE *yyin;
extern int yylineno;
extern int yyparse(void);
extern int hamon_lex_errors(void);
extern int hamon_syntax_errors(void);

int main(int argc, char **argv)
{
    int show_ast = 0;
    int ok;

    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s file.hm [--ast]\n", argv[0]);
        return 2;
    }
    if (argc == 3) {
        if (strcmp(argv[2], "--ast") != 0) {
            fprintf(stderr, "Unknown flag: %s\n", argv[2]);
            return 2;
        }
        show_ast = 1;
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror(argv[1]);
        return 2;
    }

    ok = yyparse();
    if (ok == 0 && hamon_lex_errors() == 0 && hamon_syntax_errors() == 0) {
        printf("Parsing successful: %s\n", argv[1]);
        if (show_ast) {
            printf("=== AST ===\n");
            ast_print(hamon_ast_root, 0);
        }
        return 0;
    }

    fprintf(stderr, "Parsing failed: %d syntax error(s), %d lexical error(s).\n",
            hamon_syntax_errors(), hamon_lex_errors());
    return 1;
}
