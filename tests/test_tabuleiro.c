/* Unit tests for the board logic and input parsing.
   Minimal self-contained runner: no external framework needed. */
#include "verifica.h"

#include "../src/entrada.h"
#include "../src/tabuleiro.h"

/* Builds a board from 9 chars, row by row ('.' = empty). */
static Tabuleiro montar(const char *s){
    Tabuleiro t;
    int i;
    tabuleiro_iniciar(&t);
    for(i = 0; i < TAM * TAM; i++){
        if(s[i] != '.'){
            t.casas[i / TAM][i % TAM] = s[i];
            t.jogadas++;
        }
    }
    return t;
}

static void test_tabuleiro_iniciado_vazio(void){
    Tabuleiro t;
    int l, c;
    tabuleiro_iniciar(&t);
    for(l = 0; l < TAM; l++)
        for(c = 0; c < TAM; c++)
            CHECK(t.casas[l][c] == VAZIO);
    CHECK(t.jogadas == 0);
    CHECK(!tabuleiro_cheio(&t));
}

static void test_vitoria_por_cada_linha_e_coluna(void){
    const char *linhas[] = {"XXX......", "...XXX...", "......XXX"};
    const char *colunas[] = {"X..X..X..", ".X..X..X.", "..X..X..X"};
    int i;
    for(i = 0; i < 3; i++){
        Tabuleiro a = montar(linhas[i]);
        Tabuleiro b = montar(colunas[i]);
        CHECK(tabuleiro_vitoria(&a, 'X') == VITORIA_LINHA);
        CHECK(tabuleiro_vitoria(&b, 'X') == VITORIA_COLUNA);
        CHECK(tabuleiro_vitoria(&a, 'O') == VITORIA_NENHUMA);
    }
}

static void test_vitoria_nas_diagonais(void){
    Tabuleiro p = montar("O...O...O");
    Tabuleiro s = montar("..O.O.O..");
    CHECK(tabuleiro_vitoria(&p, 'O') == VITORIA_DIAG_PRINCIPAL);
    CHECK(tabuleiro_vitoria(&s, 'O') == VITORIA_DIAG_SECUNDARIA);
}

static void test_sem_vitoria(void){
    Tabuleiro vazio = montar(".........");
    Tabuleiro empate = montar("OXOOXXXOO");
    Tabuleiro misto = montar("XXO......");
    CHECK(tabuleiro_vitoria(&vazio, 'X') == VITORIA_NENHUMA);
    /* an empty row must never count as a win for the empty symbol */
    CHECK(tabuleiro_vitoria(&vazio, VAZIO) == VITORIA_NENHUMA);
    CHECK(tabuleiro_vitoria(&empate, 'X') == VITORIA_NENHUMA);
    CHECK(tabuleiro_vitoria(&empate, 'O') == VITORIA_NENHUMA);
    CHECK(tabuleiro_cheio(&empate));
    CHECK(tabuleiro_vitoria(&misto, 'X') == VITORIA_NENHUMA);
}

static void test_validacao_de_jogada(void){
    Tabuleiro t = montar("X........");
    CHECK(tabuleiro_validar(&t, 0, 0) == JOGADA_OCUPADA);
    CHECK(tabuleiro_validar(&t, 1, 1) == JOGADA_OK);
    CHECK(tabuleiro_validar(&t, -1, 0) == JOGADA_FORA);
    CHECK(tabuleiro_validar(&t, 0, 3) == JOGADA_FORA);
    CHECK(tabuleiro_validar(&t, 3, 3) == JOGADA_FORA);
}

static void test_jogar_altera_somente_jogada_valida(void){
    Tabuleiro t;
    tabuleiro_iniciar(&t);
    CHECK(tabuleiro_jogar(&t, 1, 2, 'O') == JOGADA_OK);
    CHECK(t.casas[1][2] == 'O');
    CHECK(t.jogadas == 1);
    CHECK(tabuleiro_jogar(&t, 1, 2, 'X') == JOGADA_OCUPADA);
    CHECK(t.casas[1][2] == 'O');
    CHECK(tabuleiro_jogar(&t, 5, 0, 'X') == JOGADA_FORA);
    CHECK(t.jogadas == 1);
}

