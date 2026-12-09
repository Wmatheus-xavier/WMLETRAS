/**
 * @file conceitos.h
 * @brief Glossário de conceitos de Algoritmos e Programação de Computadores (APC).
 *
 * Mantém todos os verbetes centralizados em um vetor de structs, separado da
 * interface gráfica/ncurses para facilitar leitura, manutenção e testes.
 */
#ifndef CONCEITOS_H
#define CONCEITOS_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Representa uma entrada do glossário de conceitos de APC.
 */
typedef struct {
    const char *titulo;      /**< Nome curto exibido na lista do menu      */
    const char *explicacao;  /**< Explicação em 2-3 linhas para iniciantes */
    const char *codigo;      /**< Trecho curto de código real do projeto   */
    const char *onde_ver;    /**< Referência "arquivo:funcao" no projeto   */
} ConceitoAPC;

/**
 * @brief Retorna a quantidade total de conceitos cadastrados no glossário.
 */
int conceitos_total(void);

/**
 * @brief Retorna um ponteiro somente-leitura para o conceito de índice @p idx.
 *
 * @param idx Índice entre 0 e conceitos_total() - 1.
 * @return Ponteiro para ConceitoAPC ou NULL se @p idx estiver fora dos limites.
 */
const ConceitoAPC *conceitos_obter(int idx);

#ifdef __cplusplus
}
#endif

#endif /* CONCEITOS_H */
