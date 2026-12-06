
cmake_minimum_required(VERSION 3.28)

project(F1_MANAGER_MERCEDES VERSION 1.0 LANGUAGES CXX)

# ========================================
# CONFIGURACOES DO PROJETO
# ========================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# ========================================
# SFML 3 - JANELA E GRAFICOS
# ========================================

set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    sfml
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(sfml)

# ========================================
# DEAR IMGUI - INTERFACE
# ========================================

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.9
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(imgui)

set(IMGUI_DIR "${imgui_SOURCE_DIR}")

# ========================================
# IMGUI-SFML - INTEGRACAO
# ========================================

set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    imgui_sfml
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG v3.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(imgui_sfml)

# ========================================
# INTERFACE GRAFICA MERCEDES
# ========================================

add_executable(f1_manager
    src/ui/main.cpp
)

target_include_directories(f1_manager PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(f1_manager PRIVATE
    SFML::Graphics
    ImGui-SFML::ImGui-SFML
)

# ========================================
# MODO HEADLESS - SEM INTERFACE GRAFICA
# ========================================

# O executavel headless usa somente as classes
# do simulador. Nao depende de SFML ou ImGui.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/headless_main.cpp")

    add_executable(f1_headless
        src/headless_main.cpp
        src/carro.cpp
        src/circuito.cpp
        src/contrato.cpp
        src/piloto.cpp
        src/resultado.cpp
        src/corrida.cpp
        src/SimuladorDesempenho.cpp
    )

    target_include_directories(f1_headless PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )

endif()

# ========================================
# AVISOS DO COMPILADOR
# ========================================

if(MSVC)
    target_compile_options(f1_manager PRIVATE /W4)
else()
    target_compile_options(f1_manager PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()
