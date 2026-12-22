#ifndef OPCOES_H
#define OPCOES_H

/* Command-line options (pure parser, unit tested). */

#include <stddef.h>

#include "ia.h"

typedef enum {
    MODO_PVP = 0, /* two humans on the same terminal (default) */
    MODO_PVC,     /* human vs computer */
    MODO_CVC      /* computer vs computer (demo) */
} Modo;

typedef enum {
    COR_AUTO = -1, /* colors only when stdout is a terminal and NO_COLOR is unset */
    COR_NAO = 0,
    COR_SIM = 1
} ModoCor;

typedef struct {
    Modo modo;
    NivelIA nivel;
    int ia_comeca;          /* PvC: computer is player 1 and moves first */
    unsigned long semente;
    int semente_definida;
    ModoCor cor;
    const char *salvar;     /* path to save the last match, or NULL */
    const char *replay;     /* path of a match to replay, or NULL */
    int ajuda;
} Opcoes;

void opcoes_padrao(Opcoes *o);

/* Parses argv[1..argc-1]. Returns 1 on success; on error returns 0 and writes
   a message into `erro` (always NUL-terminated when tam_erro > 0). */
int opcoes_interpretar(int argc, char **argv, Opcoes *o, char *erro, size_t tam_erro);

/* Usage text printed by --ajuda. */
const char *opcoes_uso(void);

#endif
