/* Unit tests for the computer opponent, including an exhaustive proof that
   the hard level never loses: every possible opponent reply is explored, and
   at the AI's turns every move it considers optimal is explored too, so the
   result holds for any tie-break the random generator may pick. */
#include "verifica.h"

#include "../src/ia.h"
#include "../src/tabuleiro.h"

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

static char outro(char s){
    return s == SIMBOLO_J1 ? SIMBOLO_J2 : SIMBOLO_J1;
}

static void test_rng_deterministico_e_no_intervalo(void){
    Rng a, b;
    int i, iguais = 1, dentro = 1, visto[7] = {0}, todos = 1;
    rng_semear(&a, 42);
    rng_semear(&b, 42);
    for(i = 0; i < 1000; i++){
        int x = rng_intervalo(&a, 7), y = rng_intervalo(&b, 7);
        if(x != y) iguais = 0;
        if(x < 0 || x >= 7) dentro = 0;
        else visto[x] = 1;
    }
    for(i = 0; i < 7; i++)
        if(!visto[i]) todos = 0;
    CHECK(iguais);
    CHECK(dentro);
    CHECK(todos);

    /* any seed (including 0) must produce a varied sequence, never a stuck state */
    for(i = 0; i < 3; i++){
        int k, primeiro, variou = 0;
        rng_semear(&a, (unsigned long)i * 0x9E3779B9UL);
        primeiro = rng_intervalo(&a, 1000);
        for(k = 0; k < 20; k++)
            if(rng_intervalo(&a, 1000) != primeiro) variou = 1;
        CHECK(variou);
    }
}

static void test_valor_da_posicao(void){
    Tabuleiro vazio = montar(".........");
    /* X to move can win at (0,2) */
    Tabuleiro ganha = montar("XX.OO....");
    /* O to move, but X threatens two lines (fork): O loses */
    Tabuleiro garfo = montar("X.X.O...X");

    CHECK(ia_valor(&vazio, SIMBOLO_J1, SIMBOLO_J1) == 0);
    CHECK(ia_valor(&vazio, SIMBOLO_J2, SIMBOLO_J1) == 0);
    CHECK(ia_valor(&ganha, 'X', 'X') > 0);
    CHECK(ia_valor(&ganha, 'O', 'X') < 0);
    CHECK(ia_valor(&garfo, 'O', 'O') < 0);
}

static void test_vence_imediatamente(void){
    Tabuleiro t = montar("XX.OO....");
    int otimas[TAM * TAM], n, l = -1, c = -1;
    Rng rng;
    rng_semear(&rng, 1);

    n = ia_jogadas_otimas(&t, 'X', otimas);
    CHECK(n == 1 && otimas[0] == 2);
    CHECK(ia_escolher_jogada(&t, 'X', IA_DIFICIL, &rng, &l, &c) && l == 0 && c == 2);
    CHECK(ia_escolher_jogada(&t, 'X', IA_MEDIO, &rng, &l, &c) && l == 0 && c == 2);
    /* O to move prefers its own win (1,2) over blocking */
    CHECK(ia_escolher_jogada(&t, 'O', IA_DIFICIL, &rng, &l, &c) && l == 1 && c == 2);
    CHECK(ia_escolher_jogada(&t, 'O', IA_MEDIO, &rng, &l, &c) && l == 1 && c == 2);
}

static void test_bloqueia_ameaca(void){
    Tabuleiro t = montar("OO..X....");
    int l = -1, c = -1;
    Rng rng;
    rng_semear(&rng, 7);
    CHECK(ia_escolher_jogada(&t, 'X', IA_DIFICIL, &rng, &l, &c) && l == 0 && c == 2);
    CHECK(ia_escolher_jogada(&t, 'X', IA_MEDIO, &rng, &l, &c) && l == 0 && c == 2);
}

static void test_responde_canto_com_centro(void){
    /* the only non-losing reply to a corner opening is the centre */
    Tabuleiro t = montar("O........");
    int otimas[TAM * TAM];
    int n = ia_jogadas_otimas(&t, 'X', otimas);
    CHECK(n == 1 && otimas[0] == 4);
}

static void test_fim_de_jogo_sem_jogada(void){
    Tabuleiro vitoria = montar("OOOXX....");
    Tabuleiro cheio = montar("OXOOXXXOO");
    int otimas[TAM * TAM], l, c;
    Rng rng;
    rng_semear(&rng, 3);
    CHECK(ia_jogadas_otimas(&vitoria, 'X', otimas) == 0);
    CHECK(ia_jogadas_otimas(&cheio, 'X', otimas) == 0);
    CHECK(!ia_escolher_jogada(&vitoria, 'X', IA_DIFICIL, &rng, &l, &c));
    CHECK(!ia_escolher_jogada(&cheio, 'X', IA_FACIL, &rng, &l, &c));
}

static void test_poda_alfa_beta(void){
    Tabuleiro vazio = montar(".........");
    int otimas[TAM * TAM];
    int n = ia_jogadas_otimas(&vazio, SIMBOLO_J1, otimas);
    /* every opening draws with perfect play */
    CHECK(n == 9);
    /* plain minimax visits 549,945 positions below the root; pruning must cut that a lot */
    CHECK(ia_nos_visitados() > 0 && ia_nos_visitados() < 100000UL);
}

