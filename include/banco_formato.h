/**
 * @file banco_formato.h
 * @brief Especificacao do formato binario compacto .wmdb (WMLETRAS Database).
 *
 * Compativel com C11 e C++17.
 *
 * Layout do cabecalho de 48 bytes (todos os inteiros em little-endian):
 *   [0..3]   char[4]  magic ("WMDB")
 *   [4..7]   uint32_t versao (= 1)
 *   [8..11]  uint32_t total_palavras_completas (Camada 1)
 *   [12..15] uint32_t total_blocos (Camada 1, blocos de ate WMDB_BLOCK_SIZE)
 *   [16..19] uint32_t block_size (= 64)
 *   [20..23] uint32_t total_palavras_comuns (Camada 2)
 *   [24..27] uint32_t camada1_comp_bytes (tamanho do payload 1 comprimido com zlib)
 *   [28..31] uint32_t camada1_raw_bytes  (tamanho do payload 1 descomprimido)
 *   [32..35] uint32_t camada2_comp_bytes (tamanho do payload 2 comprimido com zlib)
 *   [36..39] uint32_t camada2_raw_bytes  (tamanho do payload 2 descomprimido)
 *   [40..43] uint32_t crc32_camada1      (zlib.crc32(raw1) & 0xFFFFFFFF)
 *   [44..47] uint32_t crc32_camada2      (zlib.crc32(raw2) & 0xFFFFFFFF)
 *
 * Apos os 48 bytes do cabecalho seguem:
 *   - payload1: camada1_comp_bytes bytes (zlib stream de raw1)
 *   - payload2: camada2_comp_bytes bytes (zlib stream de raw2)
 *
 * Formato de raw1 (Camada 1 - validacao completa):
 *   Blocos de ate WMDB_BLOCK_SIZE (64) palavras ASCII A-Z ordenadas estritamente
 *   em ordem crescente. Em cada bloco:
 *     - Primeira palavra: uint8_t lcp = 0, uint8_t suf_len = len(w), suf_len bytes ASCII.
 *     - Demais palavras:  uint8_t lcp, uint8_t suf_len, suf_len bytes ASCII.
 *
 * Formato de raw2 (Camada 2 - palavras comuns para geracao de fases):
 *   Registros ordenados estritamente por norm ASCII crescente:
 *     - uint8_t norm_len
 *     - uint8_t disp_len (0 se a forma sem acento existe; <= 48 caso contrario)
 *     - uint8_t tier     (WMDB_TIER_NUCLEO = 1 ou WMDB_TIER_COMUM = 2)
 *     - norm_len bytes ASCII A-Z
 *     - disp_len bytes UTF-8 maiusculo (somente se disp_len > 0)
 */
#ifndef BANCO_FORMATO_H
#define BANCO_FORMATO_H

#include <stdint.h>

#define WMDB_MAGIC_0        'W'
#define WMDB_MAGIC_1        'M'
#define WMDB_MAGIC_2        'D'
#define WMDB_MAGIC_3        'B'

#define WMDB_VERSAO         1u
#define WMDB_HEADER_BYTES   48u
#define WMDB_BLOCK_SIZE     64u
#define WMDB_MAX_PALAVRA    32u

#define WMDB_CAMINHO_PADRAO "data/dicionario_ptbr.wmdb"

#define WMDB_TIER_NUCLEO    1u
#define WMDB_TIER_COMUM     2u

typedef struct {
    uint8_t  magic[4];
    uint32_t versao;
    uint32_t total_palavras_completas;
    uint32_t total_blocos;
    uint32_t block_size;
    uint32_t total_palavras_comuns;
    uint32_t camada1_comp_bytes;
    uint32_t camada1_raw_bytes;
    uint32_t camada2_comp_bytes;
    uint32_t camada2_raw_bytes;
    uint32_t crc32_camada1;
    uint32_t crc32_camada2;
} WmdbHeader;

#endif /* BANCO_FORMATO_H */
