# Arquitetura

## Camadas
- `engine/` (namespace `eng`; colisão em `col`): framework, não conhece o jogo.
- `game/` (namespace `jogo`): conteúdo (jogador, inimigos, andares, HUD, arte).
- `tests/`: testes + raylib falso (`tests/stub/raylib.h`, `raylib_stub.cpp`).

**Regra de ouro:** `engine/` nunca inclui `game/` nem usa `jogo::`. As camadas de colisão ficam em
`game/config_jogo.h` (`jogo::camada::PAREDE/JOGADOR/INIMIGO`); o engine só conhece `NENHUMA/TODAS`.

## Partes puras (sem raylib, testáveis isoladas, viram libs CMake)
- `engine/colisao.*` (`engine_colisao`): plano XZ (`col::Vec2{x,y}` = mundo X,Z). Círculos e caixas, grade
  espacial, `mover` com deslize, `varrerCirculo`, `raycast`, camadas/máscaras, sensores com eventos
  Entrou/Ficou/Saiu, `Id` com geração.
- `engine/gerador_andar.*` (`engine_gerador`): árvore de salas numa grade, determinística pela semente
  (usa a saída crua do mt19937, igual em qualquer SO). Sala final = a mais distante, sempre folha.
- `engine/animador.*` + `engine/pixelart.*` (`engine_sprites`): vista/quadro em oito direções;
  bitmap RGBA, paleta, desenho por texto.
- `engine/iluminacao.*`: iluminação 3D compartilhada, com ambiente ajustável e até dezesseis luzes
  pontuais por quadro, aplicada durante o passe 3D.
- `game/arte_personagem.*`: arte 16x16 por código (também sem raylib).
- `game/arte_prisao.*`: texturas 32x32 do tema prisão (parede de tijolo, chão de ladrilho, porta de
  grades) por código, sem emenda entre repetições (também sem raylib).

## Framework com raylib (`engine`)
- `Entidade` (base), `Cena` (dona das entidades e da colisão; criar/destruir seguro durante o update;
  `criar<T>`, `contar<T>`, `primeiro<T>`, `paraCada<T>`, `aleatorio()/sorteio()`).
- `Character : Entidade`: vida, dano com invulnerabilidade e empurrão, movimento com deslize, sprite com
  sombra, barra de vida, `atirar`. Anima pelo deslocamento **real** (`andou_`, acumulado só em `andar()`;
  empurrão de dano não muda a direção). `Config::atlas` aceita três vistas ou oito direções, com quadros
  opcionais de dano, ataque e disparo.
- `Projetil` (varredura, não atravessa parede; `refletir()` devolve o tiro uma vez), `Bloco`, `Porta`
  (fecha/abre criando/removendo o corpo), `Camera3DInclinada`, `Billboard` (+ `Textura` RAII move-only e
  `desenharCaixaTexturizada`: cubo com a textura repetida, não esticada), `aplicacao` (`eng::Jogo`,
  `executar`, passo fixo com interpolação). `Bloco` e `Porta` aceitam uma textura opcional (quem cria a
  entidade é dono dela).

## Jogo (`game`)
- `Jogador : Character`: WASD, mira com mouse que orienta o corpo em oito direções; pistola separada
  do atlas, rotacionada continuamente pela mira, arma (tiro, botão esquerdo), catana (golpe em
  arco que também reflete tiros próximos, botão direito) e dash (SHIFT).
- `Inimigo : Character`: IA com linha de visão; `ConfigInimigo` (dados) + `bandido()/brutamontes()/chefe()`.
  Bandido carrega `assets/bandido_armado.png`: oito orientações, arma visível, dois passos, reação ao dano
  e dois quadros de disparo. A heroína usa atlas 8x8 de quadros 32x32 gerado por código, com membros
  tecnológicos, katana, caminhada e ataque. A pistola da heroína é desenhada separadamente para girar
  360 graus sem limitar o corpo às oito orientações.
- `Andar`: constrói salas (paredes com vão, portas, modelos de obstáculos `kModelos`, espelhados),
  tranca ao entrar, spawna inimigos a ≥ 6,5 do jogador, abre ao limpar, chefe na sala final, minimapa.
  Os elementos de cada sala são ocultados até sua descoberta; o piso normal só é desenhado nas salas abertas.
  Portas sólidas também vedam visualmente salas não visitadas, e as paredes usam 0,8 unidades de espessura.
  Trechos da parede Sul ficam translúcidos quando a linha da câmera até um inimigo cruza a parede.
  Carrega o piso de `assets/prisao_chao_quadriculado.png`; paredes e portas continuam com texturas geradas
  por código. Os recursos são compartilhados pelo andar e liberados em `encerrar()`.
- `MeuJogo : eng::Jogo`: andares, `E` desce, `R` reinicia, `F1` debug, HUD.
  Cada sala aberta recebe uma luz de teto; a sala em combate ganha fontes laterais adicionais.
- Números de balanceamento: `game/config_jogo.h` (incl. `CATANA_*`, `PARRY_*` e `DASH_*`).

## Convenções
- Atlas de sprites: 3 colunas (parado, passo A, passo B) × 3 linhas (frente, costas, lado p/ direita;
  esquerda = espelho). Frente = y positivo (para a câmera).
- Âncora do sprite nos pés; pixel art com filtro ponto.
- Nenhuma textura pode vazar ao fechar a janela (teste confere).
- `CMakeLists.txt` usa `GLOB CONFIGURE_DEPENDS` em `engine/*.cpp` e `game/*.cpp`; arquivo puro novo precisa
  ser listado na lib própria e removido do GLOB (`REMOVE_ITEM`).
