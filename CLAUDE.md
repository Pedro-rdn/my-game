# Instruções para o Claude neste projeto

Leia `contexto/README.md` antes de mexer em qualquer coisa: ele aponta para a arquitetura,
as decisões, o jeito de testar e o estado atual. Atualize esses arquivos ao fim de cada tarefa
que mudar algo relevante (nova peça, decisão, comando, pendência).

Regras rápidas (detalhes em `contexto/`):
- Responder em português, tom informal e direto. O usuário quer **a base/framework**, não um jogo pronto.
- `engine/` nunca inclui `game/` nem usa o namespace `jogo` (o teste `separacao` confere).
- Todo recurso novo vem com testes; teste os testes plantando defeitos (mutação) antes de commitar.
- Commits: terminar com as duas linhas `Co-Authored-By` e `Claude-Session` (veja `contexto/fluxo-de-trabalho.md`).
