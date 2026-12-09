# WMLETRAS — Jogo Didático de Anagramas para APC

> Jogo de anagramas com roda de letras projetado como **ferramenta didática para a disciplina de Algoritmos e Programação de Computadores (APC)** — ensina C11, estruturas de dados e algoritmos clássicos enquanto se joga.

**Autor:** Washington Matheus Almeida Xavier — matrícula 252024622  
**Disciplina:** Algoritmos e Programação de Computadores (APC)  
**Licença:** [MIT](LICENSE)

---

## Objetivos de aprendizagem

Ao jogar e explorar o código do **WMLETRAS**, o estudante pratica e visualiza em funcionamento:

- **Fundamentos de C11:** variáveis, constantes (`#define`), condicionais, laços (`for`/`while`), vetores, matrizes e strings terminadas em `'\0'`.
- **Estruturação e memória:** `struct`, passagem por ponteiro (`EstadoJogo *`), aritmética de ponteiros (`p++`, `p - inicio`) e alocação dinâmica no *heap* (`malloc`, `realloc`, `free`).
- **Modularização e persistência:** separação entre cabeçalhos (`.h`) e implementação (`.c`), leitura de arquivos texto (`fopen`/`fscanf`) e escrita binária portátil (`fread`/`fwrite`).
- **Algoritmos clássicos:** vetor de frequência (`freq[26]`), busca binária (`O(log n)`), embaralhamento de Fisher-Yates (`O(n)`), ordenação (*Bubble Sort* e *Insertion Sort*) e recursão com *backtracking* (permutações).
- **Engenharia básica:** testes unitários automatizados e detecção de erros de memória com `AddressSanitizer` e `UBSan`.

---

## Público-alvo

- **Estudantes iniciantes de APC / Introdução à Programação em C** que querem ver como conceitos de aula aparecem em um projeto real completo.
- **Professores e monitores** que desejam demonstrar algoritmos em tempo real no terminal (vetor de frequência, busca binária, Fisher-Yates, recursão e ponteiros) e propor leituras guiadas de código.

---

## Por que o projeto mistura C e C++? (Qual é a versão didática?)

O repositório gera **dois executáveis**:

| Executável | Linguagem | Comando | Papel no projeto |
|---|---|---|---|
| **`wmletras_cli`** | **C11 + ncurses** | **`make run-cli`** | **Versão didática principal em C11 puro.** Código simples e direto para leitura de iniciantes em APC, com modo *"Como funciona"*, glossário, algoritmos passo a passo, progressão e relatório final. |
| **`wmletras`** | C++17 + X11/Cairo | **`make run`** | **Interface gráfica Matrix/Cairo** com roda circular interativa, gerador procedural e **todos os recursos didáticos de APC integrados** (reutilizando os mesmos módulos C11 via `extern "C"`). |

**Por que há módulos em C++17?**  
O dicionário comprimido PT-BR (`data/dicionario_ptbr.wmdb`, 2,61 milhões de palavras) e a janela gráfica X11 usam C++17 por conveniência de containers (`std::vector`, `std::string`) e renderização. O núcleo didático do jogo em C11 conversa com o dicionário através de uma pequena ponte `extern "C"` em [`include/dict.h`](include/dict.h), permitindo que toda a lógica estudada em APC permaneça em **C11 puro**.

> **Resumo prático:** para estudar APC e usar todos os recursos didáticos, execute sempre **`make run-cli`**!

---

## Como usar em sala de aula

1. **Demonstrar o vetor de frequência `freq[26]` ao vivo:**
   - Rode `make run-cli` → **Configurações** → **1. Modo 'Como funciona'** → ligue a explicação.
   - Inicie uma partida e digite palavras válidas e inválidas (por exemplo, repetir uma letra que só existe uma vez na roda ou digitar um número). O jogo mostra cada decremento de `freq[letra]` e o momento exato em que fica `-1`.
2. **Explorar o glossário conectado ao código:**
   - No menu principal, abra **Conceitos de APC** para navegar pelos 15 verbetes. Cada entrada traz explicação curta, trecho real do projeto e o caminho `arquivo:funcao` para abrir no editor.
