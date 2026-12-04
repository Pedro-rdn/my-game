#include "mundo.h"
#include "config.h"
#include <cmath>

Mundo::Mundo() {
    sprite_.textura = criarTexturaPlaceholder();
    sprite_.tamanho = {1.6f, 1.6f};
}

Mundo::~Mundo() {
    if (sprite_.textura.id != 0) UnloadTexture(sprite_.textura);
}

void Mundo::atualizar(float dt) {
    posAnt_ = pos_;

    // Apenas para validar o esqueleto: WASD move o sprite no plano XZ.
    // (Remova/troque quando tiver sistema de entidades.)
    Vector3 dir{0, 0, 0};
    if (IsKeyDown(KEY_W)) dir.z -= 1;
    if (IsKeyDown(KEY_S)) dir.z += 1;
    if (IsKeyDown(KEY_A)) dir.x -= 1;
    if (IsKeyDown(KEY_D)) dir.x += 1;

    float len = std::sqrt(dir.x * dir.x + dir.z * dir.z);
    if (len > 0) {
        constexpr float VELOCIDADE = 6.0f;
        pos_.x += dir.x / len * VELOCIDADE * dt;
        pos_.z += dir.z / len * VELOCIDADE * dt;
        if (dir.x != 0) sprite_.espelhar = dir.x < 0;
    }
}

void Mundo::desenharCenario() const {
    DrawGrid(static_cast<int>(cfg::TAMANHO_CHAO), 1.0f);
    DrawPlane({0, 0, 0}, {cfg::TAMANHO_CHAO, cfg::TAMANHO_CHAO}, Color{40, 44, 52, 255});

    // Algumas "paredes" de teste para dar noção de profundidade.
    DrawCube({-6, 1, -4}, 2, 2, 2, DARKGRAY);
    DrawCube({5, 1.5f, -6}, 2, 3, 6, GRAY);
    DrawCubeWires({-6, 1, -4}, 2, 2, 2, LIGHTGRAY);
    DrawCubeWires({5, 1.5f, -6}, 2, 3, 6, LIGHTGRAY);
}

void Mundo::desenhar(float alpha) {
    // Interpola entre o estado anterior e o atual -> movimento suave
    Vector3 p = {posAnt_.x + (pos_.x - posAnt_.x) * alpha, 0.0f,
                 posAnt_.z + (pos_.z - posAnt_.z) * alpha};

    camera_.seguir(p, GetFrameTime());

    BeginDrawing();
    ClearBackground(Color{18, 20, 26, 255});

    BeginMode3D(camera_.raw());
    desenharCenario();

    // Sombra simples sob o sprite
    DrawCylinder({p.x, 0.01f, p.z}, 0.5f, 0.5f, 0.01f, 16, Color{0, 0, 0, 90});
    sprite_.desenhar(camera_.raw(), p);

    // Marcador do ponto do mouse no chão (base para mirar)
    Vector3 alvo;
    if (camera_.mouseNoChao(alvo)) DrawSphere(alvo, 0.15f, RED);
    EndMode3D();

    DrawFPS(10, 10);
    DrawText("WASD: mover | ESC: sair", 10, 34, 18, RAYWHITE);
    EndDrawing();
}
