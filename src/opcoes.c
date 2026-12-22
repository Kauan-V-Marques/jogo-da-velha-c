#include "opcoes.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void opcoes_padrao(Opcoes *o){
    o->modo = MODO_PVP;
    o->nivel = IA_DIFICIL;
    o->ia_comeca = 0;
    o->semente = 0;
    o->semente_definida = 0;
    o->cor = COR_AUTO;
    o->salvar = NULL;
    o->replay = NULL;
    o->ajuda = 0;
}

static int erro_fmt(char *erro, size_t tam, const char *msg, const char *arg){
    if(tam > 0)
        snprintf(erro, tam, "%s: '%s'", msg, arg ? arg : "");
    return 0;
}

/* Accepts "--opcao valor" and "--opcao=valor". Returns the value or NULL. */
static const char *valor_de(const char *arg, const char *nome_longo, const char *nome_curto,
                            int argc, char **argv, int *i){
    size_t n = strlen(nome_longo);
    if(strncmp(arg, nome_longo, n) == 0 && arg[n] == '=')
        return arg + n + 1;
    if(strcmp(arg, nome_longo) == 0 || (nome_curto && strcmp(arg, nome_curto) == 0)){
        if(*i + 1 >= argc)
            return NULL;
        (*i)++;
        return argv[*i];
    }
    return NULL;
}

static int casa_opcao(const char *arg, const char *nome_longo, const char *nome_curto){
    size_t n = strlen(nome_longo);
    return strcmp(arg, nome_longo) == 0 || (strncmp(arg, nome_longo, n) == 0 && arg[n] == '=') ||
           (nome_curto && strcmp(arg, nome_curto) == 0);
}

int opcoes_interpretar(int argc, char **argv, Opcoes *o, char *erro, size_t tam_erro){
    int i;
    if(tam_erro > 0)
        erro[0] = '\0';

    for(i = 1; i < argc; i++){
        const char *a = argv[i], *v;

        if(strcmp(a, "-h") == 0 || strcmp(a, "--ajuda") == 0 || strcmp(a, "--help") == 0){
            o->ajuda = 1;
        } else if(strcmp(a, "--ia-comeca") == 0){
            o->ia_comeca = 1;
        } else if(strcmp(a, "--cor") == 0){
            o->cor = COR_SIM;
        } else if(strcmp(a, "--sem-cor") == 0){
            o->cor = COR_NAO;
        } else if(casa_opcao(a, "--modo", "-m")){
            if((v = valor_de(a, "--modo", "-m", argc, argv, &i)) == NULL)
                return erro_fmt(erro, tam_erro, "valor ausente para", a);
            if(strcmp(v, "pvp") == 0)      o->modo = MODO_PVP;
            else if(strcmp(v, "pvc") == 0) o->modo = MODO_PVC;
            else if(strcmp(v, "cvc") == 0) o->modo = MODO_CVC;
            else return erro_fmt(erro, tam_erro, "modo invalido (use pvp, pvc ou cvc)", v);
        } else if(casa_opcao(a, "--nivel", "-n")){
            if((v = valor_de(a, "--nivel", "-n", argc, argv, &i)) == NULL)
                return erro_fmt(erro, tam_erro, "valor ausente para", a);
            if(strcmp(v, "facil") == 0)        o->nivel = IA_FACIL;
            else if(strcmp(v, "medio") == 0)   o->nivel = IA_MEDIO;
            else if(strcmp(v, "dificil") == 0) o->nivel = IA_DIFICIL;
            else return erro_fmt(erro, tam_erro, "nivel invalido (use facil, medio ou dificil)", v);
        } else if(casa_opcao(a, "--semente", NULL)){
            char *fim;
            unsigned long s;
            if((v = valor_de(a, "--semente", NULL, argc, argv, &i)) == NULL)
                return erro_fmt(erro, tam_erro, "valor ausente para", a);
            errno = 0;
            s = strtoul(v, &fim, 10);
            if(*v == '\0' || *v == '-' || *fim != '\0' || errno == ERANGE)
                return erro_fmt(erro, tam_erro, "semente invalida", v);
            o->semente = s;
            o->semente_definida = 1;
        } else if(casa_opcao(a, "--salvar", "-s")){
            if((v = valor_de(a, "--salvar", "-s", argc, argv, &i)) == NULL || *v == '\0')
                return erro_fmt(erro, tam_erro, "arquivo ausente para", a);
            o->salvar = v;
        } else if(casa_opcao(a, "--replay", "-r")){
            if((v = valor_de(a, "--replay", "-r", argc, argv, &i)) == NULL || *v == '\0')
                return erro_fmt(erro, tam_erro, "arquivo ausente para", a);
            o->replay = v;
        } else {
            return erro_fmt(erro, tam_erro, "opcao desconhecida", a);
        }
    }

    if(o->replay != NULL && o->salvar != NULL)
        return erro_fmt(erro, tam_erro, "--replay nao pode ser usado com", "--salvar");
    return 1;
}

const char *opcoes_uso(void){
    return
        "Uso: jogo_da_velha [opcoes]\n"
        "\n"
        "  -m, --modo pvp|pvc|cvc     jogador x jogador (padrao), x computador, ou computador x computador\n"
        "  -n, --nivel facil|medio|dificil\n"
        "                             forca do computador (padrao: dificil, nunca perde)\n"
        "      --ia-comeca            no modo pvc, o computador e o jogador 1 e comeca\n"
        "      --semente N            semente do sorteio do computador (partidas reproduziveis)\n"
        "  -s, --salvar ARQUIVO       grava as jogadas da ultima partida\n"
        "  -r, --replay ARQUIVO       reproduz uma partida gravada, jogada a jogada\n"
        "      --cor / --sem-cor      forca ou desliga as cores (padrao: automatico; respeita NO_COLOR)\n"
        "  -h, --ajuda                mostra esta ajuda\n";
}
