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

/**
 * @brief Versão verbosa de resposta_valida: valida e explica o algoritmo.
 *
 * Reaproveita internamente a mesma função de validação por vetor de frequência
 * freq[26] usada ao carregar fases, sem duplicar a regra de negócio.
 * Preenche @p explicacao (em ASCII puro, seguro para ncurses) descrevendo:
 * - As frequências iniciais das letras da roda
 * - Cada decremento de freq[letra] passo a passo
 * - O ponto exato de rejeição, caso a palavra seja inválida
 *
 * @param letras          Letras disponíveis na roda.
 * @param palavra         Palavra a validar.
 * @param explicacao      Buffer de saída (pode ser NULL se só quiser o retorno).
 * @param tam_explicacao  Tamanho em bytes de @p explicacao.
 * @return 1 se pode ser formada pelas letras da roda, 0 caso contrário.
 */
int resposta_valida_verbosa(const char *letras,
                            const char *palavra,
                            char       *explicacao,
                            size_t      tam_explicacao);

/**
 * @brief Classifica o motivo da validação pelas letras da roda.
 *
 * @param letras   Letras disponíveis na roda.
 * @param palavra  Palavra a analisar.
 * @return MOTIVO_VALIDACAO_OK, MOTIVO_VALIDACAO_CARACT_INVALIDO ou
 *         MOTIVO_VALIDACAO_LETRA_INSUFICIENTE.
 */
MotivoValidacao resposta_motivo_validacao(const char *letras,
                                          const char *palavra);

#ifdef __cplusplus
}
#endif

#endif /* FASES_H */
