#ifndef VERIFICA_H
#define VERIFICA_H

/* Tiny assertion helpers shared by the unit test programs (no framework). */
#include <stdio.h>

static int falhas = 0;
static int verificacoes = 0;

#define CHECK(cond) do { \
    verificacoes++; \
    if(!(cond)){ \
        falhas++; \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    } \
} while(0)

static int resumo(const char *suite){
    if(falhas){
        fprintf(stderr, "%s: %d of %d checks failed\n", suite, falhas, verificacoes);
        return 1;
    }
    printf("%s: all %d checks passed\n", suite, verificacoes);
    return 0;
}

#endif
