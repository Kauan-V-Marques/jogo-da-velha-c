#include "historico.h"

#include <string.h>

#include "entrada.h"

#define TAM_LINHA 128

void historico_iniciar(Historico *h){
    h->total = 0;
}

int historico_adicionar(Historico *h, int linha, int coluna){
    if(h->total >= TAM * TAM || linha < 0 || linha >= TAM || coluna < 0 || coluna >= TAM)
        return 0;
    h->casas[h->total++] = linha * TAM + coluna;
    return 1;
}

int historico_salvar(const Historico *h, FILE *arquivo){
    int i;
    if(fprintf(arquivo, "%s\n", HISTORICO_CABECALHO) < 0)
        return 0;
    for(i = 0; i < h->total; i++)
        if(fprintf(arquivo, "%d %d\n", h->casas[i] / TAM, h->casas[i] % TAM) < 0)
            return 0;
    return fflush(arquivo) == 0;
}

/* Copies the next line of `*p` into buf and advances *p past the newline.
   Returns 0 at the end of the text, 2 when the line did not fit (truncated)
   and 1 otherwise. */
static int proxima_linha(const char **p, char *buf, size_t tam){
    size_t n = 0;
    int truncada = 0;
    if(**p == '\0')
        return 0;
    while(**p != '\0' && **p != '\n'){
        if(n + 1 < tam)
            buf[n++] = **p;
        else
            truncada = 1;
        (*p)++;
    }
    if(**p == '\n')
        (*p)++;
    buf[n] = '\0';
    if(n > 0 && buf[n - 1] == '\r')
        buf[n - 1] = '\0'; /* accept files saved with CRLF */
    return truncada ? 2 : 1;
}

static int em_branco(const char *s){
    while(*s == ' ' || *s == '\t')
        s++;
    return *s == '\0';
}

ResultadoHistorico historico_interpretar(Historico *h, const char *texto, int *linha_erro){
    char buf[TAM_LINHA];
    const char *p = texto;
    Tabuleiro t;
    int numero = 0, viu_cabecalho = 0, jogador = 1, lida;
    ResultadoHistorico r = HIST_OK;

    historico_iniciar(h);
    tabuleiro_iniciar(&t);

    while(r == HIST_OK && (lida = proxima_linha(&p, buf, sizeof buf)) != 0){
        int l, c;
        numero++;
        if(em_branco(buf))
            continue;
        if(!viu_cabecalho){
            if(strcmp(buf, HISTORICO_CABECALHO) != 0)
                r = HIST_SEM_CABECALHO;
            viu_cabecalho = 1;
            continue;
        }
        if(buf[0] == '#')
            continue;
        if(lida == 2 || !interpretar_jogada(buf, &l, &c))
            r = HIST_LINHA_INVALIDA;
        else if(tabuleiro_vencedor(&t) != VAZIO || tabuleiro_cheio(&t))
            r = HIST_APOS_FIM;
        else if(tabuleiro_jogar(&t, l, c, simbolo_do_jogador(jogador)) != JOGADA_OK)
            r = HIST_JOGADA_ILEGAL;
        else {
            historico_adicionar(h, l, c);
            jogador = jogador == 1 ? 2 : 1;
        }
    }

    if(r == HIST_OK && !viu_cabecalho)
        r = HIST_SEM_CABECALHO;
    else if(r == HIST_OK && h->total == 0)
        r = HIST_VAZIO;
    if(linha_erro != NULL)
        *linha_erro = r == HIST_OK ? 0 : (numero > 0 ? numero : 1); /* empty file: line 1 */
    return r;
}

void historico_reproduzir(const Historico *h, int n, Tabuleiro *t){
    int i;
    if(n > h->total)
        n = h->total;
    tabuleiro_iniciar(t);
    for(i = 0; i < n; i++)
        tabuleiro_jogar(t, h->casas[i] / TAM, h->casas[i] % TAM, simbolo_do_jogador(i % 2 + 1));
}

const char *historico_mensagem(ResultadoHistorico r){
    switch(r){
        case HIST_OK:             return "ok";
        case HIST_SEM_CABECALHO:  return "arquivo sem o cabecalho '" HISTORICO_CABECALHO "'";
        case HIST_LINHA_INVALIDA: return "linha deve ter exatamente dois numeros";
        case HIST_JOGADA_ILEGAL:  return "jogada fora do tabuleiro ou em casa ocupada";
        case HIST_APOS_FIM:       return "jogada depois do fim da partida";
        case HIST_VAZIO:          return "nenhuma jogada no arquivo";
        default:                  return "erro desconhecido";
    }
}
