/**
 * @file fases.c
 * @brief Carregamento e validação das fases do WMLETRAS a partir de entrada.txt.
 */
#include "fases.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* ── Helper seguro para montar texto sem estourar o buffer ──────────────── */

/**
 * @brief Concatena texto formatado ao final de @p buf respeitando @p tam.
 *
 * Por que existe? Porque snprintf retorna quantos bytes *gostaria* de escrever,
 * mesmo quando trunca. Se somássemos o retorno diretamente a *pos sem checar,
 * (tam - *pos) sofreria underflow e causaria escrita fora do buffer.
 */
static void anexar_fmt(char *buf, size_t tam, size_t *pos, const char *fmt, ...) {
    if (!buf || tam == 0 || *pos >= tam - 1) return;

    va_list args;
    va_start(args, fmt);
    int escrito = vsnprintf(buf + *pos, tam - *pos, fmt, args);
    va_end(args);

    if (escrito < 0) return;

    /* Avança *pos sem nunca ultrapassar o último byte antes do '\0' */
    if ((size_t)escrito >= tam - *pos) {
        *pos = tam - 1;
    } else {
        *pos += (size_t)escrito;
    }
}

/* ── Núcleo único da validação por vetor de frequência freq[26] ─────────── */

/**
 * @brief Núcleo único que valida @p palavra usando as letras de @p letras.
 *
 * Usa o vetor freq[26] (índice 0='A' .. 25='Z') para contar quantas vezes cada
 * letra aparece na roda e decrementa conforme percorre @p palavra.
 *
 * Quando @p explicacao != NULL, registra cada etapa em texto legível (ASCII).
 * Quando @p motivo_out != NULL, grava o motivo exato do resultado.
 *
 * @return 1 se todas as letras de @p palavra existem na roda, 0 caso contrário.
 */
static int validar_com_frequencia(const char      *letras,
                                  const char      *palavra,
                                  char            *explicacao,
                                  size_t           tam_explicacao,
                                  MotivoValidacao *motivo_out) {
    int freq[26]   = {0};
    int usadas[26] = {0};
    size_t pos     = 0;
    int detalhar   = (explicacao != NULL && tam_explicacao > 0);

    if (detalhar) explicacao[0] = '\0';

    /* 1. Conta a frequência de cada letra disponível na roda */
    for (int i = 0; letras[i] != '\0'; i++) {
        int ch  = toupper((unsigned char)letras[i]);
        int idx = ch - 'A';
        if (idx >= 0 && idx < 26) freq[idx]++;
    }

    if (detalhar) {
        anexar_fmt(explicacao, tam_explicacao, &pos, "Letras da roda:");
        for (int i = 0; i < 26; i++) {
            if (freq[i] > 0) {
                anexar_fmt(explicacao, tam_explicacao, &pos,
                           " %c=%d", 'A' + i, freq[i]);
            }
        }
        anexar_fmt(explicacao, tam_explicacao, &pos, "\n");
    }

    /* 2. Percorre cada letra da palavra e decrementa freq[idx] */
    for (int i = 0; palavra[i] != '\0'; i++) {
        int ch  = toupper((unsigned char)palavra[i]);
        int idx = ch - 'A';

        if (idx < 0 || idx >= 26) {
            if (detalhar) {
                anexar_fmt(explicacao, tam_explicacao, &pos,
                           "Caractere '%c' invalido (fora de A-Z) -> rejeitada",
                           palavra[i]);
            }
            if (motivo_out) *motivo_out = MOTIVO_VALIDACAO_CARACT_INVALIDO;
            return 0;
        }

        int antes = freq[idx];
        freq[idx]--;
        usadas[idx]++;

        if (freq[idx] < 0) {
            if (detalhar) {
                anexar_fmt(explicacao, tam_explicacao, &pos,
                           "Voce usou '%c' %d %s -> freq['%c'] ficou %d -> rejeitada",
                           ch, usadas[idx],
                           (usadas[idx] == 1) ? "vez" : "vezes",
                           ch, freq[idx]);
            }
            if (motivo_out) *motivo_out = MOTIVO_VALIDACAO_LETRA_INSUFICIENTE;
            return 0;
        }

        if (detalhar) {
            if (i > 0) anexar_fmt(explicacao, tam_explicacao, &pos, " | ");
            anexar_fmt(explicacao, tam_explicacao, &pos,
                       "'%c': freq[%c] %d->%d", ch, ch, antes, freq[idx]);
        }
    }

    if (detalhar) {
        anexar_fmt(explicacao, tam_explicacao, &pos,
                   "\nResultado da roda: VALIDA (todas as letras disponiveis)");
    }
    if (motivo_out) *motivo_out = MOTIVO_VALIDACAO_OK;
    return 1;
}

