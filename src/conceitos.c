/**
 * @file conceitos.c
 * @brief Dados do glossário "Conceitos de APC" ligados ao código real do WMLETRAS.
 *
 * Todos os textos usam ASCII puro para garantir exibição limpa no ncurses
 * em qualquer terminal, independentemente da configuração de locale.
 */
#include "conceitos.h"

#include <stddef.h>

/* Vetor estático de structs contendo todos os conceitos do glossário. */
static const ConceitoAPC GLOSSARIO[] = {
    {
        "Variavel e Constante",
        "Variaveis guardam valores que mudam durante o jogo (como pontos e fase).\n"
        "Constantes (#define) nomeiam limites fixos para evitar 'numeros magicos'\n"
        "e facilitar ajustes em um unico lugar.",
        "#define PTS_ACERTO 100\n"
        "#define MAX_FASES  50\n"
        "estado->pontos += PTS_ACERTO;",
        "include/tipos.h e src/jogo.c:jogo_jogar"
    }
};

static const int TOTAL_CONCEITOS =
    (int)(sizeof(GLOSSARIO) / sizeof(GLOSSARIO[0]));

int conceitos_total(void) {
    return TOTAL_CONCEITOS;
}

const ConceitoAPC *conceitos_obter(int idx) {
    if (idx < 0 || idx >= TOTAL_CONCEITOS) return NULL;
    return &GLOSSARIO[idx];
}
