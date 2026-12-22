/* libFuzzer target for the line parsers used on every prompt.
   Properties checked besides "no crash / no UB" (ASan + UBSan):
   - outputs are untouched when parsing fails;
   - a successfully parsed move round-trips through printf. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/entrada.h"

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho);

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho){
    char texto[256];
    int l = 12345, c = 54321, v = 777, l2, c2;

    if(tamanho >= sizeof texto)
        tamanho = sizeof texto - 1;
    memcpy(texto, dados, tamanho);
    texto[tamanho] = '\0';

    if(interpretar_jogada(texto, &l, &c)){
        char eco[64];
        snprintf(eco, sizeof eco, "%d %d\n", l, c);
        if(!interpretar_jogada(eco, &l2, &c2) || l2 != l || c2 != c)
            abort();
    } else if(l != 12345 || c != 54321) {
        abort();
    }

    if(!interpretar_inteiro(texto, &v) && v != 777)
        abort();
    return 0;
}