/**
 * @brief Versão silenciosa usada no carregamento de fases (sem gerar texto).
 */
static int resposta_valida(const char *letras, const char *palavra) {
    return validar_com_frequencia(letras, palavra, NULL, 0, NULL);
}

int resposta_valida_verbosa(const char *letras,
                            const char *palavra,
                            char       *explicacao,
                            size_t      tam_explicacao) {
    return validar_com_frequencia(letras, palavra, explicacao, tam_explicacao, NULL);
}

MotivoValidacao resposta_motivo_validacao(const char *letras,
                                          const char *palavra) {
    MotivoValidacao motivo = MOTIVO_VALIDACAO_OK;
    validar_com_frequencia(letras, palavra, NULL, 0, &motivo);
    return motivo;
}

/* ── Carregamento das fases do arquivo entrada.txt ──────────────────────── */

int fases_carregar(const char *caminho, EstadoJogo *estado) {
    FILE *arq = fopen(caminho, "r");
    if (!arq) return 0;

    int i = 0;
    char token[MAX_PALAVRA];

    while (i < MAX_FASES && fscanf(arq, "%49s", token) == 1) {
        /* Comentário (#) ou separador (-) — ignora */
        if (token[0] == '#' || (token[0] == '-' && token[1] == '\0')) {
            /* Descarta o restante da linha para não confundir com números */
            int ch;
            while ((ch = fgetc(arq)) != '\n' && ch != EOF)
                ;
            continue;
        }

        /* Copia letras disponíveis para a fase */
        strncpy(estado->fases[i].letras, token, MAX_LETRAS - 1);
        estado->fases[i].letras[MAX_LETRAS - 1] = '\0';

        /* Converte para maiúsculas */
        for (int k = 0; estado->fases[i].letras[k]; k++)
            estado->fases[i].letras[k] =
                (char)toupper((unsigned char)estado->fases[i].letras[k]);

        /* Número de respostas */
        int total_declarado;
        if (fscanf(arq, "%d", &total_declarado) != 1) break;
        if (total_declarado < 0) total_declarado = 0;

        /* Respostas: consome todos os total_declarado tokens para não dessincronizar fases seguintes */
        int validas = 0;
        for (int j = 0; j < total_declarado; j++) {
            char resp_tmp[MAX_PALAVRA];
            if (fscanf(arq, "%49s", resp_tmp) != 1) break;

            if (validas >= MAX_RESPOSTAS) {
                continue;
            }

            /* Converte para maiúsculas */
            for (int k = 0; resp_tmp[k]; k++)
                resp_tmp[k] = (char)toupper((unsigned char)resp_tmp[k]);

            /* Valida: a resposta deve ser formável com as letras da fase */
            if (!resposta_valida(estado->fases[i].letras, resp_tmp)) {
                fprintf(stderr,
                    "[AVISO] Fase %d: resposta '%s' nao pode ser formada "
                    "pelas letras '%s'. Ignorada.\n",
                    i + 1, resp_tmp, estado->fases[i].letras);
                continue;
            }

            /* Rejeita duplicadas na mesma fase */
            int duplicada = 0;
            for (int d = 0; d < validas; d++) {
                if (strcmp(estado->fases[i].respostas[d], resp_tmp) == 0) {
                    fprintf(stderr,
                        "[AVISO] Fase %d: resposta duplicada '%s'. Ignorada.\n",
                        i + 1, resp_tmp);
                    duplicada = 1;
                    break;
                }
            }
            if (duplicada) continue;

            strncpy(estado->fases[i].respostas[validas], resp_tmp, MAX_PALAVRA - 1);
            estado->fases[i].respostas[validas][MAX_PALAVRA - 1] = '\0';
            estado->fases[i].acertos[validas] = 0;
            validas++;
        }
        estado->fases[i].total = validas;

        i++;
    }

    fclose(arq);
    estado->qtd_fases = i;
    return i;
}

void fases_reiniciar_acertos(EstadoJogo *estado) {
    for (int i = 0; i < estado->qtd_fases; i++)
        for (int j = 0; j < estado->fases[i].total; j++)
            estado->fases[i].acertos[j] = 0;
}
