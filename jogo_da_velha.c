#include <stdio.h>
#include <stdlib.h>

/* Descarta o resto da linha digitada (ex.: letras no lugar de numeros). */
void limpar_entrada(void){
    int ch;
    while((ch = getchar()) != '\n' && ch != EOF);
}

/* Le dois inteiros; repete enquanto a entrada for invalida e encerra no EOF. */
void ler_jogada(int *linha, int *coluna){
    int lidos;
    while((lidos = scanf("%d%d", linha, coluna)) != 2){
        if(lidos == EOF){
            printf("\nEntrada encerrada. Fim de jogo.\n");
            exit(0);
        }
        limpar_entrada();
        printf("Entrada invalida. Digite dois numeros (ex.: 1 2): ");
    }
}

/* Retorna 1 se a posicao esta dentro do tabuleiro e a casa esta livre. */
int jogada_valida(char jogo[3][3], int linha, int coluna){
    if(linha < 0 || linha > 2 || coluna < 0 || coluna > 2)
        return 0;
    return jogo[linha][coluna] == ' ';
}

/* Desenha o tabuleiro com os indices de linha e coluna. */
void desenhar_tabuleiro(char jogo[3][3]){
    int l, c;
    printf("\n\n\t 0   1   2\n\n");
    for(l = 0; l < 3; l++){
        for(c = 0; c < 3; c++){
            if(c == 0)
                printf("\t");
            printf(" %c ", jogo[l][c]);
            if(c < 2)
                printf("|");
            if(c == 2)
                printf("  %d", l);
        }
        if(l < 2)
            printf("\n\t-----------");
        printf("\n");
    }
}

/* Retorna 1 se o simbolo completou alguma linha, coluna ou diagonal e anuncia o vencedor. */
int anunciar_vencedor(char jogo[3][3], char s, int jogador){
    int i;
    for(i = 0; i < 3; i++){
        if(jogo[i][0] == s && jogo[i][1] == s && jogo[i][2] == s){
            printf("\nParabens! O jogador %d venceu por linha!\n", jogador);
            return 1;
        }
        if(jogo[0][i] == s && jogo[1][i] == s && jogo[2][i] == s){
            printf("\nParabens! O jogador %d venceu por coluna!\n", jogador);
            return 1;
        }
    }
    if(jogo[0][0] == s && jogo[1][1] == s && jogo[2][2] == s){
        printf("\nParabens! O jogador %d venceu na diag. principal!\n", jogador);
        return 1;
    }
    if(jogo[0][2] == s && jogo[1][1] == s && jogo[2][0] == s){
        printf("\nParabens! O jogador %d venceu na diag. secundaria!\n", jogador);
        return 1;
    }
    return 0;
}

int main(){
    int l, c, linha, coluna, jogador, ganhou, jogadas, opcao;
    char jogo[3][3];

    do{
        jogador = 1;
        ganhou = 0;
        jogadas = 0;

        for(l = 0; l < 3; l++){
            for(c = 0; c < 3; c++){
                jogo[l][c] = ' ';
            }
        }

        do{
            desenhar_tabuleiro(jogo);

            printf("\nJOGADOR 1 = 0\nJOGADOR 2 = X\n");
            printf("\nJOGADOR %d: Digite a linha e a coluna que deseja jogar: ", jogador);
            ler_jogada(&linha, &coluna);
            while(!jogada_valida(jogo, linha, coluna)){
                if(linha < 0 || linha > 2 || coluna < 0 || coluna > 2)
                    printf("Posicao fora do tabuleiro. Use valores de 0 a 2: ");
                else
                    printf("Essa casa ja esta ocupada. Escolha outra: ");
                ler_jogada(&linha, &coluna);
            }

            if(jogador == 1){
                jogo[linha][coluna] = '0';
                jogador++;
            }
            else{
                jogo[linha][coluna] = 'X';
                jogador = 1;
            }
            jogadas++;

            ganhou = anunciar_vencedor(jogo, '0', 1) || anunciar_vencedor(jogo, 'X', 2);
        }while(ganhou == 0 && jogadas < 9);

        desenhar_tabuleiro(jogo);

        if(ganhou == 0)
            printf("\nO jogo finalizou sem ganhador!\n");

        printf("\nDigite 1 para jogar novamente: \n ou Digite 2 para parar o jogo: \n ");
        if(scanf("%d", &opcao) != 1)
            opcao = 2;
    }while(opcao == 1);

    return 0;
}