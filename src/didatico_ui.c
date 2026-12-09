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

