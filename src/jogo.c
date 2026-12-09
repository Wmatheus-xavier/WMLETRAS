/**
 * @file jogo.c
 * @brief Lógica principal da partida do WMLETRAS.
 *
 * Novidades:
 *  - Modo desafio: cronômetro regressivo por fase; acertos rápidos dão bônus.
 *  - Dicionário: tentativas que não sejam palavras reais são rejeitadas sem
 *    penalidade de pontos.
 *  - Interface ncurses: HUD atualizado ao vivo a cada segundo do cronômetro.
 */
#include "jogo.h"
#include "ui.h"
#include "fases.h"
#include "ranking.h"
#include "dict.h"
#include "didatico.h"

#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ── Contexto passado ao callback de tick do cronômetro ─────────────────── */

typedef struct {
    const EstadoJogo *estado;
    int               fase_idx;
    int               palavras_restantes;
    int               tempo_total;       /* segundos configurados para a fase */
    /* Posição na tela onde o HUD do cronômetro é desenhado */
    int               row_hud;
    int               col_timer;
} CtxTick;

/* ── Helpers de cor ncurses ─────────────────────────────────────────────── */

static int par_timer(int restantes, int total) {
    if (restantes > total / 2) return PAR_VERDE;
    if (restantes > total / 4) return PAR_AMARELO;
    return PAR_VERMELHO;
}

/* ── Cálculo de bônus por velocidade ────────────────────────────────────── */

/*
 * Quanto mais tempo restante, maior o bônus.
 * Escala linear de 0 a BONUS_RAPIDO_MAX conforme restantes / tempo_total.
 * Com 0 s restantes: 0 pts.  Com 100% restantes: BONUS_RAPIDO_MAX pts.
 */
static int calcular_bonus(int restantes, int tempo_total) {
    if (tempo_total <= 0 || restantes <= 0) return 0;
    int bonus = (int)((long)restantes * BONUS_RAPIDO_MAX / tempo_total);
    if (bonus > BONUS_RAPIDO_MAX) bonus = BONUS_RAPIDO_MAX;
    return bonus;
}

/* ── Exibe o HUD completo da fase ───────────────────────────────────────── */

static void exibir_fase(const EstadoJogo *estado, int fase_idx,
                        int palavras_restantes, int segundos_restantes) {
    int         largura = estado->largura_tela;
    const Fase *fase    = &estado->fases[fase_idx];

    clear();
    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);

    /* ── Linha 0: HUD ─────────────────────────────────────────────────── */
    char hud[160];
    if (estado->modo_desafio && segundos_restantes >= 0) {
        int par = par_timer(segundos_restantes, estado->tempo_por_fase);
        snprintf(hud, sizeof(hud),
                 "  Fase %d/%d  |  Palavras: %d/%d  |  Pontos: %-5d  |  Jogador: %.18s",
                 fase_idx + 1, estado->qtd_fases,
                 fase->total - palavras_restantes, fase->total,
                 estado->pontos,
                 estado->nome_jogador);
        attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        printw("\n%s", hud);

        /* Cronômetro em cor separada */
        printw("  ");
        attron(COLOR_PAIR(par) | A_BOLD);
        printw("[TEMPO: %3d s]", segundos_restantes);
        attroff(COLOR_PAIR(par) | A_BOLD);
        printw("\n");
    } else {
        snprintf(hud, sizeof(hud),
                 "  Fase %d/%d  |  Palavras: %d/%d  |  Pontos: %-5d  |  Jogador: %.20s",
                 fase_idx + 1, estado->qtd_fases,
                 fase->total - palavras_restantes, fase->total,
                 estado->pontos,
                 estado->nome_jogador);
        printw("\n%s\n", hud);
    }

    /* ── Título ──────────────────────────────────────────────────────── */
    printw("\n");
    char titulo[96];
    const GrupoPedagogico *grupo = didatico_grupo_da_fase(fase_idx + 1);
    snprintf(titulo, sizeof(titulo), "--- FASE %d | APC: %s ---",
             fase_idx + 1, grupo ? grupo->conceito : "");
    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    ui_centralizado(largura, titulo);
    printw("\n\n");

    /* ── Letras disponíveis ──────────────────────────────────────────── */
    ui_centralizado(largura, "LETRAS DISPONIVEIS:\n\n");

    char visual[200] = "";
    for (int k = 0; fase->letras[k] != '\0'; k++) {
        char tmp[6];
        if (fase->letras[k + 1] != '\0')
            snprintf(tmp, sizeof(tmp), "%c -- ", fase->letras[k]);
        else
            snprintf(tmp, sizeof(tmp), "%c", fase->letras[k]);
        strncat(visual, tmp, sizeof(visual) - strlen(visual) - 1);
    }
    ui_centralizado(largura, visual);
    printw("\n\n");

    /* ── Lista de palavras ───────────────────────────────────────────── */
    int marg_slot = (largura - 14) / 2;
    if (marg_slot < 0) marg_slot = 0;
    for (int j = 0; j < fase->total; j++) {
        if (fase->acertos[j]) {
            attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
            printw("%*s[ %-10s ]\n", marg_slot, "", fase->respostas[j]);
        } else {
            attron(COLOR_PAIR(PAR_VERDE));
            printw("%*s[ %-10s ]\n", marg_slot, "", "??????");
        }
    }
    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    printw("\n");

    /* ── Info de modo ───────────────────────────────────────────────── */
    if (estado->usar_dicionario) {
        attron(COLOR_PAIR(PAR_AMARELO));
        ui_centralizado(largura, "[Dicionario ativo: apenas palavras reais sao aceitas]\n");
        attroff(COLOR_PAIR(PAR_AMARELO));
    }
    if (estado->modo_verbose) {
        attron(COLOR_PAIR(PAR_CIANO));
        ui_centralizado(largura, "[Modo 'Como funciona' ATIVO: explicando freq[26] em tempo real]\n");
        attroff(COLOR_PAIR(PAR_CIANO));
    }

    refresh();
}

