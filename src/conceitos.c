/**
 * @file conceitos.c
 * @brief Dados do glossário "Conceitos de APC" ligados ao código real do WMLETRAS.
 *
 * Todos os textos usam ASCII puro para garantir exibição limpa no ncurses
 * em qualquer terminal, independentemente da configuração de locale.
 */
#include "conceitos.h"

#include <stddef.h>

/* Vetor estático de structs contendo todos os conceitos do glossário. */
static const ConceitoAPC GLOSSARIO[] = {
    {
        "Variavel e Constante",
        "Variaveis guardam valores que mudam durante o jogo (como pontos e fase).\n"
        "Constantes (#define) nomeiam limites fixos para evitar 'numeros magicos'\n"
        "e facilitar ajustes em um unico lugar.",
        "#define PTS_ACERTO 100\n"
        "#define MAX_FASES  50\n"
        "estado->pontos += PTS_ACERTO;",
        "include/tipos.h e src/jogo.c:jogo_jogar"
    },
    {
        "Vetor (Array)",
        "Um vetor armazena varios valores do mesmo tipo em posicoes seguidas.\n"
        "Em fases.c, freq[26] conta quantas vezes cada letra (A..Z) aparece na\n"
        "roda, usando (letra - 'A') como indice de 0 a 25.",
        "int freq[26] = {0};\n"
        "int idx = ch - 'A';\n"
        "if (idx >= 0 && idx < 26) freq[idx]++;",
        "src/fases.c:validar_com_frequencia"
    },
    {
        "Matriz (Vetor 2D)",
        "Uma matriz organiza dados em linhas e colunas (um vetor de vetores).\n"
        "Cada Fase guarda ate MAX_RESPOSTAS palavras, cada uma com ate\n"
        "MAX_PALAVRA caracteres: respostas[linha][coluna].",
        "char respostas[MAX_RESPOSTAS][MAX_PALAVRA];\n"
        "if (strcmp(tentativa, fase->respostas[j]) == 0)\n"
        "    fase->acertos[j] = 1;",
        "include/tipos.h:Fase e src/jogo.c:avaliar_tentativa"
    },
    {
        "String em C",
        "Em C, texto e um vetor de char terminado pelo caractere nulo '\\0'.\n"
        "Percorremos ate s[i] != '\\0' e usamos funcoes da <string.h> como\n"
        "strcmp (comparar), strncpy (copiar com limite) e strlen (tamanho).",
        "for (int k = 0; tentativa[k] != '\\0'; k++)\n"
        "    tentativa[k] = (char)toupper((unsigned char)tentativa[k]);\n"
        "if (strcmp(tentativa, \"SAIR\") == 0) return;",
        "src/jogo.c:jogo_jogar"
    },
    {
        "Struct (Registro)",
        "Uma struct agrupa campos de tipos diferentes sob um unico nome.\n"
        "EstadoJogo reune fases, pontos, nome do jogador e configuracoes,\n"
        "eliminando variaveis globais soltas pelo programa.",
        "typedef struct {\n"
        "    char letras[MAX_LETRAS];\n"
        "    int  total;\n"
        "    int  acertos[MAX_RESPOSTAS];\n"
        "} Fase;",
        "include/tipos.h:Fase e EstadoJogo"
    },
    {
        "Ponteiro",
        "Um ponteiro guarda o endereco de memoria de outra variavel.\n"
        "Passar EstadoJogo *estado permite alterar os dados originais dentro\n"
        "de uma funcao sem copiar toda a struct (acesso via seta '->').",
        "void fases_reiniciar_acertos(EstadoJogo *estado) {\n"
        "    for (int i = 0; i < estado->qtd_fases; i++)\n"
        "        estado->fases[i].acertos[0] = 0;\n"
        "}",
        "src/fases.c:fases_reiniciar_acertos"
    },
    {
        "Funcao e Modularizacao",
        "Dividir o programa em funcoes curtas e arquivos (.h e .c) separa\n"
        "responsabilidades: fases.c cuida dos dados, ui.c da tela, jogo.c\n"
        "das regras. Cada modulo pode ser entendido e testado isoladamente.",
        "ResultadoTentativa avaliar_tentativa(\n"
        "    Fase *fase, const char *tentativa, int usar_dicionario);",
        "include/jogo.h e src/jogo.c:avaliar_tentativa"
    },
    {
        "Arquivos (Texto e Binario)",
        "Arquivos persistem dados alem da execucao do programa.\n"
        "fopen/fscanf/fclose leem as fases de data/entrada.txt (texto), e\n"
        "fread/fwrite salvam o ranking em ranking.bin (binario).",
        "FILE *arq = fopen(caminho, \"r\");\n"
        "if (!arq) return 0;\n"
        "while (fscanf(arq, \"%49s\", token) == 1) { ... }\n"
        "fclose(arq);",
        "src/fases.c:fases_carregar e src/ranking.c:ranking_carregar"
    },
    {
        "Busca Binaria",
        "Em uma lista ordenada, comparar com o elemento do meio descarta\n"
        "metade das possibilidades a cada passo - custo O(log n).\n"
        "E assim que o banco de 2,6 milhoes de palavras responde em microsegundos.",
        "int meio = inicio + (fim - inicio) / 2;\n"
        "int cmp  = strcmp(lista[meio], alvo);\n"
        "if (cmp < 0) inicio = meio + 1; else fim = meio - 1;",
        "src/didatico.c:didatico_busca_binaria e src/dicionario.cpp:buscar_bloco"
    },
    {
        "Embaralhamento (Fisher-Yates)",
        "Percorre o vetor do ultimo indice ate 1 e troca a posicao i com um\n"
        "indice aleatorio j em [0..i]. Garante todas as permutacoes com a\n"
        "mesma probabilidade em tempo O(n), sem vies.",
        "for (int i = n - 1; i > 0; i--) {\n"
        "    int j = proximo_aleatorio(&rng) % (i + 1);\n"
        "    char tmp = v[i]; v[i] = v[j]; v[j] = tmp;\n"
        "}",
        "src/didatico.c:didatico_fisher_yates e src/roda_letras.cpp:embaralhar"
    },
    {
        "Ordenacao (Bubble e Insertion)",
        "Organiza elementos em ordem (ex: maior pontuacao primeiro).\n"
        "ranking.c usa Bubble Sort (trocas adjacentes); didatico.c mostra\n"
        "Insertion Sort (insere cada chave na parte ja ordenada).",
        "for (int i = 1; i < r->qtd; i++) {\n"
        "    EntradaRanking chave = r->dados[i];\n"
        "    while (j >= 0 && r->dados[j].pontos < chave.pontos)\n"
        "        r->dados[j + 1] = r->dados[j--];\n"
        "}",
        "src/ranking.c:ranking_ordenar e src/didatico.c:ranking_dinamico_ordenar"
    },
    {
        "Alocacao Dinamica (Heap)",
        "malloc reserva memoria em tempo de execucao no heap, realloc redimensiona\n"
        "quando falta espaco e free devolve a memoria ao sistema.\n"
        "Permite estruturas que crescem sem limite fixo em tempo de compilacao.",
        "r->dados = malloc(cap * sizeof(EntradaRanking));\n"
        "EntradaRanking *novo = realloc(r->dados, nova_cap * sizeof(*novo));\n"
        "free(r->dados); r->dados = NULL;",
        "src/didatico.c:ranking_dinamico_adicionar e ranking_dinamico_liberar"
    },
    {
        "Recursao (Permutacoes)",
        "Uma funcao recursiva chama a si mesma para resolver um subproblema\n"
        "menor, ate atingir o caso base que interrompe as chamadas.\n"
        "Aqui geramos todas as n! permutacoes de palavras curtas (ate 5 letras).",
        "if (inicio == fim) { registrar(atual); return; }\n"
        "for (int k = inicio; k <= fim; k++) {\n"
        "    trocar(&atual[inicio], &atual[k]);\n"
        "    permutar_rec(atual, inicio + 1, fim, saida, total);\n"
        "}",
        "src/didatico.c:permutar_rec e didatico_gerar_permutacoes"
    },
    {
        "Aritmetica de Ponteiros",
        "Somar 1 a um ponteiro (p++) avanca para o proximo elemento do vetor\n"
        "na memoria. Subtrair dois ponteiros do mesmo vetor (p - inicio)\n"
        "calcula quantos elementos existem entre eles, sem precisar de indice i.",
        "const char *p = texto;\n"
        "while (*p != '\\0') { if (eh_vogal(*p)) vogais++; p++; }\n"
        "int tamanho = (int)(p - texto);",
        "src/didatico.c:didatico_contar_vogais_ponteiro"
    },
    {
        "Testes Automatizados",
        "Testes verificam automaticamente se cada funcao continua correta\n"
        "apos mudancas. O projeto usa macros ASSERT em tests/ e sanitizers\n"
        "(ASan/UBSan) para detectar invasoes e vazamentos de memoria.",
        "TEST(\"verbosa: letra insuficiente\") {\n"
        "    int ok = resposta_valida_verbosa(\"ACSR\", \"CASA\", buf, sizeof(buf));\n"
        "    ASSERT_EQ(ok, 0);\n"
        "}",
        "tests/test_framework.h, tests/test_fases.c e tests/test_didatico.c"
    }
};

static const int TOTAL_CONCEITOS =
    (int)(sizeof(GLOSSARIO) / sizeof(GLOSSARIO[0]));

int conceitos_total(void) {
    return TOTAL_CONCEITOS;
}

const ConceitoAPC *conceitos_obter(int idx) {
    if (idx < 0 || idx >= TOTAL_CONCEITOS) return NULL;
    return &GLOSSARIO[idx];
}
