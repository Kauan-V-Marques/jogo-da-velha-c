#ifndef TELA_H
#define TELA_H

/* Terminal rendering. Writes to any FILE* so it can be tested with tmpfile(). */

#include <stdio.h>

#include "placar.h"
#include "tabuleiro.h"

/* Draws the board with row/column indices. With `cor`, symbols get ANSI
   colors and the winning line (if any) is highlighted. */
void tela_desenhar_tabuleiro(FILE *saida, const Tabuleiro *t, int cor);

/* One-line scoreboard, e.g. "Placar: Jogador 1 (O) 2 x 1 Jogador 2 (X) | empates: 0". */
void tela_desenhar_placar(FILE *saida, const Placar *p, const char *nome_j1, const char *nome_j2);

#endif
