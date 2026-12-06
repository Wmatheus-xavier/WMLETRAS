# WMLETRAS 🟩

> Jogo de anagramas com **interface gráfica C++17 (X11 + Cairo/Software AA)** e **modo terminal ncurses (C11)**, estilo Matrix/hacker, com **banco de dados PT-BR de 2,61+ milhões de palavras**.

**Autor:** Washington Matheus Almeida Xavier — matrícula 252024622  
**Disciplina:** Algoritmos e Programação de Computadores (APC)  
**Licença:** [MIT](LICENSE)

---

## Como jogar

Cada fase apresenta um conjunto de letras embaralhadas. Forme palavras usando **apenas** essas letras e as encontre todas para avançar.

```
+-----------------------------------+
|  Fase 2/15  |  Palavras: 3/6  |  Pontos: 325  |  Jogador: Theus
|
|   LETRAS DISPONIVEIS:
|
|   I -- A -- L -- M -- T
|
|   [ LATIM      ]
|   [ ??????     ]
|   [ ??????     ]
|   [ MIL        ]
|   [ ??????     ]
|   [ ??????     ]
|
|   Digite a palavra (ou SAIR para salvar e sair): _
```

### Controles

| Tecla / Tecla Especial | Ação                      |
|------------------------|---------------------------|
| `↑` / `W`              | Mover seleção para cima   |
| `↓` / `S`              | Mover seleção para baixo  |
| `Enter` / `F`          | Confirmar / Entrar        |

> **Entrada sem ENTER:** graças ao ncurses, todas as teclas dos menus são capturadas imediatamente, sem precisar pressionar ENTER.

### Pontuação

| Evento                              | Pontos            |
|-------------------------------------|-------------------|
| Palavra correta                     | +100              |
| Palavra errada                      | −10 (mín. 0)      |
| Passar de fase                      | +25               |
| **Acerto rápido (modo desafio)**    | **+0 a +50 bônus** |

### Modo Desafio 🕐

- Cada fase tem um **cronômetro regressivo** configurável (30 / 45 / 60 / 90 s).
- O HUD mostra o tempo restante **ao vivo**, colorindo verde → amarelo → vermelho.
- Acertos rápidos ganham bônus proporcional ao tempo restante (máx. +50 pts).
- Tempo esgotado: a fase encerra automaticamente sem bônus de conclusão.
- Configure em **"Configurar desafio"** no menu principal.

### Interface Gráfica C++17 & Roda Circular de Letras 🎯

Além do modo terminal (`wmletras_cli`), o projeto conta com uma interface gráfica nativa em **X11** (`wmletras`) com renderização via **Cairo** (carregado dinamicamente via `dlopen`) e fallback **Software Anti-Aliased**:

- **Roda Circular de Letras (`RodaLetras`):** letras dispostas em círculo com **arrasto contínuo do mouse** (conectando letras com linha luminosa e suporte a *backtrack* para desfazer a última letra) ou entrada por teclado (`A–Z`, `Backspace`, `Enter`, `Espaço` para embaralhar).
- **4 Modos de Jogo:**
  - **Campanha:** 15 fases geradas proceduralmente com progressão de dificuldade.
  - **Infinito:** fases contínuas sem repetição de sementes.
  - **Modo Desafio:** cronômetro regressivo configurável e bônus de velocidade.
  - **Clássico:** fases originais de `data/entrada.txt`.
- **Palavras Bônus:** palavras válidas no banco PT-BR que não estão na lista alvo concedem **+25 pts** extras.

### Dicionário PT-BR (`.wmdb`) 📖

- O antigo dicionário estático foi substituído pelo banco binário comprimido `data/dicionario_ptbr.wmdb` (**2 612 260 palavras** na Camada 1 para validação O(log N) + **467 448 palavras comuns** na Camada 2 para geração de fases e exibição com acentos UTF-8).
- As tentativas são primeiro comparadas com as respostas válidas da fase. **Se a tentativa acerta, ela é aceita imediatamente**, independentemente do dicionário.
- Tentativas que **não são respostas da fase** são verificadas no banco PT-BR; palavras desconhecidas são rejeitadas **sem perda de pontos** no modo CLI (ou penalidade configurada na GUI).
- O dicionário pode ser desligado na tela **"Configurar desafio"**.

---

## Instalação e compilação

