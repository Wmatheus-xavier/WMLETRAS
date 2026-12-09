# =============================================================================
# Makefile — WMLETRAS
# Uso: make [all | gui | cli | run | run-cli | banco | debug | asan | test | test_asan | clean]
# =============================================================================

CC      := gcc
CXX     := g++

# Detecta se ncurses.h está no sistema; caso contrário, usa deps/ local
NCURSES_SYS := $(shell [ -f /usr/include/ncurses.h ] && echo yes || echo no)
ifeq ($(NCURSES_SYS),yes)
  NCURSES_INC :=
  NCURSES_LIB := -lncurses
else
  NCURSES_INC := -Ideps/usr/include
  NCURSES_LIB := -Ldeps/usr/lib/x86_64-linux-gnu -lncurses
endif

# Detecta se X11 (Xlib.h) está disponível no sistema
X11_SYS := $(shell [ -f /usr/include/X11/Xlib.h ] && echo yes || echo no)

CFLAGS      := -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude $(NCURSES_INC)
CXXFLAGS    := -std=c++17 -Wall -Wextra -Wpedantic -Werror -Iinclude
LDFLAGS_CLI := $(NCURSES_LIB) -lz
LDFLAGS_GUI := -lX11 -ldl -lz

DBGFLAGS    := -g -O0 -DDEBUG
SANFLAGS    := -fsanitize=address,undefined -g -O1

SRC_DIR     := src
TEST_DIR    := tests
OBJ_DIR     := build/obj
ASAN_DIR    := build/asan

# ── Fontes ────────────────────────────────────────────────────────────────────
CLI_C_SRCS   := $(SRC_DIR)/ui.c \
                $(SRC_DIR)/fases.c \
                $(SRC_DIR)/ranking.c \
                $(SRC_DIR)/jogo.c \
                $(SRC_DIR)/conceitos.c \
                $(SRC_DIR)/didatico.c \
                $(SRC_DIR)/didatico_ui.c
MAIN_CLI_SRC := $(SRC_DIR)/main.c

CORE_C_SRCS  := $(SRC_DIR)/fases.c \
                $(SRC_DIR)/ranking.c \
                $(SRC_DIR)/conceitos.c \
                $(SRC_DIR)/didatico.c

GUI_CXX_SRCS := $(SRC_DIR)/dicionario.cpp \
                $(SRC_DIR)/gerador_fases.cpp \
                $(SRC_DIR)/roda_letras.cpp \
                $(SRC_DIR)/canvas2d.cpp \
                $(SRC_DIR)/gui_app.cpp
MAIN_GUI_SRC := $(SRC_DIR)/main_gui.cpp

# ── Objetos padrão ────────────────────────────────────────────────────────────
CLI_C_OBJS   := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(CLI_C_SRCS))
MAIN_CLI_OBJ := $(OBJ_DIR)/main.o
CORE_C_OBJS  := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(CORE_C_SRCS))
DICT_OBJ     := $(OBJ_DIR)/dicionario.o
GUI_CXX_OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(GUI_CXX_SRCS))
MAIN_GUI_OBJ := $(OBJ_DIR)/main_gui.o

# ── Objetos ASan/UBSan ────────────────────────────────────────────────────────
ASAN_CLI_C_OBJS   := $(patsubst $(SRC_DIR)/%.c, $(ASAN_DIR)/%.o, $(CLI_C_SRCS))
ASAN_MAIN_CLI_OBJ := $(ASAN_DIR)/main.o
ASAN_CORE_C_OBJS  := $(patsubst $(SRC_DIR)/%.c, $(ASAN_DIR)/%.o, $(CORE_C_SRCS))
ASAN_DICT_OBJ     := $(ASAN_DIR)/dicionario.o
ASAN_GUI_CXX_OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(ASAN_DIR)/%.o, $(GUI_CXX_SRCS))
ASAN_MAIN_GUI_OBJ := $(ASAN_DIR)/main_gui.o

TARGET_GUI   := wmletras
TARGET_CLI   := wmletras_cli

.PHONY: all gui cli run run-cli banco debug asan test test_asan pacote clean

# =============================================================================
# Targets principais
# =============================================================================

ifeq ($(X11_SYS),yes)
all: gui cli

gui: $(TARGET_GUI)

cli: $(TARGET_CLI)

$(TARGET_GUI): $(GUI_CXX_OBJS) $(MAIN_GUI_OBJ) $(CORE_C_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS_GUI)
	@echo "[ok] $(TARGET_GUI) (GUI X11) compilado com sucesso."

$(TARGET_CLI): $(CLI_C_OBJS) $(MAIN_CLI_OBJ) $(DICT_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS_CLI)
	@echo "[ok] $(TARGET_CLI) (CLI ncurses) compilado com sucesso."

run: gui
	./$(TARGET_GUI)

run-cli: cli
	./$(TARGET_CLI)

