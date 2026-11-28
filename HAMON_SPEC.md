# Hamon Language Specification (v1.0)

Hamon is a small programming language with Urdu keywords. File extension: `.hm`.
Compiler pipeline: Lexer (Flex) -> Parser (Bison) -> AST -> Semantic analysis -> TAC -> Optimizer -> Target code -> Simulator.
Implementation language: C. Tools: Flex, Bison, gcc, make.

## 1. Program shape
```
aaghaz Hamon
   <functions and statements>
anjaam
```

## 2. Keywords
| Meaning | Keyword |
|---|---|
| program start / end | aaghaz / anjaam |
| int / float / char / string / bool / void | adad / ashariya / harf / jumla / faisla / khali |
| true / false | haan / naa |
| if / else | agar / warna |
| switch / case / default | chunao / surat / baqi |
| for / while / do-while | dohrao / jabtak / karo ... jabtak |
| break / continue | ruko / agla |
| function / return | kaam / wapas |
| print / input | likho / pucho |
| array | qatar |
| logical AND / OR / NOT | aur / ya / na |
| easter egg | kohli |

Forbidden words (lexer error, never allowed as identifier, string content or anywhere): `mohabbat`, `mhbt`, `ishq` (case-insensitive).
Error text: `[Hamon Error] Line N: '<word>' par pabandi hai.`

## 3. Tokens (regex)
- Identifier: `[a-zA-Z_][a-zA-Z0-9_]*` (keywords checked first)
- Integer: `[0-9]+`   Float: `[0-9]+\.[0-9]+`
- Char: `'[^']'`   String: `"[^"\n]*"`
- Arithmetic: `+ - * / % **`
- Relational: `> < >= <= == !=`
- Assignment: `= += -= *= /= %=`   Inc/Dec: `++ --`
- Delimiters: `( ) { } [ ] ; , :`
- Comments: `~` to end of line, and `~~ ... ~~` multi-line
- Whitespace ignored. Lexical errors: unknown character -> error with line number.

## 4. Grammar (BNF)
```
program     -> aaghaz ID item_list anjaam
item_list   -> item_list item | epsilon
item        -> func_def | stmt

func_def    -> kaam ret_type ID ( param_list_opt ) block
ret_type    -> type | khali
param_list_opt -> param_list | epsilon
param_list  -> param_list , param | param
param       -> type ID

type        -> adad | ashariya | harf | jumla | faisla

block       -> { stmt_list }
stmt_list   -> stmt_list stmt | epsilon

stmt        -> var_decl ; | array_decl ; | expr ; | if_stmt | switch_stmt
             | for_stmt | while_stmt | do_stmt | print_stmt | input_stmt
             | return_stmt | ruko ; | agla ; | kohli ; | block

var_decl    -> type ID | type ID = expr
array_decl  -> qatar type ID [ INT ] | qatar type ID [ INT ] = { expr_list }
print_stmt  -> likho ( expr_list ) ;
input_stmt  -> pucho ( ID ) ;
return_stmt -> wapas ; | wapas expr ;

if_stmt     -> agar ( expr ) stmt | agar ( expr ) stmt warna stmt
while_stmt  -> jabtak ( expr ) stmt
do_stmt     -> karo stmt jabtak ( expr ) ;
for_stmt    -> dohrao ( for_init ; expr_opt ; expr_opt ) stmt
for_init    -> var_decl | expr | epsilon

switch_stmt -> chunao ( expr ) { case_list default_opt }
case_list   -> case_list case_item | case_item
case_item   -> surat const : stmt_list
default_opt -> baqi : stmt_list | epsilon

expr        -> assign_expr
assign_expr -> lvalue assign_op assign_expr | or_expr
or_expr     -> or_expr ya and_expr | and_expr
and_expr    -> and_expr aur eq_expr | eq_expr
eq_expr     -> eq_expr (== | !=) rel_expr | rel_expr
rel_expr    -> rel_expr (< | > | <= | >=) add_expr | add_expr
add_expr    -> add_expr (+ | -) mul_expr | mul_expr
mul_expr    -> mul_expr (* | / | %) pow_expr | pow_expr
pow_expr    -> unary ** pow_expr | unary          (right associative)
unary       -> - unary | na unary | ++ lvalue | -- lvalue | postfix
postfix     -> primary | postfix [ expr ] | postfix ++ | postfix -- | ID ( arg_list_opt )
primary     -> ID | INT | FLOAT | CHAR | STRING | haan | naa | ( expr )
lvalue      -> ID | ID [ expr ]
assign_op   -> = | += | -= | *= | /= | %=
```

## 5. Precedence (high to low) and associativity
1. `()` `[]` call, postfix `++ --`  (left)
2. unary `-`, `na`, prefix `++ --`  (right)
3. `**`  (right)
4. `* / %`  (left)
5. `+ -`  (left)
6. `< > <= >=`  (left)
7. `== !=`  (left)
8. `aur`  (left)
9. `ya`  (left)
10. assignment `= += -= *= /= %=`  (right)

Dangling else: `warna` always binds to the nearest unmatched `agar` (Bison: %nonassoc LOWER_THAN_WARNA, %nonassoc warna).

## 6. Semantics
- Types: adad, ashariya, harf, jumla, faisla. adad -> ashariya widening is automatic; ashariya -> adad needs no implicit narrowing (error or warning).
- `+` on two jumla = concatenation.
- Conditions in agar/jabtak/dohrao must be faisla or adad (non-zero = true).
- Scopes: global scope + one scope per block/function. Redeclaration in same scope = error. Undeclared use = error.
- Functions: must be declared before use. Argument count and types checked. Return type checked. `khali` functions cannot return a value.
- Arrays: fixed size, zero-based; index must be adad; bounds checked only if constant.
- `ruko` only inside loop/switch; `agla` only inside loop.
- `kohli;` prints `Virat Kohli: King of the Chase!`.
- Chomsky classification: tokens are regular (Type 3); the syntax is context-free (Type 2).

## 7. Sample program
```
aaghaz Hamon

kaam adad jodo(adad a, adad b) {
    wapas a + b;
}

adad total = jodo(10, 20);
total += 5;
adad power = 2 ** 3;
jumla naam = "Ha" + "mon";
qatar adad marks[3] = {80, 90, 70};

dohrao (adad i = 0; i < 3; i++) {
    likho("Marks:", marks[i]);
}

agar (total > 18 aur power == 8) {
    likho(naam, "Pass");
} warna {
    likho("Fail");
}

kohli;
~~ multi-line
   comment ~~
anjaam
```