/* Explores the whole game tree with the AI as `ia`. Returns the number of
   finished games and counts AI losses in *derrotas. */
static long explorar(const Tabuleiro *t, char vez, char ia, long *derrotas, long *vitorias_ia){
    long jogos = 0;
    int i;
    char vencedor = tabuleiro_vencedor(t);

    if(vencedor != VAZIO || tabuleiro_cheio(t)){
        if(vencedor == outro(ia)) (*derrotas)++;
        if(vencedor == ia) (*vitorias_ia)++;
        return 1;
    }

    if(vez == ia){
        int otimas[TAM * TAM];
        int n = ia_jogadas_otimas(t, ia, otimas);
        for(i = 0; i < n; i++){
            Tabuleiro filho = *t;
            tabuleiro_jogar(&filho, otimas[i] / TAM, otimas[i] % TAM, ia);
            jogos += explorar(&filho, outro(vez), ia, derrotas, vitorias_ia);
        }
    } else {
        for(i = 0; i < TAM * TAM; i++){
            Tabuleiro filho = *t;
            if(tabuleiro_jogar(&filho, i / TAM, i % TAM, vez) != JOGADA_OK)
                continue;
            jogos += explorar(&filho, outro(vez), ia, derrotas, vitorias_ia);
        }
    }
    return jogos;
}

static void test_dificil_nunca_perde(void){
    Tabuleiro t;
    long derrotas = 0, vitorias = 0, jogos;

    tabuleiro_iniciar(&t);
    jogos = explorar(&t, SIMBOLO_J1, SIMBOLO_J1, &derrotas, &vitorias);
    CHECK(jogos > 0);
    CHECK(derrotas == 0);
    CHECK(vitorias > 0); /* it punishes mistakes */
    printf("  AI as player 1: %ld possible games, %ld wins, %ld losses\n", jogos, vitorias, derrotas);

    derrotas = vitorias = 0;
    tabuleiro_iniciar(&t);
    jogos = explorar(&t, SIMBOLO_J1, SIMBOLO_J2, &derrotas, &vitorias);
    CHECK(jogos > 0);
    CHECK(derrotas == 0);
    CHECK(vitorias > 0);
    printf("  AI as player 2: %ld possible games, %ld wins, %ld losses\n", jogos, vitorias, derrotas);
}

/* Plays a full match between two levels; returns the winning symbol or VAZIO. */
static char partida(NivelIA n1, NivelIA n2, unsigned long semente, int *ilegal){
    Tabuleiro t;
    Rng rng;
    char vez = SIMBOLO_J1;
    tabuleiro_iniciar(&t);
    rng_semear(&rng, semente);
    while(tabuleiro_vencedor(&t) == VAZIO && !tabuleiro_cheio(&t)){
        int l, c;
        ia_escolher_jogada(&t, vez, vez == SIMBOLO_J1 ? n1 : n2, &rng, &l, &c);
        if(tabuleiro_jogar(&t, l, c, vez) != JOGADA_OK){
            (*ilegal)++;
            return VAZIO;
        }
        vez = outro(vez);
    }
    return tabuleiro_vencedor(&t);
}

static void test_niveis_contra_niveis(void){
    int ilegal = 0, derrotas_dificil = 0, vitorias_dificil = 0, empates_perfeitos = 0;
    int vitorias_medio = 0, vitorias_facil = 0;
    unsigned long s;

    for(s = 1; s <= 300; s++){
        char r1 = partida(IA_DIFICIL, IA_FACIL, s, &ilegal);
        char r2 = partida(IA_FACIL, IA_DIFICIL, s, &ilegal);
        char r3 = partida(IA_DIFICIL, IA_DIFICIL, s, &ilegal);
        char r4 = partida(IA_MEDIO, IA_FACIL, s, &ilegal);
        if(r1 == SIMBOLO_J2 || r2 == SIMBOLO_J1) derrotas_dificil++;
        if(r1 == SIMBOLO_J1) vitorias_dificil++;
        if(r3 == VAZIO) empates_perfeitos++;
        if(r4 == SIMBOLO_J1) vitorias_medio++;
        if(r4 == SIMBOLO_J2) vitorias_facil++;
    }
    CHECK(ilegal == 0);
    CHECK(derrotas_dificil == 0);
    CHECK(vitorias_dificil > 200);     /* hard crushes easy */
    CHECK(empates_perfeitos == 300);   /* perfect vs perfect is always a draw */
    CHECK(vitorias_medio > vitorias_facil);
}

int main(void){
    test_rng_deterministico_e_no_intervalo();
    test_valor_da_posicao();
    test_vence_imediatamente();
    test_bloqueia_ameaca();
    test_responde_canto_com_centro();
    test_fim_de_jogo_sem_jogada();
    test_poda_alfa_beta();
    test_dificil_nunca_perde();
    test_niveis_contra_niveis();
    return resumo("test_ia");
}
