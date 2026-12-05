#include "engine/projetil.h"
#include "engine/cena.h"

#include <algorithm>

namespace eng {

Projetil::Projetil(col::Vec2 pos, col::Vec2 direcao, const ConfigTiro& cfg)
    : Entidade(pos), dir_(col::normalizado(direcao)), cfg_(cfg) {}

void Projetil::atualizar(float dt) {
    float dist = std::min(cfg_.velocidade * dt, cfg_.alcance - percorrido_);

    col::Impacto i = cena()->colisao().varrerCirculo(pos_, dir_ * dist, cfg_.raio,
                                                     cfg_.mascaraImpacto);
    if (i.acertou) {
        pos_ = i.ponto;
        if (const col::Corpo* c = cena()->colisao().obter(i.id)) {
            if (c->usuario) static_cast<Entidade*>(c->usuario)->receberDano(cfg_.dano, dir_);
        }
        destruir();
        return;
    }

    pos_ += dir_ * dist;
    percorrido_ += dist;
    if (percorrido_ >= cfg_.alcance) destruir();
}

bool Projetil::refletir(col::Vec2 novaDirecao, col::Mascara novaMascara, float multiplicadorDano,
                        float multiplicadorVelocidade, Color novaCor) {
    if (refletido_) return false;
    col::Vec2 d = col::normalizado(novaDirecao);
    if (d.x == 0.0f && d.y == 0.0f) return false;
    dir_ = d;
    cfg_.mascaraImpacto = novaMascara;
    cfg_.dano *= multiplicadorDano;
    cfg_.velocidade *= multiplicadorVelocidade;
    cfg_.cor = novaCor;
    percorrido_ = 0.0f;  // alcance novo
    refletido_ = true;
    return true;
}

void Projetil::desenhar(const Camera3D& /*cam*/, float alpha) const {
    col::Vec2 p = posInterpolada(alpha);
    DrawSphere(Vector3{p.x, 0.6f, p.y}, cfg_.raio, cfg_.cor);
}

}  // namespace eng