3. **Executar algoritmos passo a passo com a turma:**
   - No menu principal, abra **Algoritmos passo a passo** e avance com **Enter**:
     - **Busca Binária:** visualize o intervalo `[inicio, fim]` caindo pela metade a cada passo.
     - **Fisher-Yates:** acompanhe cada troca `v[i] <-> v[j]` da direita para a esquerda.
     - **Recursão (permutações):** gere todas as `n!` permutações de palavras curtas (até 5 letras).
     - **Aritmética de ponteiros:** veja `p`, `*p`, `p++` e `(p - inicio)` percorrendo uma string.
4. **Acompanhar a progressão e revisar erros:**
   - Na campanha de 15 fases, cada bloco de 3 fases destaca um tema de APC (fases 1–3 *Laços e Variáveis*, 4–6 *Vetores e Strings*, 7–9 *Funções e Structs*, 10–12 *Arquivos*, 13–15 *Busca e Ordenação*).
   - Ao terminar (ou digitar `SAIR`), o **Relatório Final** lista os conceitos vistos, os erros classificados por tipo e sugere qual conceito revisar.
5. **Seguir a leitura guiada do código:**
   - Consulte [`docs/GUIA_DE_LEITURA.md`](docs/GUIA_DE_LEITURA.md) para a ordem recomendada de leitura do arquivo mais simples ao mais avançado.

---

## Mapa: Conceito de APC → Arquivo no Projeto

| Conceito de APC | Onde ver no código | Função / Estrutura |
|---|---|---|
| Variáveis e constantes (`#define`) | [`include/tipos.h`](include/tipos.h) · [`src/jogo.c`](src/jogo.c) | `PTS_ACERTO`, `MAX_FASES`, `jogo_jogar` |
| Laços (`while` / `for`) e condicionais | [`src/jogo.c`](src/jogo.c) · [`src/main.c`](src/main.c) | `jogo_jogar`, `loop_principal` |
| Vetor (`freq[26]`) | [`src/fases.c`](src/fases.c) | `validar_com_frequencia`, `resposta_valida_verbosa` |
| Matriz de strings (`char[][]`) | [`include/tipos.h`](include/tipos.h) · [`src/jogo.c`](src/jogo.c) | `Fase.respostas[MAX_RESPOSTAS][MAX_PALAVRA]`, `avaliar_tentativa` |
| Strings em C (`'\0'`, `strcmp`, `strncpy`) | [`src/fases.c`](src/fases.c) · [`src/jogo.c`](src/jogo.c) | `fases_carregar`, `jogo_jogar` |
| `struct` (registros) | [`include/tipos.h`](include/tipos.h) · [`include/conceitos.h`](include/conceitos.h) | `Fase`, `EstadoJogo`, `EntradaRanking`, `ConceitoAPC` |
| Ponteiros (passagem por referência) | [`src/fases.c`](src/fases.c) · [`src/ranking.c`](src/ranking.c) | `fases_reiniciar_acertos`, `ranking_carregar` |
| Aritmética de ponteiros (`p++`, `p - inicio`) | [`src/didatico.c`](src/didatico.c) | `didatico_contar_vogais_ponteiro` |
| Funções e modularização (`.h` / `.c`) | [`include/jogo.h`](include/jogo.h) · [`include/didatico.h`](include/didatico.h) | `avaliar_tentativa`, separação lógica vs UI (`didatico.c` vs `didatico_ui.c`) |
| Arquivos texto (`fopen`, `fscanf`, `fclose`) | [`src/fases.c`](src/fases.c) | `fases_carregar` (`data/entrada.txt`) |
| Arquivos binários (`fread`, `fwrite`) | [`src/ranking.c`](src/ranking.c) | `ranking_carregar`, `ranking_escrever` (`ranking.bin`) |
| Busca binária (`O(log n)`) | [`src/didatico.c`](src/didatico.c) · [`src/dicionario.cpp`](src/dicionario.cpp) | `didatico_busca_binaria`, `buscar_bloco` |
| Embaralhamento (Fisher-Yates) | [`src/didatico.c`](src/didatico.c) · [`src/roda_letras.cpp`](src/roda_letras.cpp) | `didatico_fisher_yates`, `embaralhar` |
| Ordenação (*Bubble Sort* e *Insertion Sort*) | [`src/ranking.c`](src/ranking.c) · [`src/didatico.c`](src/didatico.c) | `ranking_ordenar` (Bubble), `ranking_dinamico_ordenar` (Insertion) |
| Alocação dinâmica (`malloc`/`realloc`/`free`) | [`src/didatico.c`](src/didatico.c) | `ranking_dinamico_iniciar`, `ranking_dinamico_adicionar`, `ranking_dinamico_liberar` |
| Recursão (*backtracking* de permutações) | [`src/didatico.c`](src/didatico.c) | `permutar_rec`, `didatico_gerar_permutacoes` |
| Testes unitários e ASan/UBSan | [`tests/test_framework.h`](tests/test_framework.h) · [`tests/test_didatico.c`](tests/test_didatico.c) | `make test`, `make test_asan` |

