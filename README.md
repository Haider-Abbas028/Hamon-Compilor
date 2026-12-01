# Hamon Compiler

Hamon is a small compiler project for a programming language that uses Urdu/Roman-Urdu keywords. It is implemented in C with Flex and Bison and demonstrates the main stages of a compiler: lexical analysis, parsing, semantic analysis, intermediate-code generation, optimization, target-code generation, and execution in a virtual machine.


## Overview

The compiler processes a `.hm` source file through the following pipeline:


1. **Lexical analysis (Flex):** recognizes keywords, identifiers, literals, operators, punctuation, comments, and reports lexical errors with line information.
2. **Syntax analysis (Bison):** checks the program against the grammar and builds an abstract syntax tree (AST).
3. **Semantic analysis:** checks declarations, types, scopes, array usage, function calls, return statements, and loop/switch control statements.
4. **Three-address code (TAC):** converts the AST into a flat intermediate instruction list using temporary values and labels.
5. **Optimization:** performs safe optimization on the intermediate representation. The currently enabled optimization behavior is described by the program's `--opt` output; optimization passes that are not implemented or enabled should not be assumed to run.
6. **Code generation:** translates intermediate instructions into the project's target instruction representation, using registers and memory slots.
7. **Virtual machine:** executes the generated instructions and displays program output.


## Requirements

On Ubuntu or WSL, install the build tools:


```bash
sudo apt update
sudo apt install -y build-essential flex bison make
```


## Build

From the project root, run:


```bash
make
```

The build creates the `hamon` compiler executable and the `hamon-lexer` token-dump utility (depending on the Makefile targets).


## Usage

```bash
./hamon <source-file.hm> [options]
```

Available options:

| Option | Description |
|---|---|
| *(no option)* | Parse the source and run semantic analysis. |
| `--ast` | Print the abstract syntax tree. |
| `--symtab` | Display the symbol table. |
| `--tac` | Print three-address code. |
| `--opt` | Show intermediate code and optimization information. |
| `--asm` | Print generated target instructions and their cost. |
| `--run` | Execute the compiled program in the virtual machine. |

Options can be combined. For example:

```bash
./hamon tests/functions.hm --ast --symtab --tac
```

To run a program that reads input, pipe the input to the compiler's run mode:

```bash
printf '42\n' | ./hamon tests/all_features.hm --run
```

To inspect tokens separately:

```bash
./hamon-lexer tests/tokens.hm
```


## A first program

Save this as `hello.hm`:


```hamon
aaghaz Hamon
likho("Hello from Hamon!");
adad count = 5;
likho("count =", count);
anjaam
```

Then run:


```bash
./hamon hello.hm --run
```


## Language quick reference

### Keywords

| Keyword | Meaning |
|---|---|
| `aaghaz`, `anjaam` | Start and end of a program |
| `adad`, `ashariya`, `harf`, `jumla`, `faisla`, `khali` | Integer, floating-point, character, string, Boolean, and void types |
| `agar`, `warna` | If and else |
| `chunao`, `surat`, `baqi` | Switch, case, and default |
| `dohrao`, `jabtak`, `karo` | For, while, and do-while loops |
| `ruko`, `agla` | Break and continue |
| `kaam`, `wapas` | Function declaration and return |
| `qatar` | Array declaration |
| `likho`, `pucho` | Print and input |
| `haan`, `naa`, `aur`, `ya`, `na` | True, false, logical AND, logical OR, and logical NOT |
| `kohli` | Prints the project's special Virat Kohli message |

### Operators

The grammar defines arithmetic, comparison, logical, assignment, increment/decrement, and array-indexing operators. Precedence is encoded in the parser grammar.


## Project layout

```text
Hamon/
├── README.md             # Project overview and usage guide
├── HAMON_SPEC.md        # Language specification
├── OPENCODE_PROMPTS.md  # Development phase reference
├── Makefile            # Build targets
├── run_tests.sh        # Test runner script
├── docs/               # Compiler-design notes and reference material
├── src/                # Compiler and VM implementation
└── tests/               # Example programs and test inputs
```

Important source files:


| File | Responsibility |
|---|---|
| `src/hamon.l` | Flex lexer rules |
| `src/hamon.y` | Bison grammar and AST construction |
| `src/ast.c`, `src/ast.h` | AST representation and printing |
| `src/symtab.c`, `src/symtab.h` | Scoped symbol table |
| `src/semantic.c`, `src/semantic.h` | Type and semantic checks |
| `src/tac.c`, `src/tac.h` | Three-address-code generation |
| `src/opt.c`, `src/opt.h` | Intermediate-code optimization and analysis |
| `src/codegen.c`, `src/codegen.h` | Target instruction generation |
| `src/vm.c`, `src/vm.h` | Virtual-machine execution |
| `src/main.c` | Compiler command-line driver |
| `src/lexer_main.c` | Standalone lexer driver |


## Testing

Build and run the project's tests with:


```bash
make test
make run-test
# or run the test script directly
./run_tests.sh
```

The test suite contains positive examples and inputs expected to produce lexical, syntax, or semantic errors. It also exercises compiler output and execution paths. Run the tests after making source changes to confirm the current state of the compiler.


## Documentation

The `docs/` directory contains compiler-design reference notes, including:

- FIRST and FOLLOW sets
- LL(1) parsing and predictive parsing tables
- LR/LALR parsing tables and parser states
- DAGs, common subexpressions, and optimization concepts

These notes supplement the implementation. They are not a substitute for the language specification in `HAMON_SPEC.md` or the behavior of the compiler source code.
