/**
 * @file didatico.h
 * @brief Algoritmos didáticos em C11 puro para ensino de APC (separados do jogo).
 *
 * Contém implementações comentadas e testáveis de:
 *  - Busca binária com registro passo a passo (Etapa 3)
 *  - Embaralhamento Fisher-Yates com registro passo a passo (Etapa 3)
 */
#ifndef DIDATICO_H
#define DIDATICO_H

#include <stddef.h>
#include "tipos.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Busca Binária passo a passo ────────────────────────────────────────── */

#define MAX_PASSOS_BUSCA 16

/**
 * @brief Um passo da busca binária, gravado para exibição didática.
 */
typedef struct {
    int         inicio;       /**< Índice inicial do intervalo ativo        */
    int         meio;         /**< Índice central testado neste passo       */
    int         fim;          /**< Índice final do intervalo ativo          */
    int         comparacao;   /**< Resultado de strcmp(lista[meio], alvo)   */
    const char *palavra_meio; /**< Palavra encontrada em lista[meio]        */
} PassoBuscaBinaria;


#ifdef __cplusplus
}
#endif

#endif /* DIDATICO_H */
