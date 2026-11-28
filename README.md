# Hamon

**Hamon** a chhota compiler hai jo Urdu keywords wali programming language ko
sample karke C, Flex aur Bison se banaya gaya hai. Ye Ubuntu/WSL par chalata
hai aur source code se le kar program chalane tak ka poora pipeline dikhati
hai — lexer, parser, AST, semantic check, TAC, optimizer, target code aur VM.

---

## Contents

1. [Quick start](#quick-start)
2. [Compiler pipeline](#compiler-pipeline)
3. [Command-line flags](#command-line-flags)
4. [Hello Hamon](#hello-hamon)
5. [Language reference](#language-reference)
6. [Project structure](#project-structure)
7. [Phases and commits](#phases-and-commits)
8. [Testing](#testing)
9. [Viva notes](#viva-notes)
10. [Theory docs](#theory-docs)
11. [AI tools used](#ai-tools-used)

---

## Quick start

```bash
# Ubuntu / WSL par ek hi dafa setup
sudo apt update
sudo apt install -y build-essential flex bison make

# Build aur test
make
make test
./run_tests.sh

# Koi bhi program chalao
printf '42\n' | ./hamon tests/all_features.hm --run
```

Agar aap Windows par ho to WSL terminal kholein:

```bash
cd /home/haider/Hamon
make
```

> Windows Explorer se dekhne ke liye project ki copy `D:\7th_sem\CC\Hamon`
> me bhi rakhi gayi hai. Asli git repo WSL me `/home/haider/Hamon` hai.

---

## Compiler pipeline

```
  tests/*.hm  (Urdu keywords wala source)
        |
        v
  +---------------+
  |  Flex lexer   |  tokens, line numbers, ~ / ~~ comments,
  +---------------+  forbidden-word check
        |
        v
  +---------------+
  | Bison parser  |  grammar, precedence, dangling-else,
  +---------------+  error recovery  ->  AST
        |
        v
  +---------------+
  | Semantic      |  scopes, types, function calls, returns,
  | analysis      |  ruko/agla checks  ->  symbol table
  +---------------+
        |
        v
  +---------------+
  | TAC generator |  t1, t2, ... / L1, L2, ...,
  +---------------+  jumps, calls, arrays
        |
        v
  +---------------+
  |  Optimizer    |  folding, propagation, copy propagation,
  +---------------+  CSE, dead code, loop-invariant motion
        |
        v
  +---------------+
  | Code generator|  6 registers (R0..R5), memory slots,
  +---------------+  spilling, cost per instruction
        |
        v
  +---------------+
  |     VM        |  instructions execute, likho output print hota hai
  +---------------+
```

Har stage ka output ek flag se dekha ja sakta hai, niche table mein hai.

---

## Command-line flags

```bash
./hamon file.hm [flags...]
```

| Flag | Kya dikhata hai |
|---|---|
| (koi flag nahi) | parsing + semantic analysis ka result |
| `--ast` | indented AST tree |
| `--symtab` | scoped symbol table |
| `--tac` | three-address code |
| `--opt` | TAC before/after + optimization counts + basic blocks + CFG |
| `--asm` | target instructions aur total cost |
| `--run` | poora pipeline + program ka asli output |

Flags combine bhi ho sakte hain:

```bash
./hamon tests/functions.hm --ast --symtab --tac
```

Alag binary sirf tokens dump ke liye:

```bash
./hamon-lexer tests/tokens.hm
```

---

## Hello Hamon

`tests/hello.hm`:

```hamon
aaghaz Hamon
likho("Assalam-o-Alaikum");
adad x = 5;
likho("x =", x);
anjaam
```

Chalane par:

```bash
$ ./hamon tests/hello.hm --ast
Parsing successful: tests/hello.hm
=== AST ===
PRINT [line 2]
  STRING 'Assalam-o-Alaikum' [line 2]
VAR_DECL 'x' [line 3]
  TYPE 'adad' [line 3]
  INT = 5 [line 3]
PRINT [line 4]
  STRING 'x =' [line 4]
  ID 'x' [line 4]
Semantic analysis successful.
```

---

## Language reference

### Keywords

| Hamon | Matlab |
|---|---|
| `aaghaz`, `anjaam` | program start, end |
| `adad`, `ashariya`, `harf`, `jumla`, `faisla`, `khali` | int, float, char, string, bool, void |
| `agar`, `warna` | if, else |
| `chunao`, `surat`, `baqi` | switch, case, default |
| `dohrao`, `jabtak`, `karo` | for, while, do-while |
| `ruko`, `agla` | break, continue |
| `kaam`, `wapas` | function, return |
| `qatar` | array |
| `likho`, `pucho` | print, read input |
| `haan`, `naa`, `aur`, `ya`, `na` | true, false, and, or, not |
| `kohli` | easter egg (Virat Kohli line print karta hai) |

### Operators (up se niche tak precedence)

```
postfix:  []  ++  --
unary:    -   na   ++   --
**
*  /  %
+  -
<  >  <=  >=
==  !=
aur
ya
=  +=  -=  *=  /=  %=
```

### Comments aur forbidden words

```hamon
~ ye ek line ka comment hai
~~ ye
   multi-line
   comment hai ~~
```

`mohabbat`, `mhbt` aur `ishq` (kisi bhi case me) identifier, string, char ya
comment me nahi aa sakte — lexer unhe error dikhati hai.

---

## Project structure

```
Hamon/
├── HAMON_SPEC.md          # language spec (source of truth)
├── OPENCODE_PROMPTS.md    # 9 phases ke ordered prompts (0..8)
├── Makefile               # build aur test targets
├── README.md              # ye file
├── run_tests.sh           # sab tests ek command me
├── docs/                  # FIRST/FOLLOW, LL(1), LR tables, DAG notes
├── src/
│   ├── hamon.l            # Flex: tokens, comments, forbidden words
│   ├── hamon.y            # Bison: grammar, precedence, AST actions
│   ├── tokens.h/.c        # fixed token numbers + printable names
│   ├── lexer_main.c       # token-dump driver
│   ├── main.c             # command-line driver / pipeline
│   ├── ast.h/.c           # AST nodes + indented printer
│   ├── symtab.h/.c        # scoped symbol table
│   ├── semantic.h/.c      # type aur scope checks
│   ├── tac.h/.c           # three-address code
│   ├── opt.h/.c           # optimizer, basic blocks, CFG
│   ├── codegen.h/.c       # target instructions, registers, costs
│   └── vm.h/.c            # simulator
└── tests/
    ├── tokens.hm          # lexer test (errors expected)
    ├── hello.hm
    ├── loops.hm
    ├── switch.hm
    ├── functions.hm
    ├── arrays.hm
    ├── all_features.hm    # har language feature ka example
    ├── opt_demo.hm        # optimizer demo
    ├── bad_syntax.hm      # syntax errors expected
    └── sem_errors.hm      # semantic errors expected
```

---

## Phases and commits

| Phase | Commit | Kya bana |
|---|---|---|
| 0 | `d714c52` | structure, spec, Makefile |
| 2 | `16268c5` | lexer, forbidden words, token dump |
| 3 | `c244d6a` | parser, precedence, error recovery |
| 4a | `b3b2944` | AST builder + `--ast` |
| 4b | `c526d88` | semantic analysis + `--symtab` |
| 5 | `7fa12fa` | TAC + `--tac` |
| 6 | `cbc42eb` | optimizer + `--opt` |
| 7 | `e2b5d39` | target code + VM + `--asm`, `--run` |
| 8 | `0c0b22f` | `run_tests.sh` + pehla README |
| 8b | `603fb97` | README polish: examples, viva notes, table of contents |

---

## Testing

```bash
make test         # lexer dump + parse/semantic tests
make run-test     # run_tests.sh ke through sab tests
./run_tests.sh    # directly bhi chal sakta hai
```

`run_tests.sh` positive files se PASS expect karta hai aur
`bad_syntax.hm`, `sem_errors.hm`, `tokens.hm` se errors expect karta hai.
Aakhri me `--asm` aur `--run` bhi check karta hai. Sab theek ho to:

```
All tests passed.
```

Kuch sample outputs:

```bash
$ ./hamon tests/opt_demo.hm --opt | grep -A8 "Optimization counts"
=== Optimization counts ===
  constant folding               2
  constant propagation           2
  copy propagation               0
  common subexpression elimination 1
  dead code elimination          3
  loop-invariant code motion     1

$ printf '42\n' | ./hamon tests/all_features.hm --run
Parsing successful: tests/all_features.hm
=== Program output ===
Marks:
80
Marks:
90
Marks:
70
do
do
eight
other
Hamon
Virat Kohli: King of the Chase!
Semantic analysis successful.
```

---

## Viva notes

- Grammar layered hai (`pow_expr`, `mul_expr`, `add_expr`, ...), isliye Bison
  conflicts nahi aate aur precedence rule samajhna aasan hai.
- Dangling-else `warna` ko nearest `agar` se jodne ke liye
  `%precedence TOK_LOWER_THAN_WARNA` use karta hai.
- AST node me 4 children aur ek `next` pointer hai — isi se lists (statements,
  parameters, arguments) bhi same node se chal jati hain.
- Symbol table stack of scopes hai; function ke andar naya scope push hota hai.
- TAC me `ruko`/`agla` jump labels hain; for-loop me `agla` step expression par
  jata hai taaki counter update na chhoote.
- Optimizer ke 6 passes alag-alag functions me hain — har ek ka count `--opt`
  me dikhta hai.
- Codegen 6 registers R0..R5 rakhta hai; reg full hone par purana value
  memory me store karke register reuse karta hai (spilling). Har jump/call se
  pehle registers flush+clear hote hain taaki loop me stale value na aaye.
- VM memory slots, value stack aur call frames rakhta hai — isliye functions,
  arrays aur recursion-style calls chal sakte hain.

---

## Theory docs

Compiler-design theory ke short viva notes `docs/` me hain (Hamon ke chhote
subset par based):

| Note | Topic |
|---|---|
| [FIRST / FOLLOW](docs/first_follow.md) | LL(1) table ke liye sets |
| [LL(1) parsing](docs/ll1.md) | predictive table + `x = 1 + 2 ;` trace |
| [LR / LALR tables](docs/lr_tables.md) | item sets, action/goto, Bison report |
| [DAG and optimization](docs/dag.md) | folding, CSE, basic blocks, CFG |

Index: [docs/README.md](docs/README.md)

---

## AI tools used: OpenCode with Gemini for scaffolding and debugging; all design decisions made by the group.
