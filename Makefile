# Hamon compiler build file.
CC      = gcc
FLEX    = flex
BISON   = bison
CFLAGS  = -Wall -Wextra -g

.PHONY: all lexer lexer-test parser parse-test test run-test clean

all: hamon

# Phase 2: generate the scanner and build the token-dump driver.
hamon-lexer: src/hamon.l src/lexer_main.c src/tokens.c src/tokens.h
	$(FLEX) -o src/hamon.lex.c src/hamon.l
	$(CC) $(CFLAGS) -o $@ src/hamon.lex.c src/lexer_main.c src/tokens.c

lexer: hamon-lexer

lexer-test: hamon-lexer
	@echo "=== token dump (errors in tokens.hm are expected)"
	@./hamon-lexer tests/tokens.hm || true

# Phase 3: generate the parser tables and build the compiler driver.
src/hamon.tab.c src/hamon.tab.h: src/hamon.y
	$(BISON) -d -o src/hamon.tab.c src/hamon.y

hamon: src/hamon.tab.c src/hamon.tab.h src/hamon.l src/main.c src/ast.c src/ast.h src/symtab.c src/symtab.h src/semantic.c src/semantic.h src/tac.c src/tac.h src/opt.c src/opt.h src/codegen.c src/codegen.h src/vm.c src/vm.h src/tokens.c src/tokens.h
	$(FLEX) -o src/hamon.lex.c src/hamon.l
	$(CC) $(CFLAGS) -o $@ src/hamon.tab.c src/hamon.lex.c src/main.c src/ast.c src/symtab.c src/semantic.c src/tac.c src/opt.c src/codegen.c src/vm.c src/tokens.c

parser: hamon

parse-test: hamon
	@for f in tests/hello.hm tests/loops.hm tests/switch.hm tests/functions.hm tests/arrays.hm tests/all_features.hm; do echo "=== $$f"; ./hamon $$f || exit 1; done
	@echo "=== tests/bad_syntax.hm (errors expected)"
	@./hamon tests/bad_syntax.hm || true
	@echo "=== tests/sem_errors.hm (errors expected)"
	@./hamon tests/sem_errors.hm 2>&1 | tail -3 || true

test: lexer-test parse-test

run-test: hamon
	@bash run_tests.sh

clean:
	rm -f hamon hamon-lexer src/hamon.tab.c src/hamon.tab.h src/hamon.lex.c
