cmake_minimum_required(VERSION 3.20)
project(base_jogo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# raylib baixado e compilado automaticamente (precisa de internet na 1a vez)
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

file(GLOB_RECURSE FONTES CONFIGURE_DEPENDS src/*.cpp)
add_executable(jogo ${FONTES})
target_include_directories(jogo PRIVATE src)
target_link_libraries(jogo PRIVATE raylib)

# Caminho dos assets: absoluto em dev, relativo ao distribuir
target_compile_definitions(jogo PRIVATE ASSETS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/")

if(MSVC)
  target_compile_options(jogo PRIVATE /W4)
else()
  target_compile_options(jogo PRIVATE -Wall -Wextra)
endif()

# Testes do sistema de colisão (não usam o raylib). Desligue com -DCOMPILAR_TESTES=OFF
option(COMPILAR_TESTES "Compila os testes de colisao" ON)
if(COMPILAR_TESTES)
  enable_testing()
  add_executable(teste_colisao tests/test_colisao.cpp src/colisao.cpp)
  target_include_directories(teste_colisao PRIVATE src)
  if(MSVC)
    target_compile_options(teste_colisao PRIVATE /W4)
  else()
    target_compile_options(teste_colisao PRIVATE -Wall -Wextra)
  endif()
  add_test(NAME colisao COMMAND teste_colisao)
endif()
