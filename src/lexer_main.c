#include <stdio.h>
#include "tokens.h"
#include "ast.h"

HamonValue yylval;

extern FILE *yyin;
extern char *yytext;
extern int yylineno;
extern int yylex(void);
extern int hamon_lex_errors(void);

int main(int argc, char **argv)
{
    int code;
    int errors;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s file.hm\n", argv[0]);
        return 2;
    }

    yyin = fopen(argv[1], "r");

    if (yyin == NULL) {
        perror(argv[1]);
        return 2;
    }

    printf("LINE  TOKEN                LEXEME\n");

    while ((code = yylex()) != 0) {
        printf("%-4d  %-18s  %s\n",
               yylineno,
               token_name(code),
               yytext ? yytext : "");
    }

    printf("%-4d  %-18s\n", yylineno, "EOF");

    errors = hamon_lex_errors();

    fclose(yyin);
    yyin = NULL;

    if (errors > 0) {
        fprintf(stderr, "Lexical errors: %d\n", errors);
        return 1;
    }

    return 0;
}