
# Mercedes F1 Manager - CLI e GUI Dear ImGui + SFML 3
# O comando make continua compilando o modo interativo de terminal.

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
BATCH_MAIN ?= $(SRC_DIR)/main_batch.cpp
GUI_MAIN := $(SRC_DIR)/main_gui.cpp

CLI_APP := $(BIN_DIR)/f1_manager
BATCH_APP := $(BIN_DIR)/f1_manager_headless
GUI_APP := $(BIN_DIR)/f1_manager_gui

MAIN_SRCS := $(wildcard $(SRC_DIR)/main*.cpp)
CORE_SRCS := $(filter-out $(MAIN_SRCS),$(wildcard $(SRC_DIR)/*.cpp))
CORE_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))
CLI_OBJ := $(BUILD_DIR)/$(CLI_MAIN:.cpp=.o)
BATCH_OBJ := $(BUILD_DIR)/$(BATCH_MAIN:.cpp=.o)
GUI_OBJ := $(BUILD_DIR)/$(GUI_MAIN:.cpp=.o)

# ImGui e ImGui-SFML ficam isolados: nao entram no CLI nem nos testes.
IMGUI_DIR := external/imgui
IMGUI_SFML_DIR := external/imgui-sfml
IMGUI_SRCS := $(addprefix $(IMGUI_DIR)/,imgui.cpp imgui_draw.cpp imgui_widgets.cpp imgui_tables.cpp)
IMGUI_SRCS += $(IMGUI_SFML_DIR)/imgui-SFML.cpp
IMGUI_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(IMGUI_SRCS))
GUI_INCLUDES := -I$(IMGUI_DIR) -I$(IMGUI_SFML_DIR)
SFML_CFLAGS := $(shell pkg-config --cflags sfml-graphics sfml-window sfml-system sfml-audio 2>/dev/null)
SFML_LIBS := $(shell pkg-config --libs sfml-graphics sfml-window sfml-system sfml-audio 2>/dev/null) -lGL

TEST_SRCS := $(wildcard $(TEST_DIR)/teste_*.cpp)
TEST_BINS := $(patsubst $(TEST_DIR)/%.cpp,$(BIN_DIR)/%,$(TEST_SRCS))
TOOLS_SRCS := $(wildcard $(TOOLS_DIR)/*.cpp)
TOOLS_BINS := $(patsubst $(TOOLS_DIR)/%.cpp,$(BIN_DIR)/%,$(TOOLS_SRCS))

.DEFAULT_GOAL := all
.PHONY: all run cli run-cli gui run-gui deps-gui headless run-headless \
        test tools importar-historico auditar-historico clean help

all: $(CLI_APP)

$(CLI_APP): $(CLI_OBJ) $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(GUI_APP): $(GUI_OBJ) $(IMGUI_OBJS) $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) $(SFML_LIBS) -o $@

# Dependencias fixadas nas versoes compativeis com SFML 3.
deps-gui:
	@command -v git >/dev/null || (echo "Instale git." && exit 1)
	@command -v pkg-config >/dev/null || (echo "Instale pkg-config." && exit 1)
	@pkg-config --atleast-version=3.0 sfml-graphics || (echo "Necessaria SFML 3 (sfml-graphics)." && exit 1)
	@mkdir -p external
	@if [ ! -f $(IMGUI_DIR)/imgui.h ]; then \
		git clone --depth 1 --branch v1.91.9b https://github.com/ocornut/imgui.git $(IMGUI_DIR); \
	fi
	@if [ ! -f $(IMGUI_SFML_DIR)/imgui-SFML.h ]; then \
		git clone --depth 1 --branch v3.0 https://github.com/SFML/imgui-sfml.git $(IMGUI_SFML_DIR); \
	fi
	@grep -q IM_VEC2_CLASS_EXTRA $(IMGUI_DIR)/imconfig.h || \
		cat $(IMGUI_SFML_DIR)/imconfig-SFML.h >> $(IMGUI_DIR)/imconfig.h

$(BUILD_DIR)/$(GUI_MAIN:.cpp=.o): $(GUI_MAIN)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(GUI_INCLUDES) $(SFML_CFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

# Bibliotecas de terceiros nao recebem -Werror do codigo do grupo.
$(BUILD_DIR)/external/%.o: external/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(GUI_INCLUDES) $(SFML_CFLAGS) -std=c++17 -O2 -w -MMD -MP -c $< -o $@

$(BUILD_DIR)/src/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

cli: $(CLI_APP)

run: $(CLI_APP)
	@./$(CLI_APP)

run-cli: run

gui: deps-gui
	@$(MAKE) $(GUI_APP)

run-gui: gui
	@./$(GUI_APP)

ifneq ($(wildcard $(BATCH_MAIN)),)

$(BATCH_APP): $(BATCH_OBJ) $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

headless: $(BATCH_APP)

run-headless: $(BATCH_APP)
	@./$(BATCH_APP)

else

headless run-headless:
	@echo "Modo batch ainda nao integrado. Configure BATCH_MAIN no Makefile."
	@exit 1

endif

$(BIN_DIR)/teste_%: $(TEST_DIR)/teste_%.cpp $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BIN_DIR)/%: $(TOOLS_DIR)/%.cpp $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

test: $(TEST_BINS)
	@set -e; $(foreach t,$(TEST_BINS),./$(t);) echo "Testes concluidos."

tools: $(TOOLS_BINS)

importar-historico: $(BIN_DIR)/importar_historico
	@./$(BIN_DIR)/importar_historico

auditar-historico: $(BIN_DIR)/verificar_historico
	@./$(BIN_DIR)/verificar_historico

clean:
	@rm -rf $(BUILD_DIR)
	@rm -f $(CLI_APP) $(GUI_APP) $(BATCH_APP) $(TEST_BINS) $(TOOLS_BINS)

help:
	@echo "make / make run         - CLI interativo"
	@echo "make gui / make run-gui - GUI ImGui + SFML 3"
	@echo "make deps-gui           - instala codigo-fonte das dependencias GUI"
	@echo "make headless           - compila batch quando integrado"
	@echo "make test               - compila e executa testes"
	@echo "make importar-historico / make auditar-historico"

-include $(CORE_OBJS:.o=.d) $(CLI_OBJ:.o=.d) $(BATCH_OBJ:.o=.d) \
         $(GUI_OBJ:.o=.d) $(IMGUI_OBJS:.o=.d)
