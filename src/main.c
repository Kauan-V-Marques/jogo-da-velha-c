/* Needed for isatty()/fileno() while still compiling as strict C99. */
#if defined(__unix__) || defined(__APPLE__)
#define _POSIX_C_SOURCE 200112L
#include <unistd.h>
#define TEM_ISATTY 1
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "entrada.h"
#include "historico.h"
#include "ia.h"
#include "opcoes.h"
#include "placar.h"
#include "tabuleiro.h"
#include "tela.h"

#define TAM_LINHA 128
#define TAM_ARQUIVO_REPLAY 4096

typedef enum { HUMANO, COMPUTADOR } TipoJogador;

typedef struct {
    Opcoes opcoes;
    TipoJogador tipo[2];   /* index 0 = player 1 (O), 1 = player 2 (X) */
    const char *nome[2];
    int cor;
    Rng rng;
    Placar placar;
} Jogo;

/* Reads one full line from stdin. Returns 0 on EOF.
   Lines longer than the buffer are discarded entirely so leftovers
   never leak into the next prompt. */
static int ler_linha(char *buf, size_t tam){
    if(fgets(buf, (int)tam, stdin) == NULL)
        return 0;
    if(strchr(buf, '\n') == NULL && !feof(stdin)){
        int ch;
        while((ch = getchar()) != '\n' && ch != EOF);
        buf[0] = '\0'; /* too long: treat as invalid */
    }
    return 1;
}

/* Asks until the player types two numbers; ends the program cleanly on EOF. */
static int ler_jogada(int *linha, int *coluna){
    char buf[TAM_LINHA];
    for(;;){
        if(!ler_linha(buf, sizeof buf)){
            printf("\nEntrada encerrada. Fim de jogo.\n");
            return 0;
        }
        if(interpretar_jogada(buf, linha, coluna))
            return 1;
        printf("Entrada invalida. Digite dois numeros (ex.: 1 2): ");
    }
}

static const char *descrever_vitoria(TipoVitoria v){
    switch(v){
        case VITORIA_LINHA:           return "por linha";
        case VITORIA_COLUNA:          return "por coluna";
        case VITORIA_DIAG_PRINCIPAL:  return "na diag. principal";
        case VITORIA_DIAG_SECUNDARIA: return "na diag. secundaria";
        default:                      return "";
    }
}

static int decidir_cor(ModoCor modo){
    if(modo != COR_AUTO)
        return modo == COR_SIM;
    if(getenv("NO_COLOR") != NULL && getenv("NO_COLOR")[0] != '\0')
        return 0;
#ifdef TEM_ISATTY
    return isatty(fileno(stdout));
#else
    return 0;
#endif
}

static void configurar(Jogo *j){
    const Opcoes *o = &j->opcoes;
    j->cor = decidir_cor(o->cor);
    rng_semear(&j->rng, o->semente_definida ? o->semente : (unsigned long)time(NULL));
    placar_iniciar(&j->placar);

    switch(o->modo){
        case MODO_PVC:
            j->tipo[0] = o->ia_comeca ? COMPUTADOR : HUMANO;
            j->tipo[1] = o->ia_comeca ? HUMANO : COMPUTADOR;
            j->nome[0] = o->ia_comeca ? "Computador" : "Voce";
            j->nome[1] = o->ia_comeca ? "Voce" : "Computador";
            break;
        case MODO_CVC:
            j->tipo[0] = j->tipo[1] = COMPUTADOR;
            j->nome[0] = "Computador 1";
            j->nome[1] = "Computador 2";
            break;
        case MODO_PVP:
        default:
            j->tipo[0] = j->tipo[1] = HUMANO;
            j->nome[0] = "Jogador 1";
            j->nome[1] = "Jogador 2";
            break;
    }
}

static void salvar_partida(const Jogo *j, const Historico *h){
    FILE *f = fopen(j->opcoes.salvar, "w");
    if(f == NULL || !historico_salvar(h, f)){
        fprintf(stderr, "Nao foi possivel gravar a partida em '%s'.\n", j->opcoes.salvar);
        if(f != NULL)
            fclose(f);
        return;
    }
    fclose(f);
    printf("Partida gravada em '%s' (%d jogadas).\n", j->opcoes.salvar, h->total);
}

static void anunciar_resultado(const Jogo *j, int jogador, TipoVitoria vitoria){
    if(vitoria == VITORIA_NENHUMA)
        printf("\nO jogo finalizou sem ganhador!\n");
    else if(j->opcoes.modo == MODO_PVP)
        printf("\nParabens! O jogador %d venceu %s!\n", jogador, descrever_vitoria(vitoria));
    else
        printf("\n%s (%c) venceu %s!\n", j->nome[jogador - 1], simbolo_do_jogador(jogador),
               descrever_vitoria(vitoria));
}

