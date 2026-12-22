/* Unit tests for the scoreboard, match history/replay format, command-line
   options and terminal rendering. */
#include <string.h>

#include "verifica.h"

#include "../src/historico.h"
#include "../src/opcoes.h"
#include "../src/placar.h"
#include "../src/tela.h"

/* ---------- scoreboard ---------- */

static void test_placar(void){
    Placar p;
    placar_iniciar(&p);
    CHECK(p.partidas == 0 && placar_lider(&p) == 0);

    CHECK(placar_registrar(&p, 1));
    CHECK(placar_registrar(&p, 1));
    CHECK(p.sequencia == 2 && p.lider_sequencia == 1);
    CHECK(placar_registrar(&p, 0));
    CHECK(p.sequencia == 1 && p.lider_sequencia == 0);
    CHECK(placar_registrar(&p, 2));
    CHECK(p.vitorias[0] == 2 && p.vitorias[1] == 1 && p.empates == 1 && p.partidas == 4);
    CHECK(placar_lider(&p) == 1);

    CHECK(!placar_registrar(&p, 3));
    CHECK(!placar_registrar(&p, -1));
    CHECK(p.partidas == 4);
}

/* ---------- history / replay ---------- */

static void test_historico_adicionar(void){
    Historico h;
    int i;
    historico_iniciar(&h);
    CHECK(historico_adicionar(&h, 1, 1));
    CHECK(!historico_adicionar(&h, 3, 0));
    CHECK(!historico_adicionar(&h, 0, -1));
    CHECK(h.total == 1 && h.casas[0] == 4);
    for(i = 0; i < 8; i++)
        CHECK(historico_adicionar(&h, 0, 0));
    CHECK(!historico_adicionar(&h, 0, 0)); /* full */
}

static void test_historico_ida_e_volta(void){
    Historico h, lido;
    Tabuleiro t;
    char texto[512];
    size_t n;
    int linha_erro = -1;
    FILE *f = tmpfile();

    CHECK(f != NULL);
    if(f == NULL)
        return;
    historico_iniciar(&h);
    historico_adicionar(&h, 0, 0);
    historico_adicionar(&h, 1, 1);
    historico_adicionar(&h, 0, 1);
    historico_adicionar(&h, 2, 2);
    historico_adicionar(&h, 0, 2);
    CHECK(historico_salvar(&h, f));
    rewind(f);
    n = fread(texto, 1, sizeof texto - 1, f);
    texto[n] = '\0';
    fclose(f);

    CHECK(strcmp(texto, HISTORICO_CABECALHO "\n0 0\n1 1\n0 1\n2 2\n0 2\n") == 0);
    CHECK(historico_interpretar(&lido, texto, &linha_erro) == HIST_OK);
    CHECK(linha_erro == 0);
    CHECK(lido.total == 5 && memcmp(lido.casas, h.casas, sizeof(int) * 5) == 0);

    historico_reproduzir(&lido, 5, &t);
    CHECK(tabuleiro_vencedor(&t) == SIMBOLO_J1);
    historico_reproduzir(&lido, 2, &t);
    CHECK(t.jogadas == 2 && t.casas[1][1] == SIMBOLO_J2);
    historico_reproduzir(&lido, 99, &t); /* clamped */
    CHECK(t.jogadas == 5);
}

static void test_historico_formatos_aceitos(void){
    Historico h;
    CHECK(historico_interpretar(&h, "\n" HISTORICO_CABECALHO "\r\n# comentario\n\n1 1\r\n 0\t0 \n", NULL) == HIST_OK);
    CHECK(h.total == 2 && h.casas[0] == 4 && h.casas[1] == 0);
    /* last line without newline */
    CHECK(historico_interpretar(&h, HISTORICO_CABECALHO "\n2 2", NULL) == HIST_OK && h.total == 1);
}

static void test_historico_erros(void){
    Historico h;
    int linha = 0;
    char longa[300];

    CHECK(historico_interpretar(&h, "", &linha) == HIST_SEM_CABECALHO && linha == 1); /* found by fuzzing */
    CHECK(historico_interpretar(&h, "0 0\n", &linha) == HIST_SEM_CABECALHO && linha == 1);
    CHECK(historico_interpretar(&h, HISTORICO_CABECALHO "\n", &linha) == HIST_VAZIO);
    CHECK(historico_interpretar(&h, HISTORICO_CABECALHO "\n0 0\nabc\n", &linha) == HIST_LINHA_INVALIDA && linha == 3);
    CHECK(historico_interpretar(&h, HISTORICO_CABECALHO "\n0 0\n0 0\n", &linha) == HIST_JOGADA_ILEGAL && linha == 3);
    CHECK(historico_interpretar(&h, HISTORICO_CABECALHO "\n3 0\n", &linha) == HIST_JOGADA_ILEGAL);
    /* O wins on row 0 at move 5, a 6th move is rejected */
    CHECK(historico_interpretar(&h, HISTORICO_CABECALHO "\n0 0\n1 0\n0 1\n1 1\n0 2\n2 2\n", &linha) == HIST_APOS_FIM && linha == 7);

    memset(longa, '1', sizeof longa);
    memcpy(longa, HISTORICO_CABECALHO "\n", sizeof HISTORICO_CABECALHO);
    longa[sizeof longa - 1] = '\0';
    CHECK(historico_interpretar(&h, longa, &linha) == HIST_LINHA_INVALIDA);

    CHECK(strcmp(historico_mensagem(HIST_OK), "ok") == 0);
    CHECK(strlen(historico_mensagem(HIST_APOS_FIM)) > 0);
}

