cmake_minimum_required(VERSION 3.20)
project(base_jogo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug)
endif()

set(RAIZ ${CMAKE_CURRENT_SOURCE_DIR})

# raylib baixado e compilado automaticamente (precisa de internet na 1a vez).
# Se o seu projeto pai já definiu um alvo "raylib", ele é reaproveitado.
if(NOT TARGET raylib)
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
endif()

if(MSVC)
  add_compile_options(/utf-8)  # os fontes são UTF-8
endif()

function(ativar_avisos alvo)
  if(MSVC)
    target_compile_options(${alvo} PRIVATE /W4)
  else()
    target_compile_options(${alvo} PRIVATE -Wall -Wextra)
  endif()
endfunction()

# ============================================================== framework (engine/)
# Nada aqui pode conhecer o jogo (a regra é conferida pelo teste "separacao").
#
# 1) partes puras (matemática e algoritmos): não usam o raylib
add_library(engine_colisao STATIC engine/colisao.cpp)
target_include_directories(engine_colisao PUBLIC ${RAIZ})
ativar_avisos(engine_colisao)

add_library(engine_sprites STATIC engine/animador.cpp engine/pixelart.cpp)
target_include_directories(engine_sprites PUBLIC ${RAIZ})
target_link_libraries(engine_sprites PUBLIC engine_colisao)
ativar_avisos(engine_sprites)

add_library(engine_gerador STATIC engine/gerador_andar.cpp)
target_include_directories(engine_gerador PUBLIC ${RAIZ})
ativar_avisos(engine_gerador)

# 2) o resto do framework: entidades, cena, portas, câmera, loop...
file(GLOB ENGINE_FONTES CONFIGURE_DEPENDS ${RAIZ}/engine/*.cpp)
list(REMOVE_ITEM ENGINE_FONTES ${RAIZ}/engine/colisao.cpp ${RAIZ}/engine/gerador_andar.cpp
     ${RAIZ}/engine/animador.cpp ${RAIZ}/engine/pixelart.cpp)
add_library(engine STATIC ${ENGINE_FONTES})
target_link_libraries(engine PUBLIC engine_colisao engine_gerador engine_sprites raylib)
ativar_avisos(engine)

# ================================================================ o jogo (game/)
file(GLOB GAME_FONTES CONFIGURE_DEPENDS ${RAIZ}/game/*.cpp)
add_executable(jogo ${GAME_FONTES})
target_link_libraries(jogo PRIVATE engine)
ativar_avisos(jogo)

# Caminho dos assets: absoluto em dev, relativo ao distribuir
target_compile_definitions(jogo PRIVATE ASSETS_PATH="${RAIZ}/assets/")

# ================================================================== testes (tests/)
# Desligue com -DCOMPILAR_TESTES=OFF. Rodar: ctest --test-dir build -C Debug
option(COMPILAR_TESTES "Compila os testes" ON)
if(COMPILAR_TESTES)
  enable_testing()

  # colisão (não usa o raylib)
  add_executable(teste_colisao tests/test_colisao.cpp)
  target_link_libraries(teste_colisao PRIVATE engine_colisao)
  ativar_avisos(teste_colisao)
  add_test(NAME colisao COMMAND teste_colisao)

  # gerador de andares (não usa o raylib)
  add_executable(teste_gerador tests/test_gerador.cpp)
  target_link_libraries(teste_gerador PRIVATE engine_gerador)
  ativar_avisos(teste_gerador)
  add_test(NAME gerador COMMAND teste_gerador)

  # animação e arte dos sprites (não usa o raylib)
  add_executable(teste_sprites tests/test_sprites.cpp game/arte_personagem.cpp game/arte_prisao.cpp)
  target_link_libraries(teste_sprites PRIVATE engine_sprites)
  ativar_avisos(teste_sprites)
  add_test(NAME sprites COMMAND teste_sprites)

  # lógica do framework e do jogo, sem janela. Compila as fontes direto contra o
  # raylib FALSO de tests/stub (o raylib de verdade não é usado aqui).
  set(JOGO_SEM_MAIN ${GAME_FONTES})
  list(REMOVE_ITEM JOGO_SEM_MAIN ${RAIZ}/game/main.cpp)
  add_executable(teste_jogo tests/test_jogo.cpp ${ENGINE_FONTES} ${JOGO_SEM_MAIN}
                 tests/stub/raylib_stub.cpp)
  target_include_directories(teste_jogo PRIVATE ${RAIZ}/tests/stub ${RAIZ})
  target_compile_definitions(teste_jogo PRIVATE ASSETS_PATH="${RAIZ}/assets/")
  target_link_libraries(teste_jogo PRIVATE engine_colisao engine_gerador engine_sprites)
  ativar_avisos(teste_jogo)
  add_test(NAME jogo COMMAND teste_jogo)

  # o framework não pode incluir nem citar o jogo
  add_test(NAME separacao
           COMMAND ${CMAKE_COMMAND} -DRAIZ=${RAIZ} -P ${RAIZ}/tests/verificar_separacao.cmake)
endif()
