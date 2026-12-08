# Estado atual

Último commit conhecido: 93de83d (dash). Suíte atual: 5 testes passaram. Heroína com membros tecnológicos,
katana, atlas 32x32 em oito direções e animações de caminhada e ataque; a pistola é uma camada separada
que acompanha a mira em 360 graus; bandidos com
armas, caminhada, reação a dano e disparos animados.
Tema prisão em andamento (não commitado): texturas procedurais de parede, chão e porta
(`game/arte_prisao.*`), blocos/portas texturizados e chão texturizado.

## Pronto
Colisão completa · Entidade/Cena/Character · Jogador e Inimigo (3 tipos) · andares procedurais com
portas, chefe, minimapa e dificuldade crescente · sprites por direção com passos
· dash com recarga, rastro e barra no HUD · arma de fogo e catana (golpe em arco que reflete tiros
próximos, dano, empurrão e barra de estamina que recarrega rápido ao acertar) · trechos da parede
inferior ficam translúcidos quando encobrem inimigos · bandidos usam atlas armado de oito direções
da referência do usuário · heroína com atlas detalhado de 32x32 e animações de andar, atacar e atirar · tema prisão
(paredes de tijolo, chão de ladrilho e portas de grade texturizados).
Salas pendentes (piso, paredes, obstáculos e portas) e seus ícones no minimapa ficam ocultos até serem visitadas.
O framework possui shader de iluminação ambiente e pontual; cada sala aberta ganha luz e a sala ativa recebe reforço.
Portas de aço opacas ocultam salas inexploradas; paredes agora têm espessura reduzida.

## Limitações conhecidas
- Visual real (raylib) nunca verificado pelo Claude; só lógica e o atlas ampliado (`docs/sprites.png`).
- Sem busca de caminho: inimigos contornam obstáculos só deslizando.
- Sem som, sem itens/armas variadas, sem menu; um único tipo de arma.
- Blocos de parede encostados podem dar pequeno empurrão nas emendas.
- Crash de `novaPartida` (Windows) relatado e não reproduzido.

## Ideias de próximos passos (só se o usuário pedir)
Itens e armas, drops, sons, busca de caminho simples, animação de morte/ataque, mais modelos de sala,
salas especiais (loja, tesouro), menu/pausa, salvar recorde.
