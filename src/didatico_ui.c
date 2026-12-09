/**
 * @file didatico_ui.c
 * @brief Interface ncurses para o glossário de APC e demonstrações passo a passo.
 */
#include "didatico_ui.h"
#include "conceitos.h"
#include "didatico.h"
#include "ui.h"

#include <ctype.h>
#include <ncurses.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* ── Helper para imprimir bloco multilinha alinhado ─────────────────────── */

static void imprimir_bloco(int margem, const char *texto) {
    const char *p = texto;
    while (*p != '\0') {
        const char *fim = strchr(p, '\n');
        int len = fim ? (int)(fim - p) : (int)strlen(p);
        printw("%*s%.*s\n", margem, "", len, p);
        if (!fim) break;
        p = fim + 1;
    }
}

/* ── Detalhe de um conceito do glossário ────────────────────────────────── */

static void exibir_detalhe_conceito(const ConceitoAPC *c, int indice,
                                    int total, int largura) {
    int marg = (largura - 72) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");

    /* Cabeçalho */
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s========================================================================\n",
           marg, "");
    printw("%*s  CONCEITO %d/%d: %s\n", marg, "", indice + 1, total, c->titulo);
    printw("%*s========================================================================\n\n",
           marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    /* Explicação */
    attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    printw("%*s[O QUE E]\n", marg, "");
    attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    imprimir_bloco(marg + 2, c->explicacao);
    printw("\n");
    attroff(COLOR_PAIR(PAR_NORMAL));

    /* Trecho de código real */
    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    printw("%*s[TRECHO REAL DO PROJETO]\n", marg, "");
    attroff(A_BOLD);
    imprimir_bloco(marg + 2, c->codigo);
    printw("\n");
    attroff(COLOR_PAIR(PAR_VERDE));

    /* Onde ver no código */
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s[ONDE VER NO PROJETO]\n", marg, "");
    attroff(A_BOLD);
    printw("%*s  %s\n\n", marg, "", c->onde_ver);
    attroff(COLOR_PAIR(PAR_CIANO));

    attron(COLOR_PAIR(PAR_NORMAL));
    ui_centralizado(largura, "setas esq/dir = anterior/proximo | qualquer outra tecla = voltar");
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();
}

/* ── Tela principal do glossário ────────────────────────────────────────── */

void didatico_ui_glossario(int largura) {
    int total = conceitos_total();
    if (total <= 0) return;

    int sel  = 0;
    int marg = (largura - 44) / 2;
    if (marg < 0) marg = 0;

    nodelay(stdscr, FALSE);
    curs_set(0);

    while (1) {
        clear();
        attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
        printw("%*s+------------------------------------------+\n", marg, "");
        printw("%*s|       CONCEITOS DE APC (GLOSSARIO)       |\n", marg, "");
        printw("%*s+------------------------------------------+\n", marg, "");
        attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

        for (int i = 0; i < total; i++) {
            const ConceitoAPC *c = conceitos_obter(i);
            if (!c) continue;
            if (i == sel) {
                attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD | A_REVERSE);
                printw("%*s| -> %2d. %-33.33s |\n", marg, "", i + 1, c->titulo);
                attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD | A_REVERSE);
            } else {
                attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
                printw("%*s|    %2d. %-33.33s |\n", marg, "", i + 1, c->titulo);
                attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
            }
        }

        attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
        printw("%*s+------------------------------------------+\n", marg, "");
        attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

        attron(COLOR_PAIR(PAR_NORMAL));
        ui_centralizado(largura, "setas/w-s=navegar  Enter=abrir  q/0=voltar\n");
        attroff(COLOR_PAIR(PAR_NORMAL));
        refresh();

        int ch = getch();
        if (ch == ERR || ch == 'q' || ch == 'Q' || ch == '0' || ch == 27) {
            return;
        }
        if (ch == KEY_UP || ch == 'w' || ch == 'W') {
            sel = (sel - 1 + total) % total;
        } else if (ch == KEY_DOWN || ch == 's' || ch == 'S') {
            sel = (sel + 1) % total;
        } else if (ch == '\n' || ch == '\r' || ch == 'f' || ch == 'F') {
            /* Abre o conceito e permite folhear com setas esquerda/direita */
            int atual = sel;
            while (1) {
                const ConceitoAPC *c = conceitos_obter(atual);
                if (!c) break;
                exibir_detalhe_conceito(c, atual, total, largura);
                int k = getch();
                if (k == KEY_RIGHT || k == 'd' || k == 'D') {
                    atual = (atual + 1) % total;
                    sel = atual;
                } else if (k == KEY_LEFT || k == 'a' || k == 'A') {
                    atual = (atual - 1 + total) % total;
                    sel = atual;
                } else {
                    break;
                }
            }
        }
    }
}

