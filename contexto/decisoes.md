# Decisões e porquês

- **raylib + C++ nativo** (não Godot/Unity): pedido do usuário por nativo; raylib por ser pequeno e dar
  3D + billboards fácil. Baixado por FetchContent (precisa de internet na 1ª configuração).
- **3D inclinado + sprites 2D**: câmera `Camera3DInclinada`; colisão e lógica são 2D no plano do chão.
- **Colisão própria** em vez de física pronta: controle total (deslize, varredura de tiros, camadas).
- **Engine × game separados** e conferidos por teste (`separacao`), para reaproveitar o framework em outro jogo.
- **Partes puras sem raylib** para testar rápido e com sanitizers; o resto usa um raylib falso.
- **Andares como árvore de salas** (sem ciclos): garante conexão e sala final sem saída; modelos de
  obstáculos longe do meio das paredes para nunca bloquear porta (teste de alcance por flood fill).
- **Orientação da heroína acompanha a mira, não o movimento**: o atlas escolhe uma das oito poses
  mais próximas do mouse, enquanto a pistola é desenhada em camada própria e gira livremente no plano.
  Os bandidos mantêm o comportamento de orientação que já tinham.
- **Arte por código** (grades de texto 16x16 + paleta): sem arquivos, fácil de variar por estilo.
- **Dash**: arranque de 0,16 s a ~3,4x a velocidade, com 0,9 s de recarga. A direção é travada no
  começo (input; parado usa a mira) para não "cambalear" se o jogador soltar a tecla. Usa o mesmo
  `andar()` do Character, então colisão/deslize continuam valendo. Sem invulnerabilidade: é
  mobilidade, não defesa (a katana cobre a defesa próxima).
- **Novo rumo do jogo** (pedido do usuário, em construção): heroína com katana e membros
  tecnológicos fugindo da cadeia; enfrenta bandidos E heróis; bullet hell; roguelike. Visual
  **confirmado: 3D inclinado com sprites 2D** (estilo Gungeon) em vez de 2D puro.
- **Catana E arma de fogo** (o usuário pediu os dois): esquerdo atira, direito corta com a katana,
  SHIFT dá dash. Convenção de shooter (ataque no esquerdo, melee no direito).
  O golpe usa `consultarCirculo` + filtro de ângulo + raycast contra parede (não corta através
  de muro) e reflete tiros inimigos próximos (`CATANA_REFLETIR_*` em `config_jogo.h`); cada tiro
  só é refletido uma vez. Não há mais defesa separada (parry removido).
- **Estamina da katana**: cada golpe custa 0,34 da barra; regenera lentamente sem acertos e ganha
  0,48 imediatamente, mais regeneração acelerada por 0,5 s, ao acertar inimigo ou refletir bala.
  A barra aparece no HUD abaixo da recarga do dash.
- **Parede Sul translúcida**: durante combate, a linha da câmera até um inimigo determina quais
  trechos da parede inferior ficam translúcidos; a colisão permanece sólida.
- **Iluminação**: shader do framework combina luz ambiente e até dezesseis fontes pontuais; salas
  visitadas recebem luz de teto e a sala em combate recebe reforço lateral.
- **Salas não descobertas**: pisos, paredes, obstáculos e portas ficam invisíveis até o jogador
  entrar na sala; o piso das salas abertas mantém sua textura normal. O minimapa só revela salas visitadas.
- **Portas e paredes**: portas são painéis metálicos sólidos; a folha fica opaca sem colisão se
  esconder uma sala ainda desconhecida. A espessura das paredes caiu de 2,0 para 0,8 unidades.
- **Sprites e animações dos personagens**: atlas do bandido tem oito orientações, arma sempre visível,
  passos, pose de dano e dois quadros de disparo. A heroína usa atlas 8x8 de 32 pixels por quadro,
  gerado por código, com detalhes tecnológicos, katana, caminhada, dois quadros de corte e dois de tiro.
  A heroína usa poses de frente, costas e perfil; o atlas dos bandidos permanece inalterado. O corpo
  aponta para a mira em oito direções; a pistola é uma
  camada 3D independente que acompanha o ângulo contínuo da mira.
- **Tema prisão**: piso usa a terceira textura quadriculada do tileset em
  `assets/prisao_chao_quadriculado.png`;
  paredes e portas mantêm texturas 32x32 geradas por código. As texturas são compartilhadas pelo andar
  (evita uma textura na GPU por entidade). O desenho usa
  rlgl para repetir a textura por unidade do mundo em vez de esticar. As faces são emitidas em
  sentido anti-horário vistas de fora (o raylib liga backface culling) - um teste confere a normal de
  cada face e a variação das coordenadas de textura.
- **Determinismo**: mesma `(semente, andar)` → mesmo andar em qualquer SO.
- Bug já resolvido a lembrar: não guardar ponteiro de projétil depois de a cena poder destruí-lo
  (use `contar<>` ou paraCada); entidades criadas num update só entram no fim dele.
