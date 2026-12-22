#include "entrada.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

/* Reads one int starting at *p, advancing *p. Rejects overflow and garbage glued to the number. */
static int ler_int(const char **p, int *valor){
    char *fim;
    long v;

    while(isspace((unsigned char)**p))
        (*p)++;
    if(**p == '\0')
        return 0;

    errno = 0;
    v = strtol(*p, &fim, 10);
    if(fim == *p || errno == ERANGE || v < INT_MIN || v > INT_MAX)
        return 0;
    if(*fim != '\0' && !isspace((unsigned char)*fim))
        return 0;

    *valor = (int)v;
    *p = fim;
    return 1;
}

static int so_espacos(const char *p){
    while(*p){
        if(!isspace((unsigned char)*p))
            return 0;
        p++;
    }
    return 1;
}

int interpretar_jogada(const char *texto, int *linha, int *coluna){
    const char *p = texto;
    int l, c;
    if(texto == NULL || !ler_int(&p, &l) || !ler_int(&p, &c) || !so_espacos(p))
        return 0;
    *linha = l;
    *coluna = c;
    return 1;
}

int interpretar_inteiro(const char *texto, int *valor){
    const char *p = texto;
    int v;
    if(texto == NULL || !ler_int(&p, &v) || !so_espacos(p))
        return 0;
    *valor = v;
    return 1;
}
