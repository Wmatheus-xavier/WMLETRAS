/**
 * @file test_didatico.c
 * @brief Testes unitários dos módulos didáticos de APC (glossário, algoritmos e progressão).
 */
#include "test_framework.h"
#include "conceitos.h"
#include "didatico.h"

#include <stdio.h>
#include <string.h>

static void test_glossario_conceitos(void) {
    int total = conceitos_total();

    TEST("glossario: possui todos os 15 conceitos de APC") {
        ASSERT(total >= 15);
    }

    TEST("glossario: todas as entradas tem campos preenchidos") {
        for (int i = 0; i < total; i++) {
            const ConceitoAPC *c = conceitos_obter(i);
            ASSERT(c != NULL);
            ASSERT(c->titulo != NULL && strlen(c->titulo) > 0);
            ASSERT(c->explicacao != NULL && strlen(c->explicacao) > 0);
            ASSERT(c->codigo != NULL && strlen(c->codigo) > 0);
            ASSERT(c->onde_ver != NULL && strlen(c->onde_ver) > 0);
        }
    }

    TEST("glossario: indices invalidos retornam NULL") {
        ASSERT(conceitos_obter(-1) == NULL);
        ASSERT(conceitos_obter(total) == NULL);
        ASSERT(conceitos_obter(999) == NULL);
    }
}

static void test_busca_binaria_didatica(void) {
    static const char *const lista[] = {
        "AGUA", "AMOR", "ARCO", "CAMA", "LIMA", "PIANO", "RATO", "VELA"
    };
    const int n = 8;
    PassoBuscaBinaria passos[MAX_PASSOS_BUSCA];
    int qtd = 0;

    TEST("busca binaria: encontra elemento existente e encolhe intervalo") {
        int idx = didatico_busca_binaria(lista, n, "PIANO", passos, MAX_PASSOS_BUSCA, &qtd);
        ASSERT_EQ(idx, 5);
        ASSERT(qtd >= 1 && qtd <= 4);
        ASSERT_EQ(passos[0].inicio, 0);
        ASSERT_EQ(passos[0].fim, 7);
        ASSERT_EQ(passos[qtd - 1].meio, 5);
        ASSERT_EQ(passos[qtd - 1].comparacao, 0);
    }

    TEST("busca binaria: retorna -1 quando palavra nao existe") {
        int idx = didatico_busca_binaria(lista, n, "ZEBRA", passos, MAX_PASSOS_BUSCA, &qtd);
        ASSERT_EQ(idx, -1);
        ASSERT(qtd >= 1);
    }
}

static void test_fisher_yates_didatico(void) {
    char res[MAX_LETRAS];
    PassoFisherYates passos[MAX_PASSOS_EMBARALHAR];

    TEST("fisher-yates: preserva exatamente as mesmas letras (permutacao)") {
        const char *orig = "AMORES";
        int qtd = didatico_fisher_yates(orig, 42u, res, sizeof(res),
                                        passos, MAX_PASSOS_EMBARALHAR);
        ASSERT_EQ(qtd, 5);
        ASSERT_EQ((int)strlen(res), (int)strlen(orig));

        int freq_orig[26] = {0};
        int freq_res[26]  = {0};
        for (int i = 0; orig[i]; i++) freq_orig[orig[i] - 'A']++;
        for (int i = 0; res[i];  i++) freq_res[res[i] - 'A']++;
        for (int c = 0; c < 26; c++) {
            ASSERT_EQ(freq_orig[c], freq_res[c]);
        }

        /* O estado 'depois' do último passo deve bater com o resultado final */
        ASSERT_STR_EQ(passos[qtd - 1].depois, res);
    }
}

static void test_ranking_dinamico_e_insertion_sort(void) {
    RankingDinamico r;

    TEST("ranking dinamico: malloc, multiplos reallocs, insertion sort e free") {
        ASSERT_EQ(ranking_dinamico_iniciar(&r, 2), 1);
        ASSERT_EQ(r.capacidade, 2);

        ASSERT_EQ(ranking_dinamico_adicionar(&r, "Ana",    200), 1);
        ASSERT_EQ(ranking_dinamico_adicionar(&r, "Bruno",  500), 1);
        ASSERT_EQ(ranking_dinamico_adicionar(&r, "Carla",  100), 1); /* dispara realloc -> 4 */
        ASSERT_EQ(ranking_dinamico_adicionar(&r, "Diego",  900), 1);
        ASSERT_EQ(ranking_dinamico_adicionar(&r, "Elisa",  350), 1); /* dispara realloc -> 8 */

        ASSERT_EQ(r.qtd, 5);
        ASSERT(r.capacidade >= 5);

        ranking_dinamico_ordenar(&r);

        ASSERT_STR_EQ(r.dados[0].nome, "Diego");
        ASSERT_EQ(r.dados[0].pontos, 900);
        ASSERT_STR_EQ(r.dados[1].nome, "Bruno");
        ASSERT_EQ(r.dados[1].pontos, 500);
        ASSERT_STR_EQ(r.dados[2].nome, "Elisa");
        ASSERT_EQ(r.dados[2].pontos, 350);
        ASSERT_STR_EQ(r.dados[3].nome, "Ana");
        ASSERT_EQ(r.dados[3].pontos, 200);
        ASSERT_STR_EQ(r.dados[4].nome, "Carla");
        ASSERT_EQ(r.dados[4].pontos, 100);

        ranking_dinamico_liberar(&r);
        ASSERT(r.dados == NULL);
        ASSERT_EQ(r.qtd, 0);
        ASSERT_EQ(r.capacidade, 0);
    }
}

