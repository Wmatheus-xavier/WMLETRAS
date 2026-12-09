# Guia de Leitura do Código — WMLETRAS (para Iniciantes em APC)

Este guia propõe uma **ordem progressiva de leitura** do projeto, começando pelos arquivos mais simples (constantes e structs) até algoritmos, memória dinâmica, interface de terminal e testes.

> **Dica:** mantenha o jogo aberto em outro terminal (`make run-cli`) enquanto lê cada arquivo. Assim você testa ao vivo o que acabou de ver no código.

---

## Nível 1 — Tipos, Constantes e Dados Estruturados

### 1. [`include/tipos.h`](../include/tipos.h)
**O que observar:**
- Como `#define` substitui números mágicos (`MAX_FASES`, `PTS_ACERTO`, `MAX_PALAVRA`).
- Como `struct` agrupa dados relacionados (`Fase`, `EstadoJogo`, `EntradaRanking`).
- Por que a matriz `char respostas[MAX_RESPOSTAS][MAX_PALAVRA]` guarda até 20 palavras por fase.

**Pergunta para refletir:** por que guardar tudo dentro de `EstadoJogo` é melhor do que criar 10 variáveis globais soltas?

### 2. [`include/conceitos.h`](../include/conceitos.h) e [`src/conceitos.c`](../src/conceitos.c)
**O que observar:**
- Um vetor constante de structs (`static const ConceitoAPC GLOSSARIO[]`).
- Como calcular o tamanho de um vetor estático com `sizeof(GLOSSARIO) / sizeof(GLOSSARIO[0])`.
- Separação entre **dados** (`conceitos.c`) e **exibição na tela** (`didatico_ui.c`).

---

## Nível 2 — Vetores, Strings e Arquivos Texto

### 3. [`data/entrada.txt`](../data/entrada.txt)
**O que observar:**
- O formato simples do arquivo de fases (letras, quantidade, lista de respostas, separador `-`).

### 4. [`include/fases.h`](../include/fases.h) e [`src/fases.c`](../src/fases.c)
**O que observar:**
- `validar_com_frequencia()`: o coração didático do jogo! Veja como o vetor `int freq[26]` mapeia `'A'..'Z'` para índices `0..25` via `ch - 'A'`.
- Como `resposta_valida()` e `resposta_valida_verbosa()` compartilham a **mesma função interna** sem duplicar a regra de negócio.
- Como `anexar_fmt()` usa `vsnprintf` com controle de tamanho para nunca estourar o buffer.
- Em `fases_carregar()`: abertura (`fopen`), leitura formatada (`fscanf("%49s", ...)`), normalização com `toupper` e fechamento (`fclose`).

---

## Nível 3 — Arquivos Binários e Ordenação

### 5. [`include/ranking.h`](../include/ranking.h) e [`src/ranking.c`](../src/ranking.c)
**O que observar:**
- Diferença entre arquivo texto (`"r"`) e arquivo binário (`"rb"` / `"wb"`).
- `escrever_int()` e `ler_int()`: escrita explícita byte a byte em *little-endian* (evita problemas de *padding* de structs).
- `ranking_ordenar()`: algoritmo **Bubble Sort** ordenando as pontuações do maior para o menor.

---

## Nível 4 — Algoritmos Clássicos, Memória Dinâmica, Recursão e Ponteiros

### 6. [`include/didatico.h`](../include/didatico.h) e [`src/didatico.c`](../src/didatico.c)
Leia função por função — todas são independentes e em C11 puro:
1. **`didatico_busca_binaria()`**: intervalo `[inicio, fim]`, cálculo seguro `inicio + (fim - inicio) / 2` e descarte de metade da lista a cada iteração (`O(log n)`).
2. **`didatico_fisher_yates()`**: laço regressivo `for (int i = n - 1; i > 0; i--)` garantindo embaralhamento uniforme (`O(n)`).
3. **`RankingDinamico` (`malloc` / `realloc` / `free`)**: vetor que dobra de capacidade dinamicamente no *heap*, com ordenação por **Insertion Sort** (`ranking_dinamico_ordenar()`).
4. **`didatico_gerar_permutacoes()` e `permutar_rec()`**: **recursão** com caso base (`inicio == fim`) e *backtracking* (troca → chama recursivamente → desfaz troca).
5. **`didatico_contar_vogais_ponteiro()`**: **aritmética de ponteiros** percorrendo uma string com `p++`, `*p` e calculando o comprimento com `(p - texto)`.
6. **`didatico_grupo_da_fase()` e `RelatorioPartida`**: progressão pedagógica por grupos de fases e classificação de erros.

---

## Nível 5 — Loop Principal do Jogo e Interface de Terminal

### 7. [`include/jogo.h`](../include/jogo.h) e [`src/jogo.c`](../src/jogo.c)
**O que observar:**
- `avaliar_tentativa()`: função pura (sem `printf`/`printw`), fácil de testar automaticamente.
- `jogo_jogar()`: laço externo de fases + laço interno de tentativas + integração com o modo *"Como funciona"*, banner pedagógico e relatório final.

### 8. [`src/main.c`](../src/main.c), [`src/didatico_ui.c`](../src/didatico_ui.c) e [`src/ui.c`](../src/ui.c)
**O que observar:**
- Como `main()` inicializa `EstadoJogo` com `memset(&estado, 0, sizeof(estado))` e chama o `loop_principal`.
- Como `ui_menu()` reutiliza um único componente para vários menus diferentes passando um vetor `ItemMenu[]`.
- Como `didatico_ui.c` desenha o glossário e as telas passo a passo sem misturar regras de negócio na interface.

---

## Nível 6 — Testes Automatizados e Sanitizers

### 9. [`tests/test_framework.h`](../tests/test_framework.h), [`tests/test_fases.c`](../tests/test_fases.c) e [`tests/test_didatico.c`](../tests/test_didatico.c)
**O que observar:**
- Como macros simples (`TEST`, `ASSERT`, `ASSERT_EQ`, `ASSERT_STR_EQ`) formam um framework de testes sem bibliotecas externas.
- Rode `make test` e depois `make test_asan`: o `AddressSanitizer` verifica automaticamente se `malloc`/`realloc`/`free` e os buffers de strings não têm invasões nem vazamentos.

---

## Nível 7 (Opcional / Avançado) — Ponte C/C++ e Interface Gráfica

Depois de dominar os módulos em C11, vale espiar como o CLI se conecta ao banco lexical em C++17:
- [`include/dict.h`](../include/dict.h) — ponte `extern "C"` entre C11 e C++17.
- [`src/dicionario.cpp`](../src/dicionario.cpp) — busca binária real no banco comprimido de 2,61 milhões de palavras.
- [`src/roda_letras.cpp`](../src/roda_letras.cpp), [`src/gerador_fases.cpp`](../src/gerador_fases.cpp) e [`src/gui_app.cpp`](../src/gui_app.cpp) — versão gráfica X11.
