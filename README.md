# Hamon Compiler

A small educational compiler for a Roman-Urdu-keyword programming language. Hamon is implemented in C using **Flex** for lexical analysis and **Bison** for syntax analysis. It builds an AST, checks program semantics, generates three-address code (TAC), performs safe constant folding and control-flow analysis, generates a register-based target instruction stream, and runs that stream in a custom virtual machine.

## Project Team

| Name | Roll Number |
|---|---|
| **Haider Abbas** | **23F-0632** |
| **Jahanzaib Ahmad** | **23F-0549** |
| **Muhammad Ahmad** | **23F-0558** |

---

## 1. What does Hamon do?

Think of the compiler as a translator with a series of checking desks. You write a program in a `.hm` file. The scanner recognizes the words. The parser checks whether those words are arranged correctly. The semantic checker verifies that variables and functions are used properly. Then the compiler converts the program into small instructions, prepares target instructions, and lets the Hamon virtual machine execute them.

```text
.hm source
   |
   v
Flex scanner (src/hamon.l)
   |
   v
Bison parser (src/hamon.y) --> AST (src/ast.c / ast.h)
   |
   v
Semantic analysis + symbol table
   |
   v
Three-address code (TAC)
   |
   v
Safe constant folding + basic blocks + CFG
   |
   v
Target instruction generation
   |
   v
Hamon virtual machine --> program output
```

## 2. Requirements

- GCC (C compiler)
- Flex
- Bison
- GNU Make
- A terminal: Linux, WSL, MSYS2 UCRT64, or a compatible environment

Ubuntu / WSL installation:

```bash
sudo apt update
sudo apt install -y build-essential flex bison make
```

MSYS2 UCRT64 packages can be installed from the UCRT64 terminal:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc flex bison make
```

## 3. Build

Run from the repository root:

```bash
make
```

Build the compiler explicitly:

```bash
make hamon
```

Build only the token-dump lexer:

```bash
make hamon-lexer
```

The generated executables are `hamon` and `hamon-lexer` (Windows builds may produce `.exe` files).

## 4. First Program

Create `hello.hm`:

```hamon
aaghaz Hamon
likho("Assalam-o-Alaikum");
adad x = 5;
likho("x =", x);
anjaam
```

Run it:

```bash
./hamon hello.hm --run
```

Expected program output:

```text
Assalam-o-Alaikum
x = 5
```

Windows PowerShell:

```powershell
.\hamon.exe hello.hm --run
```

## 5. Hamon Language Basics

### 5.1 Program shape

Every program starts with `aaghaz` and ends with `anjaam`:

```hamon
aaghaz Hamon
    // statements go here
anjaam
```

Use Hamon's comment markers, not C/Java comment markers:

```hamon
~ single-line comment
~~ multi-line comment ~~
```

### 5.2 Complete value type table

| Keyword | Data type | Example | Explanation |
|---|---|---|---|
| `adad` | Integer | `adad age = 20;` | Whole numbers |
| `ashariya` | Floating point | `ashariya cgpa = 3.25;` | Decimal numbers |
| `harf` | Character | `harf grade = 'A';` | One character |
| `jumla` | String | `jumla name = "Hamon";` | Text |
| `faisla` | Boolean | `faisla passed = haan;` | `haan` or `naa` |
| `khali` | Void return type | `kaam khali greet() { ... }` | Function returns no value; not a normal value variable type |

### 5.3 Keywords

| Keyword | Meaning |
|---|---|
| `aaghaz`, `anjaam` | Program start and end |
| `adad`, `ashariya`, `harf`, `jumla`, `faisla`, `khali` | Types / return type |
| `haan`, `naa` | True and false |
| `agar`, `warna` | If and else |
| `chunao`, `surat`, `baqi` | Switch, case and default |
| `dohrao` | For loop |
| `jabtak` | While loop |
| `karo ... jabtak` | Do-while loop |
| `ruko`, `agla` | Break and continue |
| `kaam`, `wapas` | Function and return |
| `likho`, `pucho` | Print and input |
| `qatar` | Array declaration |
| `aur`, `ya`, `na` | Logical AND, OR, NOT |
| `kohli` | Special statement that prints the project message |

The lexer also rejects the words `mohabbat`, `mhbt`, and `ishq` (case-insensitively), including when they occur inside identifiers or string/character content.

### 5.4 Operators

| Category | Operators |
|---|---|
| Arithmetic | `+ - * / % **` |
| Relational | `> < >= <= == !=` |
| Assignment | `= += -= *= /= %=` |
| Increment / decrement | `++ --` |
| Logical | `aur ya na` |
| Delimiters | `( ) { } [ ] ; , :` |

Precedence, high to low: postfix/calls/indexing; unary; `**`; `* / %`; `+ -`; relational; equality; `aur`; `ya`; assignment. Exponentiation and assignment are right-associative; the other binary groups are left-associative in the grammar.

### 5.5 Arrays

```hamon
qatar adad marks[3] = {80, 90, 70};
likho(marks[0]);
```

Arrays use a fixed size and zero-based indexing. Constant out-of-bounds indices are checked by semantic analysis.

### 5.6 Conditions and loops

```hamon
agar (marks[0] >= 50) {
    likho("Pass");
} warna {
    likho("Fail");
}

