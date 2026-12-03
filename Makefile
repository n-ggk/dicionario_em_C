CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -pedantic -O2 -Iinclude
LDFLAGS :=

FONTES  := src/texto.c src/lista.c src/hash.c src/trie.c src/csv.c \
           src/dicionario.c src/menu.c
OBJETOS := $(FONTES:.c=.o)
CABECALHOS := $(wildcard include/*.h)
ALVO    := dicionario

.PHONY: all run test memcheck clean

all: $(ALVO)

$(ALVO): $(OBJETOS) src/main.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c $(CABECALHOS)
	$(CC) $(CFLAGS) -c -o $@ $<

run: all
	./$(ALVO)

test: $(OBJETOS) tests/test.o
	$(CC) $(CFLAGS) -o testes $^ $(LDFLAGS)
	./testes

# Mesmos testes com AddressSanitizer e UndefinedBehaviorSanitizer.
memcheck: $(OBJETOS) tests/test.o
	$(CC) $(CFLAGS) -g -fsanitize=address,undefined -o testes_asan $^
	./testes_asan

clean:
	rm -f $(OBJETOS) src/main.o tests/test.o $(ALVO) testes testes_asan
