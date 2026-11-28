# DAG aur optimization (asli Hamon output)

DAG (Directed Acyclic Graph) me har expression ka node ek dafa banta hai.
Agar wahi expression do baar aaye to do naye nodes nahi, **wahi purana node**
reuse hota hai — yahi common subexpression elimination (CSE) hai.

## Example: `tests/opt_demo.hm`

Source:

```hamon
adad a = 2 + 3;
adad b = a;
adad c = 4 * 5;
likho(a, b, c, a + c, a + c);
```

Optimization se pehle TAC (_`--opt` ka "before" hissa_):

```
t1 = 2 + 3
a  = t1
b  = a
t2 = 4 * 5
c  = t2
t3 = a + c
print t3
t4 = a + c      <-- yahi expression doosri dafa
print t4
```

Optimization ke baad:

```
a = 5            <-- 2+3 fold hua
b = a
c = 20           <-- 4*5 fold hua
t3 = a + c
print t3
print t3         <-- t4 hata, t3 reuse
```

## DAG picture

Folding ke baad leaves constant ban jate hain, aur `a + c` ka node ek hi hai:

```
        [5]              [20]          <- constant folding (leaves)
         |                 |
         a                 c
          \               /
           [ +  ->  t3 ]                <- ek hi node, do dafa use
              /      \
          print      print
```

Agar CSE na hota to do alag `+` nodes hote:

```
   [+] -> t3        [+] -> t4
   /  \             /  \
  a    c           a    c
```

## Baaki passes isi DAG se kaise dikhte hain

| Pass | DAG me kya karta hai |
|---|---|
| Constant folding | `2 + 3` ke node ko seedha leaf `5` bana deta hai |
| Constant propagation | temp ki jagah leaf value use karta hai |
| Copy propagation | `b = a` jaisa copy node hata kar `[a]` seedha use karta hai |
| CSE | dusre `a + c` ko pehle wale node se point kar deta hai |
| Dead code | koi node jiska result kahin na male, use hata deta hai |
| Loop-invariant motion | loop ke andar ka invariant node (`a * c`) loop se pehle move karta hai |

Loop wala hissa `tests/opt_demo.hm` me:

```
i = 0
t6 = a * c      <-- pehle L1 se upar aaya (invariant)
L1:
t5 = i < 2
ifFalse t5 goto L2
print t6
...
```

## Basic blocks aur CFG

`--opt` basic blocks aur CFG bhi print karta hai. Leader rules:

1. pehli instruction,
2. har label,
3. har jump ka target,
4. jump/return ke turant baad wali instruction.

Har block `B0, B1, ...` hai aur CFG edges jump ya fall-through se bante hain.
`--asm` se final instructions aur unka total cost dikhta hai.

```bash
./hamon tests/opt_demo.hm --opt
./hamon tests/opt_demo.hm --asm
```
