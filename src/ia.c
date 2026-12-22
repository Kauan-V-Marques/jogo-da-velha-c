#include "ia.h"

#include <limits.h>

#define PONTOS_VITORIA 10

/* Not part of the game state: only a counter for diagnostics/tests. */
static unsigned long nos_visitados = 0;

void rng_semear(Rng *rng, unsigned long semente){
    /* xorshift must never hold 0; fold the seed into 32 bits */
    rng->estado = (semente ^ 0x9E3779B9UL) & 0xFFFFFFFFUL;
    if(rng->estado == 0)
        rng->estado = 0x6D2B79F5UL;
}

static unsigned long rng_proximo(Rng *rng){
    unsigned long x = rng->estado;
    x ^= (x << 13) & 0xFFFFFFFFUL;
    x ^= x >> 17;
    x ^= (x << 5) & 0xFFFFFFFFUL;
    rng->estado = x & 0xFFFFFFFFUL;
    return rng->estado;
}

int rng_intervalo(Rng *rng, int limite){
    return (int)(rng_proximo(rng) % (unsigned long)limite);
}

static char adversario(char simbolo){
    return simbolo == SIMBOLO_J1 ? SIMBOLO_J2 : SIMBOLO_J1;
}

/* Negamax with alpha-beta: value of the position for `vez`, who moves now. */
static int negamax(Tabuleiro *t, char vez, int profundidade, int alfa, int beta){
    int i, melhor = INT_MIN;

    nos_visitados++;
    /* the previous move was the opponent's: only they can have just won */
    if(tabuleiro_vitoria(t, adversario(vez)) != VITORIA_NENHUMA)
        return -(PONTOS_VITORIA - profundidade);
    if(tabuleiro_cheio(t))
        return 0;

    for(i = 0; i < TAM * TAM; i++){
        int l = i / TAM, c = i % TAM, valor;
        if(t->casas[l][c] != VAZIO)
            continue;
        t->casas[l][c] = vez;
        t->jogadas++;
        valor = -negamax(t, adversario(vez), profundidade + 1, -beta, -alfa);
        t->casas[l][c] = VAZIO;
        t->jogadas--;

        if(valor > melhor)
            melhor = valor;
        if(valor > alfa)
            alfa = valor;
        if(alfa >= beta)
            break; /* the opponent will never allow this line */
    }
    return melhor;
}

int ia_valor(const Tabuleiro *t, char simbolo, char vez){
    Tabuleiro copia = *t;
    int v = negamax(&copia, vez, 0, -PONTOS_VITORIA - 1, PONTOS_VITORIA + 1);
    return vez == simbolo ? v : -v;
}

int ia_jogadas_otimas(const Tabuleiro *t, char simbolo, int jogadas[TAM * TAM]){
    Tabuleiro copia = *t;
    int valores[TAM * TAM];
    int i, n = 0, melhor = INT_MIN;

    nos_visitados = 0;
    if(tabuleiro_vencedor(t) != VAZIO || tabuleiro_cheio(t))
        return 0;

    /* Full window per root move: pruning inside the subtrees still applies,
       but every root value is exact so ties are reported correctly. */
    for(i = 0; i < TAM * TAM; i++){
        int l = i / TAM, c = i % TAM;
        valores[i] = INT_MIN;
        if(copia.casas[l][c] != VAZIO)
            continue;
        copia.casas[l][c] = simbolo;
        copia.jogadas++;
        valores[i] = -negamax(&copia, adversario(simbolo), 1,
                              -PONTOS_VITORIA - 1, PONTOS_VITORIA + 1);
        copia.casas[l][c] = VAZIO;
        copia.jogadas--;
        if(valores[i] > melhor)
            melhor = valores[i];
    }
    for(i = 0; i < TAM * TAM; i++)
        if(valores[i] != INT_MIN && valores[i] == melhor)
            jogadas[n++] = i;
    return n;
}

/* Index of a cell that completes a line for `simbolo`, or -1. */
static int jogada_que_vence(const Tabuleiro *t, char simbolo){
    Tabuleiro copia = *t;
    int i;
    for(i = 0; i < TAM * TAM; i++){
        int l = i / TAM, c = i % TAM, vence;
        if(copia.casas[l][c] != VAZIO)
            continue;
        copia.casas[l][c] = simbolo;
        vence = tabuleiro_vitoria(&copia, simbolo) != VITORIA_NENHUMA;
        copia.casas[l][c] = VAZIO;
        if(vence)
            return i;
    }
    return -1;
}

static int jogada_aleatoria(const Tabuleiro *t, Rng *rng){
    int livres[TAM * TAM] = {0}, n = 0, i;
    for(i = 0; i < TAM * TAM; i++)
        if(t->casas[i / TAM][i % TAM] == VAZIO)
            livres[n++] = i;
    return n == 0 ? -1 : livres[rng_intervalo(rng, n)];
}

int ia_escolher_jogada(const Tabuleiro *t, char simbolo, NivelIA nivel, Rng *rng,
                       int *linha, int *coluna){
    int escolha = -1;

    if(tabuleiro_vencedor(t) != VAZIO || tabuleiro_cheio(t))
        return 0;

    switch(nivel){
        case IA_DIFICIL: {
            int otimas[TAM * TAM];
            int n = ia_jogadas_otimas(t, simbolo, otimas);
            /* random tie-break keeps perfect play from being predictable */
            escolha = otimas[rng_intervalo(rng, n)];
            break;
        }
        case IA_MEDIO:
            escolha = jogada_que_vence(t, simbolo);
            if(escolha < 0)
                escolha = jogada_que_vence(t, adversario(simbolo));
            if(escolha < 0)
                escolha = jogada_aleatoria(t, rng);
            break;
        case IA_FACIL:
        default:
            escolha = jogada_aleatoria(t, rng);
            break;
    }

    *linha = escolha / TAM;
    *coluna = escolha % TAM;
    return 1;
}

unsigned long ia_nos_visitados(void){
    return nos_visitados;
}