debug: $(GUI_CXX_SRCS) $(MAIN_GUI_SRC) $(CORE_C_SRCS)
	$(CXX) $(CXXFLAGS) $(DBGFLAGS) $^ -o $(TARGET_GUI)_debug $(LDFLAGS_GUI)
	@echo "[ok] $(TARGET_GUI)_debug compilado."

asan: $(ASAN_GUI_CXX_OBJS) $(ASAN_MAIN_GUI_OBJ) $(ASAN_CORE_C_OBJS) \
      $(ASAN_CLI_C_OBJS) $(ASAN_MAIN_CLI_OBJ) $(ASAN_DICT_OBJ)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $(ASAN_GUI_CXX_OBJS) $(ASAN_MAIN_GUI_OBJ) $(ASAN_CORE_C_OBJS) -o $(TARGET_GUI)_asan $(LDFLAGS_GUI)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $(ASAN_CLI_C_OBJS) $(ASAN_MAIN_CLI_OBJ) $(ASAN_DICT_OBJ) -o $(TARGET_CLI)_asan $(LDFLAGS_CLI)
	@echo "[ok] $(TARGET_GUI)_asan e $(TARGET_CLI)_asan compilados."

else
# Fallback sem X11 (ex: macOS CI): compila wmletras como CLI
all: $(TARGET_GUI)

gui:
	@echo "[aviso] X11 (/usr/include/X11/Xlib.h) ausente; use 'make cli'."

cli: $(TARGET_GUI)

$(TARGET_GUI): $(CLI_C_OBJS) $(MAIN_CLI_OBJ) $(DICT_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS_CLI)
	@echo "[ok] $(TARGET_GUI) (CLI fallback) compilado com sucesso."

run: cli
	./$(TARGET_GUI)

run-cli: cli
	./$(TARGET_GUI)

debug: $(CLI_C_SRCS) $(MAIN_CLI_SRC) $(SRC_DIR)/dicionario.cpp
	$(CXX) $(CXXFLAGS) $(DBGFLAGS) $^ -o $(TARGET_GUI)_debug $(LDFLAGS_CLI)
	@echo "[ok] $(TARGET_GUI)_debug compilado."

asan: $(ASAN_CLI_C_OBJS) $(ASAN_MAIN_CLI_OBJ) $(ASAN_DICT_OBJ)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $^ -o $(TARGET_GUI)_asan $(LDFLAGS_CLI)
	@echo "[ok] $(TARGET_GUI)_asan compilado."
endif

banco:
	python3 tools/gerar_banco_ptbr.py

