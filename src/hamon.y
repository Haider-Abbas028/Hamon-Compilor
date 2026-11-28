/* Bison grammar for Hamon (phase 4a): builds an AST while parsing. */
%{
#include <stdio.h>
#include "ast.h"

extern int yylex(void);
extern int yylineno;
extern HamonValue yylval;

static int syntax_errors = 0;

/* Print one syntax error with the line number from the lexer. */
void yyerror(const char *msg)
{
    fprintf(stderr, "[Syntax Error] Line %d: %s.\n", yylineno, msg);
    syntax_errors++;
}

/* Let the driver read the syntax error count. */
int hamon_syntax_errors(void)
{
    return syntax_errors;
}
%}

%define api.value.type {HamonValue}
%define parse.error verbose

/* Tokens keep the fixed numbers from tokens.h so Flex and Bison agree. */
%token TOK_AAGHAZ 258
%token TOK_ANJAAM 259
%token TOK_ADAD 260
%token TOK_ASHARIYA 261
%token TOK_HARF 262
%token TOK_JUMLA 263
%token TOK_FAISLA 264
%token TOK_KHALI 265
%token TOK_HAAN 266
%token TOK_NAA 267
%token TOK_AGAR 268
%token TOK_WARNA 269
%token TOK_CHUNAO 270
%token TOK_SURAT 271
%token TOK_BAQI 272
%token TOK_DOHRAO 273
%token TOK_JABTAK 274
%token TOK_KARO 275
%token TOK_RUKO 276
%token TOK_AGLA 277
%token TOK_KAAM 278
%token TOK_WAPAS 279
%token TOK_LIKHO 280
%token TOK_PUCHO 281
%token TOK_QATAR 282
%token TOK_AUR 283
%token TOK_YA 284
%token TOK_NA 285
%token TOK_KOHLI 286
%token <str> TOK_ID 287
%token <ival> TOK_INT 288
%token <fval> TOK_FLOAT 289
%token <cval> TOK_CHAR 290
%token <str> TOK_STRING 291
%token TOK_PLUS 292
%token TOK_MINUS 293
%token TOK_STAR 294
%token TOK_SLASH 295
%token TOK_PERCENT 296
%token TOK_POW 297
%token TOK_GT 298
%token TOK_LT 299
%token TOK_GE 300
%token TOK_LE 301
%token TOK_EQ 302
%token TOK_NE 303
%token TOK_ASSIGN 304
%token TOK_PLUS_ASSIGN 305
%token TOK_MINUS_ASSIGN 306
%token TOK_STAR_ASSIGN 307
%token TOK_SLASH_ASSIGN 308
%token TOK_PERCENT_ASSIGN 309
%token TOK_INC 310
%token TOK_DEC 311
%token TOK_LPAREN 312
%token TOK_RPAREN 313
%token TOK_LBRACE 314
%token TOK_RBRACE 315
%token TOK_LBRACKET 316
%token TOK_RBRACKET 317
%token TOK_SEMI 318
%token TOK_COMMA 319
%token TOK_COLON 320

/* Dangling else: warna binds to the nearest unmatched agar. */
%precedence TOK_LOWER_THAN_WARNA
%precedence TOK_WARNA

/* Every nonterminal below carries an AST node. */
%type <node> program item_list item func_def ret_type param_list_opt param_list param type
%type <node> block stmt_list stmt var_decl array_decl print_stmt input_stmt return_stmt
%type <node> if_stmt while_stmt do_stmt for_stmt for_init expr_opt switch_stmt case_list
%type <node> case_item default_opt const expr assign_expr lvalue or_expr and_expr eq_expr
%type <node> rel_expr add_expr mul_expr pow_expr unary postfix primary arg_list_opt arg_list expr_list

%%

/* program -> aaghaz ID item_list anjaam */
program
    : TOK_AAGHAZ TOK_ID item_list TOK_ANJAAM { hamon_ast_root = $3; $$ = $3; }
    ;

/* item_list -> item_list item | epsilon */
item_list
    : item_list item { AstNode *list = $1; ast_append(&list, $2); $$ = list; }
    | %empty { $$ = NULL; }
    ;