/* ── Callback de tick do cronômetro ─────────────────────────────────────── */

/*
 * Chamado a cada segundo por ui_ler_linha_timeout().
 * Atualiza apenas a porção do HUD que mostra o tempo restante,
 * evitando redesenhar toda a tela.
 */
static void tick_hud(int segundos_restantes, void *dados) {
    CtxTick *ctx = (CtxTick *)dados;
    int par = par_timer(segundos_restantes, ctx->tempo_total);

    /* Salva posição atual (onde o usuário está digitando) */
    int row_atual, col_atual;
    getyx(stdscr, row_atual, col_atual);

    /* Atualiza o campo [TEMPO: xxx s] na linha do HUD */
    if (ctx->col_timer >= 0 && ctx->col_timer < COLS) {
        attron(COLOR_PAIR(par) | A_BOLD);
        mvprintw(ctx->row_hud, ctx->col_timer, "[TEMPO: %3d s]", segundos_restantes);
        attroff(A_BOLD);
    }

    /* Restaura posição do cursor */
    move(row_atual, col_atual);
    refresh();
}


/* ── Impressão com quebra de linha para o modo "Como funciona" ──────────── */

/**
 * @brief Exibe um texto longo dividido em linhas que cabem no terminal.
 *
 * Quebra respeitando '\n' explícito e largura máxima de 72 colunas
 * para manter a leitura limpa em qualquer terminal ncurses.
 */
