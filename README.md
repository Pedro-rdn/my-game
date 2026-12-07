# My Game (raylib + C++17)

Shooter top-down com cenário 3D e sprites 2D. Cada andar é um mapa de salas gerado
proceduralmente: as portas trancam quando você entra, abrem quando os inimigos caem, e a sala
mais distante guarda o chefe.
O projeto é dividido em **framework** (`engine/`) e **conteúdo do jogo** (`game/`).

## Requisitos
- CMake 3.20+, Git, compilador C++17
- Linux: `sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxi-dev libxext-dev libxcursor-dev mesa-common-dev`
- Windows: Visual Studio com "Desktop development with C++" (ou MinGW + Ninja)
- macOS: `xcode-select --install`

## Compilar e rodar
    cmake -S . -B build
    cmake --build build
    ./build/jogo          # Windows: build\Debug\jogo.exe

A primeira configuração baixa e compila o raylib (leva alguns minutos).
Apague a pasta `build` se trocar de compilador.

Os personagens têm sprites minimalistas que **mudam conforme a direção em que andam**
(de frente, de costas e de lado, com passos), desenhados por código — veja `docs/sprites.png`.

**Controles:** WASD anda, mouse mira, botão esquerdo corta com a **catana**, **F1** mostra as
colisões, **ESPAÇO** ou **botão direito** defende (parry, veja abaixo), **SHIFT** dá um dash,
**R** reinicia depois de morrer, **E** desce para o próximo andar depois de derrotar o chefe.

## Estrutura

    engine/   framework: não conhece o jogo
    game/     conteúdo: jogador, inimigos, andares, HUD
    tests/    testes (e um raylib falso para rodar a lógica sem janela)
    assets/   texturas e sons (use ASSETS_PATH "arquivo.png")

**Regra de ouro:** `engine/` nunca inclui nada de `game/` nem usa o namespace `jogo`.
O teste `separacao` falha se isso acontecer. Já o `game/` usa o `engine/` à vontade.

### engine/ (namespace `eng`, colisão em `col`)
| Arquivo | O que faz |
|---|---|
| `colisao.*` | Colisão 2D: círculos e caixas, grade espacial, `mover` com deslize, `varrerCirculo`, `raycast`, consultas, eventos Entrou/Ficou/Saiu. Não usa o raylib. |
| `gerador_andar.*` | Gerador do mapa de um andar: salas numa grade ligadas por portas, em forma de árvore, com início e sala final. Não usa o raylib. |
| `entidade.h` | `Entidade`: base de tudo que vive na cena (atualizar, desenhar, receberDano, aoColidir, teletransportar). |
| `character.*` | `Character : Entidade`: vida, dano com invulnerabilidade e empurrão, corpo de colisão, movimento com deslize, sprite com sombra, barra de vida, disparo. **Jogador e inimigos herdam dele.** |
| `projetil.*` | Projétil em linha reta (varredura: não atravessa paredes). |
| `bloco.*` | Bloco sólido e imóvel (parede, pilar). |
| `porta.*` | Porta que fecha (bloqueia como parede) e abre (passagem livre). |
| `cena.*` | Dona das entidades e da colisão: ciclo de vida seguro, contatos, consultas por tipo, desenho ordenado. |
| `camera.*` | Câmera inclinada que segue um alvo; mouse → ponto no chão. |
| `billboard.*` | Sprites 2D no mundo 3D (atlas) e textura com liberação automática. |
| `animador.*` | Escolhe a vista (frente/costas/lado, espelhada à esquerda) e o quadro (parado/passo A/passo B) pelo deslocamento real. Os pés avançam pela distância andada. Não usa o raylib. |
| `pixelart.*` | Bitmaps RGBA, paletas e desenho a partir de texto, para criar sprites por código. Não usa o raylib. |
| `aplicacao.*` | Janela e loop de passo fixo com interpolação; o jogo implementa `eng::Jogo`. |