static void test_permutacoes_recursao(void) {
    char saida[MAX_PERMUTACOES][MAX_LEN_PERMUTACAO + 1];

    TEST("recursao: permutacoes de 3 letras gera 3! = 6") {
        int n = didatico_gerar_permutacoes("SOL", saida);
        ASSERT_EQ(n, 6);
    }

    TEST("recursao: permutacoes de 5 letras gera 5! = 120") {
        int n = didatico_gerar_permutacoes("LETRA", saida);
        ASSERT_EQ(n, 120);
    }

    TEST("recursao: rejeita palavra vazia ou maior que 5 letras") {
        ASSERT_EQ(didatico_gerar_permutacoes("", saida), 0);
        ASSERT_EQ(didatico_gerar_permutacoes("GRANDE", saida), 0);
    }
}

static void test_aritmetica_ponteiros(void) {
    int tam = 0;

    TEST("ponteiros: conta vogais e tamanho via p++ e (p - inicio)") {
        int v = didatico_contar_vogais_ponteiro("WMLETRAS", &tam);
        ASSERT_EQ(tam, 8);
        ASSERT_EQ(v, 2);
    }

    TEST("ponteiros: string vazia retorna 0") {
        int v = didatico_contar_vogais_ponteiro("", &tam);
        ASSERT_EQ(tam, 0);
        ASSERT_EQ(v, 0);
    }
}

static void test_progressao_e_relatorio(void) {
    TEST("progressao: mapeia grupos de fases 1-3, 4-6, 7-9, 10-12, 13-15") {
        ASSERT_EQ(didatico_grupo_da_fase(1)->id, 0);
        ASSERT_EQ(didatico_grupo_da_fase(3)->id, 0);
        ASSERT_EQ(didatico_grupo_da_fase(4)->id, 1);
        ASSERT_EQ(didatico_grupo_da_fase(6)->id, 1);
        ASSERT_EQ(didatico_grupo_da_fase(7)->id, 2);
        ASSERT_EQ(didatico_grupo_da_fase(10)->id, 3);
        ASSERT_EQ(didatico_grupo_da_fase(13)->id, 4);
        ASSERT_EQ(didatico_grupo_da_fase(15)->id, 4);
    }

    TEST("relatorio: contabiliza erros por tipo e sugere conceito") {
        RelatorioPartida rel;
        relatorio_iniciar(&rel);
        relatorio_registrar_fase(&rel, 1);
        relatorio_registrar_fase(&rel, 5);

        /* Letra insuficiente (2x) */
        relatorio_registrar_erro(&rel, "ACSR", "CASA", 0);
        relatorio_registrar_erro(&rel, "ACSR", "ARARA", 1);
        /* Caractere inválido (1x) */
        relatorio_registrar_erro(&rel, "ACSR", "CA1A", 1);
        /* Fora do dicionário (1x, mas letras existem na roda) */
        relatorio_registrar_erro(&rel, "ACSR", "SRCA", 1);

        ASSERT_EQ(rel.grupos_vistos[0], 1);
        ASSERT_EQ(rel.grupos_vistos[1], 1);
        ASSERT_EQ(rel.grupos_vistos[2], 0);
        ASSERT_EQ(rel.erros_letra_insuficiente, 2);
        ASSERT_EQ(rel.erros_caract_invalido, 1);
        ASSERT_EQ(rel.erros_fora_dicionario, 1);
        ASSERT(strstr(relatorio_conceito_sugerido(&rel), "freq[26]") != NULL);
    }
}

int main(void) {
    printf("=== Testes: didatico ===\n");
    test_glossario_conceitos();
    test_busca_binaria_didatica();
    test_fisher_yates_didatico();
    test_ranking_dinamico_e_insertion_sort();
    test_permutacoes_recursao();
    test_aritmetica_ponteiros();
    test_progressao_e_relatorio();
    return test_relatorio();
}
