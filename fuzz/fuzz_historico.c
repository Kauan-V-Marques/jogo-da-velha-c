/* libFuzzer target for the replay file parser (untrusted file contents).
   Every accepted history must describe a legal match: replaying it never
   fails, and saving + parsing it again yields the same moves. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/historico.h"

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho);

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho){
    static char texto[4096];
    Historico h, h2;
    Tabuleiro t;
    int linha = -1, i;
    char salvo[512];
    FILE *f;
    size_t n;

    if(tamanho >= sizeof texto)
        tamanho = sizeof texto - 1;
    memcpy(texto, dados, tamanho);
    texto[tamanho] = '\0';

    if(historico_interpretar(&h, texto, &linha) != HIST_OK){
        if(linha < 1)
            abort(); /* errors always point at a line */
        return 0;
    }
    if(h.total < 1 || h.total > TAM * TAM || linha != 0)
        abort();

    tabuleiro_iniciar(&t);
    for(i = 0; i < h.total; i++){
        if(tabuleiro_vencedor(&t) != VAZIO)
            abort(); /* moves after a win were accepted */
        if(tabuleiro_jogar(&t, h.casas[i] / TAM, h.casas[i] % TAM, simbolo_do_jogador(i % 2 + 1)) != JOGADA_OK)
            abort();
    }

    f = tmpfile();
    if(f == NULL)
        return 0;
    historico_salvar(&h, f);
    rewind(f);
    n = fread(salvo, 1, sizeof salvo - 1, f);
    salvo[n] = '\0';
    fclose(f);
    if(historico_interpretar(&h2, salvo, NULL) != HIST_OK || h2.total != h.total ||
       memcmp(h.casas, h2.casas, sizeof(int) * (size_t)h.total) != 0)
        abort();
    return 0;
}
