# WMLETRAS 🟩

> Jogo de anagramas com **interface gráfica C++17 (X11/XWayland + Cairo/Software AA)** e **modo terminal ncurses (C11)**, estilo Matrix/hacker, alimentado por um **banco lexical PT-BR de 2,61+ milhões de palavras** e **roda circular interativa**.

**Autor:** Washington Matheus Almeida Xavier — matrícula 252024622  
**Disciplina:** Algoritmos e Programação de Computadores (APC)  
**Licença:** [MIT](LICENSE)

---

## Como jogar

Cada fase apresenta um conjunto de letras embaralhadas em círculo. Forme palavras válidas em português usando **apenas** as letras disponíveis e encontre todas as palavras-alvo para avançar.

### Modos de Jogo

1. **Campanha (Banco PT-BR):** 15 fases geradas proceduralmente a partir do banco lexical, com progressão gradual de dificuldade (*Fácil → Média → Difícil → Desafio*).
2. **Modo Infinito:** geração contínua de novas rodas e desafios sem repetir sementes.
3. **Modo Desafio:** cronômetro regressivo por fase (30 / 45 / 60 / 90 s) com bônus proporcional à velocidade de acerto.
4. **Fases Clássicas:** as 15 fases editáveis de [`data/entrada.txt`](data/entrada.txt).

### Roda Circular de Letras 🎯

- As letras disponíveis são dispostas em círculo e embaralhadas com Fisher-Yates (com animação angular suave).
- **Arrasto contínuo com o mouse:** clique em uma letra e arraste pelos nós para traçar o caminho da palavra; voltar para o **penúltimo nó** desfaz o último passo (*backtrack*).
- **Letras repetidas:** nós distintos com a mesma letra podem ser usados na mesma palavra.
- **Prévia ao vivo:** exibe a palavra sendo montada com indicação visual de prefixo válido ou palavra existente no dicionário PT-BR.
- **Palavras Bônus:** palavras reais em português formáveis com as letras da roda que não fazem parte da lista-alvo concedem **+25 pts** extras na GUI.

### Controles

#### Interface Gráfica (`wmletras`)

| Ação / Tecla               | Efeito                                                  |
|----------------------------|---------------------------------------------------------|
| Arrastar com botão esquerdo| Traçar o caminho da palavra na roda e soltar para enviar|
| Voltar ao penúltimo nó     | Desfazer a última letra do caminho (*backtrack*)        |
| `A`–`Z`                    | Selecionar letra correspondente na roda                 |
| `Backspace`                | Remover a última letra do caminho                       |
| `Enter`                    | Confirmar palavra                                       |
| `Espaço`                   | Embaralhar letras na roda                               |
| `Esc`                      | Limpar caminho atual                                    |
| Botões na tela / Setas     | Navegar nos menus, pedir dica (`-15 pts`) ou salvar/sair|

#### Modo Terminal (`wmletras_cli`)

| Tecla / Comando | Ação                                      |
|-----------------|-------------------------------------------|
| `↑` / `W`       | Mover seleção para cima nos menus         |
| `↓` / `S`       | Mover seleção para baixo nos menus        |
| `Enter` / `F`   | Confirmar / Entrar                        |
| `SAIR`          | Salvar pontuação no ranking e encerrar    |

> **Entrada sem ENTER:** no modo terminal via `ncurses`, todas as teclas dos menus são capturadas imediatamente.

### Pontuação

| Evento                           | Pontos             |
|----------------------------------|--------------------|
| Palavra-alvo correta             | `+100`             |
| Palavra bônus no banco PT-BR (GUI)| `+25`             |
| Passar de fase                   | `+25`              |
| Acerto rápido (Modo Desafio)     | `+0` a `+50` bônus |
| Usar dica (GUI)                  | `−15`              |
| Palavra errada                   | `−10` (mín. `0`)   |

### Modo Desafio 🕐

- Cronômetro regressivo configurável (`30 / 45 / 60 / 90 s`) e tamanho da roda configurável na GUI (`5 / 6 / 7 / 8` letras).
- O HUD mostra o tempo restante ao vivo com transição de cor verde → amarelo → vermelho.
- Acertos rápidos ganham bônus proporcional ao tempo restante (máximo `+50 pts`).
- Tempo esgotado encerra a fase sem o bônus de conclusão.