/* Plays one match. Returns 0 if input ended (EOF), 1 otherwise. */
static int jogar_partida(Jogo *j){
    Tabuleiro t;
    Historico h;
    int jogador = 1, linha, coluna;
    TipoVitoria vitoria = VITORIA_NENHUMA;

    tabuleiro_iniciar(&t);
    historico_iniciar(&h);

    while(vitoria == VITORIA_NENHUMA && !tabuleiro_cheio(&t)){
        char simbolo = simbolo_do_jogador(jogador);

        tela_desenhar_tabuleiro(stdout, &t, j->cor);

        if(j->tipo[jogador - 1] == COMPUTADOR){
            ia_escolher_jogada(&t, simbolo, j->opcoes.nivel, &j->rng, &linha, &coluna);
            tabuleiro_jogar(&t, linha, coluna, simbolo);
            printf("\n%s (%c) jogou %d %d\n", j->nome[jogador - 1], simbolo, linha, coluna);
        } else {
            printf("\nJOGADOR 1 = %c\nJOGADOR 2 = %c\n", SIMBOLO_J1, SIMBOLO_J2);
            printf("\nJOGADOR %d: Digite a linha e a coluna que deseja jogar: ", jogador);
            for(;;){
                ResultadoJogada r;
                if(!ler_jogada(&linha, &coluna)){
                    /* keep what was played so far: replay shows it as interrupted */
                    if(j->opcoes.salvar != NULL && h.total > 0)
                        salvar_partida(j, &h);
                    return 0;
                }
                r = tabuleiro_jogar(&t, linha, coluna, simbolo);
                if(r == JOGADA_OK)
                    break;
                if(r == JOGADA_FORA)
                    printf("Posicao fora do tabuleiro. Use valores de 0 a 2: ");
                else
                    printf("Essa casa ja esta ocupada. Escolha outra: ");
            }
        }
        historico_adicionar(&h, linha, coluna);

        vitoria = tabuleiro_vitoria(&t, simbolo);
        if(vitoria == VITORIA_NENHUMA)
            jogador = (jogador == 1) ? 2 : 1;
    }

    tela_desenhar_tabuleiro(stdout, &t, j->cor);
    anunciar_resultado(j, jogador, vitoria);

    placar_registrar(&j->placar, vitoria == VITORIA_NENHUMA ? 0 : jogador);
    printf("\n");
    tela_desenhar_placar(stdout, &j->placar, j->nome[0], j->nome[1]);

    if(j->opcoes.salvar != NULL)
        salvar_partida(j, &h);
    return 1;
}

/* Reads the whole file into buf (NUL-terminated). Returns 0 on error or if too big. */
static int ler_arquivo(const char *caminho, char *buf, size_t tam){
    FILE *f = fopen(caminho, "r");
    size_t n;
    int ok;
    if(f == NULL)
        return 0;
    n = fread(buf, 1, tam - 1, f);
    ok = !ferror(f) && (n < tam - 1 || fgetc(f) == EOF);
    buf[n] = '\0';
    fclose(f);
    return ok;
}

static int reproduzir(const Jogo *j){
    static char texto[TAM_ARQUIVO_REPLAY];
    Historico h;
    Tabuleiro t;
    int linha_erro = 0, i;
    ResultadoHistorico r;
    char vencedor;

    if(!ler_arquivo(j->opcoes.replay, texto, sizeof texto)){
        fprintf(stderr, "Nao foi possivel ler '%s'.\n", j->opcoes.replay);
        return 1;
    }
    r = historico_interpretar(&h, texto, &linha_erro);
    if(r != HIST_OK){
        fprintf(stderr, "Replay invalido em '%s' (linha %d): %s.\n",
                j->opcoes.replay, linha_erro, historico_mensagem(r));
        return 1;
    }

    printf("Replay de '%s': %d jogadas\n", j->opcoes.replay, h.total);
    for(i = 1; i <= h.total; i++){
        int jogador = (i - 1) % 2 + 1;
        historico_reproduzir(&h, i, &t);
        printf("\nJogada %d: jogador %d (%c) em %d %d", i, jogador, simbolo_do_jogador(jogador),
               h.casas[i - 1] / TAM, h.casas[i - 1] % TAM);
        tela_desenhar_tabuleiro(stdout, &t, j->cor);
    }

    vencedor = tabuleiro_vencedor(&t);
    if(vencedor != VAZIO){
        int jogador = vencedor == SIMBOLO_J1 ? 1 : 2;
        printf("\nResultado: o jogador %d venceu %s.\n", jogador,
               descrever_vitoria(tabuleiro_vitoria(&t, vencedor)));
    } else if(tabuleiro_cheio(&t)){
        printf("\nResultado: empate.\n");
    } else {
        printf("\nResultado: partida interrompida.\n");
    }
    return 0;
}

int main(int argc, char **argv){
    Jogo j;
    char buf[TAM_LINHA], erro[160];
    int opcao;

    opcoes_padrao(&j.opcoes);
    if(!opcoes_interpretar(argc, argv, &j.opcoes, erro, sizeof erro)){
        fprintf(stderr, "%s\n\n%s", erro, opcoes_uso());
        return 2;
    }
    if(j.opcoes.ajuda){
        printf("%s", opcoes_uso());
        return 0;
    }

    configurar(&j);
    if(j.opcoes.replay != NULL)
        return reproduzir(&j);

    do{
        if(!jogar_partida(&j))
            return 0;

        printf("\nDigite 1 para jogar novamente: \n ou Digite 2 para parar o jogo: \n ");
        if(!ler_linha(buf, sizeof buf) || !interpretar_inteiro(buf, &opcao))
            opcao = 2;
    }while(opcao == 1);

    return 0;
}