/* ── Helper: aguarda Enter para avançar o próximo passo ─────────────────── */

/**
 * @brief Bloqueia até o usuário pressionar Enter (retorna 1) ou 'q'/Esc (0).
 */
static int aguardar_enter(int largura, const char *mensagem) {
    printw("\n");
    attron(COLOR_PAIR(PAR_NORMAL));
    ui_centralizado(largura, mensagem);
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();
    curs_set(0);
    nodelay(stdscr, FALSE);

    while (1) {
        int ch = getch();
        if (ch == '\n' || ch == '\r') return 1;
        if (ch == 'q' || ch == 'Q' || ch == 27 || ch == ERR) return 0;
    }
}

/* ── Passo a passo 1: Busca Binária ─────────────────────────────────────── */

static void demo_busca_binaria(int largura) {
    /* Lista pequena, fixa e já ordenada alfabeticamente para fins didáticos */
    static const char *const PALAVRAS[] = {
        "AGUA", "AMOR", "ARCO", "ATOR", "CAMA", "CARO",
        "CELA", "CRIA", "CURA", "DRAMA", "FALA", "LIMA",
        "LUPA", "NOIVA", "PIANO", "RATO", "ROTA", "VELA"
    };
    const int n = (int)(sizeof(PALAVRAS) / sizeof(PALAVRAS[0]));

    int marg = (largura - 72) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s========================================================================\n", marg, "");
    printw("%*s  PASSO A PASSO: BUSCA BINARIA (lista ordenada com %d palavras)\n", marg, "", n);
    printw("%*s========================================================================\n\n", marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_VERDE));
    printw("%*sLista ordenada (indices 0 a %d):\n", marg, "", n - 1);
    for (int i = 0; i < n; i++) {
        if (i % 6 == 0) printw("%*s  ", marg, "");
        printw("[%2d] %-6s ", i, PALAVRAS[i]);
        if (i % 6 == 5 || i == n - 1) printw("\n");
    }
    attroff(COLOR_PAIR(PAR_VERDE));

    printw("\n");
    attron(COLOR_PAIR(PAR_NORMAL));
    printw("%*sDigite a palavra a buscar (Enter vazio usa \"PIANO\"): ", marg, "");
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();

    char alvo[MAX_PALAVRA];
    if (!ui_ler_linha(alvo, MAX_PALAVRA - 1)) return;
    if (alvo[0] == '\0') {
        strncpy(alvo, "PIANO", sizeof(alvo) - 1);
        alvo[sizeof(alvo) - 1] = '\0';
    }
    for (int i = 0; alvo[i]; i++) {
        alvo[i] = (char)toupper((unsigned char)alvo[i]);
    }

    PassoBuscaBinaria passos[MAX_PASSOS_BUSCA];
    int qtd_passos = 0;
    int encontrado = didatico_busca_binaria(PALAVRAS, n, alvo,
                                            passos, MAX_PASSOS_BUSCA, &qtd_passos);

    for (int p = 0; p < qtd_passos; p++) {
        const PassoBuscaBinaria *st = &passos[p];
        clear();
        printw("\n");
        attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
        printw("%*s=== BUSCA BINARIA | Alvo: \"%s\" | Passo %d de %d ===\n\n",
               marg, "", alvo, p + 1, qtd_passos);
        attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

        /* Mostra a lista destacando o intervalo ativo [inicio, fim] e o meio */
        for (int i = 0; i < n; i++) {
            if (i % 6 == 0) printw("%*s", marg, "");
            if (i == st->meio) {
                attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD | A_REVERSE);
                printw("[%2d:%-5s]", i, PALAVRAS[i]);
                attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD | A_REVERSE);
                printw(" ");
            } else if (i >= st->inicio && i <= st->fim) {
                attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
                printw(" %2d:%-5s  ", i, PALAVRAS[i]);
                attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
            } else {
                attron(COLOR_PAIR(PAR_NORMAL));
                printw("  . .....  ");
                attroff(COLOR_PAIR(PAR_NORMAL));
            }
            if (i % 6 == 5 || i == n - 1) printw("\n");
        }

        printw("\n");
        attron(COLOR_PAIR(PAR_NORMAL));
        printw("%*sIntervalo atual : [inicio=%d, fim=%d] (%d elementos restantes)\n",
               marg, "", st->inicio, st->fim, st->fim - st->inicio + 1);
        printw("%*sMeio calculado  : meio = %d + (%d - %d) / 2 = %d -> \"%s\"\n",
               marg, "", st->inicio, st->fim, st->inicio, st->meio, st->palavra_meio);
        attroff(COLOR_PAIR(PAR_NORMAL));

        if (st->comparacao == 0) {
            attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
            printw("%*sDecisao         : \"%s\" == \"%s\" -> ENCONTRADA no indice %d!\n",
                   marg, "", st->palavra_meio, alvo, st->meio);
            attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        } else if (st->comparacao < 0) {
            attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
            printw("%*sDecisao         : \"%s\" < \"%s\" -> descarta esquerda, inicio = %d\n",
                   marg, "", st->palavra_meio, alvo, st->meio + 1);
            attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
        } else {
            attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
            printw("%*sDecisao         : \"%s\" > \"%s\" -> descarta direita, fim = %d\n",
                   marg, "", st->palavra_meio, alvo, st->meio - 1);
            attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
        }

        const char *prompt = (p + 1 < qtd_passos)
            ? "Pressione ENTER para o proximo passo (ou 'q' para sair)..."
            : "Pressione ENTER para ver o resumo final...";
        if (!aguardar_enter(largura, prompt)) return;
    }

    /* Resumo final */
    clear();
    printw("\n\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    ui_centralizado(largura, "=== RESUMO DA BUSCA BINARIA ===\n\n");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    char resumo[120];
    if (encontrado >= 0) {
        attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        snprintf(resumo, sizeof(resumo),
                 "Palavra \"%s\" ENCONTRADA no indice %d em apenas %d passo(s)!\n",
                 alvo, encontrado, qtd_passos);
        ui_centralizado(largura, resumo);
        attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    } else {
        attron(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
        snprintf(resumo, sizeof(resumo),
                 "Palavra \"%s\" NAO existe na lista (intervalo esvaziou em %d passo(s)).\n",
                 alvo, qtd_passos);
        ui_centralizado(largura, resumo);
        attroff(COLOR_PAIR(PAR_VERMELHO) | A_BOLD);
    }

    attron(COLOR_PAIR(PAR_NORMAL));
    snprintf(resumo, sizeof(resumo),
             "(Uma busca linear teria testado ate %d palavras.)\n", n);
    ui_centralizado(largura, resumo);
    attroff(COLOR_PAIR(PAR_NORMAL));

    aguardar_enter(largura, "Pressione ENTER para voltar...");
}

/* ── Passo a passo 2: Embaralhamento Fisher-Yates ───────────────────────── */

static void imprimir_vetor_letras(int marg, const char *titulo, const char *v,
                                  int destaque_a, int destaque_b) {
    printw("%*s%-10s", marg, "", titulo);
    for (int k = 0; v[k] != '\0'; k++) {
        if (k == destaque_a || k == destaque_b) {
            attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD | A_REVERSE);
            printw(" %c ", v[k]);
            attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD | A_REVERSE);
            printw(" ");
        } else {
            attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
            printw("[%c] ", v[k]);
            attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        }
    }
    printw("\n%*s%-10s", marg, "", "indices:");
    for (int k = 0; v[k] != '\0'; k++) {
        printw(" %d  ", k);
    }
    printw("\n");
}