---

## Dicionário PT-BR (`WMDB`) e Gerador de Fases 📖

- **Banco binário `data/dicionario_ptbr.wmdb`:** gerado por [`tools/gerar_banco_ptbr.py`](tools/gerar_banco_ptbr.py) unificando `aspell pt_BR` flexionado, `/usr/share/dict/brazilian`, `/usr/share/hunspell/pt_BR.dic` e `data/entrada.txt`:
  - **Camada 1:** **2.612.260 palavras** únicas em blocos *front-coded* (`block_size = 64`), comprimidos com `zlib` e validados por `CRC32` para consulta exata e de prefixos via busca binária.
  - **Camada 2:** **467.448 palavras comuns/lemas** com forma de exibição UTF-8 acentuada (ex.: `CORAÇÃO`, `SAÚDE`, `FÁCIL`), sendo **12.287 palavras núcleo (`tier 1`)** usadas como sementes do gerador.
- **Normalização UTF-8 PT-BR:** aceita entradas com ou sem acentos/cedilha (`ÁÀÂÃÉÊÍÓÔÕÚÜÇ`) e valida em cima da forma normalizada.
- **Prioridade na fase:** tentativas que batem com uma resposta-alvo da fase são aceitas imediatamente; apenas tentativas que não são alvos passam pela validação de palavra bônus/dicionário.
- **Ponte `extern "C"`:** [`include/dict.h`](include/dict.h) expõe `dict_inicializar()`, `dict_existe()`, `dict_existe_prefixo()`, `dict_total_palavras()`, `dict_carregado_do_banco()` e `dict_normalizar()` para os módulos em C11.

---

## Instalação e compilação

### Pré-requisitos
- GCC ≥ 9 e G++ ≥ 9 (`C11` + `C++17`)
- `make`
- **libncurses-dev**, **zlib1g-dev** e **libx11-dev** (sem X11 no sistema, o `Makefile` compila automaticamente apenas a versão CLI)
- `python3` (opcional, apenas para regerar o banco via `make banco`)

### Instalar dependências (Debian/Ubuntu)

```bash
sudo apt-get install libncurses-dev zlib1g-dev libx11-dev
```

Caso não tenha `sudo` para `ncurses`, o `Makefile` detecta automaticamente a ausência do header no sistema e usa a cópia local em `deps/`.

### Compilar e executar

```bash
git clone https://github.com/Wmatheus-xavier/Sistema-Jogo-C.git
cd Sistema-Jogo-C
make        # compila wmletras (GUI) e wmletras_cli (terminal)
make run    # executa a interface gráfica C++
```

> **Importante:** execute sempre a partir da raiz do projeto (onde está o `Makefile`), pois o jogo carrega `data/entrada.txt` e `data/dicionario_ptbr.wmdb` por caminho relativo.

### Outros targets do Makefile

| Comando            | O que faz                                                              |
|--------------------|------------------------------------------------------------------------|
| `make all`         | Compila GUI (`wmletras`) e CLI (`wmletras_cli`) com `-Werror`          |
| `make gui`         | Compila apenas a interface gráfica (`wmletras`)                        |
| `make cli`         | Compila apenas a interface de terminal (`wmletras_cli`)                |
| `make run`         | Compila e executa a GUI (`./wmletras`)                                 |
| `make run-cli`     | Compila e executa o terminal (`./wmletras_cli`)                        |
| `make banco`       | Regera `data/dicionario_ptbr.wmdb` via `tools/gerar_banco_ptbr.py`     |
| `make debug`       | Compila com `-g -O0` (`wmletras_debug`)                                |
| `make asan`        | Compila com AddressSanitizer + UBSan (`wmletras_asan`, `wmletras_cli_asan`) |
| `make test`        | Compila e executa todos os 7 binários de teste em `tests/`             |
| `make test_asan`   | Compila e executa todos os 7 testes com AddressSanitizer + UBSan       |
| `make clean`       | Remove binários e artefatos de build (`build/`)                        |

