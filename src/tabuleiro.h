#ifndef TABULEIRO_H
#define TABULEIRO_H

/* Pure game logic: no I/O here, so everything can be unit tested. */

#define TAM 3
#define VAZIO ' '
#define SIMBOLO_J1 'O'
#define SIMBOLO_J2 'X'

typedef struct {
    char casas[TAM][TAM];
    int jogadas;
} Tabuleiro;

/* Result of trying to place a mark on the board. */
typedef enum {
    JOGADA_OK = 0,
    JOGADA_FORA,    /* row or column outside 0..2 */
    JOGADA_OCUPADA  /* cell already taken */
} ResultadoJogada;

/* How a player won (or VITORIA_NENHUMA). */
typedef enum {
    VITORIA_NENHUMA = 0,
    VITORIA_LINHA,
    VITORIA_COLUNA,
    VITORIA_DIAG_PRINCIPAL,
    VITORIA_DIAG_SECUNDARIA
} TipoVitoria;

void tabuleiro_iniciar(Tabuleiro *t);

/* Checks a move without changing the board. */
ResultadoJogada tabuleiro_validar(const Tabuleiro *t, int linha, int coluna);

/* Places `simbolo` if the move is valid; returns the validation result. */
ResultadoJogada tabuleiro_jogar(Tabuleiro *t, int linha, int coluna, char simbolo);

/* Returns how `simbolo` completed a line, column or diagonal, if it did. */
TipoVitoria tabuleiro_vitoria(const Tabuleiro *t, char simbolo);

/* Fills `casas` with the flat indices (linha * TAM + coluna) of the line
   `simbolo` completed and returns 1; returns 0 when there is no win. */
int tabuleiro_casas_vencedoras(const Tabuleiro *t, char simbolo, int casas[TAM]);

/* Symbol that has won (SIMBOLO_J1 / SIMBOLO_J2) or VAZIO. */
char tabuleiro_vencedor(const Tabuleiro *t);

/* 1 when all 9 cells are filled. */
int tabuleiro_cheio(const Tabuleiro *t);

/* Symbol used by player 1 or 2. */
char simbolo_do_jogador(int jogador);

#endif