dohrao (adad i = 0; i < 3; i++) {
    likho(marks[i]);
}
```

`jabtak (condition) { ... }` is a while loop. `karo { ... } jabtak (condition);` is a do-while loop.

### 5.7 Functions

```hamon
kaam adad add(adad a, adad b) {
    wapas a + b;
}

adad result = add(10, 20);
likho(result);
```

Functions must be declared before they are called. The semantic phase checks parameter count/types and return behavior.

### 5.8 Input and output

```hamon
jumla name;
pucho(name);
likho("Hello", name);
```

`pucho` reads input during VM execution. When running interactively, type the requested input when the prompt appears.

## 6. Source Code Map

| File | Simple explanation |
|---|---|
| `src/hamon.l` | Scanner rules: reads characters and produces tokens |
| `src/tokens.h` | Token IDs shared between scanner and parser |
| `src/tokens.c` | Converts token IDs into readable names for token output |
| `src/lexer_main.c` | Small standalone program to print tokens |
| `src/hamon.y` | Bison grammar; checks syntax and builds AST nodes |
| `src/ast.h`, `src/ast.c` | AST node definitions, constructors and printing |
| `src/symtab.h`, `src/symtab.c` | Stores variable/function names, types and scopes |
| `src/semantic.h`, `src/semantic.c` | Checks declarations, types, arrays, functions and control statements |
| `src/tac.h`, `src/tac.c` | Converts AST into three-address code |
| `src/opt.h`, `src/opt.c` | Safe constant folding, basic-block and CFG analysis |
| `src/codegen.h`, `src/codegen.c` | Converts TAC into target instructions and assigns storage |
| `src/vm.h`, `src/vm.c` | Executes target instructions and handles runtime errors |
| `src/main.c` | Main command-line driver; controls compiler stages |
| `Makefile` | Build and test commands |
| `HAMON_SPEC.md` | Formal language specification and grammar summary |
| `docs/` | Course reference notes: FIRST/FOLLOW, LL(1), LR tables, DAG |
| `tests/` | Sample valid and invalid programs |

## 7. Compiler Phases - In Very Simple Words

1. **Lexical analysis:** breaks the source into tokens. Main file: `src/hamon.l`.
2. **Syntax analysis:** checks token order and creates the AST. Main file: `src/hamon.y`.
3. **Semantic analysis:** checks whether names/types/functions/arrays are used correctly. Main files: `src/semantic.c`, `src/symtab.c`.
4. **Intermediate code:** converts AST operations into simple TAC instructions. Main file: `src/tac.c`.
5. **Optimization:** simplifies safe constant expressions and displays basic blocks/CFG. Main file: `src/opt.c`.
6. **Target code generation:** creates register/memory-based instructions. Main file: `src/codegen.c`.
7. **Execution:** VM runs the target instructions. Main file: `src/vm.c`.

**Honesty about parser/optimizer features:** the actual parser is generated by Bison from `src/hamon.y`; course notes cover FIRST/FOLLOW, LL(1), LR-family tables and DAGs for study. The optimizer currently enables safe constant folding. Constant propagation, copy propagation, common subexpression elimination, dead-code elimination and loop-invariant code motion are present as disabled stubs and must not be described as active optimizations.

## 8. Command Reference

The compiler accepts a source file followed by any combination of these switches:

| Switch | What it displays / does |
|---|---|
| *(no switch)* | Parse and run semantic analysis |
| `--ast` | Print the abstract syntax tree |
| `--symtab` | Print symbol-table information |
| `--tac` | Print three-address code |
| `--opt` | Show TAC before/after optimization, optimization counts, basic blocks and CFG |
| `--asm` | Print target instructions and estimated cost |
| `--run` | Execute the program in the virtual machine |

Examples:

```bash
# AST and symbol table
./hamon tests/hello.hm --ast --symtab

# TAC and optimization details
./hamon tests/opt_demo.hm --tac --opt

# Target instruction listing
./hamon tests/hello.hm --asm

# Execute
./hamon tests/hello.hm --run