static void demo_fisher_yates(int largura) {
    int marg = (largura - 68) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s====================================================================\n", marg, "");
    printw("%*s  PASSO A PASSO: EMBARALHAMENTO FISHER-YATES\n", marg, "");
    printw("%*s====================================================================\n\n", marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    printw("%*sDigite de 3 a 10 letras (Enter vazio usa \"AMORES\"): ", marg, "");
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();

    char entrada[16];
    if (!ui_ler_linha(entrada, 10)) return;
    if (strlen(entrada) < 2) {
        strncpy(entrada, "AMORES", sizeof(entrada) - 1);
        entrada[sizeof(entrada) - 1] = '\0';
    }
    for (int i = 0; entrada[i]; i++) {
        entrada[i] = (char)toupper((unsigned char)entrada[i]);
    }

    char resultado[MAX_LETRAS];
    PassoFisherYates passos[MAX_PASSOS_EMBARALHAR];
    unsigned int semente = (unsigned int)time(NULL);
    int qtd = didatico_fisher_yates(entrada, semente,
                                    resultado, sizeof(resultado),
                                    passos, MAX_PASSOS_EMBARALHAR);

    for (int p = 0; p < qtd; p++) {
        const PassoFisherYates *st = &passos[p];
        clear();
        printw("\n");
        attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
        printw("%*s=== FISHER-YATES | Passo %d de %d ===\n\n", marg, "", p + 1, qtd);
        attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

        attron(COLOR_PAIR(PAR_NORMAL));
        printw("%*sOriginal: %s\n\n", marg, "", entrada);
        attroff(COLOR_PAIR(PAR_NORMAL));

        imprimir_vetor_letras(marg, "Antes:", st->antes, st->i, st->j);

        printw("\n");
        attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
        printw("%*sSorteado j = %d no intervalo [0..%d] -> troca v[%d] ('%c') <-> v[%d] ('%c')\n\n",
               marg, "", st->j, st->i,
               st->i, st->antes[st->i], st->j, st->antes[st->j]);
        attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);

        imprimir_vetor_letras(marg, "Depois:", st->depois, st->i, st->j);

        const char *prompt = (p + 1 < qtd)
            ? "Pressione ENTER para a proxima troca (ou 'q' para sair)..."
            : "Pressione ENTER para ver o resultado final...";
        if (!aguardar_enter(largura, prompt)) return;
    }

    clear();
    printw("\n\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    ui_centralizado(largura, "=== RESULTADO DO FISHER-YATES ===\n\n");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    char linha[96];
    attron(COLOR_PAIR(PAR_NORMAL));
    snprintf(linha, sizeof(linha), "Antes  : %s\n", entrada);
    ui_centralizado(largura, linha);
    attroff(COLOR_PAIR(PAR_NORMAL));

    attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
    snprintf(linha, sizeof(linha), "Depois : %s\n\n", resultado);
    ui_centralizado(largura, linha);
    attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    snprintf(linha, sizeof(linha), "Total de trocas realizadas: %d (complexidade O(n)).\n", qtd);
    ui_centralizado(largura, linha);
    attroff(COLOR_PAIR(PAR_NORMAL));

    aguardar_enter(largura, "Pressione ENTER para voltar...");
}

/* ── Demo extra: Recursão (permutações de até 5 letras) ─────────────────── */

static void demo_permutacoes(int largura) {
    int marg = (largura - 68) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s====================================================================\n", marg, "");
    printw("%*s  RECURSAO: PERMUTACOES DE PALAVRA CURTA (max %d letras)\n",
           marg, "", MAX_LEN_PERMUTACAO);
    printw("%*s====================================================================\n\n", marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    printw("%*sDigite uma palavra de 1 a %d letras (Enter vazio usa \"SOL\"): ",
           marg, "", MAX_LEN_PERMUTACAO);
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();

    char entrada[16];
    if (!ui_ler_linha(entrada, MAX_LEN_PERMUTACAO)) return;
    if (entrada[0] == '\0') {
        strncpy(entrada, "SOL", sizeof(entrada) - 1);
        entrada[sizeof(entrada) - 1] = '\0';
    }
    for (int i = 0; entrada[i]; i++) {
        entrada[i] = (char)toupper((unsigned char)entrada[i]);
    }

    char perm[MAX_PERMUTACOES][MAX_LEN_PERMUTACAO + 1];
    int total = didatico_gerar_permutacoes(entrada, perm);

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s=== PERMUTACOES DE \"%s\" (total = %d) ===\n\n", marg, "", entrada, total);
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_VERDE));
    int mostrar = total < 60 ? total : 60;
    for (int i = 0; i < mostrar; i++) {
        if (i % 6 == 0) printw("%*s", marg, "");
        printw("%-8s ", perm[i]);
        if (i % 6 == 5 || i == mostrar - 1) printw("\n");
    }
    if (total > mostrar) {
        printw("%*s... (+%d permutacoes geradas no total)\n",
               marg, "", total - mostrar);
    }
    attroff(COLOR_PAIR(PAR_VERDE));

    aguardar_enter(largura, "Pressione ENTER para voltar...");
}

