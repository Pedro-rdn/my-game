# Garante a regra de ouro do projeto: engine/ (framework) nunca depende de game/ (conteúdo).
# Uso: cmake -DRAIZ=<pasta do projeto> -P tests/verificar_separacao.cmake
if(NOT RAIZ)
  message(FATAL_ERROR "passe -DRAIZ=<pasta do projeto>")
endif()

file(GLOB_RECURSE ARQUIVOS "${RAIZ}/engine/*.h" "${RAIZ}/engine/*.cpp")
list(LENGTH ARQUIVOS total)
if(total EQUAL 0)
  message(FATAL_ERROR "nenhum arquivo encontrado em ${RAIZ}/engine")
endif()

set(problemas "")
foreach(arq ${ARQUIVOS})
  # #include "game/..."  ou  #include <game/...>
  file(STRINGS "${arq}" achados REGEX "#[ \t]*include[ \t]*[\"<]game/")
  foreach(linha ${achados})
    list(APPEND problemas "${arq}: ${linha}")
  endforeach()
  # uso do namespace do jogo
  file(STRINGS "${arq}" achados REGEX "jogo::|namespace[ \t]+jogo")
  foreach(linha ${achados})
    list(APPEND problemas "${arq}: ${linha}")
  endforeach()
endforeach()

if(problemas)
  string(REPLACE ";" "\n  " texto "${problemas}")
  message(FATAL_ERROR "engine/ depende de game/:\n  ${texto}")
endif()
message(STATUS "OK: ${total} arquivos de engine/ sem nenhuma dependencia de game/")
