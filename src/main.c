#include <stdio.h>
#include <string.h>

#include "entrada.h"
#include "tabuleiro.h"

#define TAM_LINHA 128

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

static void desenhar_tabuleiro(const Tabuleiro *t){
    int l, c;
    printf("\n\n\t 0   1   2\n\n");
    for(l = 0; l < TAM; l++){
        printf("\t");
        for(c = 0; c < TAM; c++){
            printf(" %c ", t->casas[l][c]);
            if(c < TAM - 1)
                printf("|");
        }
        printf("  %d\n", l);
        if(l < TAM - 1)
            printf("\t-----------\n");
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

/* Plays one match. Returns 0 if input ended (EOF), 1 otherwise. */
static int jogar_partida(void){
    Tabuleiro t;
    int jogador = 1, linha, coluna;
    TipoVitoria vitoria = VITORIA_NENHUMA;

    tabuleiro_iniciar(&t);

    while(vitoria == VITORIA_NENHUMA && !tabuleiro_cheio(&t)){
        ResultadoJogada r;

        desenhar_tabuleiro(&t);
        printf("\nJOGADOR 1 = %c\nJOGADOR 2 = %c\n", SIMBOLO_J1, SIMBOLO_J2);
        printf("\nJOGADOR %d: Digite a linha e a coluna que deseja jogar: ", jogador);

        for(;;){
            if(!ler_jogada(&linha, &coluna))
                return 0;
            r = tabuleiro_jogar(&t, linha, coluna, simbolo_do_jogador(jogador));
            if(r == JOGADA_OK)
                break;
            if(r == JOGADA_FORA)
                printf("Posicao fora do tabuleiro. Use valores de 0 a 2: ");
            else
                printf("Essa casa ja esta ocupada. Escolha outra: ");
        }

        vitoria = tabuleiro_vitoria(&t, simbolo_do_jogador(jogador));
        if(vitoria == VITORIA_NENHUMA)
            jogador = (jogador == 1) ? 2 : 1;
    }

    desenhar_tabuleiro(&t);
    if(vitoria != VITORIA_NENHUMA)
        printf("\nParabens! O jogador %d venceu %s!\n", jogador, descrever_vitoria(vitoria));
    else
        printf("\nO jogo finalizou sem ganhador!\n");
    return 1;
}

int main(void){
    char buf[TAM_LINHA];
    int opcao;

    do{
        if(!jogar_partida())
            return 0;

        printf("\nDigite 1 para jogar novamente: \n ou Digite 2 para parar o jogo: \n ");
        if(!ler_linha(buf, sizeof buf) || !interpretar_inteiro(buf, &opcao))
            opcao = 2;
    }while(opcao == 1);

    return 0;
}