---

## Instalação, compilação e execução

### Pré-requisitos (Linux / Debian / Ubuntu)

```bash
sudo apt-get install gcc g++ make libncurses-dev zlib1g-dev libx11-dev
```

*(Sem X11 instalado, o `Makefile` compila automaticamente apenas a versão CLI.)*

### Compilar e rodar

```bash
cd Sistema-Jogo-C
make            # compila wmletras (GUI) e wmletras_cli (CLI didático)
make run-cli    # executa a versão didática de terminal (C11 + ncurses)
make run        # executa a interface gráfica X11 (C++17)
```

> Execute sempre a partir da raiz do projeto, pois os caminhos `data/entrada.txt` e `data/dicionario_ptbr.wmdb` são relativos.

### Comandos do `Makefile`

| Comando | Descrição |
|---|---|
| `make` / `make all` | Compila GUI (`wmletras`) e CLI didático (`wmletras_cli`) com `-Werror` |
| `make cli` | Compila apenas a versão didática CLI (`wmletras_cli`) |
| `make run-cli` | Compila e executa a versão didática no terminal (`./wmletras_cli`) |
| `make run` | Compila e executa a interface gráfica (`./wmletras`) |
| `make test` | Compila e executa todos os 8 conjuntos de testes em `tests/` |
| `make test_asan` | Executa todos os testes com `AddressSanitizer` e `UBSan` (memória/UB) |
| `make asan` | Compila os binários do jogo com sanitizers (`*_asan`) |
| `make banco` | Regera `data/dicionario_ptbr.wmdb` com `tools/gerar_banco_ptbr.py` |
| `make clean` | Remove `build/` e binários gerados na raiz |
| `make pacote` | Gera o pacote limpo de entrega (`wmletras_entregavel.tar.gz`) sem `build/`, `deps/`, binários ou `.git` |

---

## Controles do CLI Didático (`wmletras_cli`)

| Tecla / Comando | Ação |
|---|---|
| `↑` / `↓` ou `W` / `S` | Navegar nos menus e no glossário |
| `←` / `→` ou `A` / `D` | Folhear conceito anterior / próximo dentro do glossário |
| `Enter` / `F` | Confirmar opção / avançar passo nos algoritmos |
| `Q` / `0` / `Esc` | Voltar ao menu anterior |
| `SAIR` (durante a partida) | Salva pontuação no ranking e exibe o Relatório Final de APC |

### Pontuação

- Palavra-alvo correta: `+100 pts` (no Modo Desafio, até `+50 pts` de bônus por velocidade)
- Fase concluída: `+25 pts`
- Palavra errada: `-10 pts` (mínimo `0`; palavras fora do dicionário não descontam pontos)
- Easter egg: digite `67` em **Configurações**.

---

## Estrutura do entregável

```text
Sistema-Jogo-C/
├── docs/
│   └── GUIA_DE_LEITURA.md     # Ordem sugerida de leitura do código para iniciantes
├── data/
│   ├── entrada.txt            # 15 fases da campanha CLI
│   └── dicionario_ptbr.wmdb   # Banco lexical PT-BR (2,61M+ palavras)
├── include/                   # Cabeçalhos (.h para C11, .hpp para GUI C++17)
├── src/                       # Fontes (núcleo didático em C11 + GUI opcional em C++17)
├── tests/                     # Micro-framework próprio + 8 suítes de testes (C e C++)
├── tools/                     # Script gerador do banco lexical
├── Makefile
├── README.md
└── LICENSE
```
