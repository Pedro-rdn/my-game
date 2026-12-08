# Visão geral

**Projeto:** base de um jogo estilo *Enter the Gungeon*: cenário 3D inclinado com sprites 2D (billboards),
nativo, em C++17 + raylib 5.5 + CMake. Repositório: `Pedro-rdn/my-game` (branch `main`).

**O que o usuário (Pedro) pediu, em ordem:** base/esqueleto sem jogo pronto → sistema de colisão →
`Character` com `Jogador` e `Inimigo` herdando → separar framework (`engine/`) do conteúdo (`game/`) →
salas geradas proceduralmente → sprites minimalistas que mudam com a direção em que anda → parry
(refletir tiros) → dash → **novo rumo do jogo**: heroína com katana e membros tecnológicos fugindo da
cadeia, enfrentando bandidos e heróis, bullet hell, roguelike (visual 3D inclinado confirmado).
Ele pede por incrementos; faça exatamente o pedido, sem inflar o escopo.

**Ambiente dele:** Windows + Visual Studio (CMake). Problemas já vistos:
- cache da pasta `out/` ou `build/` velho (projeto movido, arquivos novos): *Projeto → Excluir Cache e
  Reconfigurar*, ou apagar `out`/`build`;
- sem compilador C++ achado (nmake): instalar o workload "Desktop development with C++".
Um crash de acesso de gravação em `MeuJogo::novaPartida` foi relatado e nunca reproduzido; o usuário
disse que estava tudo bem.

**Ambiente do Claude (sandbox):** sem internet para baixar o raylib e sem janela. Por isso a lógica é
testada contra um raylib falso (`tests/stub`). O visual real nunca foi visto pelo Claude: avisar isso
ao entregar algo visual.

**Idioma/tom:** português do Brasil, informal. Comentários e nomes do código em português.