/* item -> func_def | stmt */
item
    : func_def { $$ = $1; }
    | stmt { $$ = $1; }
    ;

/* func_def -> kaam ret_type ID ( param_list_opt ) block */
func_def
    : TOK_KAAM ret_type TOK_ID TOK_LPAREN param_list_opt TOK_RPAREN block
        { $$ = ast_make_text(AST_FUNC, $3, yylineno, $2, $5, $7, NULL); }
    ;

/* ret_type -> type | khali */
ret_type
    : type { $$ = $1; }
    | TOK_KHALI { $$ = ast_make_text(AST_TYPE, "khali", yylineno, NULL, NULL, NULL, NULL); }
    ;

/* param_list_opt -> param_list | epsilon */
param_list_opt
    : param_list { $$ = $1; }
    | %empty { $$ = NULL; }
    ;

/* param_list -> param_list , param | param */
param_list
    : param_list TOK_COMMA param { AstNode *list = $1; ast_append(&list, $3); $$ = list; }
    | param { $$ = $1; }
    ;

/* param -> type ID */
param
    : type TOK_ID { $$ = ast_make_text(AST_PARAM, $2, yylineno, $1, NULL, NULL, NULL); }
    ;

/* type -> adad | ashariya | harf | jumla | faisla */
type
    : TOK_ADAD { $$ = ast_make_text(AST_TYPE, "adad", yylineno, NULL, NULL, NULL, NULL); }
    | TOK_ASHARIYA { $$ = ast_make_text(AST_TYPE, "ashariya", yylineno, NULL, NULL, NULL, NULL); }
    | TOK_HARF { $$ = ast_make_text(AST_TYPE, "harf", yylineno, NULL, NULL, NULL, NULL); }
    | TOK_JUMLA { $$ = ast_make_text(AST_TYPE, "jumla", yylineno, NULL, NULL, NULL, NULL); }
    | TOK_FAISLA { $$ = ast_make_text(AST_TYPE, "faisla", yylineno, NULL, NULL, NULL, NULL); }
    ;

/* block -> { stmt_list } */
block
    : TOK_LBRACE stmt_list TOK_RBRACE { $$ = ast_make(AST_BLOCK, yylineno, $2, NULL, NULL, NULL); }
    ;

/* stmt_list -> stmt_list stmt | epsilon */
stmt_list
    : stmt_list stmt { AstNode *list = $1; ast_append(&list, $2); $$ = list; }
    | %empty { $$ = NULL; }
    ;

/* stmt: one statement; error ; skips a bad statement and keeps parsing. */
stmt
    : var_decl TOK_SEMI { $$ = $1; }
    | array_decl TOK_SEMI { $$ = $1; }
    | expr TOK_SEMI { $$ = ast_make(AST_EXPR_STMT, yylineno, $1, NULL, NULL, NULL); }
    | if_stmt { $$ = $1; }
    | switch_stmt { $$ = $1; }
    | for_stmt { $$ = $1; }
    | while_stmt { $$ = $1; }
    | do_stmt { $$ = $1; }
    | print_stmt { $$ = $1; }
    | input_stmt { $$ = $1; }
    | return_stmt { $$ = $1; }
    | TOK_RUKO TOK_SEMI { $$ = ast_make(AST_BREAK, yylineno, NULL, NULL, NULL, NULL); }
    | TOK_AGLA TOK_SEMI { $$ = ast_make(AST_CONTINUE, yylineno, NULL, NULL, NULL, NULL); }
    | TOK_KOHLI TOK_SEMI { $$ = ast_make(AST_KOHLI, yylineno, NULL, NULL, NULL, NULL); }
    | block { $$ = $1; }
    | error TOK_SEMI { $$ = ast_make(AST_EMPTY, yylineno, NULL, NULL, NULL, NULL); }
    ;

/* var_decl -> type ID | type ID = expr */
var_decl
    : type TOK_ID { $$ = ast_make_text(AST_VAR_DECL, $2, yylineno, $1, NULL, NULL, NULL); }
    | type TOK_ID TOK_ASSIGN expr { $$ = ast_make_text(AST_VAR_DECL, $2, yylineno, $1, $4, NULL, NULL); }
    ;

