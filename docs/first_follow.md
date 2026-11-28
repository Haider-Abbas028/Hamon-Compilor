# FIRST aur FOLLOW sets

## Definition (simple words)

- **FIRST(X)**: terminal symbols jo X se shuru ho sakte hain. Agar X khali
  (`ε`) ho sakta hai to `ε` bhi FIRST me aata hai.
- **FOLLOW(A)**: terminal symbols jo A ke turant baad aa sakte hain kisi bhi
  valid derivation me. Start symbol ke FOLLOW me `$` (end of input) hota hai.

In sets se hi LL(1) parse table banti hai (agla note dekhein).

## Mini grammar (Hamon ka chhota subset)

```
A  -> id = E ;
E  -> T E'
E' -> + T E' | ε
T  -> id | num | ( E )
```

`E'` right-recursive rakha hai taaki left recursion na ho.

## FIRST — kaise nikale

1. Terminal ka FIRST khud hota hai: `FIRST(id) = {id}`, `FIRST(num) = {num}`,
   `FIRST(+) = {+}`, `FIRST(;) = {;}`.
2. `T -> id | num | ( E )` se:
   `FIRST(T) = {id, num, (}`
3. `E -> T E'`; kyunki T `ε` nahi deta, `FIRST(E) = FIRST(T) = {id, num, (}`
4. `E' -> + T E' | ε` se:
   `FIRST(E') = {+, ε}`
5. `A -> id = E ;` se:
   `FIRST(A) = {id}`

Table:

| Symbol | FIRST |
|---|---|
| `A` | `{id}` |
| `E` | `{id, num, (}` |
| `E'` | `{+, ε}` |
| `T` | `{id, num, (}` |

## FOLLOW — kaise nikale

Rules:

- Start symbol `A` ke FOLLOW me `$` daalein.
- Agar `P -> α A β` ho, to `FIRST(β) \ {ε}` ko `FOLLOW(A)` me daalein.
- Agar β `ε` de sakta hai ya production `P -> α A` ho, to `FOLLOW(P)` bhi
  `FOLLOW(A)` me aata hai.

Is grammar par:

1. `A` start symbol hai → `FOLLOW(A) = {$}`
2. `A -> id = E ;` me E ke baad `;` hai → `FOLLOW(E)` me `;` aaya.
3. `T -> ( E )` me E ke baad `)` hai → `FOLLOW(E)` me `)` bhi aaya.
4. `E -> T E'` se T ke baad E' aata hai →
   `FOLLOW(T)` me `FIRST(E') \ {ε} = {+}`.
5. `E' -> + T E'` se T ke baad E' again → `+` already hai.
6. `E -> T E'` me E' rightmost hai →
   `FOLLOW(E') = FOLLOW(E) = {;, ), $}`.
7. `E' → ε` ho sakta hai, isliye `FOLLOW(T)` me `FOLLOW(E')` bhi jodtein:
   `FOLLOW(T) = {+, ;, ), $}`

Final table:

| Symbol | FOLLOW |
|---|---|
| `A` | `{$}` |
| `E` | `{;, ), $}` |
| `E'` | `{;, ), $}` |
| `T` | `{+, ;, ), $}` |

## Hamon se link

- `agar ( expr ) stmt` me `expr` ke baad `)` aa sakta hai → `FOLLOW(expr)` me
  `)` hai. Isi liye parser `TOK_RPAREN` expect karta hai.
- `stmt_list -> stmt_list stmt | ε` me `ε` hai → FIRST/FOLLOW conflict se
  bachne ke liye Bison LALR table banata hai, aur hum `stmt` ko `;` se break
  karte hain (error recovery bhi `error TOK_SEMI` hai).
- Hamon ka asli parser **LL(1) nahi**, LALR(1) hai. Ye note sirf theory demo
  hai; agla note LL(1) table dikhata hai.