### Pré-requisitos
- GCC ≥ 9 e G++ ≥ 9 (C11 + C++17)
- make
- **libncurses-dev**, **zlib1g-dev** e **libx11-dev** (para GUI X11; sem X11, compila apenas a versão CLI)
- Linux, macOS ou Windows com MinGW/MSYS2 + PDCurses

### Instalar dependências (Debian/Ubuntu)

```bash
sudo apt-get install libncurses-dev zlib1g-dev libx11-dev
```

Caso não tenha sudo, o Makefile detecta automaticamente a ausência do header
e usa a cópia local em `deps/` (criada pelo script abaixo):

```bash
apt-get download libncurses-dev
dpkg-deb -x libncurses-dev_*.deb deps/
```

### Compilar e executar

```bash
git clone https://github.com/Wmatheus-xavier/Sistema-Jogo-C.git
cd wmletras
make        # compila
make run    # compila e executa
```

> **Importante:** execute sempre a partir da raiz do projeto (onde está o `Makefile`), pois o jogo procura `data/entrada.txt` como caminho relativo.

### Outros targets do Makefile

| Comando          | O que faz                                                        |
|------------------|------------------------------------------------------------------|
| `make all`       | Compila GUI (`wmletras`) e CLI (`wmletras_cli`) com `-Werror`    |
| `make gui`       | Compila apenas a interface gráfica (`wmletras`)                  |
| `make cli`       | Compila apenas a interface de terminal (`wmletras_cli`)          |
| `make run`       | Compila e executa a GUI (`./wmletras`)                           |
| `make run-cli`   | Compila e executa o terminal (`./wmletras_cli`)                  |
| `make banco`     | Regera `data/dicionario_ptbr.wmdb` via `tools/gerar_banco_ptbr.py`|
| `make debug`     | Compila com `-g -O0` (`wmletras_debug`)                          |
| `make asan`      | Compila com AddressSanitizer + UBSan (`*_asan`)                  |
| `make test`      | Compila e executa todos os 7 binários de teste em `tests/`       |
| `make test_asan` | Compila e executa todos os 7 testes com ASan + UBSan             |
| `make clean`     | Remove binários e artefatos de build (`build/`)                  |

---

## Estrutura do projeto

```
wmletras/
├── data/
│   ├── dicionario_ptbr.wmdb # Banco binário PT-BR (2,61M+ palavras)
│   └── entrada.txt          # Fases clássicas do jogo (editável)
├── include/
│   ├── banco_formato.h      # Especificação binária WMDB v1
│   ├── canvas2d.hpp         # Canvas 2D ARGB32 (Cairo + Software AA)
│   ├── dict.h               # Ponte extern "C" para o dicionário PT-BR
│   ├── dicionario.hpp       # Motor DicionarioPTBR (C++17)
│   ├── fases.h              # Carregamento e validação de fases
│   ├── gerador_fases.hpp    # Gerador procedural de fases e campanha
│   ├── gui_app.hpp          # Aplicação gráfica X11 (GuiApp)
│   ├── jogo.h               # Lógica da partida CLI
│   ├── ranking.h            # Persistência portátil do ranking
│   ├── roda_letras.hpp      # Roda circular de letras com arrasto
│   ├── tipos.h              # Structs e constantes compartilhadas
│   └── ui.h                 # UI ncurses (menus, cronômetro, ranking_exibir)
├── src/
│   ├── canvas2d.cpp         # Implementação Cairo (dlopen) + Software AA
│   ├── dicionario.cpp       # Implementação DicionarioPTBR + ponte extern "C"
│   ├── fases.c              # Implementação do carregador de fases
│   ├── gerador_fases.cpp    # Implementação do gerador de fases
│   ├── gui_app.cpp          # Interface gráfica X11 + loop de eventos
│   ├── jogo.c               # Lógica da partida CLI + cronômetro
│   ├── main.c               # Ponto de entrada CLI (ncurses)
│   ├── main_gui.cpp         # Ponto de entrada GUI + --headless-demo
│   ├── ranking.c            # Persistência binária do ranking (desacoplada da UI)
│   ├── roda_letras.cpp      # Física e interação da roda de letras
│   └── ui.c                 # Implementação ncurses da UI e ranking_exibir
├── tests/
│   ├── test_framework.h
│   ├── test_dict.c
│   ├── test_fases.c
│   ├── test_ranking.c
│   ├── test_roda_letras.cpp
│   ├── test_dicionario_novo.cpp
│   ├── test_gerador_fases.cpp
│   └── test_gui_render.cpp
├── tools/
│   └── gerar_banco_ptbr.py  # Gerador do banco .wmdb
├── Makefile
├── LICENSE
└── README.md
```

