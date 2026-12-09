/**
 * @file didatico.c
 * @brief Implementação em C11 puro dos algoritmos didáticos de APC.
 */
#include "didatico.h"
#include "fases.h"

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
    r->dados      = NULL;
    r->qtd        = 0;
    r->capacidade = 0;
}

/* ── Recursão: Permutações de palavra curta (Etapa 4) ───────────────────── */

static void trocar_chars(char *a, char *b) {
    char tmp = *a;
    *a = *b;
    *b = tmp;
}

/**
 * @brief Função recursiva que fixa um caractere por nível até chegar ao fim.
 *
 * Caso base: inicio == fim (a permutação está completa e é gravada na saída).
 * Passo recursivo: troca atual[inicio] com cada posição k >= inicio, chama a
 * si mesma para (inicio + 1) e desfaz a troca ao voltar (backtracking).
 */
static void permutar_rec(char *atual,
                         int   inicio,
                         int   fim,
                         char  saida[MAX_PERMUTACOES][MAX_LEN_PERMUTACAO + 1],
                         int  *total) {
    if (inicio == fim) {
        if (*total < MAX_PERMUTACOES) {
            strncpy(saida[*total], atual, MAX_LEN_PERMUTACAO);
            saida[*total][MAX_LEN_PERMUTACAO] = '\0';
            (*total)++;
        }
        return;
    }

    for (int k = inicio; k <= fim; k++) {
        trocar_chars(&atual[inicio], &atual[k]);
        permutar_rec(atual, inicio + 1, fim, saida, total);
        trocar_chars(&atual[inicio], &atual[k]); /* desfaz para testar o próximo */
    }
}

int didatico_gerar_permutacoes(const char *palavra,
                               char        saida[MAX_PERMUTACOES][MAX_LEN_PERMUTACAO + 1]) {
    if (!palavra || !saida) return 0;

    size_t len = strlen(palavra);
    if (len == 0 || len > MAX_LEN_PERMUTACAO) return 0;

    char copia[MAX_LEN_PERMUTACAO + 1];
    memcpy(copia, palavra, len + 1);

    int total = 0;
    permutar_rec(copia, 0, (int)len - 1, saida, &total);
    return total;
}

/* ── Aritmética de ponteiros sobre string (Etapa 4) ─────────────────────── */

int didatico_contar_vogais_ponteiro(const char *texto, int *tamanho_out) {
    if (!texto) {
        if (tamanho_out) *tamanho_out = 0;
        return 0;
    }

    /* 'p' começa apontando para o endereço do primeiro caractere (texto[0]).
     * A cada volta, 'p++' avança 1 * sizeof(char) = 1 byte na memória,
     * até '*p' encontrar o terminador nulo '\0'. */
    const char *p = texto;
    int vogais = 0;

    while (*p != '\0') {
        int c = toupper((unsigned char)*p);
        if (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U') {
            vogais++;
        }
        p++;
    }

    /* Subtração de ponteiros no mesmo vetor retorna a distância em elementos */
    if (tamanho_out) {
        *tamanho_out = (int)(p - texto);
    }
    return vogais;
}

/* ── Progressão pedagógica e relatório final da partida (Etapa 5) ───────── */

static const GrupoPedagogico GRUPOS_PEDAGOGICOS[NUM_GRUPOS_PEDAGOGICOS] = {
    {
        0,
        "Fases 1-3",
        "Lacos e Variaveis",
        "Destaque: o loop while controla fases e tentativas enquanto variaveis guardam pontos e acertos."
    },
    {
        1,
        "Fases 4-6",
        "Vetores e Strings",
        "Destaque: o vetor freq[26] valida cada letra da string digitada sem permitir repeticoes indevidas."
    },
    {
        2,
        "Fases 7-9",
        "Funcoes e Structs",
        "Destaque: cada Fase e EstadoJogo sao structs passadas por ponteiro entre funcoes modulares."
    },
    {
        3,
        "Fases 10-12",
        "Arquivos (Texto e Binario)",
        "Destaque: fases vem de data/entrada.txt (fscanf) e o ranking e salvo em ranking.bin (fwrite)."
    },
    {
        4,
        "Fases 13-15",
        "Busca e Ordenacao",
        "Destaque: o dicionario usa busca binaria O(log n) e o ranking ordena pontuacoes do maior ao menor."
    }
};

const GrupoPedagogico *didatico_grupo_por_id(int id) {
    if (id < 0 || id >= NUM_GRUPOS_PEDAGOGICOS) return NULL;
    return &GRUPOS_PEDAGOGICOS[id];
}

const GrupoPedagogico *didatico_grupo_da_fase(int num_fase) {
    if (num_fase <= 3)  return &GRUPOS_PEDAGOGICOS[0];
    if (num_fase <= 6)  return &GRUPOS_PEDAGOGICOS[1];
    if (num_fase <= 9)  return &GRUPOS_PEDAGOGICOS[2];
    if (num_fase <= 12) return &GRUPOS_PEDAGOGICOS[3];
    return &GRUPOS_PEDAGOGICOS[4];
}

void relatorio_iniciar(RelatorioPartida *rel) {
    if (!rel) return;
    memset(rel, 0, sizeof(*rel));
}

void relatorio_registrar_fase(RelatorioPartida *rel, int num_fase) {
    if (!rel) return;
    const GrupoPedagogico *g = didatico_grupo_da_fase(num_fase);
    if (g && g->id >= 0 && g->id < NUM_GRUPOS_PEDAGOGICOS) {
        rel->grupos_vistos[g->id] = 1;
    }
}

void relatorio_registrar_erro(RelatorioPartida *rel,
                              const char       *letras_roda,
                              const char       *tentativa,
                              int               fora_do_dicionario) {
    if (!rel) return;

    MotivoValidacao motivo = resposta_motivo_validacao(letras_roda, tentativa);
    if (motivo == MOTIVO_VALIDACAO_CARACT_INVALIDO) {
        rel->erros_caract_invalido++;
    } else if (motivo == MOTIVO_VALIDACAO_LETRA_INSUFICIENTE) {
        rel->erros_letra_insuficiente++;
    } else if (fora_do_dicionario) {
        rel->erros_fora_dicionario++;
    } else {
        rel->erros_palavra_nao_alvo++;
    }
}

const char *relatorio_conceito_sugerido(const RelatorioPartida *rel) {
    if (!rel) return "Vetor (Array) - freq[26] em src/fases.c";

    /* Prioriza o tipo de erro mais frequente na partida */
    if (rel->erros_caract_invalido > 0 &&
        rel->erros_caract_invalido >= rel->erros_letra_insuficiente &&
        rel->erros_caract_invalido >= rel->erros_fora_dicionario) {
        return "String em C e validacao de caracteres (src/fases.c:validar_com_frequencia)";
    }
    if (rel->erros_letra_insuficiente > 0 &&
        rel->erros_letra_insuficiente >= rel->erros_fora_dicionario) {
        return "Vetor de frequencia freq[26] (src/fases.c:validar_com_frequencia)";
    }
    if (rel->erros_fora_dicionario > 0) {
        return "Busca Binaria no dicionario (src/didatico.c:didatico_busca_binaria)";
    }
    if (rel->erros_palavra_nao_alvo > 0) {
        return "Matriz de strings respostas[][] (src/jogo.c:avaliar_tentativa)";
    }
    return "Alocacao Dinamica e Recursao (src/didatico.c) - parabens, partida sem erros!";
}
