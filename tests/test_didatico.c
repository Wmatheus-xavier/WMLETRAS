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
}

int main(void) {
    printf("=== Testes: didatico ===\n");
    test_glossario_conceitos();
    return test_relatorio();
}