/* ── Demo extra: Aritmética de ponteiros sobre string ───────────────────── */

static void demo_aritmetica_ponteiros(int largura) {
    int marg = (largura - 68) / 2;
    if (marg < 2) marg = 2;

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s====================================================================\n", marg, "");
    printw("%*s  ARITMETICA DE PONTEIROS SOBRE STRING (p++, *p, p - inicio)\n", marg, "");
    printw("%*s====================================================================\n\n", marg, "");
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    attron(COLOR_PAIR(PAR_NORMAL));
    printw("%*sDigite uma palavra (Enter vazio usa \"WMLETRAS\"): ", marg, "");
    attroff(COLOR_PAIR(PAR_NORMAL));
    refresh();

    char entrada[32];
    if (!ui_ler_linha(entrada, 20)) return;
    if (entrada[0] == '\0') {
        strncpy(entrada, "WMLETRAS", sizeof(entrada) - 1);
        entrada[sizeof(entrada) - 1] = '\0';
    }

    int tam = 0;
    int vogais = didatico_contar_vogais_ponteiro(entrada, &tam);

    clear();
    printw("\n");
    attron(COLOR_PAIR(PAR_CIANO) | A_BOLD);
    printw("%*s=== PERCORRENDO \"%s\" COM PONTEIRO p ===\n\n", marg, "", entrada);
    attroff(COLOR_PAIR(PAR_CIANO) | A_BOLD);

    for (const char *p = entrada; ; p++) {
        int desloc = (int)(p - entrada);
        attron(COLOR_PAIR(PAR_NORMAL));
        if (*p == '\0') {
            printw("%*sp = inicio + %2d  |  *p = '\\0'  (fim da string!)\n",
                   marg, "", desloc);
            attroff(COLOR_PAIR(PAR_NORMAL));
            break;
        }
        int c = toupper((unsigned char)*p);
        int eh_vogal = (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U');
        if (eh_vogal) attron(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        printw("%*sp = inicio + %2d  |  *p = '%c'   %s\n",
               marg, "", desloc, *p, eh_vogal ? "<-- vogal" : "");
        if (eh_vogal) attroff(COLOR_PAIR(PAR_VERDE) | A_BOLD);
        attroff(COLOR_PAIR(PAR_NORMAL));
    }

    printw("\n");
    attron(COLOR_PAIR(PAR_AMARELO) | A_BOLD);
    printw("%*sTamanho calculado por (p - inicio) = %d | Vogais encontradas = %d\n",
           marg, "", tam, vogais);
    attroff(COLOR_PAIR(PAR_AMARELO) | A_BOLD);

    aguardar_enter(largura, "Pressione ENTER para voltar...");
}

/* ── Submenu de algoritmos passo a passo ────────────────────────────────── */

void didatico_ui_algoritmos(int largura) {
    static const ItemMenu itens[] = {
        { "Busca Binaria passo a passo" },
        { "Fisher-Yates passo a passo"  },
        { "Recursao (permutacoes)"      },
        { "Aritmetica de ponteiros"     },
        { "Voltar ao menu"              }
    };

    while (1) {
        int op = ui_menu("ALGORITMOS PASSO A PASSO", itens, 5, 4, largura);
        if (op == 0) {
            demo_busca_binaria(largura);
        } else if (op == 1) {
            demo_fisher_yates(largura);
        } else if (op == 2) {
            demo_permutacoes(largura);
        } else if (op == 3) {
            demo_aritmetica_ponteiros(largura);
        } else {
            return;
        }
    }
}
