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

