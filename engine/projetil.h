#pragma once
#include "engine/entidade.h"

namespace eng {

struct ConfigTiro {
    float        dano       = 1.0f;
    float        velocidade = 15.0f;   // unidades por segundo
    float        raio       = 0.12f;
    float        alcance    = 30.0f;   // some depois de percorrer isso
    col::Mascara mascaraImpacto = col::camada::TODAS;  // o que o tiro acerta
    Color        cor        = YELLOW;
};

// Projétil em linha reta. Usa varredura de círculo: nunca atravessa uma parede,
// por mais rápido que seja. Ao acertar um corpo ligado a uma entidade, chama
// receberDano() nela; em qualquer impacto o projétil some.
class Projetil : public Entidade {
public:
    Projetil(col::Vec2 pos, col::Vec2 direcao, const ConfigTiro& cfg);

    void atualizar(float dt) override;
    void desenhar(const Camera3D& cam, float alpha) const override;

    col::Vec2    direcao() const { return dir_; }
    col::Mascara mascaraImpacto() const { return cfg_.mascaraImpacto; }
    bool         refletido() const { return refletido_; }

    // Devolve o tiro: muda de direção, passa a acertar `novaMascara`, ganha força e
    // alcance novo. Cada projétil só pode ser refletido uma vez.
    // Devolve false (e não muda nada) se já tinha sido refletido ou a direção é nula.
    bool refletir(col::Vec2 novaDirecao, col::Mascara novaMascara, float multiplicadorDano,
                  float multiplicadorVelocidade, Color novaCor);

private:
    col::Vec2  dir_;
    ConfigTiro cfg_;
    float      percorrido_ = 0.0f;
    bool       refletido_ = false;
};

}  // namespace eng