/* ---------- command-line options ---------- */

static int interpretar(int argc, const char **argv, Opcoes *o, char *erro){
    opcoes_padrao(o);
    return opcoes_interpretar(argc, (char **)argv, o, erro, 128);
}

static void test_opcoes_padrao(void){
    Opcoes o;
    char erro[128];
    const char *argv[] = {"jogo"};
    CHECK(interpretar(1, argv, &o, erro));
    CHECK(o.modo == MODO_PVP && o.nivel == IA_DIFICIL && o.cor == COR_AUTO);
    CHECK(!o.ia_comeca && !o.semente_definida && o.salvar == NULL && o.replay == NULL && !o.ajuda);
}

static void test_opcoes_validas(void){
    Opcoes o;
    char erro[128];
    const char *a1[] = {"jogo", "--modo", "pvc", "-n", "medio", "--ia-comeca", "--semente=123", "--sem-cor", "-s", "p.txt"};
    const char *a2[] = {"jogo", "-m", "cvc", "--nivel=facil", "--cor", "--semente", "7"};
    const char *a3[] = {"jogo", "--replay=partida.txt"};
    const char *a4[] = {"jogo", "-h"};

    CHECK(interpretar(10, a1, &o, erro));
    CHECK(o.modo == MODO_PVC && o.nivel == IA_MEDIO && o.ia_comeca && o.semente_definida && o.semente == 123);
    CHECK(o.cor == COR_NAO && o.salvar != NULL && strcmp(o.salvar, "p.txt") == 0);

    CHECK(interpretar(7, a2, &o, erro));
    CHECK(o.modo == MODO_CVC && o.nivel == IA_FACIL && o.cor == COR_SIM && o.semente == 7);

    CHECK(interpretar(2, a3, &o, erro) && strcmp(o.replay, "partida.txt") == 0);
    CHECK(interpretar(2, a4, &o, erro) && o.ajuda);
}

static void test_opcoes_invalidas(void){
    Opcoes o;
    char erro[128];
    const char *a1[] = {"jogo", "--modo", "xyz"};
    const char *a2[] = {"jogo", "--nivel"};
    const char *a3[] = {"jogo", "--semente", "-5"};
    const char *a4[] = {"jogo", "--semente", "12abc"};
    const char *a5[] = {"jogo", "--voar"};
    const char *a6[] = {"jogo", "-r", "a.txt", "-s", "b.txt"};
    const char *a7[] = {"jogo", "--salvar="};
    const char *a8[] = {"jogo", "--modox"};

    CHECK(!interpretar(3, a1, &o, erro) && strstr(erro, "xyz") != NULL);
    CHECK(!interpretar(2, a2, &o, erro) && strstr(erro, "ausente") != NULL);
    CHECK(!interpretar(3, a3, &o, erro));
    CHECK(!interpretar(3, a4, &o, erro));
    CHECK(!interpretar(2, a5, &o, erro) && strstr(erro, "--voar") != NULL);
    CHECK(!interpretar(5, a6, &o, erro));
    CHECK(!interpretar(2, a7, &o, erro));
    CHECK(!interpretar(2, a8, &o, erro));
    CHECK(strstr(opcoes_uso(), "--modo") != NULL);
}

/* ---------- rendering ---------- */

static void renderizar(const Tabuleiro *t, int cor, char *saida, size_t tam){
    FILE *f = tmpfile();
    size_t n = 0;
    if(f != NULL){
        tela_desenhar_tabuleiro(f, t, cor);
        rewind(f);
        n = fread(saida, 1, tam - 1, f);
        fclose(f);
    }
    saida[n] = '\0';
}

static void test_tela(void){
    Tabuleiro t;
    char sem_cor[1024], com_cor[2048];
    Placar p;
    FILE *f;

    tabuleiro_iniciar(&t);
    tabuleiro_jogar(&t, 0, 0, 'O');
    tabuleiro_jogar(&t, 0, 1, 'O');
    tabuleiro_jogar(&t, 0, 2, 'O');
    tabuleiro_jogar(&t, 1, 1, 'X');

    renderizar(&t, 0, sem_cor, sizeof sem_cor);
    renderizar(&t, 1, com_cor, sizeof com_cor);
    CHECK(strstr(sem_cor, " O | O | O   0") != NULL);
    CHECK(strchr(sem_cor, '\033') == NULL);
    CHECK(strstr(com_cor, "\033[") != NULL);
    CHECK(strstr(com_cor, "\033[1;30;42m O ") != NULL); /* winning cells highlighted */
    CHECK(strstr(com_cor, "\033[1;33m X ") != NULL);   /* X in its own colour */

    placar_iniciar(&p);
    placar_registrar(&p, 2);
    placar_registrar(&p, 2);
    f = tmpfile();
    CHECK(f != NULL);
    if(f != NULL){
        size_t n;
        tela_desenhar_placar(f, &p, "Voce", "Computador");
        rewind(f);
        n = fread(sem_cor, 1, sizeof sem_cor - 1, f);
        sem_cor[n] = '\0';
        fclose(f);
        CHECK(strstr(sem_cor, "Voce (O) 0 x 2 Computador (X)") != NULL);
        CHECK(strstr(sem_cor, "Computador esta em sequencia de 2 vitorias") != NULL);
    }
}

int main(void){
    test_placar();
    test_historico_adicionar();
    test_historico_ida_e_volta();
    test_historico_formatos_aceitos();
    test_historico_erros();
    test_opcoes_padrao();
    test_opcoes_validas();
    test_opcoes_invalidas();
    test_tela();
    return resumo("test_recursos");
}