### game/ (namespace `jogo`)
| Arquivo | O que faz |
|---|---|
| `config_jogo.h` | Camadas de colisão, tamanho das salas e números de balanceamento. |
| `arte_personagem.*` | A arte 16x16 dos personagens (atlas 3x3) com cores e acessório (máscara, chifres, coroa) por estilo. Não usa o raylib. |
| `jogador.*` | `Jogador : Character`: WASD, mira com o mouse, catana (golpe em arco), defesa (parry) e dash. |
| `inimigo.*` | `Inimigo : Character`: persegue, mantém distância, circula e atira com linha de visão. `ConfigInimigo` define os tipos (`bandido`, `brutamontes`). |
| `andar.*` | Constrói cada sala do mapa gerado (paredes com vão, portas, obstáculos), tranca as portas ao entrar, faz os inimigos surgirem, abre ao limpar e guarda o chefe. Também desenha o minimapa. |
| `meu_jogo.*` | `MeuJogo : eng::Jogo`: liga tudo, desce de andar e desenha o HUD. |
| `main.cpp` | Abre a janela e roda o jogo. |

## Como estender

**Novo inimigo** — só dados, em `game/inimigo.cpp`:

    ConfigInimigo atirador() {
        ConfigInimigo c;
        c.vida = 2; c.velocidade = 2.5f; c.cadenciaTiro = 0.8f; c.cor = GREEN;
        return c;
    }
    // e em Andar::ativar(): elenco.push_back(atirador());

**Novo tipo de personagem** (comportamento diferente) — herde de `eng::Character`:

    class Chefe : public eng::Character {
    public:
        Chefe(col::Vec2 pos) : Character(config(), pos) {}
        void atualizar(float dt) override {
            Character::atualizar(dt);          // timers e empurrão
            // sua IA: andar(dir, dt), atirar(dir, tiro)...
        }
    };
    cena.criar<Chefe>(col::Vec2{0, 0});

## Catana
- O ataque do jogador é um golpe em arco: botão esquerdo corta tudo que estiver a até 2,2
  unidades, dentro de ~115° para o lado do mouse. Segurar repete no ritmo da cadência (0,35 s).
- O corte não atravessa parede: inimigo atrás de um bloco não leva dano.
- O dano empurra o inimigo para longe de você (o mesmo empurrão que você leva quando é acertado).
- Ajustes em `game/config_jogo.h` (`CATANA_*`). Os inimigos continuam atirando; a defesa contra
  balas é o parry abaixo.

## Defesa (parry)
- Quando um tiro inimigo estiver bem perto (raio de 1,9 unidades; aparece um anel em volta do jogador),
  aperte **ESPAÇO** ou o **botão direito**: a defesa fica ativa por 0,2 s e **reflete** todo tiro inimigo
  que estiver no raio, inclusive os que chegarem durante a janela.
- O tiro volta para onde o **mouse** aponta (sem mira, volta por onde veio), com +30% de velocidade e
  **o dobro do dano**, e agora acerta inimigos em vez de você. Cada tiro só é refletido uma vez.
- Errar custa caro: 0,8 s de espera antes de poder defender de novo (barra azul no HUD).
  Refletir de verdade quase zera a espera (0,15 s).
- Ajustes em `game/config_jogo.h` (`PARRY_*`). No framework, `eng::Projetil::refletir(...)` faz o trabalho.

## Dash
- Aperte **SHIFT** para dar um arranque curto (0,16 s) na direção em que está **andando**; parado,
  ele vai na direção do **mouse**.
- A velocidade do dash é ~3,4× a normal e ele continua na mesma direção até acabar (trocar de tecla
  no meio não muda o rumo). A colisão continua valendo: dá para dashar contra a parede, mas não
  atravessá-la.
- Depois de usar, espera 0,9 s para poder dar outro (barra verde no HUD). O personagem fica azulado
  e deixa um rastro enquanto dura.
- Ajustes em `game/config_jogo.h` (`DASH_*`).

## Sprites que mudam com a direção
- Atlas de 3 colunas x 3 linhas: linhas = frente, costas, lado (para a direita; a esquerda é o espelho);
  colunas = parado, passo A, passo B.
- O sprite vira para onde o personagem **anda de verdade**: encostado na parede ou levando empurrão
  de dano ele não anima. A mira do mouse não vira o sprite.
- Em diagonal, mantém a vista atual (nada de ficar trocando).
- Novo visual: crie um `EstiloPersonagem` (cores e acessório) em `game/arte_personagem.cpp` e passe
  em `Config::atlas` (`gerarAtlasPersonagem(estilo)`). Sem atlas, o `Character` usa um boneco parado.