# ── Regras de compilação de objetos ───────────────────────────────────────────
ALL_HEADERS := $(wildcard include/*.h include/*.hpp)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(ALL_HEADERS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(ALL_HEADERS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ASAN_DIR)/%.o: $(SRC_DIR)/%.c $(ALL_HEADERS) | $(ASAN_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) -c $< -o $@

$(ASAN_DIR)/%.o: $(SRC_DIR)/%.cpp $(ALL_HEADERS) | $(ASAN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -c $< -o $@

$(OBJ_DIR) $(ASAN_DIR):
	mkdir -p $@

# =============================================================================
# Testes (normais)
# =============================================================================

TEST_BINS := build/test_dict \
             build/test_fases \
             build/test_ranking \
             build/test_didatico \
             build/test_roda_letras \
             build/test_dicionario_novo \
             build/test_gerador_fases

ifeq ($(X11_SYS),yes)
TEST_BINS += build/test_gui_render
endif

build/test_dict: $(TEST_DIR)/test_dict.c $(CLI_C_OBJS) $(DICT_OBJ) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -I$(TEST_DIR) -c $< -o $(OBJ_DIR)/test_dict.o
	$(CXX) $(CXXFLAGS) $(OBJ_DIR)/test_dict.o $(CLI_C_OBJS) $(DICT_OBJ) -o $@ $(LDFLAGS_CLI)

build/test_fases: $(TEST_DIR)/test_fases.c $(OBJ_DIR)/fases.o | $(OBJ_DIR)
	$(CC) $(CFLAGS) -I$(TEST_DIR) $^ -o $@

build/test_ranking: $(TEST_DIR)/test_ranking.c $(OBJ_DIR)/ranking.o | $(OBJ_DIR)
	$(CC) $(CFLAGS) -I$(TEST_DIR) $^ -o $@

build/test_didatico: $(TEST_DIR)/test_didatico.c $(OBJ_DIR)/conceitos.o $(OBJ_DIR)/didatico.o $(OBJ_DIR)/fases.o | $(OBJ_DIR)
	$(CC) $(CFLAGS) -I$(TEST_DIR) $^ -o $@

build/test_roda_letras: $(TEST_DIR)/test_roda_letras.cpp $(OBJ_DIR)/roda_letras.o | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -I$(TEST_DIR) $^ -o $@

build/test_dicionario_novo: $(TEST_DIR)/test_dicionario_novo.cpp $(DICT_OBJ) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -I$(TEST_DIR) $^ -o $@ -lz

build/test_gerador_fases: $(TEST_DIR)/test_gerador_fases.cpp $(OBJ_DIR)/gerador_fases.o $(DICT_OBJ) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -I$(TEST_DIR) $^ -o $@ -lz

build/test_gui_render: $(TEST_DIR)/test_gui_render.cpp $(GUI_CXX_OBJS) $(CORE_C_OBJS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -I$(TEST_DIR) $^ -o $@ $(LDFLAGS_GUI)

test: $(TEST_BINS)
	@echo ""
	@FAIL=0; \
	for t in $(TEST_BINS); do \
	    echo "--- $$t ---"; \
	    ./$$t || FAIL=1; \
	done; \
	if [ $$FAIL -eq 0 ]; then \
	    echo "[PASS] Todos os testes passaram."; \
	else \
	    echo "[FAIL] Algum teste falhou."; exit 1; \
	fi

# =============================================================================
# Testes com ASan + UBSan
# =============================================================================

ASAN_TEST_BINS := $(ASAN_DIR)/test_dict \
                  $(ASAN_DIR)/test_fases \
                  $(ASAN_DIR)/test_ranking \
                  $(ASAN_DIR)/test_didatico \
                  $(ASAN_DIR)/test_roda_letras \
                  $(ASAN_DIR)/test_dicionario_novo \
                  $(ASAN_DIR)/test_gerador_fases

ifeq ($(X11_SYS),yes)
ASAN_TEST_BINS += $(ASAN_DIR)/test_gui_render
endif

$(ASAN_DIR)/test_dict: $(TEST_DIR)/test_dict.c $(ASAN_CLI_C_OBJS) $(ASAN_DICT_OBJ) | $(ASAN_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) -I$(TEST_DIR) -c $< -o $(ASAN_DIR)/test_dict.o
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $(ASAN_DIR)/test_dict.o $(ASAN_CLI_C_OBJS) $(ASAN_DICT_OBJ) -o $@ $(LDFLAGS_CLI)

$(ASAN_DIR)/test_fases: $(TEST_DIR)/test_fases.c $(ASAN_DIR)/fases.o | $(ASAN_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@

$(ASAN_DIR)/test_ranking: $(TEST_DIR)/test_ranking.c $(ASAN_DIR)/ranking.o | $(ASAN_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@

$(ASAN_DIR)/test_didatico: $(TEST_DIR)/test_didatico.c $(ASAN_DIR)/conceitos.o $(ASAN_DIR)/didatico.o $(ASAN_DIR)/fases.o | $(ASAN_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@

$(ASAN_DIR)/test_roda_letras: $(TEST_DIR)/test_roda_letras.cpp $(ASAN_DIR)/roda_letras.o | $(ASAN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@

$(ASAN_DIR)/test_dicionario_novo: $(TEST_DIR)/test_dicionario_novo.cpp $(ASAN_DICT_OBJ) | $(ASAN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@ -lz

$(ASAN_DIR)/test_gerador_fases: $(TEST_DIR)/test_gerador_fases.cpp $(ASAN_DIR)/gerador_fases.o $(ASAN_DICT_OBJ) | $(ASAN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@ -lz

$(ASAN_DIR)/test_gui_render: $(TEST_DIR)/test_gui_render.cpp $(ASAN_GUI_CXX_OBJS) $(ASAN_CORE_C_OBJS) | $(ASAN_DIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) -I$(TEST_DIR) $^ -o $@ $(LDFLAGS_GUI)

test_asan: $(ASAN_TEST_BINS)
	@echo ""
	@FAIL=0; \
	for t in $(ASAN_TEST_BINS); do \
	    echo "--- $$t (ASan/UBSan) ---"; \
	    if [ "$$t" = "$(ASAN_DIR)/test_gui_render" ]; then \
	        ASAN_OPTIONS=detect_leaks=0 ./$$t || FAIL=1; \
	    else \
	        ./$$t || FAIL=1; \
	    fi; \
	done; \
	if [ $$FAIL -eq 0 ]; then \
	    echo "[PASS] Todos os testes ASan/UBSan passaram."; \
	else \
	    echo "[FAIL] Algum teste ASan/UBSan falhou."; exit 1; \
	fi

# =============================================================================
# Empacotamento do entregável limpo e limpeza
# =============================================================================

PACOTE := wmletras_entregavel.tar.gz

pacote:
	rm -f $(PACOTE)
	tar -czf $(PACOTE) \
	    --exclude='*.o' --exclude='*.out' --exclude='__pycache__' \
	    src include tests data tools docs Makefile README.md LICENSE
	@echo "[ok] Entregavel limpo gerado em $(PACOTE)."

clean:
	rm -rf build/ $(TARGET_GUI) $(TARGET_CLI) $(TARGET_GUI)_debug $(TARGET_GUI)_asan $(TARGET_CLI)_asan $(PACOTE)
	@echo "[ok] Limpeza concluida."
