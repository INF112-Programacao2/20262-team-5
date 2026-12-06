# Mercedes F1 Manager - Headless e GUI SFML 3
# O comando make compila o modo headless.

CXX := g++
CPPFLAGS := -Iinclude
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic
LDFLAGS :=
LDLIBS :=

ifeq ($(STRICT),1)
CXXFLAGS += -Werror
endif

SRC_DIR := src
TEST_DIR := tests
TOOLS_DIR := tools
BUILD_DIR := build
BIN_DIR := bin

CLI_MAIN := $(SRC_DIR)/main_headless.cpp
GUI_MAIN := $(SRC_DIR)/main_gui.cpp

CLI_APP := $(BIN_DIR)/f1_manager
GUI_APP := $(BIN_DIR)/f1_manager_gui

MODE ?= season
SEED ?= 42
INPUT ?=

MAIN_SRCS := $(wildcard $(SRC_DIR)/main*.cpp)
CORE_SRCS := $(filter-out $(MAIN_SRCS),$(wildcard $(SRC_DIR)/*.cpp))
CORE_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))

CLI_OBJ := $(BUILD_DIR)/$(CLI_MAIN:.cpp=.o)
GUI_OBJ := $(BUILD_DIR)/$(GUI_MAIN:.cpp=.o)

# As dependencias graficas ficam isoladas do headless e dos testes.
SFML_PACKAGES := sfml-graphics sfml-window sfml-system sfml-audio
SFML_CFLAGS := $(shell pkg-config --cflags $(SFML_PACKAGES) 2>/dev/null)
SFML_LIBS := $(shell pkg-config --libs $(SFML_PACKAGES) 2>/dev/null)

TEST_SRCS := $(wildcard $(TEST_DIR)/teste_*.cpp)
TEST_BINS := $(patsubst $(TEST_DIR)/%.cpp,$(BIN_DIR)/%,$(TEST_SRCS))

TOOLS_SRCS := $(wildcard $(TOOLS_DIR)/*.cpp)
TOOLS_BINS := $(patsubst $(TOOLS_DIR)/%.cpp,$(BIN_DIR)/%,$(TOOLS_SRCS))

.DEFAULT_GOAL := all

.PHONY: all run cli run-cli gui run-gui deps-gui \
        headless run-headless test tools importar-historico \
        auditar-historico clean help

# Compilacao padrao
all: $(CLI_APP)

$(CLI_APP): $(CLI_OBJ) $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Interface grafica
$(GUI_APP): $(GUI_OBJ) $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) $(SFML_LIBS) -o $@

# Verificacao das dependencias da SFML 3.
deps-gui:
	@command -v pkg-config >/dev/null || \
		(echo "Instale pkg-config." && exit 1)
	@pkg-config --exists $(SFML_PACKAGES) || \
		(echo "Modulos da SFML nao encontrados." && exit 1)
	@pkg-config --atleast-version=3.0 sfml-graphics || \
		(echo "Necessaria SFML 3." && exit 1)
	@echo "Dependencias graficas verificadas."

$(GUI_OBJ): $(GUI_MAIN)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(SFML_CFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/src/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

# Comandos de execucao
cli: $(CLI_APP)

run: run-headless

run-cli: run

gui: deps-gui
	@$(MAKE) $(GUI_APP)

run-gui: gui
	@./$(GUI_APP)

# Modo headless
headless: $(CLI_APP)

run-headless: headless
	@mkdir -p in-out/input in-out/output
ifeq ($(strip $(INPUT)),)
	@./$(CLI_APP) --mode "$(MODE)" --seed "$(SEED)"
else
	@./$(CLI_APP) --input "$(INPUT)" --seed "$(SEED)"
endif

# Testes automatizados
$(BIN_DIR)/teste_%: $(TEST_DIR)/teste_%.cpp $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

test: $(TEST_BINS)
	@set -e; $(foreach t,$(TEST_BINS),./$(t);) echo "Testes concluidos."

# Ferramentas auxiliares
$(BIN_DIR)/%: $(TOOLS_DIR)/%.cpp $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

tools: $(TOOLS_BINS)

importar-historico: $(BIN_DIR)/importar_historico
	@./$(BIN_DIR)/importar_historico

auditar-historico: $(BIN_DIR)/verificar_historico
	@./$(BIN_DIR)/verificar_historico

# Limpeza dos arquivos gerados
clean:
	@rm -rf $(BUILD_DIR)
	@rm -f $(CLI_APP) $(GUI_APP) $(TEST_BINS) $(TOOLS_BINS)

# Comandos disponiveis
help:
	@echo ""
	@echo "========== MERCEDES F1 MANAGER =========="
	@echo ""
	@echo "make                    - Compila o headless"
	@echo "make run                - Executa o headless"
	@echo "make headless           - Compila o headless"
	@echo "make run-headless       - Executa o headless"
	@echo "make gui                - Compila a GUI SFML 3"
	@echo "make run-gui            - Executa a GUI"
	@echo "make deps-gui           - Verifica a SFML 3"
	@echo "make test               - Executa os testes"
	@echo "make tools              - Compila as ferramentas"
	@echo "make importar-historico - Importa dados historicos"
	@echo "make auditar-historico  - Verifica dados historicos"
	@echo "make clean              - Limpa a compilacao"
	@echo "make help               - Exibe os comandos"
	@echo ""
	@echo "========================================="

-include $(CORE_OBJS:.o=.d) $(CLI_OBJ:.o=.d) $(GUI_OBJ:.o=.d)