/* array_decl -> qatar type ID [ INT ] = { expr_list } (initializer optional) */
array_decl
    : TOK_QATAR type TOK_ID TOK_LBRACKET TOK_INT TOK_RBRACKET
        { $$ = ast_make_text(AST_ARRAY_DECL, $3, yylineno, $2, ast_int($5, yylineno), NULL, NULL); }
    | TOK_QATAR type TOK_ID TOK_LBRACKET TOK_INT TOK_RBRACKET TOK_ASSIGN TOK_LBRACE expr_list TOK_RBRACE
        { $$ = ast_make_text(AST_ARRAY_DECL, $3, yylineno, $2, ast_int($5, yylineno), $9, NULL); }
    ;

/* print_stmt -> likho ( expr_list ) ; */
print_stmt
    : TOK_LIKHO TOK_LPAREN expr_list TOK_RPAREN TOK_SEMI
        { $$ = ast_make(AST_PRINT, yylineno, $3, NULL, NULL, NULL); }
    ;

/* input_stmt -> pucho ( ID ) ; */
input_stmt
    : TOK_PUCHO TOK_LPAREN TOK_ID TOK_RPAREN TOK_SEMI
        { $$ = ast_make(AST_INPUT, yylineno, ast_id($3, yylineno), NULL, NULL, NULL); }
    ;

/* return_stmt -> wapas ; | wapas expr ; */
return_stmt
    : TOK_WAPAS TOK_SEMI { $$ = ast_make(AST_RETURN, yylineno, NULL, NULL, NULL, NULL); }
    | TOK_WAPAS expr TOK_SEMI { $$ = ast_make(AST_RETURN, yylineno, $2, NULL, NULL, NULL); }
    ;

/* if_stmt: the short form has LOWER_THAN_WARNA so else binds nearest if. */
if_stmt
    : TOK_AGAR TOK_LPAREN expr TOK_RPAREN stmt %prec TOK_LOWER_THAN_WARNA
        { $$ = ast_make(AST_IF, yylineno, $3, $5, NULL, NULL); }
    | TOK_AGAR TOK_LPAREN expr TOK_RPAREN stmt TOK_WARNA stmt
        { $$ = ast_make(AST_IF, yylineno, $3, $5, $7, NULL); }
    ;

/* while_stmt -> jabtak ( expr ) stmt */
while_stmt
    : TOK_JABTAK TOK_LPAREN expr TOK_RPAREN stmt
        { $$ = ast_make(AST_WHILE, yylineno, $3, $5, NULL, NULL); }
    ;

/* do_stmt -> karo stmt jabtak ( expr ) ; */
do_stmt
    : TOK_KARO stmt TOK_JABTAK TOK_LPAREN expr TOK_RPAREN TOK_SEMI
        { $$ = ast_make(AST_DO, yylineno, $2, $5, NULL, NULL); }
    ;

/* for_stmt -> dohrao ( for_init ; expr_opt ; expr_opt ) stmt */
for_stmt
    : TOK_DOHRAO TOK_LPAREN for_init TOK_SEMI expr_opt TOK_SEMI expr_opt TOK_RPAREN stmt
        { $$ = ast_make(AST_FOR, yylineno, $3, $5, $7, $9); }
    ;

/* for_init -> var_decl | expr | epsilon */
for_init
    : var_decl { $$ = $1; }
    | expr { $$ = $1; }
    | %empty { $$ = NULL; }
    ;

/* expr_opt -> expr | epsilon */
expr_opt
    : expr { $$ = $1; }
    | %empty { $$ = NULL; }
    ;

/* switch_stmt -> chunao ( expr ) { case_list default_opt } */
switch_stmt
    : TOK_CHUNAO TOK_LPAREN expr TOK_RPAREN TOK_LBRACE case_list default_opt TOK_RBRACE
        { $$ = ast_make(AST_SWITCH, yylineno, $3, $6, $7, NULL); }
    ;

/* case_list -> case_list case_item | case_item */
case_list
    : case_list case_item { AstNode *list = $1; ast_append(&list, $2); $$ = list; }
    | case_item { $$ = $1; }
    ;

/* case_item -> surat const : stmt_list */
case_item
    : TOK_SURAT const TOK_COLON stmt_list { $$ = ast_make(AST_CASE, yylineno, $2, $4, NULL, NULL); }
    ;