- Para desenhar à mão, edite as grades de texto no topo de `game/arte_personagem.cpp`.

## Andares procedurais
- O mesmo `(semente, número do andar)` gera sempre o mesmo andar (mesmo entre Windows, Linux e macOS).
- O mapa é uma árvore de salas: sempre há caminho entre quaisquer duas, e duas salas coladas
  sempre têm porta entre elas. A sala **final** é a mais distante do início, sempre um beco sem saída.
- Cada sala sorteia um **modelo de obstáculos** (vazia, pilares, coberturas, pilar central, muros),
  espelhado ao acaso. Os modelos ficam longe do meio das paredes para nunca bloquear uma porta;
  um teste confere que de qualquer porta se chega a todas as outras e a todos os pontos de surgimento.
- Ao passar da margem de uma sala nova, as portas dela trancam e os inimigos surgem longe de você.
  Ao derrotar todos, as portas abrem e você recupera 1 de vida.
- A sala final tem o chefe e capangas. Derrotá-lo mostra "aperte E para descer".
- A dificuldade sobe a cada andar (+1 sala até 12, +1 inimigo por sala, +20% de vida dos inimigos).
- Ajustes em `game/config_jogo.h` (tamanho das salas, quantidade de salas, curas) e em
  `game/andar.cpp` (modelos de obstáculos em `kModelos`).

**Nova sala/modelo** — acrescente uma linha em `kModelos` (`game/andar.cpp`):

    {2, {{-4, 0, 1, 6, 2}, {4, 0, 1, 6, 2}}},   // x, z, largura, profundidade, altura

**Nova camada de colisão** — em `game/config_jogo.h`: `constexpr col::Mascara ITEM = 1u << 3;`.

**Outro jogo com o mesmo framework** — copie `engine/`, escreva suas classes
(`eng::Jogo`, `Character`, ...) e chame `eng::executar(...)` no `main`.

## Notas de colisão
- Tudo acontece no plano do chão: `col::Vec2{x, y}` = (X, Z) do mundo.
- Cada corpo tem `camada` (o que ele é) e `mascara` (com o que ele esbarra).
- `sensor = true` cria uma zona que não bloqueia, só gera eventos.
- Blocos de parede encostados podem dar um pequeno empurrão nas emendas; para salas
  novas, junte-os numa caixa só.
- Para tiros rápidos use `varrerCirculo` (o `mover` com deslocamentos acima de ~100
  unidades pode atravessar paredes finas).
- Personagens não têm busca de caminho: contornam obstáculos só deslizando por eles.

## Testes
Compilados junto com o jogo (desligue com `-DCOMPILAR_TESTES=OFF`):

    ctest --test-dir build -C Debug --output-on-failure

| Teste | O que cobre |
|---|---|
| `colisao` | 95 verificações do sistema de colisão (inclui testes aleatórios). |
| `gerador` | Regras do mapa (árvore conectada, portas simétricas, sala final) em milhares de andares. |
| `jogo` | Entidades, Character, projéteis, IA, portas, andares (alcance de cada porta, atravessar cada porta andando, trancar e abrir, chefe, descer de andar) e o jogo inteiro rodando pelo loop, com um raylib falso (`tests/stub`). Inclui o parry (alcance, janela, recarga, tiro refletido machuca o inimigo), o dash (velocidade, direção travada, mira como fallback, recarga e colisão com a parede) e a catana (arco, alcance, cadência, parede no meio e sem mira). Confere também que nenhuma textura vaza ao fechar a janela e que o sprite segue a direção em que se anda (jogador e inimigos). |
| `sprites` | Animador (direções, diagonais, parado, passos pela distância), pixel art e todos os quadros da arte (formato, pés no chão, só as pernas mudam). `PREVIEW_PPM=atlas.ppm ./teste_sprites` salva o atlas ampliado. |
| `separacao` | `engine/` não depende de `game/`. |

O teste `jogo` valida a lógica, não o visual: como o raylib é falso, ele não mostra
nada na tela. Para ver o jogo, rode `./build/jogo`.
