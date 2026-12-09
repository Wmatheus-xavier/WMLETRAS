/**
 * @file fases.h
 * @brief Carregamento e validação das fases a partir de entrada.txt.
 */
#ifndef FASES_H
#define FASES_H

#include <stddef.h>
#include "tipos.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Motivo detalhado retornado pela validação de letras da roda.
 */
typedef enum {
    MOTIVO_VALIDACAO_OK                 = 0, /**< Todas as letras existem na roda */
    MOTIVO_VALIDACAO_CARACT_INVALIDO    = 1, /**< Contém caractere fora de A-Z    */
    MOTIVO_VALIDACAO_LETRA_INSUFICIENTE = 2  /**< Usa alguma letra mais vezes que a roda tem */
} MotivoValidacao;

/**
 * @brief Carrega as fases de @p caminho para o estado do jogo.
 *
 * Respeita os limites MAX_FASES e MAX_RESPOSTAS. Respostas são convertidas
 * para maiúsculas na leitura. Linhas com apenas "-" são separadores e
 * ignoradas.
 *
 * @param caminho  Caminho para o arquivo de fases (ex: "data/entrada.txt").
 * @param estado   Ponteiro para o EstadoJogo a preencher.
 * @return Número de fases carregadas (0 indica falha).
 */
int fases_carregar(const char *caminho, EstadoJogo *estado);

/**
 * @brief Reinicia os acertos de todas as fases para 0.
 *
 * Deve ser chamado ao iniciar uma nova partida para não acumular
 * acertos de partidas anteriores.
 *
 * @param estado Ponteiro para o EstadoJogo.
 */
void fases_reiniciar_acertos(EstadoJogo *estado);

int resposta_valida_verbosa(const char *letras,
                            const char *palavra,
                            char       *explicacao,
                            size_t      tam_explicacao);

#ifdef __cplusplus
}
#endif

#endif /* FASES_H */