/* default_opt -> baqi : stmt_list | epsilon */
default_opt
    : TOK_BAQI TOK_COLON stmt_list { $$ = ast_make(AST_BLOCK, yylineno, $3, NULL, NULL, NULL); }
    | %empty { $$ = NULL; }
    ;

/* const: a literal used as a switch label. */
const
    : TOK_INT { $$ = ast_int($1, yylineno); }
    | TOK_FLOAT { $$ = ast_float($1, yylineno); }
    | TOK_CHAR { $$ = ast_char($1, yylineno); }
    | TOK_STRING { $$ = ast_string($1, yylineno); }
    | TOK_HAAN { $$ = ast_bool(1, yylineno); }
    | TOK_NAA { $$ = ast_bool(0, yylineno); }
    ;

/* expr -> assign_expr */
expr
    : assign_expr { $$ = $1; }
    ;

/* assign_expr -> lvalue assign_op assign_expr | or_expr (right associative) */
assign_expr
    : lvalue TOK_ASSIGN assign_expr
        { $$ = ast_make_text(AST_ASSIGN, "=", yylineno, $1, $3, NULL, NULL); }
    | lvalue TOK_PLUS_ASSIGN assign_expr
        { $$ = ast_make_text(AST_ASSIGN, "+=", yylineno, $1, $3, NULL, NULL); }
    | lvalue TOK_MINUS_ASSIGN assign_expr
        { $$ = ast_make_text(AST_ASSIGN, "-=", yylineno, $1, $3, NULL, NULL); }
    | lvalue TOK_STAR_ASSIGN assign_expr
        { $$ = ast_make_text(AST_ASSIGN, "*=", yylineno, $1, $3, NULL, NULL); }
    | lvalue TOK_SLASH_ASSIGN assign_expr
        { $$ = ast_make_text(AST_ASSIGN, "/=", yylineno, $1, $3, NULL, NULL); }
    | lvalue TOK_PERCENT_ASSIGN assign_expr
        { $$ = ast_make_text(AST_ASSIGN, "%=", yylineno, $1, $3, NULL, NULL); }
    | or_expr { $$ = $1; }
    ;

/* lvalue -> postfix (semantic phase allows only ID and ID[expr] here). */
lvalue
    : postfix { $$ = $1; }
    ;

/* or_expr -> or_expr ya and_expr | and_expr */
or_expr
    : or_expr TOK_YA and_expr { $$ = ast_make_text(AST_BINOP, "ya", yylineno, $1, $3, NULL, NULL); }
    | and_expr { $$ = $1; }
    ;

/* and_expr -> and_expr aur eq_expr | eq_expr */
and_expr
    : and_expr TOK_AUR eq_expr { $$ = ast_make_text(AST_BINOP, "aur", yylineno, $1, $3, NULL, NULL); }
    | eq_expr { $$ = $1; }
    ;

/* eq_expr -> eq_expr (== | !=) rel_expr | rel_expr */
eq_expr
    : eq_expr TOK_EQ rel_expr { $$ = ast_make_text(AST_BINOP, "==", yylineno, $1, $3, NULL, NULL); }
    | eq_expr TOK_NE rel_expr { $$ = ast_make_text(AST_BINOP, "!=", yylineno, $1, $3, NULL, NULL); }
    | rel_expr { $$ = $1; }
    ;

/* rel_expr -> rel_expr (< | > | <= | >=) add_expr | add_expr */
rel_expr
    : rel_expr TOK_LT add_expr { $$ = ast_make_text(AST_BINOP, "<", yylineno, $1, $3, NULL, NULL); }
    | rel_expr TOK_GT add_expr { $$ = ast_make_text(AST_BINOP, ">", yylineno, $1, $3, NULL, NULL); }
    | rel_expr TOK_LE add_expr { $$ = ast_make_text(AST_BINOP, "<=", yylineno, $1, $3, NULL, NULL); }
    | rel_expr TOK_GE add_expr { $$ = ast_make_text(AST_BINOP, ">=", yylineno, $1, $3, NULL, NULL); }
    | add_expr { $$ = $1; }
    ;

