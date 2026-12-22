#ifndef HISTORICO_H
#define HISTORICO_H

/* Move history of one match plus a small text format to save and replay it.

   File format (one move per line, player 1 always moves first):

       # jogo-da-velha replay v1
       # any other line starting with '#' is a comment
       1 1
       0 0
       ...

   Loading validates every move by replaying it on a board, so a file can never
   describe an impossible match (occupied cell, moves after a win, > 9 moves). */

#include <stdio.h>

#include "tabuleiro.h"

#define HISTORICO_CABECALHO "# jogo-da-velha replay v1"

typedef struct {
    int casas[TAM * TAM]; /* flat index linha * TAM + coluna, in play order */
    int total;
} Historico;

typedef enum {
    HIST_OK = 0,
    HIST_SEM_CABECALHO, /* first non-empty line is not HISTORICO_CABECALHO */
    HIST_LINHA_INVALIDA, /* not exactly two integers */
    HIST_JOGADA_ILEGAL,  /* outside the board or on an occupied cell */
    HIST_APOS_FIM,       /* move after the match was already decided */
    HIST_VAZIO           /* header only, no moves */
} ResultadoHistorico;

void historico_iniciar(Historico *h);

/* Appends a move; returns 0 if the history is full or the cell is invalid. */
int historico_adicionar(Historico *h, int linha, int coluna);

/* Writes the history in the text format above. Returns 1 on success. */
int historico_salvar(const Historico *h, FILE *arquivo);

/* Parses a whole NUL-terminated text. On error returns the code and, when
   `linha_erro` is not NULL, the 1-based line where it happened. */
ResultadoHistorico historico_interpretar(Historico *h, const char *texto, int *linha_erro);

/* Rebuilds the board after the first `n` moves (n is clamped to total). */
void historico_reproduzir(const Historico *h, int n, Tabuleiro *t);

/* Human readable message for a result code (Portuguese, shown to players). */
const char *historico_mensagem(ResultadoHistorico r);

#endif
