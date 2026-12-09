/**
 * @file didatico_ui.c
 * @brief Interface ncurses para o glossário de APC e demonstrações passo a passo.
 */
#include "didatico_ui.h"
#include "conceitos.h"
#include "ui.h"

#include <ncurses.h>
#include <stdio.h>
#include <string.h>


static void imprimir_bloco(int margem, const char *texto) {
    const char *p = texto;
    while (*p != '\0') {
        const char *fim = strchr(p, '\n');
        int len = fim ? (int)(fim - p) : (int)strlen(p);
        printw("%*s%.*s\n", margem, "", len, p);
        if (!fim) break;
        p = fim + 1;
    }
}

/* ── Detalhe de um conceito do glossário ────────────────────────────────── */

static void exibir_detalhe_conceito(const ConceitoAPC *c, int indice,
                                    int total, int largura) {
    int marg = (largura - 72) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");

    /* Cabeçalho */
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s========================================================================\n",
           marg, "");
    printw("%*s  CONCEITO %d/%d: %s\n", marg, "", indice + 1, total, c->titulo);
    printw("%*s========================================================================\n\n",
           marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    /* Explicação */
    attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    printw("%*s[O QUE E]\n", marg, "");
    attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    imprimir_bloco(marg + 2, c->explicacao);
    printw("\n");
    attroff(COLOR_PAIR(PAR_NORMAL));

    /* Trecho de código real */
    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    printw("%*s[TRECHO REAL DO PROJETO]\n", marg, "");
    attroff(A_BOLD);
    imprimir_bloco(marg + 2, c->codigo);
    printw("\n");
    attroff(COLOR_PAIR(PAR_VERDE));

    /* Onde ver no código */
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s[ONDE VER NO PROJETO]\n", marg, "");
    attroff(A_BOLD);
    printw("%*s  %s\n\n", marg, "", c->onde_ver);
    attroff(COLOR_PAIR(PAR_CIANO));

    attron(COLOR_PAIR(PAR_NORMAL));
    ui_centralizado(largura, "setas esq/dir = anterior/proximo | qualquer outra tecla = voltar");
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();
}
