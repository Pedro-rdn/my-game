#include "game/jogador.h"
#include "engine/cena.h"
#include "game/arte_personagem.h"
#include "game/config_jogo.h"

#include <algorithm>

namespace jogo {

eng::Character::Config Jogador::criarConfig() {
    Config c;
    c.vida = cfg::JOGADOR_VIDA;
    c.raio = cfg::JOGADOR_RAIO;
    c.velocidade = cfg::JOGADOR_VELOCIDADE;
    c.tempoInvulneravel = cfg::JOGADOR_INVULNERAVEL;
    c.corSprite = SKYBLUE;
    c.atlas = gerarAtlasPersonagem(estiloJogador());  // muda conforme a direção em que anda
    c.camada = camada::JOGADOR;
    c.mascara = camada::PAREDE | camada::INIMIGO;  // esbarra em paredes e inimigos
    c.mostrarBarraDeVida = false;                  // a vida do jogador fica no HUD
    return c;
}

Jogador::Jogador(col::Vec2 pos) : Character(criarConfig(), pos), mira_(pos) {
    tiro_.dano = cfg::ARMA_DANO;
    tiro_.velocidade = cfg::ARMA_VELOCIDADE;
    tiro_.alcance = cfg::ARMA_ALCANCE;
    tiro_.raio = 0.12f;
    tiro_.cor = YELLOW;
    tiro_.mascaraImpacto = camada::PAREDE | camada::INIMIGO;
}

void Jogador::atualizar(float dt) {
    Character::atualizar(dt);  // timers e empurrão
    if (morto()) return;

    // Andar
    col::Vec2 dir{0.0f, 0.0f};
    if (IsKeyDown(KEY_W)) dir.y -= 1.0f;
    if (IsKeyDown(KEY_S)) dir.y += 1.0f;
    if (IsKeyDown(KEY_A)) dir.x -= 1.0f;
    if (IsKeyDown(KEY_D)) dir.x += 1.0f;
    float len = col::comprimento(dir);
    if (len > 0.0f) andar(dir / len, dt);

    // Mirar (o sprite vira para onde se ANDA, não para onde se mira)
    col::Vec2 paraMira = mira_ - pos_;

    // Atirar
    recarga_ = std::max(0.0f, recarga_ - dt);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && recarga_ <= 0.0f &&
        col::comprimento(paraMira) > 0.05f) {
        float erro = cena()->sorteio(-1.0f, 1.0f) * cfg::ARMA_ESPALHAMENTO;
        atirar(col::girar(col::normalizado(paraMira), erro), tiro_);
        recarga_ = cfg::ARMA_CADENCIA;
    }
}

}  // namespace jogo
