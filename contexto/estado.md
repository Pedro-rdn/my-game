# Estado atual

Último commit conhecido: 93de83d (dash). Testes: `jogo` ~33,9 mil verificações, `colisao` 95,
`gerador` ~369 mil, `sprites` ~22,6 mil, `separacao` OK. Catana + arma (as duas juntas: esquerdo
atira, direito corta) no novo rumo do jogo - anti-herói, cadeia, bullet hell, roguelike.
Tema prisão em andamento (não commitado): texturas procedurais de parede, chão e porta
(`game/arte_prisao.*`), blocos/portas texturizados e chão texturizado.

## Pronto
Colisão completa · Entidade/Cena/Character · Jogador e Inimigo (3 tipos) · andares procedurais com
portas, chefe, minimapa e dificuldade crescente · sprites por direção com passos
· dash com recarga, rastro e barra no HUD · arma de fogo e catana (golpe em arco que reflete tiros
próximos, dano, empurrão) · tema prisão (paredes de tijolo, chão de ladrilho e portas de grade texturizados).

## Limitações conhecidas
- Visual real (raylib) nunca verificado pelo Claude; só lógica e o atlas ampliado (`docs/sprites.png`).
- Sem busca de caminho: inimigos contornam obstáculos só deslizando.
- Sem som, sem itens/armas variadas, sem menu; um único tipo de arma.
- Blocos de parede encostados podem dar pequeno empurrão nas emendas.
- Crash de `novaPartida` (Windows) relatado e não reproduzido.

## Ideias de próximos passos (só se o usuário pedir)
Itens e armas, drops, sons, busca de caminho simples, animação de morte/ataque, mais modelos de sala,
salas especiais (loja, tesouro), menu/pausa, salvar recorde.
