# OpenCode prompts for Hamon (paste one at a time, in order)

Before each step: read the output, run it, and make sure you can explain every file. Commit to git after each phase.

## 0. Master context (paste first, once)
```
I am building a compiler for my own language "Hamon" for a university Compiler Construction project.
Read HAMON_SPEC.md in this folder carefully: it is the single source of truth for keywords, tokens, grammar and semantics.
Rules:
- Use C with Flex and Bison only. Build with a Makefile. Target: Ubuntu on WSL.
- Keep code simple and short, the kind a student can explain in a viva. No clever tricks.
- Put short comments in simple English above every function and every grammar rule.
- Do not invent new language features; if the spec is unclear, ask me.
- Work in phases. After each phase, tell me how to build, run, and test it, and explain what each file does in 5 lines.
Start by creating the folder structure: src/, tests/, docs/, Makefile. Do nothing else yet.
```

## 1. Lexer
```
Phase 2: write src/hamon.l (Flex) for every token in section 3 of HAMON_SPEC.md.
- Keywords must be reserved tokens, identifiers must not match them.
- Forbidden words mohabbat, mhbt, ishq (case-insensitive) must print the error from the spec with the line number and count as lexical errors.
- Support ~ and ~~ ... ~~ comments, track line numbers.
- Make a small test driver mode that prints every token as: LINE  TOKEN_NAME  LEXEME.
Create tests/tokens.hm and show the token output.
```

## 2. Parser
```
Phase 3: write src/hamon.y (Bison) implementing the grammar in section 4 and the precedence/associativity in section 5 of HAMON_SPEC.md.
- Resolve the dangling else exactly as the spec says (%nonassoc).
- Parser must report syntax errors with line numbers and try to continue (use the error token on statements).
- For now just print "Parsing successful" or the errors.
Test with tests/hello.hm, tests/loops.hm, tests/switch.hm, tests/functions.hm, tests/arrays.hm and a bad file tests/bad_syntax.hm.
```

## 3. AST
```
Phase 4a: add an AST. Create src/ast.h and src/ast.c with node types for expressions, statements, declarations and functions.
Change the Bison actions so the parser builds the AST. Add a function that prints the AST as an indented tree.
Keep it simple: one struct with a node type, up to 3 children, and a value field.
```

## 4. Semantic analysis
```
Phase 4b: create src/symtab.c/h and src/semantic.c/h.
- Symbol table with scopes (stack of tables): name, type, kind (variable/array/function), scope level.
- Walk the AST and check: undeclared variable, redeclared variable in same scope, type mismatch in assignment/operators, adad->ashariya conversion, function call argument count and types, return type, ruko/agla outside loops, array index must be adad.
- Print errors as: [Semantic Error] Line N: message.
- Add a command line flag --symtab that prints the symbol table.
Test with tests/sem_errors.hm containing every error type.
```

## 5. TAC
```
Phase 5: create src/tac.c/h that walks the checked AST and generates Three-Address Code (temps t1,t2..., labels L1,L2...).
Cover: declarations, arithmetic, **, string concat, if/else, nested if, switch/case/default, dohrao, jabtak, karo-jabtak, ruko/agla, functions (param, call, return), array load/store, likho, pucho, kohli.
Add flag --tac to print the code. Show the TAC for tests/all_features.hm.
```

## 6. Optimizer
```
Phase 6: create src/opt.c/h working on the TAC list.
Implement: basic block identification, control-flow graph (print it), constant folding, constant propagation, copy propagation, common subexpression elimination, dead code elimination, and simple loop-invariant code motion.
Flag --opt prints the TAC before and after, plus a count of removed instructions per technique.
Keep each technique in its own small function.
```

## 7. Target code + simulator
```
Phase 7: create src/codegen.c/h.
- Design a small target instruction set (LOAD, STORE, ADD, SUB, MUL, DIV, MOD, CMP, JMP, JZ, JNZ, CALL, RET, PRINT, READ, HALT) with a cost per instruction.
- Simple register allocation with 6 registers (R0..R5), spilling to memory when full.
- Translate optimized TAC to this instruction set. Flag --asm prints it with total cost.
- Also write src/vm.c: a tiny virtual machine that runs the target code so Hamon programs actually execute and print output.
Make "./hamon file.hm --run" do the whole pipeline.
```

## 8. Final polish
```
Write tests/all_features.hm that uses every feature, a run_tests.sh that runs all tests, and a README.md with build instructions, the pipeline diagram, and a section "AI tools used: OpenCode with Gemini for scaffolding and debugging; all design decisions made by the group."
```
