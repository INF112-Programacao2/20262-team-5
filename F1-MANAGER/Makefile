
# F1 Manager - Mercedes
# Compilacao em C++17

CXX := g++
CPPFLAGS := -Iinclude
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic
LDFLAGS :=
LDLIBS :=

ifeq ($(STRICT),1)
CXXFLAGS += -Werror
endif

ifeq ($(OS),Windows_NT)
EXE := .exe
else
EXE :=
endif

SRC_DIR := src
TEST_DIR := tests
TOOLS_DIR := tools
BUILD_DIR := build
BIN_DIR := bin

APP_SRC := $(SRC_DIR)/main_headless.cpp
APP_OBJ := $(BUILD_DIR)/src/main_headless.o
APP := $(BIN_DIR)/f1_manager$(EXE)

# Arquivos com main() ficam fora do nucleo do projeto.
MAIN_SRCS := $(wildcard $(SRC_DIR)/main*.cpp)
CORE_SRCS := $(filter-out $(MAIN_SRCS),$(wildcard $(SRC_DIR)/*.cpp))
CORE_OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/src/%.o,$(CORE_SRCS))

TEST_SRCS := $(wildcard $(TEST_DIR)/teste_*.cpp)
TEST_BINS := $(patsubst $(TEST_DIR)/%.cpp,$(BIN_DIR)/%$(EXE),$(TEST_SRCS))

TOOLS_SRCS := $(wildcard $(TOOLS_DIR)/*.cpp)
TOOLS_BINS := $(patsubst $(TOOLS_DIR)/%.cpp,$(BIN_DIR)/%$(EXE),$(TOOLS_SRCS))

.DEFAULT_GOAL := all

.PHONY: all run test tools clean help importar-historico auditar-historico

all: $(APP)

$(APP): $(APP_OBJ) $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/src/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BIN_DIR)/teste_%$(EXE): $(TEST_DIR)/teste_%.cpp $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BIN_DIR)/%$(EXE): $(TOOLS_DIR)/%.cpp $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

run: $(APP)
	@./$(APP)

test: $(TEST_BINS)
	@set -e; $(foreach t,$(TEST_BINS),echo "Executando $(t)"; ./$(t);) echo "Todos os testes passaram."

tools: $(TOOLS_BINS)
	@echo "Ferramentas compiladas."

importar-historico: $(BIN_DIR)/importar_historico$(EXE)
	@./$(BIN_DIR)/importar_historico$(EXE)

auditar-historico: $(BIN_DIR)/verificar_historico$(EXE)
	@./$(BIN_DIR)/verificar_historico$(EXE)

clean:
	@rm -rf $(BUILD_DIR)
	@rm -f $(APP) $(TEST_BINS) $(TOOLS_BINS)
	@echo "Compilacao limpa."

help:
	@echo "make                  Compila o F1 Manager"
	@echo "make run              Executa o sistema"
	@echo "make test             Executa os testes"
	@echo "make tools            Compila as ferramentas"
	@echo "make importar-historico  Importa os CSVs"
	@echo "make auditar-historico  Valida o historico"
	@echo "make clean            Limpa a compilacao"

-include $(CORE_OBJS:.o=.d) $(APP_OBJ:.o=.d)