### Modo Headless (prévia visual offscreen)

```bash
./wmletras --headless-demo /tmp/wmletras_preview.ppm
```

---

## Estrutura do projeto

```text
Sistema-Jogo-C/
├── data/
│   ├── dicionario_ptbr.wmdb   # Banco lexical binário PT-BR (2,61M+ palavras)
│   └── entrada.txt            # 15 fases clássicas (96 respostas validadas)
├── include/
│   ├── banco_formato.h        # Especificação binária WMDB v1
│   ├── canvas2d.hpp           # Renderizador 2D ARGB32 (Cairo + Software AA)
│   ├── dict.h                 # Ponte extern "C" para o dicionário PT-BR
│   ├── dicionario.hpp         # Motor DicionarioPTBR (C++17)
│   ├── fases.h                # Carregamento e validação de fases
│   ├── gerador_fases.hpp      # Gerador procedural de fases e campanha
│   ├── gui_app.hpp            # Aplicação gráfica X11 (GuiApp)
│   ├── jogo.h                 # Lógica da partida CLI
│   ├── ranking.h              # Persistência portátil do ranking
│   ├── roda_letras.hpp        # Roda circular de letras com arrasto
│   ├── tipos.h                # Structs e constantes compartilhadas
│   └── ui.h                   # UI ncurses (menus, cronômetro, ranking_exibir)
├── src/
│   ├── canvas2d.cpp           # Cairo via dlopen + fallback Software AA (SDF)
│   ├── dicionario.cpp         # Implementação DicionarioPTBR + ponte extern "C"
│   ├── fases.c                # Carregamento de fases com rejeição de duplicatas
│   ├── gerador_fases.cpp      # Gerador de fases por dificuldade e campanha
│   ├── gui_app.cpp            # Interface gráfica X11 + loop de eventos
│   ├── jogo.c                 # Lógica da partida CLI + cronômetro
│   ├── main.c                 # Ponto de entrada CLI (ncurses)
│   ├── main_gui.cpp           # Ponto de entrada GUI + --headless-demo
│   ├── ranking.c              # Persistência binária do ranking (formato WMLR)
│   ├── roda_letras.cpp        # Geometria circular, embaralhamento e caminho
│   └── ui.c                   # Implementação ncurses da UI e ranking_exibir
├── tests/
│   ├── test_framework.h       # Micro-framework de testes C (sem dependências)
│   ├── test_dict.c            # Testes da ponte C e regressão das 15 fases
│   ├── test_fases.c           # Testes do carregador de fases
│   ├── test_ranking.c         # Testes de persistência do ranking
│   ├── test_roda_letras.cpp   # Testes da roda circular, arrasto e backtrack
│   ├── test_dicionario_novo.cpp # Testes UTF-8, prefixos e benchmark
│   ├── test_gerador_fases.cpp # Testes de geração por dificuldade e campanha
│   └── test_gui_render.cpp    # Testes de renderização offscreen de todas as telas
├── tools/
│   └── gerar_banco_ptbr.py    # Gerador do banco data/dicionario_ptbr.wmdb
├── .github/workflows/ci.yml   # Pipeline CI (build, testes e ASan/UBSan)
├── Makefile
├── LICENSE
└── README.md
```

---

## Formato do `data/entrada.txt`

```text
# Comentários começam com #
LETRAS_DA_FASE
NUMERO_DE_RESPOSTAS
RESPOSTA1
RESPOSTA2
...
-
```

**Regras:**
- `LETRAS_DA_FASE`: string sem espaços, maiúsculas ou minúsculas (convertidas automaticamente).
- `NUMERO_DE_RESPOSTAS`: inteiro de 1 a 20 (tokens excedentes são consumidos sem dessincronizar as fases seguintes).
- Cada `RESPOSTA` deve ser formável com as letras da fase e única na fase — respostas inválidas ou duplicadas são ignoradas com aviso em `stderr`.
- O separador `-` marca o fim de cada fase (suporta até 50 fases).

---

## Easter egg 🥚

Há um código secreto (`67`) escondido na tela de **Configurações** (tanto na CLI quanto na GUI). Os pontos bônus são acumulados e aplicados na sua próxima partida.

