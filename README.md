# Base do Jogo (raylib + C++17)

Esqueleto sem jogabilidade: janela, loop de passo fixo, câmera 3D inclinada,
chão 3D e um sprite billboard 2D.

## Requisitos
- CMake 3.20+, Git, compilador C++17
- Linux: `sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxi-dev libxext-dev libxcursor-dev mesa-common-dev`
- Windows: Visual Studio com "Desktop development with C++"
- macOS: `xcode-select --install`

## Compilar e rodar
    cmake -S . -B build
    cmake --build build
    ./build/jogo          # Windows: build\Debug\jogo.exe

A primeira configuração baixa e compila o raylib (leva alguns minutos).

## Estrutura
- `src/main.cpp`    janela + loop de passo fixo com interpolação
- `src/mundo.*`     simulação (`atualizar`) separada do desenho (`desenhar`)
- `src/camera.*`    câmera inclinada que segue um alvo + raio do mouse no chão
- `src/billboard.*` sprites 2D no mundo 3D (suporta atlas)
- `src/colisao.*`   sistema de colisão 2D (não depende do raylib)
- `src/config.h`    constantes (janela, câmera, passo fixo)
- `tests/`          testes da colisão
- `assets/`         coloque texturas/sons aqui (use `ASSETS_PATH "arquivo.png"`)

## Colisão
Tudo acontece no plano do chão: `Vec2{x, y}` = (X, Z) do mundo.
No jogo, **F1** liga/desliga o desenho das formas de colisão e de um laser de mira
(raycast) que para na primeira parede.

    col::Colisao colisao(2.0f);                    // tamanho da célula da grade

    col::Corpo c;
    c.forma   = col::Forma::circulo(0.45f);        // ou Forma::caixa(largura, altura)
    c.pos     = {0, 0};
    c.camada  = col::camada::JOGADOR;              // o que ele É
    c.mascara = col::camada::PAREDE;               // com o que ele COLIDE
    col::Id id = colisao.criar(c);

    colisao.mover(id, {dx, dz});                   // para nas paredes e desliza
    colisao.varrerCirculo(origem, delta, raio, mascara);  // tiros: nunca atravessam paredes
    colisao.raycast(origem, direcao, alcance, mascara);   // mira, linha de visão
    colisao.consultarCirculo(centro, raio, mascara, ids); // explosões
    colisao.atualizarEventos();                    // Entrou / Ficou / Saiu (1x por passo)

Notas:
- `sensor = true` cria uma zona que não bloqueia, só gera eventos (portas, armadilhas).
- `notificar = true` faz o corpo participar dos eventos.
- Em `mover`, varreduras e consultas, quem decide é a máscara de quem age.
- `mover` só move o corpo indicado: inimigos não se empurram entre si (próximo passo).
- Paredes formadas por vários blocos encostados podem dar um pequeno empurrão nas emendas;
  para evitar, junte-as numa caixa só ao montar a sala.
- Deslocamentos acima de ~100 unidades numa única chamada de `mover` podem atravessar
  paredes finas. Para tiros rápidos use `varrerCirculo`.

## Testes
Compilados junto com o jogo (desligue com `-DCOMPILAR_TESTES=OFF`):

    ./build/teste_colisao          # Windows: build\Debug\teste_colisao.exe

ou, sem CMake nem raylib:

    g++ -std=c++17 -O2 -Isrc tests/test_colisao.cpp src/colisao.cpp -o teste_colisao
