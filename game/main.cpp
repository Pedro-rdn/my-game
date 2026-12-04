#include "engine/aplicacao.h"
#include "game/meu_jogo.h"

int main() {
    eng::ConfigJanela janela;
    janela.titulo = "My Game";

    jogo::MeuJogo meuJogo;
    return eng::executar(janela, meuJogo);
}