static void exibir_explicacao_algoritmo(int largura, const char *texto) {
    int max_col = largura - 6;
    if (max_col > 72) max_col = 72;
    if (max_col < 30) max_col = 30;

    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    ui_centralizado(largura, "=== COMO FUNCIONA (vetor freq[26]) ===\n");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    const char *p = texto;
    while (*p != '\0') {
        char linha[96];
        int len = 0;

        /* Copia até encontrar '\n', fim da string ou atingir max_col */
        while (p[len] != '\0' && p[len] != '\n' && len < max_col) {
            len++;
        }

        /* Se quebrou no meio de uma palavra, recua até o último espaço */
        if (p[len] != '\0' && p[len] != '\n') {
            int recuo = len;
            while (recuo > 0 && p[recuo - 1] != ' ') recuo--;
            if (recuo > 0) len = recuo;
        }

        if (len >= (int)sizeof(linha)) len = (int)sizeof(linha) - 1;
        memcpy(linha, p, (size_t)len);
        linha[len] = '\0';
        ui_centralizado(largura, linha);
        printw("\n");

        p += len;
        if (*p == '\n') p++;
        while (*p == ' ') p++;

    attroff(COLOR_PAIR(PAR_NORMAL));
}

/* ── Banner pedagógico de início de fase e relatório final (Etapa 5) ────── */

static void exibir_banner_fase(int largura, int num_fase) {
    const GrupoPedagogico *g = didatico_grupo_da_fase(num_fase);
    if (!g) return;

    clear();
    printw("\n\n\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    char cab[96];
    snprintf(cab, sizeof(cab), "=== FASE %d (%s) ===", num_fase, g->faixa);
    ui_centralizado(largura, cab);
    printw("\n\n");

    char tema[96];
    snprintf(tema, sizeof(tema), "Conceito de APC em destaque: %s", g->conceito);
    attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    ui_centralizado(largura, tema);
    printw("\n\n");
    attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    ui_centralizado(largura, g->mensagem);
    printw("\n");
    attroff(COLOR_PAIR(PAR_NORMAL));

    refresh();
    ui_pausar(largura);
}


static void exibir_relatorio_final(int largura, int pontos,
                                   const RelatorioPartida *rel,
                                   int zerou) {
    int marg = (largura - 68) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s====================================================================\n", marg, "");
    if (zerou) {
        printw("%*s  PARABENS! VOCE ZEROU O WMLETRAS! - RELATORIO DE APC\n", marg, "");
    } else {
        printw("%*s  RELATORIO FINAL DA PARTIDA - CONCEITOS DE APC\n", marg, "");
    }
    printw("%*s====================================================================\n\n", marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    printw("%*sPontuacao final: %d pts  |  Acertos: %d\n\n", marg, "", pontos, rel->acertos);
    attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);

    /* Conceitos vistos na partida */
    attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    printw("%*s[CONCEITOS VISTOS NESTA PARTIDA]\n", marg, "");
    attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    attron(COLOR_PAIR(PAR_NORMAL));
    int algum = 0;
    for (int i = 0; i < NUM_GRUPOS_PEDAGOGICOS; i++) {
        if (rel->grupos_vistos[i]) {
            const GrupoPedagogico *g = didatico_grupo_por_id(i);
            if (g) {
                printw("%*s  - %s: %s\n", marg, "", g->faixa, g->conceito);
                algum = 1;
            }
        }
    }
    if (!algum) {
        printw("%*s  - Nenhum grupo concluido.\n", marg, "");
    }
    printw("\n");
    attroff(COLOR_PAIR(PAR_NORMAL));

    /* Erros por tipo */
    attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    printw("%*s[ERROS POR TIPO]\n", marg, "");
    attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    attron(COLOR_PAIR(PAR_NORMAL));
    printw("%*s  - Letra insuficiente na roda : %d\n", marg, "", rel->erros_letra_insuficiente);
    printw("%*s  - Caractere invalido (A-Z)   : %d\n", marg, "", rel->erros_caract_invalido);
    printw("%*s  - Fora do dicionario         : %d\n", marg, "", rel->erros_fora_dicionario);
    printw("%*s  - Palavra valida fora da fase: %d\n\n", marg, "", rel->erros_palavra_nao_alvo);
    attroff(COLOR_PAIR(PAR_NORMAL));

    /* Conceito sugerido para revisar */
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s[CONCEITO SUGERIDO PARA REVISAR]\n", marg, "");
    attroff(A_BOLD);
    printw("%*s  %s\n", marg, "", relatorio_conceito_sugerido(rel));
    attroff(COLOR_PAIR(PAR_CIANO));

    refresh();
    ui_pausar(largura);

/* ── Avaliação de tentativa (pura: sem I/O, testável) ───────────────────── */

ResultadoTentativa avaliar_tentativa(Fase       *fase,
                                     const char *tentativa,
                                     int         usar_dicionario) {
    /* 1. Verifica contra as respostas pendentes da fase */
    for (int j = 0; j < fase->total; j++) {
        if (fase->acertos[j] == 0 &&
            strcmp(tentativa, fase->respostas[j]) == 0) {
            fase->acertos[j] = 1;
            return TENT_ACERTO;
        }
    }

    /* 2. Filtra pelo dicionário (só se não acertou) */
    if (usar_dicionario && !dict_existe(tentativa))
        return TENT_DICT;

    /* 3. Palavra real (ou dicionário desligado) mas errada */
    return TENT_ERRADA;
}

/* ── Loop principal da partida ──────────────────────────────────────────── */

void jogo_jogar(EstadoJogo *estado,
                const char *arq_fases,
                const char *arq_rank) {
    int largura = estado->largura_tela;

    /* Carrega fases */
    if (fases_carregar(arq_fases, estado) == 0) {
        clear();
        attron(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
        printw("\n\n  ERRO: arquivo '%s' nao encontrado ou vazio.\n", arq_fases);
        printw("  Certifique-se de que o arquivo esta na pasta correta.\n\n");
        attroff(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
        refresh();
        ui_pausar(largura);
        return;
    }

    /* Inicializa a partida */
    fases_reiniciar_acertos(estado);
    estado->pontos           = estado->bonus_easter_egg;
    estado->bonus_easter_egg = 0;

    /* Tempo por fase: usa configurado ou padrão */
    int tempo_fase = (estado->tempo_por_fase > 0)
                      ? estado->tempo_por_fase
                      : TEMPO_PADRAO_FASE;

    ui_tela_inicio_jogo(largura);

    char tentativa[MAX_PALAVRA];
    int  fase_idx = 0;

    RelatorioPartida relatorio;
    relatorio_iniciar(&relatorio);

    while (fase_idx < estado->qtd_fases) {
        Fase *fase     = &estado->fases[fase_idx];
        int   restantes = fase->total;

        /* Registra o conceito da fase e exibe a dica pedagógica inicial */
        relatorio_registrar_fase(&relatorio, fase_idx + 1);
        exibir_banner_fase(largura, fase_idx + 1);

        /* Tempo inicial para a fase (modo desafio) */
        time_t fase_inicio = time(NULL);

        while (restantes > 0) {
            /* Calcula segundos restantes antes de exibir */
            int seg_restantes = -1; /* -1 = modo normal sem timer */
            if (estado->modo_desafio) {
                int decorrido = (int)(time(NULL) - fase_inicio);
                seg_restantes = tempo_fase - decorrido;
                if (seg_restantes < 0) seg_restantes = 0;
            }

            exibir_fase(estado, fase_idx, restantes, seg_restantes);

            /* Verifica timeout antes de pedir input */
            if (estado->modo_desafio && seg_restantes <= 0) {
                /* Tempo esgotado — avança a fase sem bônus */
                attron(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
                printw("\n");
                ui_centralizado(largura, "TEMPO ESGOTADO! Avancando para proxima fase...\n");
                attroff(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
                refresh();
                ui_pausar(largura);
                goto proxima_fase;
            }

            ui_centralizado(largura,
                "Digite a palavra (ou SAIR para salvar e sair): ");
            refresh();

            /* Calcula coluna onde começa o campo [TEMPO: xxx s] no HUD
             * Linha 1 (índice 0 = printw, 1 = HUD) — a linha \n do HUD é
             * impressa na linha 1 da tela ncurses.
             * Para localizar a posição exata usamos o comprimento do hud. */
            CtxTick ctx_tick;
            if (estado->modo_desafio) {
                /* Monta string igual à do HUD para medir comprimento */
                char hud_tmp[160];
                snprintf(hud_tmp, sizeof(hud_tmp),
                         "  Fase %d/%d  |  Palavras: %d/%d  |  Pontos: %-5d  |  Jogador: %.18s  ",
                         fase_idx + 1, estado->qtd_fases,
                         fase->total - restantes, fase->total,
                         estado->pontos,
                         estado->nome_jogador);
                ctx_tick.estado            = estado;
                ctx_tick.fase_idx          = fase_idx;
                ctx_tick.palavras_restantes = restantes;
                ctx_tick.tempo_total       = tempo_fase;
                ctx_tick.row_hud           = 1; /* HUD fica na 2ª linha (idx 1) */
                ctx_tick.col_timer         = (int)strlen(hud_tmp);
                int max_col = (COLS > 14) ? (COLS - 14) : 0;
                if (ctx_tick.col_timer > max_col) ctx_tick.col_timer = max_col;
                if (ctx_tick.col_timer < 0) ctx_tick.col_timer = 0;
            }

            /* Calcula tempo restante para o timeout */
            int seg_para_timeout = 0;
            if (estado->modo_desafio) {
                int decorrido = (int)(time(NULL) - fase_inicio);
                seg_para_timeout = tempo_fase - decorrido;
                if (seg_para_timeout <= 0) seg_para_timeout = 1; /* pelo menos 1 s */
            }

            int res = ui_ler_linha_timeout(
                tentativa, MAX_PALAVRA - 1,
                seg_para_timeout,
                estado->modo_desafio ? tick_hud : NULL,
                estado->modo_desafio ? (void *)&ctx_tick : NULL
            );

            if (res == 0) {
                /* EOF — salva e encerra */
                ranking_salvar(arq_rank, estado->nome_jogador, estado->pontos);
                return;
            }

            if (res == 2) {
                /* Timeout da fase */
                attron(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
                printw("\n");
                ui_centralizado(largura, "TEMPO ESGOTADO! Avancando para proxima fase...\n");
                attroff(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
                refresh();
                ui_pausar(largura);
                goto proxima_fase;
            }

            if (tentativa[0] == '\0') continue; /* linha vazia */

            /* Converte para maiúsculas */
            for (int k = 0; tentativa[k]; k++)
                tentativa[k] = (char)toupper((unsigned char)tentativa[k]);

            if (strcmp(tentativa, "SAIR") == 0) {
                ranking_salvar(arq_rank, estado->nome_jogador, estado->pontos);
                return;
            }

            /* ── Avalia tentativa (resposta → dicionário → erro) ─────── */
            ResultadoTentativa res_tent =
                avaliar_tentativa(fase, tentativa, estado->usar_dicionario);

            if (res_tent == TENT_ACERTO) {
                relatorio.acertos++;
            } else {
                relatorio_registrar_erro(&relatorio, fase->letras, tentativa,
                                         res_tent == TENT_DICT);
            }

            /* Modo "Como funciona": mostra o passo a passo do vetor freq[26]
             * antes da mensagem final, sem pausar duas vezes seguidas. */
            if (estado->modo_verbose) {
                char explicacao[512];
                resposta_valida_verbosa(fase->letras, tentativa,
                                        explicacao, sizeof(explicacao));
                exibir_explicacao_algoritmo(largura, explicacao);
            }

            if (res_tent == TENT_ACERTO) restantes--;

            if (res_tent == TENT_DICT) {
                printw("\n");
                attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
                ui_centralizado(largura, "\"");
                printw("%s", tentativa);
                printw("\" nao e uma palavra conhecida. Tente outra!\n");
                attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
                refresh();
                ui_pausar(largura);
                continue; /* sem penalidade */
            }

            if (res_tent == TENT_ACERTO) {
                estado->pontos += PTS_ACERTO;

                /* Bônus por velocidade (modo desafio) */
                int bonus = 0;
                if (estado->modo_desafio) {
                    int decorrido = (int)(time(NULL) - fase_inicio);
                    int restantes_tempo = tempo_fase - decorrido;
                    bonus = calcular_bonus(restantes_tempo, tempo_fase);
                    estado->pontos += bonus;
                }

                printw("\n");
                attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
                if (bonus > 0) {
                    char msg_bonus[80];
                    snprintf(msg_bonus, sizeof(msg_bonus),
                             "BOA! +%d pts (acerto) + %d pts (bonus velocidade)!\n",
                             PTS_ACERTO, bonus);
                    ui_centralizado(largura, msg_bonus);
                } else {
                    ui_centralizado(largura, "BOA! +100 pontos!\n");
                }
                attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
                refresh();
                ui_pausar(largura);
            } else {
                estado->pontos -= PTS_ERRO;
                if (estado->pontos < 0) estado->pontos = 0;
                printw("\n");
                attron(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
                ui_centralizado(largura,
                    "Palavra incorreta ou ja encontrada! -10 pontos.\n");
                attroff(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
                refresh();
                ui_pausar(largura);
            }
        } /* while (restantes > 0) */

        /* Fase concluída normalmente */
        estado->pontos += PTS_FASE;
        clear();
        printw("\n\n\n");
        attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        char msg_fase[80];
        snprintf(msg_fase, sizeof(msg_fase),
                 "FASE %d CONCLUIDA! +25 pontos. Total: %d pts\n",
                 fase_idx + 1, estado->pontos);
        ui_centralizado(largura, msg_fase);
        attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        refresh();
        ui_pausar(largura);

proxima_fase:
        fase_idx++;
    } /* while (fase_idx < qtd_fases) */

    /* Zerou o jogo */
    clear();
    printw("\n\n\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    ui_centralizado(largura, "PARABENS! VOCE ZEROU O WMLETRAS!\n\n");
    char msg_final[60];
    snprintf(msg_final, sizeof(msg_final),
             "Pontuacao final: %d pts\n", estado->pontos);
    ui_centralizado(largura, msg_final);
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    refresh();

    ranking_salvar(arq_rank, estado->nome_jogador, estado->pontos);
    ui_pausar(largura);
}
