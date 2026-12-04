# My Game (raylib + C++17)

Shooter top-down com cenário 3D e sprites 2D, em ondas de inimigos.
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

**Controles:** WASD anda, mouse mira, botão esquerdo atira, **F1** mostra as colisões,
**R** reinicia depois de morrer.

## Estrutura

    engine/   framework: não conhece o jogo
    game/     conteúdo: jogador, inimigos, fase, HUD
    tests/    testes (e um raylib falso para rodar a lógica sem janela)
    assets/   texturas e sons (use ASSETS_PATH "arquivo.png")

**Regra de ouro:** `engine/` nunca inclui nada de `game/` nem usa o namespace `jogo`.
O teste `separacao` falha se isso acontecer. Já o `game/` usa o `engine/` à vontade.

### engine/ (namespace `eng`, colisão em `col`)
| Arquivo | O que faz |
|---|---|
| `colisao.*` | Colisão 2D: círculos e caixas, grade espacial, `mover` com deslize, `varrerCirculo`, `raycast`, consultas, eventos Entrou/Ficou/Saiu. Não usa o raylib. |
| `entidade.h` | `Entidade`: base de tudo que vive na cena (atualizar, desenhar, receberDano, aoColidir). |
| `character.*` | `Character : Entidade`: vida, dano com invulnerabilidade e empurrão, corpo de colisão, movimento com deslize, sprite com sombra, barra de vida, disparo. **Jogador e inimigos herdam dele.** |
| `projetil.*` | Projétil em linha reta (varredura: não atravessa paredes). |
| `bloco.*` | Bloco sólido e imóvel (parede, pilar). |
| `cena.*` | Dona das entidades e da colisão: ciclo de vida seguro, contatos, consultas por tipo, desenho ordenado. |
| `camera.*` | Câmera inclinada que segue um alvo; mouse → ponto no chão. |
| `billboard.*` | Sprites 2D no mundo 3D (atlas) e textura com liberação automática. |
| `aplicacao.*` | Janela e loop de passo fixo com interpolação; o jogo implementa `eng::Jogo`. |

### game/ (namespace `jogo`)
| Arquivo | O que faz |
|---|---|
| `config_jogo.h` | Camadas de colisão e números de balanceamento. |
| `jogador.*` | `Jogador : Character`: WASD, mira com o mouse, arma. |
| `inimigo.*` | `Inimigo : Character`: persegue, mantém distância, circula e atira com linha de visão. `ConfigInimigo` define os tipos (`bandido`, `brutamontes`). |
| `fase.*` | Arena (paredes, pilares) e ondas de inimigos. |
| `meu_jogo.*` | `MeuJogo : eng::Jogo`: liga tudo e desenha o HUD. |
| `main.cpp` | Abre a janela e roda o jogo. |

## Como estender

**Novo inimigo** — só dados, em `game/inimigo.cpp`:

    ConfigInimigo atirador() {
        ConfigInimigo c;
        c.vida = 2; c.velocidade = 2.5f; c.cadenciaTiro = 0.8f; c.cor = GREEN;
        return c;
    }
    // e na Fase::lancarOnda():  cena_->criar<Inimigo>(pos, atirador());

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
| `jogo` | Entidades, Character, projéteis, IA, ondas e o jogo inteiro rodando pelo loop, com um raylib falso (`tests/stub`). Confere também que nenhuma textura vaza ao fechar a janela. |
| `separacao` | `engine/` não depende de `game/`. |

O teste `jogo` valida a lógica, não o visual: como o raylib é falso, ele não mostra
nada na tela. Para ver o jogo, rode `./build/jogo`.
