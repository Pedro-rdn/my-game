# Decisões e porquês

- **raylib + C++ nativo** (não Godot/Unity): pedido do usuário por nativo; raylib por ser pequeno e dar
  3D + billboards fácil. Baixado por FetchContent (precisa de internet na 1ª configuração).
- **3D inclinado + sprites 2D**: câmera `Camera3DInclinada`; colisão e lógica são 2D no plano do chão.
- **Colisão própria** em vez de física pronta: controle total (deslize, varredura de tiros, camadas).
- **Engine × game separados** e conferidos por teste (`separacao`), para reaproveitar o framework em outro jogo.
- **Partes puras sem raylib** para testar rápido e com sanitizers; o resto usa um raylib falso.
- **Andares como árvore de salas** (sem ciclos): garante conexão e sala final sem saída; modelos de
  obstáculos longe do meio das paredes para nunca bloquear porta (teste de alcance por flood fill).
- **Sprite vira pelo deslocamento real**, não pela mira: pedido do usuário ("direção que ando").
  Diagonal mantém a vista (histerese de 20%) para não tremer; pés avançam por distância (0,45/pose).
- **Arte por código** (grades de texto 16x16 + paleta): sem arquivos, fácil de variar por estilo.
- **Dash**: arranque de 0,16 s a ~3,4x a velocidade, com 0,9 s de recarga. A direção é travada no
  começo (input; parado usa a mira) para não "cambalear" se o jogador soltar a tecla. Usa o mesmo
  `andar()` do Character, então colisão/deslize continuam valendo. Sem invulnerabilidade: é
  mobilidade, não defesa (a katana cobre a defesa próxima).
- **Novo rumo do jogo** (pedido do usuário, em construção): anti-herói com catana e partes
  robóticas fugindo da cadeia; enfrenta bandidos E heróis; bullet hell; roguelike. Visual
  **confirmado: 3D inclinado com sprites 2D** (estilo Gungeon) em vez de 2D puro.
- **Catana E arma de fogo** (o usuário pediu os dois): esquerdo atira, direito corta com a katana,
  SHIFT dá dash. Convenção de shooter (ataque no esquerdo, melee no direito).
  O golpe usa `consultarCirculo` + filtro de ângulo + raycast contra parede (não corta através
  de muro) e reflete tiros inimigos próximos (`CATANA_REFLETIR_*` em `config_jogo.h`); cada tiro
  só é refletido uma vez. Não há mais defesa separada (parry removido).
- **Tema prisão**: texturas 32x32 geradas por código (sem arquivos), uma vez por andar e
  compartilhadas por todos os blocos/portas (evita uma textura na GPU por entidade). O desenho usa
  rlgl para repetir a textura por unidade do mundo em vez de esticar. As faces são emitidas em
  sentido anti-horário vistas de fora (o raylib liga backface culling) - um teste confere a normal de
  cada face e a variação das coordenadas de textura.
- **Determinismo**: mesma `(semente, andar)` → mesmo andar em qualquer SO.
- Bug já resolvido a lembrar: não guardar ponteiro de projétil depois de a cena poder destruí-lo
  (use `contar<>` ou paraCada); entidades criadas num update só entram no fim dele.