---

## Formato do `data/entrada.txt`

```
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
- `NUMERO_DE_RESPOSTAS`: inteiro de 1 a 20.
- Cada `RESPOSTA` deve ser formável com as letras da fase — o jogo valida isso na carga e ignora respostas inválidas com aviso no stderr.
- O separador `-` marca o fim de cada fase.
- Suporta até 50 fases.
- Linhas iniciadas com `#` são ignoradas (comentários).

**Exemplo:**
```
# Fase fácil — letras de RAAUG
RAAUG
5
RUGA
GRAU
RUA
AGUA
AGUAR
-
```

---

## Easter egg 🥚

Há um código secreto escondido na tela de **Configurações**. Os pontos bônus são acumulados e aplicados na sua próxima partida. Tente descobrir!

---

## Decisões técnicas

| Decisão | Justificativa |
|---------|---------------|
| Arquivos separados por módulo | Facilita leitura, teste e manutenção independente |
| `EstadoJogo` passado por ponteiro | Elimina variáveis globais; estado localizável e testável |
| Formato de ranking campo a campo | Evita dependência de padding/endianness do compilador |
| `ui_menu()` genérico com ncurses | Entrada em tempo real sem ENTER; setas funcionam |
| Cronômetro via `time()` + `timeout(100)` ncurses | Sem threads; callback de tick a cada segundo no getch loop |
| Dicionário como tabela hash estática | Zero alocação dinâmica; `dict_existe()` em O(1) médio |
| `ui_ler_linha_timeout()` com callback | Separa I/O de lógica; cronômetro atualizável sem redesenho total |
| `fscanf` + validação `resposta_valida()` | Detecta erros no `entrada.txt` em tempo de carga |
| Testes sem framework externo | Sem dependências; `make test` funciona em qualquer máquina com gcc |

---

## Referências de aprendizado

- Abertura de arquivos em C: <https://youtu.be/MtYuhRtQPHU>
- Limpeza de tela via ANSI: <https://stackoverflow.com/q/55672661>
- Cores no terminal: <https://youtu.be/Hl-7xMl7bn0>

---

## Implementado ✅

As ideias abaixo estavam listadas como "evolução futura" no commit inicial e
foram totalmente implementadas no código local (branch `main`):

| # | Ideia original | Onde encontrar |
|---|----------------|----------------|
| 1 | **Modo desafio com tempo** — cronômetro regressivo por fase; acertos rápidos dão bônus proporcional ao tempo restante (máx. +50 pts, `BONUS_RAPIDO_MAX`). | [`src/jogo.c`](src/jogo.c) · [`src/main.c`](src/main.c) · [`include/tipos.h`](include/tipos.h) |
| 2 | **Dicionário embutido** — 1 536 palavras PT-BR em tabela hash; tentativas inválidas rejeitadas sem penalidade; desligável no menu. | [`src/dict.c`](src/dict.c) · [`include/dict.h`](include/dict.h) |
| 3 | **Interface ncurses** — `printf` substituído por `printw`/`mvprintw`; menus com setas sem ENTER; entrada em tempo real com `getch()`; HUD do cronômetro atualizado ao vivo via `mvprintw`. | [`src/ui.c`](src/ui.c) · [`include/ui.h`](include/ui.h) |

---

## Ideias de evolução futura 🔭

1. **Mais fases** — ampliar `data/entrada.txt` com novas letras e respostas (contribuições bem-vindas!).
2. **Feedback visual de erro** — chamar `beep()` / `flash()` do ncurses ao errar uma palavra, em vez de apenas texto vermelho.
3. **Animação de letra revelada** — usar `mvchgat()` para piscar o slot de resposta quando uma palavra é acertada, sem redesenhar toda a tela.
4. **Suporte a acentos** — migrar de `ncurses` + `char` para `ncursesw` + `wchar_t` para aceitar ã/õ/é/etc. tanto na entrada quanto nas respostas (branch recomendado: `feat/acentos`).
