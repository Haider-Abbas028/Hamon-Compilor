# Hamon compiler build file.
CC      = gcc
FLEX    = flex
CFLAGS  = -Wall -Wextra -g

.PHONY: all lexer lexer-test clean

all: lexer-test

# Generate the scanner and build the token-dump driver.
hamon-lexer: src/hamon.l src/lexer_main.c src/tokens.c src/tokens.h
	$(FLEX) -o src/hamon.lex.c src/hamon.l
	$(CC) $(CFLAGS) -o hamon-lexer src/hamon.lex.c src/lexer_main.c src/tokens.c

lexer: hamon-lexer

lexer-test: hamon-lexer
	./hamon-lexer tests/tokens.hm

clean:
	rm -f hamon-lexer src/hamon.lex.c
