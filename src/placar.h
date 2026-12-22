#ifndef PLACAR_H
#define PLACAR_H

/* Scoreboard kept across "play again" rounds. */

typedef struct {
    int vitorias[2];   /* index 0 = player 1, 1 = player 2 */
    int empates;
    int partidas;
    int sequencia;     /* current streak length of `lider_sequencia` */
    int lider_sequencia; /* 1 or 2 for a win streak, 0 for draws */
} Placar;

void placar_iniciar(Placar *p);

/* Records a finished match: vencedor = 1 or 2, or 0 for a draw.
   Any other value is ignored and returns 0; returns 1 on success. */
int placar_registrar(Placar *p, int vencedor);

/* 1 or 2 when that player has more wins, 0 when tied. */
int placar_lider(const Placar *p);

#endif
