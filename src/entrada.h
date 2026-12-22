#ifndef ENTRADA_H
#define ENTRADA_H

/* Line-based input parsing (pure functions, unit tested). */

/* Parses exactly two integers from a line such as "1 2\n".
   Returns 1 on success; 0 for anything else ("a b", "1", "1 2 3", "1x 2"). */
int interpretar_jogada(const char *linha_texto, int *linha, int *coluna);

/* Parses exactly one integer from a line. Returns 1 on success. */
int interpretar_inteiro(const char *linha_texto, int *valor);

#endif
