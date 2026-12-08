#include "game/meu_jogo.h"
#include "game/config_jogo.h"
#include "game/jogador.h"

namespace jogo {

void MeuJogo::iniciar() {
    iluminacao_.iniciar();
    iluminacao_.definirAmbiente(Vector3{0.32f, 0.33f, 0.38f});
    novaPartida();
}

void MeuJogo::encerrar() {
    jogador_ = nullptr;
    cena_.reset();      // libera as texturas das entidades enquanto a janela ainda existe
    andar_.encerrar();  // e as texturas do andar (parede, chão, porta)
    iluminacao_.encerrar();
}

void MeuJogo::novaPartida() {
    semente_ = static_cast<unsigned>(GetTime() * 1000000.0) + 1u;
    numeroAndar_ = 1;
    construirAndar(-1.0f);
}

void MeuJogo::construirAndar(float vidaAnterior) {
    cena_ = std::make_unique<eng::Cena>(semente_ + static_cast<unsigned>(numeroAndar_));
    andar_ = Andar();
    jogador_ = andar_.iniciar(*cena_, numeroAndar_, semente_);
    if (vidaAnterior >= 0.0f) jogador_->definirVida(vidaAnterior);
    camera_.teletransportar(Vector3{jogador_->pos().x, 0.0f, jogador_->pos().y});
}

void MeuJogo::descerDeAndar() {
    const float vida = jogador_->vida() + cfg::CURA_NOVO_ANDAR;
    ++numeroAndar_;
    construirAndar(vida);  // definirVida limita ao máximo
}

// Uma vez por quadro: teclas de toque único e a mira (o mouse).
void MeuJogo::aoQuadro() {
    if (IsKeyPressed(KEY_F1)) debug_ = !debug_;
    if (IsKeyPressed(KEY_R) && jogador_->morto()) {
        novaPartida();
        return;
    }
    if (IsKeyPressed(KEY_E) && andar_.concluido()) descerDeAndar();

    mouseNoChao_ = camera_.mouseNoChao(alvoMouse_);
    if (mouseNoChao_) jogador_->definirMira(col::Vec2{alvoMouse_.x, alvoMouse_.z});
}

void MeuJogo::atualizar(float dt) {
    andar_.atualizar();
    cena_->atualizar(dt);
}

void MeuJogo::desenhar(float alpha) {
    col::Vec2 p = jogador_->posInterpolada(alpha);
    camera_.seguir(Vector3{p.x, 0.0f, p.y}, GetFrameTime());

    iluminacao_.limparLuzes();
    for (const Andar::Sala& sala : andar_.salas()) {
        if (sala.estado != Andar::Estado::Ativa) continue;
        const Color cor = sala.layout.tipo == eng::TipoSala::Final
            ? Color{255, 166, 112, 255} : Color{255, 226, 178, 255};
        iluminacao_.adicionarLuzPontual(Vector3{sala.centro.x, 2.15f, sala.centro.y},
                                         cor, 1.25f, 22.0f);
        // Luzes menores nas laterais dão volume aos pilares e às paredes em combate.
        for (const col::Vec2 offset : {col::Vec2{-5.0f, -3.5f}, col::Vec2{5.0f, -3.5f},
                                       col::Vec2{-5.0f, 3.5f}, col::Vec2{5.0f, 3.5f}})
            iluminacao_.adicionarLuzPontual(
                Vector3{sala.centro.x + offset.x, 2.0f, sala.centro.y + offset.y},
                cor, 0.48f, 13.0f);
    }
    for (const Andar::Sala& sala : andar_.salas()) {
        if (sala.estado != Andar::Estado::Limpa) continue;
        const Color cor = sala.layout.tipo == eng::TipoSala::Inicio
            ? Color{185, 220, 255, 255} : Color{255, 224, 184, 255};
        iluminacao_.adicionarLuzPontual(Vector3{sala.centro.x, 2.15f, sala.centro.y},
                                         cor, 0.95f, 20.0f);
    }

    BeginMode3D(camera_.raw());
    iluminacao_.comecar(camera_.raw());
    andar_.desenharChao();
    cena_->desenhar(camera_.raw(), alpha);
    if (mouseNoChao_) DrawSphere(alvoMouse_, 0.15f, RED);  // mira
    if (debug_) cena_->desenharColisoes();
    iluminacao_.terminar();
    EndMode3D();

    cena_->desenharHud(camera_.raw());  // barras de vida dos inimigos
    desenharHud();
}

void MeuJogo::desenharHud() const {
    DrawFPS(10, 10);
    DrawText("WASD: mover | esquerdo: atirar | direito: cortar com a katana | SHIFT: dash | F1: debug", 10, 34, 18, RAYWHITE);

    // vida do jogador: um quadrado por ponto de vida
    const int total = static_cast<int>(jogador_->vidaMaxima());
    const int cheios = static_cast<int>(jogador_->vida() + 0.999f);
    for (int i = 0; i < total; ++i) {
        Color cor = i < cheios ? RED : Color{70, 30, 30, 255};
        DrawRectangle(10 + i * 26, 62, 22, 22, cor);
    }

    // dash: barra que enche até ficar pronta (cor viva = pronta)
    const float dash = jogador_->prontidaDash();
    DrawRectangle(10, 90, 104, 8, Color{30, 40, 50, 200});
    DrawRectangle(12, 92, static_cast<int>(100 * dash), 4,
                  dash >= 1.0f ? Color{150, 230, 160, 255} : Color{80, 120, 90, 255});

    // Katana: estamina restante, recarrega mais depressa quando acerta.
    const float estaminaKatana = jogador_->estaminaKatana();
    DrawRectangle(10, 102, 104, 8, Color{45, 35, 35, 220});
    DrawRectangle(12, 104, static_cast<int>(100 * estaminaKatana), 4,
                  estaminaKatana >= cfg::CATANA_CUSTO_ESTAMINA
                      ? Color{230, 170, 90, 255} : Color{150, 90, 65, 255});

    DrawText(TextFormat("Andar %d   Salas %d/%d   Inimigos: %d", andar_.numero(), andar_.salasLimpas(),
                        andar_.totalSalas(), andar_.inimigosRestantes()),
             10, 116, 20, RAYWHITE);

    andar_.desenharMinimapa(GetScreenWidth() - 20, 20);

    const char* msg = nullptr;
    if (jogador_->morto()) msg = "VOCE MORREU - aperte R para reiniciar";
    else if (andar_.concluido()) msg = "ANDAR CONCLUIDO - aperte E para descer";
    if (msg) {
        int largura = MeasureText(msg, 32);
        DrawText(msg, (GetScreenWidth() - largura) / 2, GetScreenHeight() / 2 - 16, 32, WHITE);
    }
}

}  // namespace jogo
