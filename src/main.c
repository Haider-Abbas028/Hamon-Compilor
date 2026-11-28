/* Driver for the parser phase: parse one .hm file and report the result. */
#include <stdio.h>

extern FILE *yyin;
extern int yylineno;
extern int yyparse(void);
extern int hamon_lex_errors(void);
extern int hamon_syntax_errors(void);

int main(int argc, char **argv)
{
    int ok;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s file.hm\n", argv[0]);
        return 2;
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror(argv[1]);
        return 2;
    }

    ok = yyparse();
    if (ok == 0 && hamon_lex_errors() == 0 && hamon_syntax_errors() == 0) {
        printf("Parsing successful: %s\n", argv[1]);
        return 0;
    }

    fprintf(stderr, "Parsing failed: %d syntax error(s), %d lexical error(s).\n",
            hamon_syntax_errors(), hamon_lex_errors());
    return 1;
}