---

## Decisões técnicas

| Decisão | Justificativa |
|---------|---------------|
| Banco `WMDB` *front-coded* + `zlib` + `CRC32` | Armazena 2,61M+ palavras em ~3,7 MiB com busca binária por blocos em microssegundos |
| Camada 2 separada com formas UTF-8 | Mantém geração de fases com vocabulário natural e exibição acentuada sem inflar o índice |
| `RodaLetras` desacoplada da renderização | Permite testar geometria, Fisher-Yates, arrasto e *backtrack* sem depender de X11 |
| `Canvas2D` com `libcairo.so.2` via `dlopen` + fallback SDF | Renderização anti-aliased com UTF-8 sem exigir headers `-dev` de Cairo em build time |
| Isolamento de `<X11/Xlib.h>` em `src/gui_app.cpp` | Evita poluição de macros (`None`, `Status`, `Bool`) nos headers C++ do projeto |
| Ponte `extern "C"` em `include/dict.h` | Integra o novo motor C++17 ao modo terminal C11 sem duplicar dicionário |
| `ranking.c` desacoplado de `ncurses` | Compartilha leitura/escrita portátil (`WMLR`) entre CLI e GUI via `ranking_carregar()` |
| `EstadoJogo` passado por ponteiro | Elimina variáveis globais soltas; estado localizável e testável |

---

## Implementado ✅

| # | Recurso | Onde encontrar |
|---|---------|----------------|
| 1 | **Interface Gráfica C++17 (`wmletras`)** — X11 + Cairo/Software AA, tema Matrix, 9 telas e `--headless-demo`. | [`src/canvas2d.cpp`](src/canvas2d.cpp) · [`src/gui_app.cpp`](src/gui_app.cpp) · [`src/main_gui.cpp`](src/main_gui.cpp) |
| 2 | **Roda Circular de Letras** — posicionamento circular, arrasto contínuo, *backtrack* e teclado sincronizado. | [`include/roda_letras.hpp`](include/roda_letras.hpp) · [`src/roda_letras.cpp`](src/roda_letras.cpp) |
| 3 | **Banco Lexical PT-BR (`2,61M+` palavras)** — formato binário `WMDB` + gerador Python + validação UTF-8/prefixos. | [`tools/gerar_banco_ptbr.py`](tools/gerar_banco_ptbr.py) · [`include/dicionario.hpp`](include/dicionario.hpp) · [`src/dicionario.cpp`](src/dicionario.cpp) |
| 4 | **Gerador Procedural de Fases** — sementes núcleo, 4 dificuldades, campanha de 15 fases e modo infinito. | [`include/gerador_fases.hpp`](include/gerador_fases.hpp) · [`src/gerador_fases.cpp`](src/gerador_fases.cpp) |
| 5 | **Modo Desafio com Cronômetro** — regressivo por fase com bônus proporcional à velocidade. | [`src/jogo.c`](src/jogo.c) · [`src/gui_app.cpp`](src/gui_app.cpp) · [`include/tipos.h`](include/tipos.h) |
| 6 | **Interface Terminal ncurses (`wmletras_cli`)** — menus sem ENTER, HUD ao vivo e ponte C para o banco PT-BR. | [`src/ui.c`](src/ui.c) · [`src/main.c`](src/main.c) · [`include/dict.h`](include/dict.h) |
| 7 | **Suíte de 7 Testes + ASan/UBSan** — cobertura C11 e C++17 automatizada no `Makefile` e GitHub Actions. | [`tests/`](tests/) · [`.github/workflows/ci.yml`](.github/workflows/ci.yml) |

---

## Ideias de evolução futura 🔭

1. **Efeitos sonoros na GUI** — adicionar feedback sonoro leve (acerto, erro, bônus e vitória) opcional nas configurações.
2. **Persistência de progresso de campanha** — salvar fase atual e sementes usadas em arquivo para continuar depois.
3. **Suporte nativo a Wayland** — backend adicional sem depender de XWayland.
4. **Acentos no modo terminal** — migrar `wmletras_cli` para `ncursesw` + `wchar_t` para exibir e digitar acentos também no terminal.
