#ifndef IA_H
#define IA_H

/* Computer opponent: minimax with alpha-beta pruning plus weaker levels.
   Pure logic (no I/O, no global state) so it can be tested exhaustively. */

#include "tabuleiro.h"

typedef enum {
    IA_FACIL = 0, /* random legal move */
    IA_MEDIO,     /* wins or blocks when it can, otherwise random */
    IA_DIFICIL    /* perfect play (minimax), never loses */
} NivelIA;

/* Small deterministic PRNG (xorshift32) so matches are reproducible with --semente. */
typedef struct {
    unsigned long estado;
} Rng;

void rng_semear(Rng *rng, unsigned long semente);

/* Returns a pseudo-random number in [0, limite). `limite` must be > 0. */
int rng_intervalo(Rng *rng, int limite);

/* Minimax value of the position for `simbolo`, assuming `vez` moves next and
   both sides play perfectly: > 0 win, 0 draw, < 0 loss. Faster wins (and
   slower losses) score higher in absolute value. */
int ia_valor(const Tabuleiro *t, char simbolo, char vez);

/* Writes the flat indices (linha * TAM + coluna) of every optimal move for
   `simbolo` into `jogadas` and returns how many there are (0 if game over). */
int ia_jogadas_otimas(const Tabuleiro *t, char simbolo, int jogadas[TAM * TAM]);

/* Picks a move for `simbolo` at the given level. Returns 1 and fills
   linha/coluna, or 0 when the game is already over. */
int ia_escolher_jogada(const Tabuleiro *t, char simbolo, NivelIA nivel, Rng *rng,
                       int *linha, int *coluna);

/* Number of positions visited by the last ia_jogadas_otimas() call
   (useful to show the effect of alpha-beta pruning in tests). */
unsigned long ia_nos_visitados(void);

#endif
