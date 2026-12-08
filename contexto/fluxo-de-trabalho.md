# Fluxo de trabalho

## Repositório
Clone em `/home/claude/my-game` (se sumir: `add_repo` do `Pedro-rdn/my-game` e clonar). Branch `main`.
Antes de começar: `git pull` e `git status`.

## Compilar e testar aqui (sem raylib real)
Da raiz do projeto:

    # lógica do framework + jogo, com raylib falso, ASan+UBSan
    g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -I. -Itests/stub \
        tests/test_jogo.cpp engine/*.cpp game/arte_personagem.cpp game/andar.cpp game/inimigo.cpp \
        game/jogador.cpp game/meu_jogo.cpp tests/stub/raylib_stub.cpp -o /tmp/tj && /tmp/tj
    # colisão e gerador
    g++ -std=c++17 -O1 -I. tests/test_colisao.cpp engine/colisao.cpp -o /tmp/tc && /tmp/tc
    g++ -std=c++17 -O1 -I. tests/test_gerador.cpp engine/gerador_andar.cpp -o /tmp/tg && /tmp/tg
    # sprites (puro); PREVIEW_PPM=atlas.ppm gera o atlas ampliado
    g++ -std=c++17 -I. tests/test_sprites.cpp game/arte_personagem.cpp engine/animador.cpp \
        engine/pixelart.cpp engine/colisao.cpp -o /tmp/ts && /tmp/ts
    # separação engine/game
    cmake -DRAIZ=$PWD -P tests/verificar_separacao.cmake

O `engine/*.cpp` do primeiro comando já inclui as peças puras. Ao criar arquivo novo, ajuste esses comandos
e o `CMakeLists.txt` (o `ctest` real só roda onde o raylib compila, ou seja, no Windows do usuário).

## Build no Windows (raylib de verdade)
No prompt do projeto, com o `vcvars64` do Visual Studio carregado:

    cmake --build out\build\x64-debug
    ctest --test-dir out\build\x64-debug --output-on-failure

Se aparecer `HEAP CORRUPTION DETECTED` (ou crash estranho ao fechar o jogo), quase sempre é
**objeto velho no build**: uma classe mudou de tamanho e algum `.cpp` que a usa não foi recompilado.
Confira com `ninja -C out\build\x64-debug -t deps <arquivo>.obj` (poucas ou nenhuma dependência =
build suspeito). Limpe só os alvos do projeto (o raylib fica) e recompile:

    ninja -C out\build\x64-debug -t clean engine engine_colisao engine_gerador engine_sprites jogo teste_jogo teste_colisao teste_gerador teste_sprites
    cmake --build out\build\x64-debug
Se o stub não tiver uma função do raylib que você usou, declare-a em `tests/stub/raylib.h` com a
assinatura da 5.5 e implemente em `raylib_stub.cpp`.

## Testar os testes (mutação)
Antes de commitar recurso novo: copie o arquivo, plante um defeito com `sed` (inverter condição,
apagar linha, trocar constante), rode o teste e confirme que falha; restaure. Sobrevivente = teste
fraco (ex.: teste que usa a mesma constante do código é tautológico; compare com número literal).
Ao contar quadros em testes, lembre que a entidade nova só anda a partir do tick seguinte.

## Commit e push
- Mensagem clara em português; terminar com:

      Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>
      Claude-Session: https://claude.ai/code/session_01Rp2Fs3duRZ5Y5Yz6JfffmY

- `git push origin main`. Nunca commitar `build/`, `out/`, `.vs/`.

## Ao entregar
Uma ou duas frases do resultado, avisar que o visual real não foi visto (se for o caso), citar como
pegar a mudança no VS (Excluir Cache e Reconfigurar) quando criar arquivos ou mexer no CMake.
Atualizar `contexto/estado.md` (e o README da raiz se o uso mudou).
