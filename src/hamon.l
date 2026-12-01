
/* Hamon lexical analyzer. */
%option noyywrap yylineno nodefault nounput noinput

%x COMMENT LINE_COMMENT

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "tokens.h"
#include "ast.h"

extern HamonValue yylval;

static int lexical_errors = 0;

static char *lex_copy(const char *text, int len)
{
    char *copy = malloc((size_t)len + 1);

    if (copy == NULL) {
        fprintf(stderr, "Out of memory.\n");
        exit(2);
    }

    memcpy(copy, text, (size_t)len);
    copy[len] = '\0';

    return copy;
}

static void forbidden_error(const char *word, int len)
{
    fprintf(stderr,
            "[Hamon Error] Line %d: '%.*s' par pabandi hai.\n",
            yylineno, len, word);

    lexical_errors++;
}

static int check_forbidden(const char *text)
{
    const char *p = text;
    int found = 0;

    while (*p != '\0') {
        if (strncasecmp(p, "mohabbat", 8) == 0) {
            forbidden_error(p, 8);
            p += 8;
            found = 1;
        }
        else if (strncasecmp(p, "mhbt", 4) == 0) {
            forbidden_error(p, 4);
            p += 4;
            found = 1;
        }
        else if (strncasecmp(p, "ishq", 4) == 0) {
            forbidden_error(p, 4);
            p += 4;
            found = 1;
        }
        else {
            p++;
        }
    }

    return found;
}

int hamon_lex_errors(void)
{
    return lexical_errors;
}
%}

ID        [a-zA-Z_][a-zA-Z0-9_]*
INT       [0-9]+
FLOAT     [0-9]+\.[0-9]+

FORBIDDEN ([mM][oO][hH][aA][bB][bB][aA][tT]|[mM][hH][bB][tT]|[iI][sS][hH][qQ])

%%

/* Comments */
"~~"                    { BEGIN(COMMENT); }
"~"                     { BEGIN(LINE_COMMENT); }

<LINE_COMMENT>[^\n]+      { check_forbidden(yytext); }
<LINE_COMMENT>\n          { BEGIN(INITIAL); }

<COMMENT>"~~"             { BEGIN(INITIAL); }
<COMMENT>{FORBIDDEN}      { forbidden_error(yytext, yyleng); }
<COMMENT>\n              { }
<COMMENT>.                { }

/* Whitespace */
[ \t\r]+                { }
\n                      { }

/* Keywords */
"aaghaz"                 { return TOK_AAGHAZ; }
"anjaam"                 { return TOK_ANJAAM; }
"adad"                   { return TOK_ADAD; }
"ashariya"               { return TOK_ASHARIYA; }
"harf"                   { return TOK_HARF; }
"jumla"                  { return TOK_JUMLA; }
"faisla"                 { return TOK_FAISLA; }
"khali"                  { return TOK_KHALI; }
"haan"                   { return TOK_HAAN; }
"naa"                    { return TOK_NAA; }
"agar"                   { return TOK_AGAR; }
"warna"                  { return TOK_WARNA; }
"chunao"                 { return TOK_CHUNAO; }
"surat"                  { return TOK_SURAT; }
"baqi"                   { return TOK_BAQI; }
"dohrao"                 { return TOK_DOHRAO; }
"jabtak"                 { return TOK_JABTAK; }
"karo"                   { return TOK_KARO; }
"ruko"                   { return TOK_RUKO; }
"agla"                   { return TOK_AGLA; }
"kaam"                   { return TOK_KAAM; }
"wapas"                  { return TOK_WAPAS; }
"likho"                  { return TOK_LIKHO; }
"pucho"                  { return TOK_PUCHO; }
"qatar"                  { return TOK_QATAR; }
"aur"                    { return TOK_AUR; }
"ya"                     { return TOK_YA; }
"na"                     { return TOK_NA; }
"kohli"                  { return TOK_KOHLI; }

/* Operators */
"**"                     { return TOK_POW; }
"+="                     { return TOK_PLUS_ASSIGN; }
"-="                     { return TOK_MINUS_ASSIGN; }
"*="                     { return TOK_STAR_ASSIGN; }
"/="                     { return TOK_SLASH_ASSIGN; }
"%="                     { return TOK_PERCENT_ASSIGN; }
">="                     { return TOK_GE; }
"<="                     { return TOK_LE; }
"=="                     { return TOK_EQ; }
"!="                     { return TOK_NE; }
"++"                     { return TOK_INC; }
"--"                     { return TOK_DEC; }

"+"                      { return TOK_PLUS; }
"-"                      { return TOK_MINUS; }
"*"                      { return TOK_STAR; }
"/"                      { return TOK_SLASH; }
"%"                      { return TOK_PERCENT; }
">"                      { return TOK_GT; }
"<"                      { return TOK_LT; }
"="                      { return TOK_ASSIGN; }

/* Delimiters */
"("                      { return TOK_LPAREN; }
")"                      { return TOK_RPAREN; }
"{"                      { return TOK_LBRACE; }
"}"                      { return TOK_RBRACE; }
"["                      { return TOK_LBRACKET; }
"]"                      { return TOK_RBRACKET; }
";"                      { return TOK_SEMI; }
","                      { return TOK_COMMA; }
":"                      { return TOK_COLON; }

/* Literals */
{FLOAT}                  { yylval.fval = atof(yytext); return TOK_FLOAT; }
{INT}                    { yylval.ival = atoi(yytext); return TOK_INT; }

'[^']'                   {
                             if (!check_forbidden(yytext)) {
                                 yylval.cval = yytext[1];
                                 return TOK_CHAR;
                             }
                         }

\"[^\"\n]*\"             {
                             if (!check_forbidden(yytext)) {
                                 yylval.str = lex_copy(yytext + 1, yyleng - 2);
                                 return TOK_STRING;
                             }
                         }

/* Forbidden words */
{FORBIDDEN}              { forbidden_error(yytext, yyleng); }

/* Identifiers */
{ID}                     {
                             if (!check_forbidden(yytext)) {
                                 yylval.str = lex_copy(yytext, yyleng);
                                 return TOK_ID;
                             }
                         }

/* Invalid characters */
.                        {
                             fprintf(stderr,
                                     "[Hamon Error] Line %d: unknown character '%s'.\n",
                                     yylineno, yytext);
                             lexical_errors++;
                         }

%%
