/* Property fuzzer for the computer opponent: the fuzzer input drives the
   opponent's moves (any byte sequence = any strategy, including weird ones)
   and the hard AI must never lose nor play an illegal move. */
#include <stdlib.h>

#include "../src/ia.h"

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho);

int LLVMFuzzerTestOneInput(const unsigned char *dados, size_t tamanho){
    Tabuleiro t;
    Rng rng;
    size_t i = 0;
    char ia, vez = SIMBOLO_J1;

    if(tamanho < 1)
        return 0;
    ia = (dados[0] & 1) ? SIMBOLO_J1 : SIMBOLO_J2;
    rng_semear(&rng, dados[0]);
    tabuleiro_iniciar(&t);

    for(i = 1; tabuleiro_vencedor(&t) == VAZIO && !tabuleiro_cheio(&t); ){
        int l, c;
        if(vez == ia){
            if(!ia_escolher_jogada(&t, ia, IA_DIFICIL, &rng, &l, &c) ||
               tabuleiro_jogar(&t, l, c, ia) != JOGADA_OK)
                abort();
        } else {
            /* opponent picks the n-th free cell, n taken from the input */
            int livres[TAM * TAM], n = 0, k;
            for(k = 0; k < TAM * TAM; k++)
                if(t.casas[k / TAM][k % TAM] == VAZIO)
                    livres[n++] = k;
            k = livres[(i < tamanho ? dados[i++] : 0) % n];
            tabuleiro_jogar(&t, k / TAM, k % TAM, vez);
        }
        vez = vez == SIMBOLO_J1 ? SIMBOLO_J2 : SIMBOLO_J1;
    }

    if(tabuleiro_vencedor(&t) != VAZIO && tabuleiro_vencedor(&t) != ia)
        abort(); /* the perfect player lost */
    return 0;
}
