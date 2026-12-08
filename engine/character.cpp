#include "engine/character.h"
#include "engine/cena.h"

#include <algorithm>
#include <cmath>

namespace eng {

namespace {
constexpr float kForcaEmpurrao = 1.2f;   // recuo curto ao levar dano, sem afastar demais
constexpr float kAtritoEmpurrao = 10.0f; // quão rápido o empurrão some
constexpr float kDuracaoFlash = 0.1f;
}  // namespace

Character::Character(const Config& cfg, col::Vec2 pos)
    : Entidade(pos), cfg_(cfg), vida_(cfg.vida) {}

void Character::aoEntrar() {
    col::Corpo c;
    c.forma = col::Forma::circulo(cfg_.raio);
    c.camada = cfg_.camada;
    c.mascara = cfg_.mascara;
    c.notificar = cfg_.notificar;
    corpo_ = criarCorpo(c);

    if (!cfg_.atlas.vazio()) {
        sprite_.textura = criarTexturaDeBitmap(cfg_.atlas);
        sprite_.colunas = cfg_.atlasQuadrosPorDirecao;
        sprite_.linhas = cfg_.atlasOitoDirecoes ? 8 : kVistas;
    } else {
        sprite_.textura = criarTexturaPlaceholder(cfg_.corSprite);
    }
    sprite_.tamanho = {cfg_.tamanhoSprite, cfg_.tamanhoSprite};
}

// ------------------------------------------------------------------- movimento
col::ResultadoMovimento Character::deslocar(col::Vec2 delta) {
    if (!corpo_.valido()) {
        pos_ += delta;
        col::ResultadoMovimento r;
        r.posFinal = pos_;
        return r;
    }
    col::ResultadoMovimento r = cena()->colisao().mover(corpo_, delta);
    pos_ = r.posFinal;
    return r;
}

col::ResultadoMovimento Character::andar(col::Vec2 direcao, float dt) {
    const col::Vec2 antes = pos_;
    col::ResultadoMovimento r = deslocar(direcao * (cfg_.velocidade * dt));
    andou_ += pos_ - antes;  // só o que andou de verdade: encostado na parede, fica parado
    return r;
}

void Character::atirar(col::Vec2 direcao, const ConfigTiro& tiro) {
    direcao = col::normalizado(direcao);
    if (direcao.x == 0.0f && direcao.y == 0.0f) return;
    col::Vec2 origem = pos_ + direcao * (cfg_.raio + tiro.raio + 0.05f);
    cena()->criar<Projetil>(origem, direcao, tiro);
}

// ------------------------------------------------------------------------ vida
void Character::receberDano(float dano, col::Vec2 direcao) {
    if (morto() || invulneravel_ > 0.0f || dano <= 0.0f) return;
    vida_ = std::max(0.0f, vida_ - dano);
    invulneravel_ = cfg_.tempoInvulneravel;
    flashDano_ = kDuracaoFlash;
    danoAnimacao_ = 0.22f;
    empurrar(col::normalizado(direcao) * kForcaEmpurrao);
    if (morto()) aoMorrer();
}

void Character::animarAtaque(float duracao) {
    if (duracao <= 0.0f) return;
    ataqueAnimacao_ = duracao;
    duracaoAtaqueAnimacao_ = duracao;
}

void Character::animarTiro(float duracao) {
    if (duracao <= 0.0f) return;
    tiroAnimacao_ = duracao;
    duracaoTiroAnimacao_ = duracao;
}

void Character::curar(float quantidade) {
    if (morto() || quantidade <= 0.0f) return;
    vida_ = std::min(cfg_.vida, vida_ + quantidade);
}

void Character::definirVida(float vida) { vida_ = std::max(0.0f, std::min(cfg_.vida, vida)); }

// ------------------------------------------------------------------ atualização
void Character::atualizar(float dt) {
    invulneravel_ = std::max(0.0f, invulneravel_ - dt);
    flashDano_ = std::max(0.0f, flashDano_ - dt);
    danoAnimacao_ = std::max(0.0f, danoAnimacao_ - dt);
    ataqueAnimacao_ = std::max(0.0f, ataqueAnimacao_ - dt);
    tiroAnimacao_ = std::max(0.0f, tiroAnimacao_ - dt);

    // Anima pelo que andou no passo anterior (empurrão de dano não conta como andar).
    animador_.atualizar(andou_, dt, cfg_.velocidade * 0.2f);
    andou_ = col::Vec2{};
    sprite_.espelhar = cfg_.atlasOitoDirecoes ? false : animador_.espelhar();
    if (!cfg_.atlas.vazio()) {
        int estado = animador_.andando() ? animador_.quadro() : 0;
        if (danoAnimacao_ > 0.0f && cfg_.atlasQuadroDano >= 0 &&
            cfg_.atlasQuadroDano < cfg_.atlasQuadrosPorDirecao) {
            estado = cfg_.atlasQuadroDano;
        } else if (ataqueAnimacao_ > 0.0f && cfg_.atlasQuadroAtaque >= 0 &&
                   cfg_.atlasQuadroAtaque + 1 < cfg_.atlasQuadrosPorDirecao) {
            estado = cfg_.atlasQuadroAtaque +
                     (ataqueAnimacao_ <= duracaoAtaqueAnimacao_ * 0.5f ? 1 : 0);
        } else if (tiroAnimacao_ > 0.0f && cfg_.atlasQuadroTiro >= 0 &&
                   cfg_.atlasQuadroTiro + 1 < cfg_.atlasQuadrosPorDirecao) {
            estado = cfg_.atlasQuadroTiro +
                     (tiroAnimacao_ <= duracaoTiroAnimacao_ * 0.5f ? 1 : 0);
        }
        const int direcao = cfg_.atlasOitoDirecoes
            ? animador_.frameOitoDirecoes() : static_cast<int>(animador_.vista());
        sprite_.frame = direcao * cfg_.atlasQuadrosPorDirecao + estado;
    }

    if (impulso_.x != 0.0f || impulso_.y != 0.0f) {
        deslocar(impulso_ * dt);
        impulso_ = impulso_ * std::exp(-kAtritoEmpurrao * dt);
        if (col::comprimento(impulso_) < 0.05f) impulso_ = col::Vec2{};
    }
}

// ---------------------------------------------------------------------- desenho
Color Character::tinta() const {
    if (morto()) return Color{255, 255, 255, 70};
    if (flashDano_ > 0.0f) return Color{255, 90, 90, 255};
    if (invulneravel_ > 0.0f && (static_cast<int>(invulneravel_ * 20.0f) % 2) == 0)
        return Color{255, 255, 255, 110};
    return WHITE;
}

void Character::desenhar(const Camera3D& cam, float alpha) const {
    col::Vec2 p = posInterpolada(alpha);
    DrawCylinder(Vector3{p.x, 0.01f, p.y}, cfg_.raio, cfg_.raio, 0.01f, 16, Color{0, 0, 0, 90});
    sprite_.desenhar(cam, Vector3{p.x, 0.0f, p.y}, tinta());
}

void Character::desenharHud(const Camera3D& cam) const {
    if (!cfg_.mostrarBarraDeVida || morto() || vida_ >= cfg_.vida) return;
    Vector2 s = GetWorldToScreen(Vector3{pos_.x, cfg_.tamanhoSprite + 0.3f, pos_.y}, cam);
    const int largura = 34, altura = 5;
    int x = static_cast<int>(s.x) - largura / 2;
    int y = static_cast<int>(s.y);
    DrawRectangle(x - 1, y - 1, largura + 2, altura + 2, Color{0, 0, 0, 180});
    DrawRectangle(x, y, static_cast<int>(largura * (vida_ / cfg_.vida)), altura, RED);
}

}  // namespace eng
