# Hamon

A small compiler for an Urdu-keyword programming language, written in C with
Flex (lexer) and Bison (parser). It runs on Ubuntu/WSL.

## Build and test

```bash
sudo apt install -y build-essential flex bison make
make                 # build ./hamon and ./hamon-lexer
make test            # lexer dump + parser/semantic tests
./run_tests.sh       # all tests, including --asm and --run
make clean
```

## Pipeline

```
source .hm
    |
    v
Flex lexer  --->  tokens + line numbers + forbidden-word check
    |
    v
Bison parser ---> AST (indented tree via --ast)
    |
    v
Semantic check --> scoped symbol table (--symtab)
    |
    v
TAC generator ---> temps t1.., labels L1.. (--tac)
    |
    v
Optimizer -------> folding, propagation, CSE, dead code, loop invariant (--opt)
    |
    v
Code generator ---> 6 registers R0..R5, memory slots, cost per instruction (--asm)
    |
    v
Virtual machine --> executes the instructions (--run)
```

## Usage

```bash
./hamon tests/hello.hm
./hamon tests/hello.hm --ast
./hamon tests/functions.hm --symtab
./hamon tests/all_features.hm --tac
./hamon tests/opt_demo.hm --opt
./hamon tests/opt_demo.hm --asm
printf '42\n' | ./hamon tests/all_features.hm --run
./hamon-lexer tests/tokens.hm
```

Flags can be combined, for example `./hamon tests/hello.hm --ast --symtab --tac`.

## Language at a glance

| Keyword | Meaning |
|---|---|
| `aaghaz` / `anjaam` | program start / end |
| `adad`, `ashariya`, `harf`, `jumla`, `faisla`, `khali` | int, float, char, string, bool, void |
| `agar` / `warna` | if / else |
| `chunao`, `surat`, `baqi` | switch, case, default |
| `dohrao`, `jabtak`, `karo` | for, while, do |
| `ruko`, `agla` | break, continue |
| `kaam`, `wapas` | function, return |
| `qatar` | array |
| `likho`, `pucho` | print, read |
| `haan`, `naa`, `aur`, `ya`, `na` | true, false, and, or, not |
| `kohli` | easter egg |
| `~ text ~`, `~~ text ~~` | single-line and multi-line comments |

Forbidden words (`mohabbat`, `mhbt`, `ishq`, any case) are rejected inside
identifiers, strings, chars and comments.

## Source layout

```
src/hamon.l      Flex rules, comments, forbidden words, line numbers
src/hamon.y      Bison grammar, precedence, error recovery, AST actions
src/tokens.*     shared token numbers and printable names
src/ast.*        AST nodes and indented tree printer
src/symtab.*     scoped symbol table
src/semantic.*   type/scope/call/return checks
src/tac.*        three-address code with temps, labels and control flow
src/opt.*        basic blocks, CFG and six optimization passes
src/codegen.*    target instructions, 6 registers with spilling, costs
src/vm.*         simulator that executes the target code
src/main.c       command-line driver
tests/           .hm programs, including expected-error cases
```

## AI tools used: OpenCode with Gemini for scaffolding and debugging; all design decisions made by the group.
