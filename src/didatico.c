/**
 * @file didatico.c
 * @brief Implementação em C11 puro dos algoritmos didáticos de APC.
 */
#include "didatico.h"

#include <string.h>

/* ── Busca Binária passo a passo ────────────────────────────────────────── */

int didatico_busca_binaria(const char *const  lista[],
                           int                n,
                           const char        *alvo,
                           PassoBuscaBinaria *passos,
                           int                max_passos,
                           int               *qtd_passos) {
    int inicio = 0;
    int fim    = n - 1;
    int total  = 0;

    if (!lista || !alvo || n <= 0) {
        if (qtd_passos) *qtd_passos = 0;
        return -1;
    }

    /* Enquanto houver pelo menos um elemento no intervalo [inicio, fim] */
    while (inicio <= fim) {
        /* Evita overflow de (inicio + fim) em listas muito grandes */
        int meio = inicio + (fim - inicio) / 2;
        int cmp  = strcmp(lista[meio], alvo);

        if (passos && total < max_passos) {
            passos[total].inicio       = inicio;
            passos[total].meio         = meio;
            passos[total].fim          = fim;
            passos[total].comparacao   = cmp;
            passos[total].palavra_meio = lista[meio];
        }
        total++;

        if (cmp == 0) {
            /* Achou exatamente no meio! */
            if (qtd_passos) *qtd_passos = total;
            return meio;
        }
        if (cmp < 0) {
            /* lista[meio] vem ANTES de alvo: descarta metade esquerda */
            inicio = meio + 1;
        } else {
            /* lista[meio] vem DEPOIS de alvo: descarta metade direita */
            fim = meio - 1;
        }
    }

    if (qtd_passos) *qtd_passos = total;
    return -1;
}

/* ── Fisher-Yates passo a passo ─────────────────────────────────────────── */

/* Gerador pseudoaleatório linear congruente simples (não altera rand() global) */
static unsigned int proximo_aleatorio(unsigned int *estado) {
    *estado = (*estado) * 1103515245u + 12345u;