static void test_simbolos_dos_jogadores(void){
    CHECK(simbolo_do_jogador(1) == SIMBOLO_J1);
    CHECK(simbolo_do_jogador(2) == SIMBOLO_J2);
    CHECK(SIMBOLO_J1 != SIMBOLO_J2);
}

static void test_casas_vencedoras(void){
    int casas[TAM] = {-1, -1, -1};
    Tabuleiro linha = montar("...XXX...");
    Tabuleiro coluna = montar("..O..O..O");
    Tabuleiro diag = montar("X...X...X");
    Tabuleiro anti = montar("..O.O.O..");
    Tabuleiro nada = montar("XO.......");

    CHECK(tabuleiro_casas_vencedoras(&linha, 'X', casas) && casas[0] == 3 && casas[1] == 4 && casas[2] == 5);
    CHECK(tabuleiro_casas_vencedoras(&coluna, 'O', casas) && casas[0] == 2 && casas[1] == 5 && casas[2] == 8);
    CHECK(tabuleiro_casas_vencedoras(&diag, 'X', casas) && casas[0] == 0 && casas[1] == 4 && casas[2] == 8);
    CHECK(tabuleiro_casas_vencedoras(&anti, 'O', casas) && casas[0] == 2 && casas[1] == 4 && casas[2] == 6);
    CHECK(!tabuleiro_casas_vencedoras(&nada, 'X', casas));
    CHECK(!tabuleiro_casas_vencedoras(&linha, 'O', casas));
}

static void test_vencedor(void){
    Tabuleiro o = montar("OOOXX....");
    Tabuleiro x = montar("XO.XO.X..");
    Tabuleiro nenhum = montar("OXOOXXXOO");
    CHECK(tabuleiro_vencedor(&o) == SIMBOLO_J1);
    CHECK(tabuleiro_vencedor(&x) == SIMBOLO_J2);
    CHECK(tabuleiro_vencedor(&nenhum) == VAZIO);
}

static void test_interpretar_jogada(void){
    int l = -9, c = -9;
    CHECK(interpretar_jogada("1 2\n", &l, &c) && l == 1 && c == 2);
    CHECK(interpretar_jogada("  0\t2  \n", &l, &c) && l == 0 && c == 2);
    CHECK(interpretar_jogada("-1 5", &l, &c) && l == -1 && c == 5);

    l = c = 7;
    CHECK(!interpretar_jogada("a b\n", &l, &c));
    CHECK(!interpretar_jogada("1\n", &l, &c));
    CHECK(!interpretar_jogada("1 2 3\n", &l, &c));
    CHECK(!interpretar_jogada("1x 2\n", &l, &c));
    CHECK(!interpretar_jogada("\n", &l, &c));
    CHECK(!interpretar_jogada("99999999999 1\n", &l, &c));
    CHECK(!interpretar_jogada(NULL, &l, &c));
    /* outputs are untouched on failure */
    CHECK(l == 7 && c == 7);
}

static void test_interpretar_inteiro(void){
    int v = 0;
    CHECK(interpretar_inteiro("1\n", &v) && v == 1);
    CHECK(interpretar_inteiro(" 2 ", &v) && v == 2);
    CHECK(!interpretar_inteiro("sim\n", &v));
    CHECK(!interpretar_inteiro("1 2\n", &v));
    CHECK(!interpretar_inteiro("", &v));
}

int main(void){
    test_tabuleiro_iniciado_vazio();
    test_vitoria_por_cada_linha_e_coluna();
    test_vitoria_nas_diagonais();
    test_sem_vitoria();
    test_validacao_de_jogada();
    test_jogar_altera_somente_jogada_valida();
    test_simbolos_dos_jogadores();
    test_casas_vencedoras();
    test_vencedor();
    test_interpretar_jogada();
    test_interpretar_inteiro();

    return resumo("test_tabuleiro");
}
