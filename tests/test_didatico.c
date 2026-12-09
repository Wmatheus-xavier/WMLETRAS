/**
 * @file test_didatico.c
 * @brief Testes unitários dos módulos didáticos de APC (glossário, algoritmos e progressão).
 */
#include "test_framework.h"
#include "conceitos.h"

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



int main(void) {
    printf("=== Testes: didatico ===\n");
    test_glossario_conceitos();
    return test_relatorio();
}
