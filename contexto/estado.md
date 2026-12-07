# Estado atual

Último commit conhecido: 93de83d (dash). Testes: `jogo` ~33,9 mil verificações, `colisao` 95,
`gerador` ~369 mil, `sprites` ~19,5 mil, `separacao` OK. Catana + arma (as duas juntas: esquerdo
atira, direito corta) no novo rumo do jogo - anti-herói, cadeia, bullet hell, roguelike.

## Pronto
Colisão completa · Entidade/Cena/Character · Jogador e Inimigo (3 tipos) · andares procedurais com
portas, chefe, minimapa e dificuldade crescente · sprites por direção com passos · parry com anel e HUD
· dash com recarga, rastro e barra no HUD · arma de fogo e catana (golpe em arco, dano, empurrão).

## Limitações conhecidas
- Visual real (raylib) nunca verificado pelo Claude; só lógica e o atlas ampliado (`docs/sprites.png`).
- Sem busca de caminho: inimigos contornam obstáculos só deslizando.
- Sem som, sem itens/armas variadas, sem menu; um único tipo de arma.
- Blocos de parede encostados podem dar pequeno empurrão nas emendas.
- Crash de `novaPartida` (Windows) relatado e não reproduzido.

## Ideias de próximos passos (só se o usuário pedir)
Itens e armas, drops, sons, busca de caminho simples, animação de morte/ataque, mais modelos de sala,
salas especiais (loja, tesouro), menu/pausa, salvar recorde.
