# LR(0) / SLR states aur Bison (LALR)

Chhoti grammar:

```
0  S' -> S
1  S  -> E
2  E  -> E + T
3  E  -> T
4  T  -> id
5  T  -> num
```

Augmented start `S'` aur end marker `$` hai. Dot `.` item me batata hai ki
parser abhi kahan tak dekh chuka hai.

## Canonical item sets (LR(0))

```
I0: S' -> . S
    S  -> . E
    E  -> . E + T
    E  -> . T
    T  -> . id
    T  -> . num

I1: S' -> S .                 (accept)
I2: S  -> E .
    E  -> E . + T
I3: E  -> T .
I4: T  -> id .
I5: T  -> num .
I6: E  -> E + . T
    T  -> . id
    T  -> . num
I7: E  -> E + T .
```

Transitions:

```
I0 --S--> I1     I0 --E--> I2     I0 --T--> I3
I0 --id--> I4    I0 --num--> I5
I2 --+--> I6     I6 --T--> I7
I6 --id--> I4    I6 --num--> I5
```

## SLR action/goto table

Khaali cell = error. `sN` = shift state N, `rN` = production N se reduce.

| State | id | num | + | $ | goto S | goto E | goto T |
|---|---|---|---|---|---|---|---|
| I0 | s4 | s5 | | | 1 | 2 | 3 |
| I1 | | | | accept | | | |
| I2 | | | s6 | r1 | | | |
| I3 | r3 | r3 | | r3 | | | |
| I4 | r4 | r4 | | r4 | | | |
| I5 | r5 | r5 | | r5 | | | |
| I6 | s4 | s5 | | | | | 7 |
| I7 | r2 | r2 | | r2 | | | |

Shifting `id + num` par: `s4 → r4 → goto3 → r3 → goto2 → s6 → s5 → r5 →
goto7 → r2 → goto1 → r1 → accept`.

LALR(1) isi table ko lookahead se refine karta hai. Bison exactly yahi karti
hai; isliye hamari chhoti table sirf samjhane ke liye hai.

## Hamon grammar me ye kahan dikhta hai

- `bison -v` se `.output` report banta hai. Hamare grammar me **0 shift/reduce
  aur 0 reduce/reduce conflicts** hain:

```bash
cd /home/haider/Hamon
bison -v -o /tmp/hamon_check.c src/hamon.y
grep -n conflict /tmp/hamon_check.output || echo "0 conflicts"
```

- Precedence layers (`pow_expr`, `mul_expr`, `add_expr`, `rel_expr`,
  `eq_expr`, `and_expr`, `or_expr`, `assign_expr`) hi ek layering hai — isliye
  `%prec TOK_UMINUS` jaisi hack ki zarurat nahi.
- Dangling else: short `if_stmt` rule par `%prec TOK_LOWER_THAN_WARNA` aur
  `TOK_WARNA` ka `%precedence` hai. Conflict aane par Bison shift karti hai,
  yani `warna` nearest `agar` se judta hai. `--ast` se ye verify hota hai:

```bash
./hamon /tmp/else.hm --ast
# IF
#   INT = 1
#   IF  <-- andar wala agar
#     ...
#     PRINT 2   <-- warna isi ke andar
```

- Recovery: `stmt: error TOK_SEMI` — Bison error state me `;` tak skip karke
  agle statement se parse dobara shuru karti hai. Isliye `bad_syntax.hm`
  do errors dikhata hai aur phir bhi aage tak pahunch jata hai.
