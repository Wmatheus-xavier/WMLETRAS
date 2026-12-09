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

/**
 * @brief Executa busca binária em uma lista ordenada e registra cada passo.
 *
 * @param lista       Vetor ordenado de strings (em ordem alfabética crescente).
 * @param n           Quantidade de elementos em @p lista.
 * @param alvo        Palavra procurada.
 * @param passos      Vetor de saída para os passos (pode ser NULL).
 * @param max_passos  Capacidade de @p passos.
 * @param qtd_passos  Saída: número de passos executados (pode ser NULL).
 * @return Índice do elemento encontrado, ou -1 se não existir na lista.
 */
int didatico_busca_binaria(const char *const  lista[],
                           int                n,
                           const char        *alvo,
                           PassoBuscaBinaria *passos,
                           int                max_passos,
                           int               *qtd_passos);

/* ── Fisher-Yates passo a passo ─────────────────────────────────────────── */

#define MAX_PASSOS_EMBARALHAR MAX_LETRAS

/**
 * @brief Uma troca (i <-> j) do algoritmo de embaralhamento Fisher-Yates.
 */
typedef struct {
    int  i;                    /**< Índice atual percorrido de trás para frente */
    int  j;                    /**< Índice sorteado em [0..i]                   */
    char antes[MAX_LETRAS];    /**< Estado do vetor ANTES da troca              */
    char depois[MAX_LETRAS];   /**< Estado do vetor DEPOIS da troca             */
} PassoFisherYates;

/**
 * @brief Embaralha uma string usando Fisher-Yates e registra cada troca.
 *
 * Usa uma semente explícita para permitir reprodução determinística em testes
 * e demonstrações em sala de aula.
 *
 * @param letras_originais String original (não modificada).
 * @param semente          Semente inteira para o sorteio de índices.
 * @param resultado        Buffer de saída com o vetor embaralhado.
 * @param tam_resultado    Tamanho em bytes de @p resultado.
 * @param passos           Vetor de saída com cada troca (pode ser NULL).
 * @param max_passos       Capacidade de @p passos.
 * @return Quantidade de passos registrados.
 */
int didatico_fisher_yates(const char       *letras_originais,
                          unsigned int      semente,
                          char             *resultado,
                          size_t            tam_resultado,
                          PassoFisherYates *passos,
                          int               max_passos);

/* ── Alocação dinâmica + Insertion Sort: Ranking em memória (Etapa 4) ───── */

/**
 * @brief Ranking dinâmico em memória (cresce sob demanda com malloc/realloc).
 *
 * Diferente de ArquivoRanking (que usa vetor fixo de MAX_RANKING entradas),
 * esta estrutura demonstra alocação dinâmica no heap e liberação com free().
 */
typedef struct {
    EntradaRanking *dados;      /**< Vetor alocado dinamicamente no heap     */
    int             qtd;        /**< Entradas atualmente armazenadas         */
    int             capacidade; /**< Capacidade atual antes do realloc       */
} RankingDinamico;

/** @brief Inicializa o ranking dinâmico alocando @p capacidade_inicial vagas. */
int ranking_dinamico_iniciar(RankingDinamico *r, int capacidade_inicial);

/** @brief Insere uma entrada, dobrando a capacidade com realloc se necessário. */
int ranking_dinamico_adicionar(RankingDinamico *r, const char *nome, int pontos);

/** @brief Ordena as entradas em ordem decrescente de pontos usando Insertion Sort. */
void ranking_dinamico_ordenar(RankingDinamico *r);

/** @brief Libera a memória alocada no heap com free() e zera a struct. */
void ranking_dinamico_liberar(RankingDinamico *r);

/* ── Recursão: Permutações de palavra curta (Etapa 4) ───────────────────── */

#define MAX_LEN_PERMUTACAO 5    /**< Limite didático: 5! = 120 permutações   */
#define MAX_PERMUTACOES    120

/**
 * @brief Gera recursivamente todas as permutações de uma palavra de até 5 letras.
 *
 * @param palavra  Palavra de entrada (1 a MAX_LEN_PERMUTACAO caracteres).
 * @param saida    Matriz de saída onde cada linha recebe uma permutação.
 * @return Total de permutações geradas (n!), ou 0 se @p palavra for vazia ou > 5 chars.
 */
int didatico_gerar_permutacoes(const char *palavra,
                               char        saida[MAX_PERMUTACOES][MAX_LEN_PERMUTACAO + 1]);

/* ── Aritmética de ponteiros sobre string (Etapa 4) ─────────────────────── */

/**
 * @brief Conta vogais e tamanho de uma string usando apenas aritmética de ponteiros.
 *
 * @param texto        String terminada em '\0'.
 * @param tamanho_out  Saída opcional: comprimento calculado por (fim - inicio).
 * @return Quantidade de vogais (A, E, I, O, U) encontradas.
 */
int didatico_contar_vogais_ponteiro(const char *texto, int *tamanho_out);

/* ── Progressão pedagógica e relatório final da partida (Etapa 5) ───────── */

#define NUM_GRUPOS_PEDAGOGICOS 5

/**
 * @brief Conceito de APC associado a um grupo de fases da campanha CLI.
 */
typedef struct {
    int         id;        /**< Índice do grupo (0 a 4)                  */
    const char *faixa;     /**< Ex: "Fases 1-3"                          */
    const char *conceito;  /**< Ex: "Lacos e Variaveis"                  */
    const char *mensagem;  /**< Dica curta exibida no início da fase     */
} GrupoPedagogico;

/**
 * @brief Acumula os conceitos vistos e erros por tipo ao longo da partida.
 */
typedef struct {
    int grupos_vistos[NUM_GRUPOS_PEDAGOGICOS];
    int acertos;
    int erros_letra_insuficiente;
    int erros_caract_invalido;
    int erros_fora_dicionario;
    int erros_palavra_nao_alvo;
} RelatorioPartida;

/** @brief Retorna o grupo pedagógico para a fase @p num_fase (1 a 15+). */
const GrupoPedagogico *didatico_grupo_da_fase(int num_fase);

/** @brief Retorna o grupo pedagógico pelo seu índice (0 a NUM_GRUPOS_PEDAGOGICOS-1). */
const GrupoPedagogico *didatico_grupo_por_id(int id);

/** @brief Zera os contadores do relatório no início de uma partida. */
void relatorio_iniciar(RelatorioPartida *rel);

/** @brief Marca como visto o conceito correspondente à fase @p num_fase (1-based). */
void relatorio_registrar_fase(RelatorioPartida *rel, int num_fase);

/**
 * @brief Classifica e contabiliza uma tentativa incorreta por tipo de erro.
 *
 * Ordem de diagnóstico:
 *  1. Caractere inválido (fora de A-Z)
 *  2. Letra insuficiente na roda (freq[letra] < 0)
 *  3. Palavra fora do dicionário
 *  4. Palavra válida que não faz parte da lista-alvo da fase
 */
void relatorio_registrar_erro(RelatorioPartida *rel,
                              const char       *letras_roda,
                              const char       *tentativa,
                              int               fora_do_dicionario);

/** @brief Sugere um conceito de APC para revisão com base nos erros da partida. */
const char *relatorio_conceito_sugerido(const RelatorioPartida *rel);

#ifdef __cplusplus
}
#endif

#endif /* DIDATICO_H */
