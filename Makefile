CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -Werror -pedantic -Wshadow -Wconversion -O2
SAN     := -fsanitize=address,undefined -fno-omit-frame-pointer -g

BIN      := jogo_da_velha
LIB_SRC  := src/tabuleiro.c src/entrada.c src/ia.c src/placar.c src/historico.c src/opcoes.c src/tela.c
HEADERS  := $(LIB_SRC:.c=.h) tests/verifica.h
TESTS    := tests/test_tabuleiro tests/test_ia tests/test_recursos

FUZZ_TARGETS := entrada historico ia
FUZZ_TIME    ?= 30
FUZZ_CC      ?= clang

.PHONY: all run test unit e2e sanitize fuzz fuzz-regress coverage lint clean

all: $(BIN)

$(BIN): src/main.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC)

tests/test_%: tests/test_%.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(LIB_SRC)

run: $(BIN)
	./$(BIN)

unit: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

e2e: $(BIN)
	./tests/partidas.sh ./$(BIN)

test: unit e2e fuzz-regress

# Rebuild everything with AddressSanitizer + UBSan and run all tests.
sanitize: clean
	$(MAKE) test CFLAGS="$(CFLAGS) $(SAN)"

# Replays the committed fuzz corpus through each target with any compiler,
# so inputs that once found bugs keep being tested on every build.
fuzz-regress: $(addprefix fuzz/regress_,$(FUZZ_TARGETS))
	@for t in $(FUZZ_TARGETS); do ./fuzz/regress_$$t fuzz/corpus/$$t/* || exit 1; done

fuzz/regress_%: fuzz/fuzz_%.c fuzz/executar_corpus.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $< fuzz/executar_corpus.c $(LIB_SRC)

# Coverage-guided fuzzing with libFuzzer (needs clang): FUZZ_TIME seconds per target.
# New interesting inputs are written to fuzz/out/<target>; crashes to fuzz/crash-*.
fuzz:
	@for t in $(FUZZ_TARGETS); do \
	    mkdir -p fuzz/out/$$t && \
	    $(FUZZ_CC) -std=c99 -g -O1 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all \
	        -o fuzz/libfuzzer_$$t fuzz/fuzz_$$t.c $(LIB_SRC) && \
	    ./fuzz/libfuzzer_$$t -max_total_time=$(FUZZ_TIME) -max_len=512 \
	        -artifact_prefix=fuzz/crash-$$t- fuzz/out/$$t fuzz/corpus/$$t || exit 1; \
	done

# Line coverage of unit + end-to-end tests (gcc + gcov). Library objects are
# shared by every test binary so their counters add up; fails below COV_MIN %.
COV_DIR := build/cov
COV_MIN ?= 90
coverage: clean
	mkdir -p $(COV_DIR)
	@for f in $(LIB_SRC) src/main.c; do \
	    gcc -std=c99 -O0 --coverage -c $$f -o $(COV_DIR)/$$(basename $${f%.c}).o || exit 1; \
	done
	@for t in $(TESTS); do \
	    gcc -std=c99 -O0 --coverage -o $$t $$t.c $(addprefix $(COV_DIR)/,$(notdir $(LIB_SRC:.c=.o))) && ./$$t >/dev/null || exit 1; \
	done
	gcc --coverage -o $(BIN) $(COV_DIR)/*.o
	./tests/partidas.sh ./$(BIN) >/dev/null
	@gcov -n -o $(COV_DIR) $(LIB_SRC) src/main.c | awk -v min=$(COV_MIN) ' \
	    /^File / { f = $$2 } \
	    /^Lines executed/ && f != "" { split($$2, a, ":"); sub("%", "", a[2]); split($$0, b, " of "); \
	        printf "%-22s %6.2f%% of %s lines\n", f, a[2], b[2]; cov += a[2] * b[2]; tot += b[2]; f = "" } \
	    END { pct = cov / tot; printf "TOTAL                  %6.2f%%\n", pct; if (pct < min) { print "coverage below " min "%"; exit 1 } }'

# Static analysis.
lint:
	cppcheck --std=c99 --enable=warning,style,performance,portability --inline-suppr \
	    --suppress=missingIncludeSystem --error-exitcode=1 -q src tests fuzz

clean:
	rm -f $(BIN) $(BIN).exe $(TESTS) $(addsuffix .exe,$(TESTS)) fuzz/regress_* fuzz/libfuzzer_*
	rm -rf build *.gcov tests/*.gcda tests/*.gcno
