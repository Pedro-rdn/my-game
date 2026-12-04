#include "game/meu_jogo.h"
#include "game/config_jogo.h"
#include "game/jogador.h"

namespace jogo {

void MeuJogo::iniciar() { novaPartida(); }

void MeuJogo::encerrar() {
    jogador_ = nullptr;
    cena_.reset();  // libera as texturas enquanto a janela ainda existe
}

void MeuJogo::novaPartida() {
    unsigned semente = static_cast<unsigned>(GetTime() * 1000000.0);
    cena_ = std::make_unique<eng::Cena>(semente);
    fase_ = Fase();
    jogador_ = fase_.iniciar(*cena_);
    camera_.teletransportar(Vector3{0.0f, 0.0f, 0.0f});
}

// Uma vez por quadro: teclas de toque único e a mira (o mouse).
void MeuJogo::aoQuadro() {
    if (IsKeyPressed(KEY_F1)) debug_ = !debug_;
    if (IsKeyPressed(KEY_R) && jogador_->morto()) novaPartida();

    mouseNoChao_ = camera_.mouseNoChao(alvoMouse_);
    if (mouseNoChao_) jogador_->definirMira(col::Vec2{alvoMouse_.x, alvoMouse_.z});
}

void MeuJogo::atualizar(float dt) {
    fase_.atualizar(dt);
    cena_->atualizar(dt);
}

void MeuJogo::desenhar(float alpha) {
    col::Vec2 p = jogador_->posInterpolada(alpha);
    camera_.seguir(Vector3{p.x, 0.0f, p.y}, GetFrameTime());

    BeginMode3D(camera_.raw());
    fase_.desenharChao();
    cena_->desenhar(camera_.raw(), alpha);
    if (mouseNoChao_) DrawSphere(alvoMouse_, 0.15f, RED);  // mira
    if (debug_) cena_->desenharColisoes();
    EndMode3D();

    cena_->desenharHud(camera_.raw());  // barras de vida dos inimigos
    desenharHud();
}

void MeuJogo::desenharHud() const {
    DrawFPS(10, 10);
    DrawText("WASD: mover | mouse: mirar e atirar | F1: debug | ESC: sair", 10, 34, 18, RAYWHITE);

    // vida do jogador: um quadrado por ponto de vida
    const int total = static_cast<int>(jogador_->vidaMaxima());
    const int cheios = static_cast<int>(jogador_->vida() + 0.999f);
    for (int i = 0; i < total; ++i) {
        Color cor = i < cheios ? RED : Color{70, 30, 30, 255};
        DrawRectangle(10 + i * 26, 62, 22, 22, cor);
    }

    DrawText(TextFormat("Onda %d   Inimigos: %d", fase_.onda(), fase_.inimigosRestantes()), 10, 92,
             20, RAYWHITE);

    if (jogador_->morto()) {
        const char* msg = "VOCE MORREU - aperte R para reiniciar";
        int largura = MeasureText(msg, 32);
        DrawText(msg, (GetScreenWidth() - largura) / 2, GetScreenHeight() / 2 - 16, 32, WHITE);
    }
}

}  // namespace jogo
