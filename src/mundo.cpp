#include "mundo.h"
#include "config.h"
#include <cmath>

namespace {

// Blocos do cenário de teste. O MESMO dado alimenta o desenho e a colisão,
// então os dois nunca saem de sincronia. (x, z) = centro no chão.
struct Bloco {
    float x, z;
    float largura, profundidade, altura;
    Color cor;
};

const Bloco kBlocos[] = {
    // obstáculos de teste
    {-6.0f, -4.0f, 2.0f, 2.0f, 2.0f, DARKGRAY},
    { 5.0f, -6.0f, 2.0f, 6.0f, 3.0f, GRAY},
    // paredes do perímetro (o chão vai de -20 a 20)
    { 0.0f, -21.0f, 44.0f,  2.0f, 2.5f, Color{70, 74, 84, 255}},
    { 0.0f,  21.0f, 44.0f,  2.0f, 2.5f, Color{70, 74, 84, 255}},
    {-21.0f,  0.0f,  2.0f, 40.0f, 2.5f, Color{70, 74, 84, 255}},
    { 21.0f,  0.0f,  2.0f, 40.0f, 2.5f, Color{70, 74, 84, 255}},
};

constexpr float RAIO_JOGADOR = 0.45f;
constexpr float VELOCIDADE   = 6.0f;
constexpr col::Vec2 POS_GATILHO{0.0f, 6.0f};
constexpr float RAIO_GATILHO = 2.5f;

}  // namespace

Mundo::Mundo() {
    sprite_.textura = criarTexturaPlaceholder();
    sprite_.tamanho = {1.6f, 1.6f};
    criarColisores();
}

Mundo::~Mundo() {
    if (sprite_.textura.id != 0) UnloadTexture(sprite_.textura);
}

void Mundo::criarColisores() {
    using namespace col;

    for (const Bloco& b : kBlocos) {
        Corpo c;
        c.forma = Forma::caixa(b.largura, b.profundidade);
        c.pos = {b.x, b.z};
        c.camada = camada::PAREDE;
        c.mascara = camada::NENHUMA;  // parede não se move: não precisa enxergar ninguém
        colisao_.criar(c);
    }

    Corpo j;
    j.forma = Forma::circulo(RAIO_JOGADOR);
    j.pos = {pos_.x, pos_.z};
    j.camada = camada::JOGADOR;
    j.mascara = camada::PAREDE;
    j.notificar = true;
    jogador_ = colisao_.criar(j);

    // Zona de teste: um sensor não bloqueia ninguém, só avisa quem entra e sai.
    Corpo g;
    g.forma = Forma::circulo(RAIO_GATILHO);
    g.pos = POS_GATILHO;
    g.camada = camada::GATILHO;
    g.mascara = camada::JOGADOR;
    g.sensor = true;
    g.notificar = true;
    gatilho_ = colisao_.criar(g);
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
        // Quem move o jogador agora é o sistema de colisão (para nas paredes e desliza).
        colisao_.mover(jogador_, {dir.x / len * VELOCIDADE * dt, dir.z / len * VELOCIDADE * dt});
        if (dir.x != 0) sprite_.espelhar = dir.x < 0;
    }

    if (const col::Corpo* c = colisao_.obter(jogador_)) pos_ = {c->pos.x, 0.0f, c->pos.y};

    // Eventos: depois de mover tudo, uma vez por passo.
    for (const col::Evento& e : colisao_.atualizarEventos()) {
        if (e.a != gatilho_ && e.b != gatilho_) continue;
        if (e.tipo == col::Evento::Tipo::Entrou) dentroDoGatilho_ = true;
        if (e.tipo == col::Evento::Tipo::Saiu) dentroDoGatilho_ = false;
    }
}

void Mundo::desenharCenario() const {
    DrawGrid(static_cast<int>(cfg::TAMANHO_CHAO), 1.0f);
    DrawPlane({0, 0, 0}, {cfg::TAMANHO_CHAO, cfg::TAMANHO_CHAO}, Color{40, 44, 52, 255});

    for (const Bloco& b : kBlocos) {
        Vector3 centro{b.x, b.altura * 0.5f, b.z};
        DrawCube(centro, b.largura, b.altura, b.profundidade, b.cor);
        DrawCubeWires(centro, b.largura, b.altura, b.profundidade, LIGHTGRAY);
    }
}

// Desenha as formas de colisão por cima do cenário e um "laser" de mira
// que para na primeira parede (demonstra o raycast).
void Mundo::desenharDebugColisao(Vector3 pj) const {
    colisao_.paraCadaCorpo([&](col::Id, const col::Corpo& c) {
        Color cor = RED;  // paredes
        if (c.sensor) cor = dentroDoGatilho_ ? GREEN : YELLOW;
        else if (c.camada & col::camada::JOGADOR) cor = SKYBLUE;

        Vector3 centro{c.pos.x, 0.05f, c.pos.y};
        if (c.forma.tipo == col::Forma::Tipo::Circulo) {
            // DrawCircle3D desenha no plano XY; girar 90 graus em X deita o círculo no chão
            DrawCircle3D(centro, c.forma.raio, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, cor);
        } else {
            DrawCubeWires(centro, c.forma.meio.x * 2.0f, 0.1f, c.forma.meio.y * 2.0f, cor);
        }
    });

    Vector3 alvo;
    if (!camera_.mouseNoChao(alvo)) return;
    col::Vec2 origem{pj.x, pj.z};
    col::Vec2 dir{alvo.x - pj.x, alvo.z - pj.z};
    if (col::comprimento(dir) < 0.01f) return;

    constexpr float ALCANCE = 30.0f;
    col::Impacto i = colisao_.raycast(origem, dir, ALCANCE, col::camada::PAREDE, jogador_);
    col::Vec2 fim = i.ponto;  // sem impacto, `ponto` é o fim do alcance
    DrawLine3D(Vector3{origem.x, 0.5f, origem.y}, Vector3{fim.x, 0.5f, fim.y}, RED);
    if (i.acertou) DrawSphere(Vector3{fim.x, 0.5f, fim.y}, 0.12f, YELLOW);
}

void Mundo::desenhar(float alpha) {
    if (IsKeyPressed(KEY_F1)) debug_ = !debug_;  // aqui (todo frame) para não perder o toque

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

    if (debug_) desenharDebugColisao(p);
    EndMode3D();

    DrawFPS(10, 10);
    DrawText("WASD: mover | F1: debug de colisao | ESC: sair", 10, 34, 18, RAYWHITE);
    if (debug_) {
        DrawText(TextFormat("zona de teste: %s", dentroDoGatilho_ ? "DENTRO" : "fora"), 10, 58, 18,
                 dentroDoGatilho_ ? GREEN : YELLOW);
    }
    EndDrawing();
}
