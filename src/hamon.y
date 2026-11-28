/* Bison grammar for Hamon (phase 3): checks syntax only, AST comes later. */
%{
#include <stdio.h>

extern int yylex(void);
extern int yylineno;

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

%define parse.error verbose

/* Token numbers are fixed in tokens.h so lexer and parser always agree. */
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
%token TOK_ID 287
%token TOK_INT 288
%token TOK_FLOAT 289
%token TOK_CHAR 290
%token TOK_STRING 291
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

/* Dangling else: warna must bind to the nearest unmatched agar. */
%precedence TOK_LOWER_THAN_WARNA
%precedence TOK_WARNA

/* Operator precedence (spec section 5) is built into the layered
   expression rules below: postfix > unary > ** > * / % > + - >
   relational > equality > aur > ya > assignment.
   Because each level is its own nonterminal, Bison needs no %left/%right. */

%%

/* program -> aaghaz ID item_list anjaam */
program
    : TOK_AAGHAZ TOK_ID item_list TOK_ANJAAM
    ;

/* item_list -> item_list item | epsilon */
item_list
    : item_list item
    | %empty
    ;

/* item -> func_def | stmt */
item
    : func_def
    | stmt
    ;

/* func_def -> kaam ret_type ID ( param_list_opt ) block */
func_def
    : TOK_KAAM ret_type TOK_ID TOK_LPAREN param_list_opt TOK_RPAREN block
    ;

/* ret_type -> type | khali */
ret_type
    : type
    | TOK_KHALI
    ;

/* param_list_opt -> param_list | epsilon */
param_list_opt
    : param_list
    | %empty
    ;

/* param_list -> param_list , param | param */
param_list
    : param_list TOK_COMMA param
    | param
    ;

/* param -> type ID */
param
    : type TOK_ID
    ;

/* type -> adad | ashariya | harf | jumla | faisla */
type
    : TOK_ADAD
    | TOK_ASHARIYA
    | TOK_HARF
    | TOK_JUMLA
    | TOK_FAISLA
    ;

/* block -> { stmt_list } */
block
    : TOK_LBRACE stmt_list TOK_RBRACE
    ;

/* stmt_list -> stmt_list stmt | epsilon */
stmt_list
    : stmt_list stmt
    | %empty
    ;

/* stmt: one statement; error ; skips a bad statement and keeps parsing. */
stmt
    : var_decl TOK_SEMI
    | array_decl TOK_SEMI
    | expr TOK_SEMI
    | if_stmt
    | switch_stmt
    | for_stmt
    | while_stmt
    | do_stmt
    | print_stmt
    | input_stmt
    | return_stmt
    | TOK_RUKO TOK_SEMI
    | TOK_AGLA TOK_SEMI
    | TOK_KOHLI TOK_SEMI
    | block
    | error TOK_SEMI
    ;

/* var_decl -> type ID | type ID = expr */
var_decl
    : type TOK_ID
    | type TOK_ID TOK_ASSIGN expr
    ;

/* array_decl -> qatar type ID [ INT ] = { expr_list } (initializer optional) */
array_decl
    : TOK_QATAR type TOK_ID TOK_LBRACKET TOK_INT TOK_RBRACKET
    | TOK_QATAR type TOK_ID TOK_LBRACKET TOK_INT TOK_RBRACKET TOK_ASSIGN TOK_LBRACE expr_list TOK_RBRACE
    ;

/* print_stmt -> likho ( expr_list ) ; */
print_stmt
    : TOK_LIKHO TOK_LPAREN expr_list TOK_RPAREN TOK_SEMI
    ;

/* input_stmt -> pucho ( ID ) ; */
input_stmt
    : TOK_PUCHO TOK_LPAREN TOK_ID TOK_RPAREN TOK_SEMI
    ;

/* return_stmt -> wapas ; | wapas expr ; */
return_stmt
    : TOK_WAPAS TOK_SEMI
    | TOK_WAPAS expr TOK_SEMI
    ;

/* if_stmt: the short form has LOWER_THAN_WARNA so else binds nearest if. */
if_stmt
    : TOK_AGAR TOK_LPAREN expr TOK_RPAREN stmt %prec TOK_LOWER_THAN_WARNA
    | TOK_AGAR TOK_LPAREN expr TOK_RPAREN stmt TOK_WARNA stmt
    ;

/* while_stmt -> jabtak ( expr ) stmt */
while_stmt
    : TOK_JABTAK TOK_LPAREN expr TOK_RPAREN stmt
    ;

/* do_stmt -> karo stmt jabtak ( expr ) ; */
do_stmt
    : TOK_KARO stmt TOK_JABTAK TOK_LPAREN expr TOK_RPAREN TOK_SEMI
    ;

/* for_stmt -> dohrao ( for_init ; expr_opt ; expr_opt ) stmt */
for_stmt
    : TOK_DOHRAO TOK_LPAREN for_init TOK_SEMI expr_opt TOK_SEMI expr_opt TOK_RPAREN stmt
    ;

/* for_init -> var_decl | expr | epsilon */
for_init
    : var_decl
    | expr
    | %empty
    ;

/* expr_opt -> expr | epsilon */
expr_opt
    : expr
    | %empty
    ;

/* switch_stmt -> chunao ( expr ) { case_list default_opt } */
switch_stmt
    : TOK_CHUNAO TOK_LPAREN expr TOK_RPAREN TOK_LBRACE case_list default_opt TOK_RBRACE
    ;

/* case_list -> case_list case_item | case_item */
case_list
    : case_list case_item
    | case_item
    ;

/* case_item -> surat const : stmt_list */
case_item
    : TOK_SURAT const TOK_COLON stmt_list
    ;

/* default_opt -> baqi : stmt_list | epsilon */
default_opt
    : TOK_BAQI TOK_COLON stmt_list
    | %empty
    ;

/* const: a literal used as a switch label. */
const
    : TOK_INT
    | TOK_FLOAT
    | TOK_CHAR
    | TOK_STRING
    | TOK_HAAN
    | TOK_NAA
    ;

/* expr -> assign_expr */
expr
    : assign_expr
    ;

/* assign_expr -> lvalue assign_op assign_expr | or_expr.
   Assignment is right associative; lvalue is checked in the semantic phase. */
assign_expr
    : lvalue TOK_ASSIGN assign_expr
    | lvalue TOK_PLUS_ASSIGN assign_expr
    | lvalue TOK_MINUS_ASSIGN assign_expr
    | lvalue TOK_STAR_ASSIGN assign_expr
    | lvalue TOK_SLASH_ASSIGN assign_expr
    | lvalue TOK_PERCENT_ASSIGN assign_expr
    | or_expr
    ;

/* lvalue -> postfix (semantic phase allows only ID and ID[expr] here). */
lvalue
    : postfix
    ;

/* or_expr -> or_expr ya and_expr | and_expr */
or_expr
    : or_expr TOK_YA and_expr
    | and_expr
    ;

/* and_expr -> and_expr aur eq_expr | eq_expr */
and_expr
    : and_expr TOK_AUR eq_expr
    | eq_expr
    ;

/* eq_expr -> eq_expr (== | !=) rel_expr | rel_expr */
eq_expr
    : eq_expr TOK_EQ rel_expr
    | eq_expr TOK_NE rel_expr
    | rel_expr
    ;

/* rel_expr -> rel_expr (< | > | <= | >=) add_expr | add_expr */
rel_expr
    : rel_expr TOK_LT add_expr
    | rel_expr TOK_GT add_expr
    | rel_expr TOK_LE add_expr
    | rel_expr TOK_GE add_expr
    | add_expr
    ;

/* add_expr -> add_expr (+ | -) mul_expr | mul_expr */
add_expr
    : add_expr TOK_PLUS mul_expr
    | add_expr TOK_MINUS mul_expr
    | mul_expr
    ;

/* mul_expr -> mul_expr (* | / | %) pow_expr | pow_expr */
mul_expr
    : mul_expr TOK_STAR pow_expr
    | mul_expr TOK_SLASH pow_expr
    | mul_expr TOK_PERCENT pow_expr
    | pow_expr
    ;

/* pow_expr -> unary ** pow_expr | unary (right associative) */
pow_expr
    : unary TOK_POW pow_expr
    | unary
    ;

/* unary -> - unary | na unary | ++ lvalue | -- lvalue | postfix */
unary
    : TOK_MINUS unary
    | TOK_NA unary
    | TOK_INC lvalue
    | TOK_DEC lvalue
    | postfix
    ;

/* postfix -> primary | postfix [ expr ] | postfix ++/-- | ID ( args ) */
postfix
    : primary
    | postfix TOK_LBRACKET expr TOK_RBRACKET
    | postfix TOK_INC
    | postfix TOK_DEC
    | TOK_ID TOK_LPAREN arg_list_opt TOK_RPAREN
    ;

/* primary -> ID | INT | FLOAT | CHAR | STRING | haan | naa | ( expr ) */
primary
    : TOK_ID
    | TOK_INT
    | TOK_FLOAT
    | TOK_CHAR
    | TOK_STRING
    | TOK_HAAN
    | TOK_NAA
    | TOK_LPAREN expr TOK_RPAREN
    ;

/* arg_list_opt -> arg_list | epsilon */
arg_list_opt
    : arg_list
    | %empty
    ;

/* arg_list -> arg_list , expr | expr */
arg_list
    : arg_list TOK_COMMA expr
    | expr
    ;

/* expr_list -> expr_list , expr | expr */
expr_list
    : expr_list TOK_COMMA expr
    | expr
    ;

%%
