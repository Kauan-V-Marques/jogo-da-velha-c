#include "tela.h"

#define ANSI_RESET    "\033[0m"
#define ANSI_J1       "\033[1;36m" /* bold cyan */
#define ANSI_J2       "\033[1;33m" /* bold yellow */
#define ANSI_VITORIA  "\033[1;30;42m" /* black on green */
#define ANSI_GRADE    "\033[2m"    /* dim */

static int eh_vencedora(const int casas[TAM], int n, int indice){
    int i;
    for(i = 0; i < n; i++)
        if(casas[i] == indice)
            return 1;
    return 0;
}

static void desenhar_casa(FILE *saida, char s, int destaque, int cor){
    if(!cor || s == VAZIO){
        fprintf(saida, " %c ", s);
        return;
    }
    if(destaque)
        fprintf(saida, ANSI_VITORIA " %c " ANSI_RESET, s);
    else
        fprintf(saida, "%s %c " ANSI_RESET, s == SIMBOLO_J1 ? ANSI_J1 : ANSI_J2, s);
}

void tela_desenhar_tabuleiro(FILE *saida, const Tabuleiro *t, int cor){
    int vencedoras[TAM] = {-1, -1, -1}, n = 0, l, c;
    char vencedor = tabuleiro_vencedor(t);

    if(vencedor != VAZIO && tabuleiro_casas_vencedoras(t, vencedor, vencedoras))
        n = TAM;

    fputs("\n\n\t 0   1   2\n\n", saida);
    for(l = 0; l < TAM; l++){
        fputc('\t', saida);
        for(c = 0; c < TAM; c++){
            desenhar_casa(saida, t->casas[l][c], eh_vencedora(vencedoras, n, l * TAM + c), cor);
            if(c < TAM - 1)
                fputs(cor ? ANSI_GRADE "|" ANSI_RESET : "|", saida);
        }
        fprintf(saida, "  %d\n", l);
        if(l < TAM - 1)
            fputs(cor ? "\t" ANSI_GRADE "-----------" ANSI_RESET "\n" : "\t-----------\n", saida);
    }
}

void tela_desenhar_placar(FILE *saida, const Placar *p, const char *nome_j1, const char *nome_j2){
    fprintf(saida, "Placar: %s (%c) %d x %d %s (%c) | empates: %d | partidas: %d\n",
            nome_j1, SIMBOLO_J1, p->vitorias[0], p->vitorias[1], nome_j2, SIMBOLO_J2,
            p->empates, p->partidas);
    if(p->sequencia >= 2 && p->lider_sequencia != 0)
        fprintf(saida, "%s esta em sequencia de %d vitorias!\n",
                p->lider_sequencia == 1 ? nome_j1 : nome_j2, p->sequencia);
}
