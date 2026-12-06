/**
 * @file dict.h
 * @brief Interface C para o dicionário PT-BR (ponte para DicionarioPTBR em C++17).
 */
#ifndef DICT_H
#define DICT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Inicializa/carrega o dicionário a partir do arquivo .wmdb informado.
 *        Se caminho_wmdb for NULL ou vazio, utiliza o carregamento padrão.
 * @return 1 se carregado do banco .wmdb com sucesso, 0 caso contrário.
 */
int dict_inicializar(const char *caminho_wmdb);

/**
 * @brief Verifica se @p palavra existe no dicionário (aceita acentos UTF-8 e minúsculas).
 * @return 1 se existe, 0 caso contrário.
 */
int dict_existe(const char *palavra);

/**
 * @brief Verifica se existe ao menos uma palavra no dicionário começando com @p prefixo.
 * @return 1 se existe prefixo, 0 caso contrário.
 */
int dict_existe_prefixo(const char *prefixo);

/**
 * @brief Retorna o total de palavras carregadas na Camada 1 do dicionário.
 */
size_t dict_total_palavras(void);

/**
 * @brief Retorna 1 se o dicionário foi carregado de um arquivo .wmdb, 0 se fallback.
 */
int dict_carregado_do_banco(void);

/**
 * @brief Normaliza @p entrada (UTF-8 PT-BR -> ASCII A-Z maiúsculo sem acentos) para @p saida.
 */
void dict_normalizar(const char *entrada, char *saida, size_t tam_saida);

#ifdef __cplusplus
}
#endif

#endif /* DICT_H */
