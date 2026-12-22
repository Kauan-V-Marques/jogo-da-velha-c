#include "placar.h"

void placar_iniciar(Placar *p){
    p->vitorias[0] = p->vitorias[1] = 0;
    p->empates = 0;
    p->partidas = 0;
    p->sequencia = 0;
    p->lider_sequencia = 0;
}

int placar_registrar(Placar *p, int vencedor){
    if(vencedor < 0 || vencedor > 2)
        return 0;
    if(vencedor == 0)
        p->empates++;
    else
        p->vitorias[vencedor - 1]++;
    p->partidas++;

    if(p->sequencia > 0 && p->lider_sequencia == vencedor)
        p->sequencia++;
    else {
        p->lider_sequencia = vencedor;
        p->sequencia = 1;
    }
    return 1;
}

int placar_lider(const Placar *p){
    if(p->vitorias[0] > p->vitorias[1])
        return 1;
    if(p->vitorias[1] > p->vitorias[0])
        return 2;
    return 0;
}