/* add_expr -> add_expr (+ | -) mul_expr | mul_expr */
add_expr
    : add_expr TOK_PLUS mul_expr { $$ = ast_make_text(AST_BINOP, "+", yylineno, $1, $3, NULL, NULL); }
    | add_expr TOK_MINUS mul_expr { $$ = ast_make_text(AST_BINOP, "-", yylineno, $1, $3, NULL, NULL); }
    | mul_expr { $$ = $1; }
    ;

/* mul_expr -> mul_expr (* | / | %) pow_expr | pow_expr */
mul_expr
    : mul_expr TOK_STAR pow_expr { $$ = ast_make_text(AST_BINOP, "*", yylineno, $1, $3, NULL, NULL); }
    | mul_expr TOK_SLASH pow_expr { $$ = ast_make_text(AST_BINOP, "/", yylineno, $1, $3, NULL, NULL); }
    | mul_expr TOK_PERCENT pow_expr { $$ = ast_make_text(AST_BINOP, "%", yylineno, $1, $3, NULL, NULL); }
    | pow_expr { $$ = $1; }
    ;

/* pow_expr -> unary ** pow_expr | unary (right associative) */
pow_expr
    : unary TOK_POW pow_expr { $$ = ast_make_text(AST_BINOP, "**", yylineno, $1, $3, NULL, NULL); }
    | unary { $$ = $1; }
    ;

/* unary -> - unary | na unary | ++ lvalue | -- lvalue | postfix */
unary
    : TOK_MINUS unary { $$ = ast_make_text(AST_UNOP, "-", yylineno, $2, NULL, NULL, NULL); }
    | TOK_NA unary { $$ = ast_make_text(AST_UNOP, "na", yylineno, $2, NULL, NULL, NULL); }
    | TOK_INC lvalue { $$ = ast_make_text(AST_UNOP, "++", yylineno, $2, NULL, NULL, NULL); }
    | TOK_DEC lvalue { $$ = ast_make_text(AST_UNOP, "--", yylineno, $2, NULL, NULL, NULL); }
    | postfix { $$ = $1; }
    ;

/* postfix -> primary | postfix [ expr ] | postfix ++/-- | ID ( args ) */
postfix
    : primary { $$ = $1; }
    | postfix TOK_LBRACKET expr TOK_RBRACKET { $$ = ast_make(AST_INDEX, yylineno, $1, $3, NULL, NULL); }
    | postfix TOK_INC { $$ = ast_make_text(AST_UNOP, "post++", yylineno, $1, NULL, NULL, NULL); }
    | postfix TOK_DEC { $$ = ast_make_text(AST_UNOP, "post--", yylineno, $1, NULL, NULL, NULL); }
    | TOK_ID TOK_LPAREN arg_list_opt TOK_RPAREN
        { $$ = ast_make_text(AST_CALL, $1, yylineno, $3, NULL, NULL, NULL); }
    ;

/* primary -> ID | INT | FLOAT | CHAR | STRING | haan | naa | ( expr ) */
primary
    : TOK_ID { $$ = ast_id($1, yylineno); }
    | TOK_INT { $$ = ast_int($1, yylineno); }
    | TOK_FLOAT { $$ = ast_float($1, yylineno); }
    | TOK_CHAR { $$ = ast_char($1, yylineno); }
    | TOK_STRING { $$ = ast_string($1, yylineno); }
    | TOK_HAAN { $$ = ast_bool(1, yylineno); }
    | TOK_NAA { $$ = ast_bool(0, yylineno); }
    | TOK_LPAREN expr TOK_RPAREN { $$ = $2; }
    ;

/* arg_list_opt -> arg_list | epsilon */
arg_list_opt
    : arg_list { $$ = $1; }
    | %empty { $$ = NULL; }
    ;

/* arg_list -> arg_list , expr | expr */
arg_list
    : arg_list TOK_COMMA expr { AstNode *list = $1; ast_append(&list, $3); $$ = list; }
    | expr { $$ = $1; }
    ;

/* expr_list -> expr_list , expr | expr */
expr_list
    : expr_list TOK_COMMA expr { AstNode *list = $1; ast_append(&list, $3); $$ = list; }
    | expr { $$ = $1; }
    ;

%%