# Show everything available in one run
./hamon tests/hello.hm --ast --symtab --tac --opt --asm --run
```

### Run with input

```bash
printf '100\n' | ./hamon tests/all_features.hm --run
```

In PowerShell, use the executable form and provide input interactively if piping behaves differently:

```powershell
.\hamon.exe tests\all_features.hm --run
```

## 9. Tests and Reproducible Commands

| Test file | What it demonstrates | Command |
|---|---|---|
| `hello.hm` | Print, variable, multiple print arguments | `./hamon tests/hello.hm --run` |
| `loops.hm` | For, while, do-while, continue and break | `./hamon tests/loops.hm --run` |
| `functions.hm` | Function declaration/call and return handling | `./hamon tests/functions.hm --run` |
| `arrays.hm` | Array initialization, indexing and loop use | `./hamon tests/arrays.hm --run` |
| `switch.hm` | Case matching and switch exit | `./hamon tests/switch.hm --run` |
| `all_features.hm` | Integrated language-feature test; supplies input to pucho | `printf '100\n' | ./hamon tests/all_features.hm --run` |
| `opt_demo.hm` | Constant folding, block/CFG output and execution | `./hamon tests/opt_demo.hm --opt --run` |
| `bad_syntax.hm` | Expected syntax rejection | `./hamon tests/bad_syntax.hm` |
| `sem_errors.hm` | Expected semantic rejection | `./hamon tests/sem_errors.hm` |
| `tokens.hm` | Token dump and deliberate lexical errors | `./hamon-lexer tests/tokens.hm` |
| `runtime_error.hm` | Division-by-zero runtime error | Create the file as shown below, then run it |

Create the runtime-error test file:

```bash
cat > tests/runtime_error.hm <<'EOF'
aaghaz Hamon
adad a = 10;
adad b = 0;
adad result = a / b;
likho(result);
anjaam
EOF
```

Run it:

```bash
./hamon tests/runtime_error.hm --run
```

Expected diagnostic:

```text
[Hamon Runtime Error] Division by zero.
Execution: FAILED
Program execution failed.
```

The `bad_syntax.hm`, `sem_errors.hm`, `tokens.hm`, and `runtime_error.hm` cases are negative tests: an error is the expected result.

## 10. Makefile Test Targets

```bash
make test       # lexer and parser-oriented tests
make run-test   # runs the project execution test script
bash run_tests.sh
```

`make clean` removes generated binaries and generated Flex/Bison source files. Run `make` again to rebuild.

## 11. Known Limitations and Future Work

- Only safe constant folding is currently active in the optimizer.
- Constant propagation, copy propagation, common-subexpression elimination, dead-code elimination and loop-invariant code motion remain disabled until sufficient control-flow and alias information is available.
- The target instruction format is interpreted by Hamon's VM; it is not native machine code for a physical processor.
- The lexer does not define general C-style escape processing for strings/characters.
- Constant array bounds are checked semantically; dynamic index safety depends on runtime behavior.
- More exhaustive automated regression tests, memory-safety checks and broader edge-case coverage are useful future improvements.

## 12. Quick Cheat Sheet

```bash
make
make hamon-lexer
./hamon tests/hello.hm --run
./hamon tests/hello.hm --ast --symtab
./hamon tests/hello.hm --tac
./hamon tests/opt_demo.hm --opt
./hamon tests/hello.hm --asm
./hamon tests/opt_demo.hm --opt --run
./hamon-lexer tests/tokens.hm
./hamon tests/bad_syntax.hm
./hamon tests/sem_errors.hm
make test
make run-test
make clean
```

## 13. Project Layout

```text
Hamon/
├── README.md
├── HAMON_SPEC.md
├── Makefile
├── run_tests.sh
├── OPENCODE_PROMPTS.md
├── docs/
│   ├── README.md
│   ├── first_follow.md
│   ├── ll1.md
│   ├── lr_tables.md
│   └── dag.md
├── src/
│   ├── hamon.l
│   ├── hamon.y
│   ├── tokens.c / tokens.h
│   ├── ast.c / ast.h
│   ├── symtab.c / symtab.h
│   ├── semantic.c / semantic.h
│   ├── tac.c / tac.h
│   ├── opt.c / opt.h
│   ├── codegen.c / codegen.h
│   ├── vm.c / vm.h
│   ├── lexer_main.c
│   └── main.c
└── tests/
    ├── hello.hm
    ├── loops.hm
    ├── functions.hm
    ├── arrays.hm
    ├── switch.hm
    ├── all_features.hm
    ├── opt_demo.hm
    ├── bad_syntax.hm
    ├── sem_errors.hm
    └── tokens.hm
```

---

**Hamon Compiler | Compiler Construction Project**
