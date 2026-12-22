CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -Werror -pedantic -Wshadow -Wconversion -O2
SAN     := -fsanitize=address,undefined -fno-omit-frame-pointer -g

BIN     := jogo_da_velha
TESTBIN := tests/test_tabuleiro
LIB_SRC := src/tabuleiro.c src/entrada.c
HEADERS := src/tabuleiro.h src/entrada.h

.PHONY: all run test unit e2e sanitize clean

all: $(BIN)

$(BIN): src/main.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC)

$(TESTBIN): tests/test_tabuleiro.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_tabuleiro.c $(LIB_SRC)

run: $(BIN)
	./$(BIN)

unit: $(TESTBIN)
	./$(TESTBIN)

e2e: $(BIN)
	./tests/partidas.sh ./$(BIN)

test: unit e2e

# Rebuild everything with AddressSanitizer + UBSan and run all tests.
sanitize: clean
	$(MAKE) test CFLAGS="$(CFLAGS) $(SAN)"

clean:
	rm -f $(BIN) $(BIN).exe $(TESTBIN) $(TESTBIN).exe
