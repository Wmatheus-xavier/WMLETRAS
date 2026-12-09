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

    TEST("glossario: possui pelo menos 11 conceitos de APC") {
        ASSERT(total >= 11);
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

int main(void) {
    printf("=== Testes: didatico ===\n");
    test_glossario_conceitos();
    test_busca_binaria_didatica();
    test_fisher_yates_didatico();
    return test_relatorio();
}
