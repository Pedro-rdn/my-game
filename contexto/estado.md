# Estado atual

Último commit conhecido: dcb7879 (parry). Testes: `jogo` ~33,8 mil verificações, `colisao` 95,
`gerador` ~369 mil, `sprites` ~19,5 mil, `separacao` OK, tudo passando. Dash adicionado: `jogo`
agora com 33.835 verificações.

## Pronto
Colisão completa · Entidade/Cena/Character · Jogador e Inimigo (3 tipos) · andares procedurais com
portas, chefe, minimapa e dificuldade crescente · sprites por direção com passos · parry com anel e HUD
· dash com recarga, rastro e barra no HUD.

## Limitações conhecidas
- Visual real (raylib) nunca verificado pelo Claude; só lógica e o atlas ampliado (`docs/sprites.png`).
- Sem busca de caminho: inimigos contornam obstáculos só deslizando.
- Sem som, sem itens/armas variadas, sem menu; um único tipo de arma.
- Blocos de parede encostados podem dar pequeno empurrão nas emendas.
- Crash de `novaPartida` (Windows) relatado e não reproduzido.

## Ideias de próximos passos (só se o usuário pedir)
Itens e armas, drops, sons, busca de caminho simples, animação de morte/ataque, mais modelos de sala,
salas especiais (loja, tesouro), menu/pausa, salvar recorde.
