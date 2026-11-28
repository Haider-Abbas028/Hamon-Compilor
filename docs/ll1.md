# LL(1) parse table aur trace

Mini grammar (previous note se):

```
A  -> id = E ;
E  -> T E'
E' -> + T E' | ε
T  -> id | num | ( E )
```

## Table banane ka rule

Har nonterminal X aur har lookahead terminal `a` ke liye:

- Agar `X -> α` aur `a ∈ FIRST(α)` → table[X, a] = `X -> α`
- Agar `ε ∈ FIRST(α)` (ya α khali hai) → table[X, b] = `X -> α`
  har `b ∈ FOLLOW(X)` ke liye
- Ek cell me do rules aaye to grammar LL(1) nahi.

Pichhle note ke FIRST/FOLLOW use karke:

| Nonterminal | id | num | ( | + | ) | ; | $ |
|---|---|---|---|---|---|---|---|
| `A` | `id = E ;` | | | | | | |
| `E` | `T E'` | `T E'` | `T E'` | | | | |
| `E'` | | | | `+ T E'` | `ε` | `ε` | `ε` |
| `T` | `id` | `num` | `( E )` | | | | |

Koi cell do baar nahi bhara → ye subset LL(1) hai.

## Trace: `x = 1 + 2 ;`

Tokens: `id = num + num ; $`. Stack me top left likha hai.

| Step | Stack (top se) | Lookahead | Action |
|---|---|---|---|
| 1 | `A $` | `id` | `A -> id = E ;` |
| 2 | `id = E ; $` | `id` | match `id` |
| 3 | `= E ; $` | `=` | match `=` |
| 4 | `E ; $` | `num` | `E -> T E'` |
| 5 | `T E' ; $` | `num` | `T -> num` |
| 6 | `num E' ; $` | `num` | match `num` |
| 7 | `E' ; $` | `+` | `E' -> + T E'` |
| 8 | `+ T E' ; $` | `+` | match `+` |
| 9 | `T E' ; $` | `num` | `T -> num` |
| 10 | `num E' ; $` | `num` | match `num` |
| 11 | `E' ; $` | `;` | `E' -> ε` |
| 12 | `; $` | `;` | match `;` |
| 13 | `$` | `$` | accept |

## Top-down vs Hamon

- LL(1) = top-down, leftmost derivation, stack + lookahead.
- Bison = bottom-up LALR(1), rightmost derivation reverse me.
- Hamon me precedence layers (`pow_expr`, `mul_expr`, `add_expr`, ...)
  aur `%precedence TOK_LOWER_THAN_WARNA` ki wajah se parse table conflict-free
  hai. Verify karne ka command:

```bash
cd /home/haider/Hamon
bison -v -o /tmp/hamon_check.c src/hamon.y
grep -n conflict /tmp/hamon_check.output || echo "0 conflicts"
```
