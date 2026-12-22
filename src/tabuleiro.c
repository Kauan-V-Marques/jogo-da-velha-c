#include "tabuleiro.h"

void tabuleiro_iniciar(Tabuleiro *t){
    int l, c;
    for(l = 0; l < TAM; l++)
        for(c = 0; c < TAM; c++)
            t->casas[l][c] = VAZIO;
    t->jogadas = 0;
}

ResultadoJogada tabuleiro_validar(const Tabuleiro *t, int linha, int coluna){
    if(linha < 0 || linha >= TAM || coluna < 0 || coluna >= TAM)
        return JOGADA_FORA;
    if(t->casas[linha][coluna] != VAZIO)
        return JOGADA_OCUPADA;
    return JOGADA_OK;
}

ResultadoJogada tabuleiro_jogar(Tabuleiro *t, int linha, int coluna, char simbolo){
    ResultadoJogada r = tabuleiro_validar(t, linha, coluna);
    if(r == JOGADA_OK){
        t->casas[linha][coluna] = simbolo;
        t->jogadas++;
    }
    return r;
}

TipoVitoria tabuleiro_vitoria(const Tabuleiro *t, char s){
    int i;
    if(s == VAZIO)
        return VITORIA_NENHUMA;
    for(i = 0; i < TAM; i++){
        if(t->casas[i][0] == s && t->casas[i][1] == s && t->casas[i][2] == s)
            return VITORIA_LINHA;
        if(t->casas[0][i] == s && t->casas[1][i] == s && t->casas[2][i] == s)
            return VITORIA_COLUNA;
    }
    if(t->casas[0][0] == s && t->casas[1][1] == s && t->casas[2][2] == s)
        return VITORIA_DIAG_PRINCIPAL;
    if(t->casas[0][2] == s && t->casas[1][1] == s && t->casas[2][0] == s)
        return VITORIA_DIAG_SECUNDARIA;
    return VITORIA_NENHUMA;
}

int tabuleiro_casas_vencedoras(const Tabuleiro *t, char s, int casas[TAM]){
    int i;
    switch(tabuleiro_vitoria(t, s)){
        case VITORIA_LINHA:
            for(i = 0; i < TAM; i++)
                if(t->casas[i][0] == s && t->casas[i][1] == s && t->casas[i][2] == s)
                    break;
            casas[0] = i * TAM; casas[1] = i * TAM + 1; casas[2] = i * TAM + 2;
            return 1;
        case VITORIA_COLUNA:
            for(i = 0; i < TAM; i++)
                if(t->casas[0][i] == s && t->casas[1][i] == s && t->casas[2][i] == s)
                    break;
            casas[0] = i; casas[1] = TAM + i; casas[2] = 2 * TAM + i;
            return 1;
        case VITORIA_DIAG_PRINCIPAL:
            casas[0] = 0; casas[1] = 4; casas[2] = 8;
            return 1;
        case VITORIA_DIAG_SECUNDARIA:
            casas[0] = 2; casas[1] = 4; casas[2] = 6;
            return 1;
        default:
            return 0;
    }
}

char tabuleiro_vencedor(const Tabuleiro *t){
    if(tabuleiro_vitoria(t, SIMBOLO_J1) != VITORIA_NENHUMA)
        return SIMBOLO_J1;
    if(tabuleiro_vitoria(t, SIMBOLO_J2) != VITORIA_NENHUMA)
        return SIMBOLO_J2;
    return VAZIO;
}

int tabuleiro_cheio(const Tabuleiro *t){
    return t->jogadas >= TAM * TAM;
}

char simbolo_do_jogador(int jogador){
    return jogador == 1 ? SIMBOLO_J1 : SIMBOLO_J2;
}
