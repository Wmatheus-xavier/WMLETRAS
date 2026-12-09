/**
 * @file didatico.c
 * @brief Implementação em C11 puro dos algoritmos didáticos de APC.
 */
#include "didatico.h"

#include <ctype.h>
#include <stdlib.h>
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
    return (*estado >> 16) & 0x7FFFu;
}

int didatico_fisher_yates(const char       *letras_originais,
                          unsigned int      semente,
                          char             *resultado,
                          size_t            tam_resultado,
                          PassoFisherYates *passos,
                          int               max_passos) {
    if (!letras_originais || !resultado || tam_resultado == 0) return 0;

    /* Copia com limite seguro para não invadir memória */
    size_t n = strlen(letras_originais);
    if (n >= tam_resultado) n = tam_resultado - 1;
    if (n >= MAX_LETRAS)    n = MAX_LETRAS - 1;
    memcpy(resultado, letras_originais, n);
    resultado[n] = '\0';

    if (n <= 1) return 0;

    unsigned int rng = (semente == 0) ? 1u : semente;
    int total = 0;

    /* Percorre do último índice (n - 1) até 1, sorteando j em [0..i] */
    for (int i = (int)n - 1; i > 0; i--) {
        int j = (int)(proximo_aleatorio(&rng) % (unsigned int)(i + 1));

        if (passos && total < max_passos) {
            passos[total].i = i;
            passos[total].j = j;
            memcpy(passos[total].antes, resultado, n + 1);
        }

        /* Troca os elementos nas posições i e j */
        char tmp     = resultado[i];
        resultado[i] = resultado[j];
        resultado[j] = tmp;

        if (passos && total < max_passos) {
            memcpy(passos[total].depois, resultado, n + 1);
            total++;
        }
    }

    return total;
}

/* ── Alocação dinâmica + Insertion Sort: Ranking em memória (Etapa 4) ───── */

int ranking_dinamico_iniciar(RankingDinamico *r, int capacidade_inicial) {
    if (!r) return 0;
    if (capacidade_inicial < 1) capacidade_inicial = 4;

    /* malloc reserva um bloco contínuo de memória no heap */
    r->dados = (EntradaRanking *)malloc((size_t)capacidade_inicial * sizeof(EntradaRanking));
    if (!r->dados) {
        r->qtd        = 0;
        r->capacidade = 0;
        return 0;
    }

    r->qtd        = 0;
    r->capacidade = capacidade_inicial;
    return 1;
}

int ranking_dinamico_adicionar(RankingDinamico *r, const char *nome, int pontos) {
    if (!r || !r->dados) return 0;

    /* Se o vetor encheu, dobra a capacidade usando realloc */
    if (r->qtd >= r->capacidade) {
        int nova_cap = r->capacidade * 2;
        /* Usa ponteiro temporário: se realloc falhar, r->dados não se perde */
        EntradaRanking *novo = (EntradaRanking *)realloc(
            r->dados, (size_t)nova_cap * sizeof(EntradaRanking));
        if (!novo) return 0;
        r->dados      = novo;
        r->capacidade = nova_cap;
    }

    const char *nome_seguro = nome ? nome : "";
    strncpy(r->dados[r->qtd].nome, nome_seguro, MAX_NOME - 1);
    r->dados[r->qtd].nome[MAX_NOME - 1] = '\0';
    r->dados[r->qtd].pontos = pontos;
    r->qtd++;
    return 1;
}

void ranking_dinamico_ordenar(RankingDinamico *r) {
    if (!r || !r->dados || r->qtd <= 1) return;

    /* Insertion Sort (ordem decrescente de pontos):
     * A cada passo i, insere a 'chave' na posição correta do prefixo [0..i-1],
     * deslocando entradas com menos pontos uma casa para a direita. */
    for (int i = 1; i < r->qtd; i++) {
        EntradaRanking chave = r->dados[i];
        int j = i - 1;

        while (j >= 0 && r->dados[j].pontos < chave.pontos) {
            r->dados[j + 1] = r->dados[j];
            j--;
        }
        r->dados[j + 1] = chave;
    }
}

void ranking_dinamico_liberar(RankingDinamico *r) {
    if (!r) return;
    /* free devolve o bloco ao sistema; zerar o ponteiro evita uso após free */
    free(r->dados);
