#pragma once
#include "engine/entidade.h"

namespace eng {

// Bloco sólido e imóvel (parede, pilar, caixote): um cubo que bloqueia quem o enxerga.
class Bloco : public Entidade {
public:
    // `pos` é o centro no chão. `camada` é a camada de colisão que ele ocupa.
    Bloco(col::Vec2 pos, float largura, float profundidade, float altura, Color cor,
          col::Mascara camada);

    void desenhar(const Camera3D& cam, float alpha) const override;

protected:
    void aoEntrar() override;

private:
    float        largura_, profundidade_, altura_;
    Color        cor_;
    col::Mascara camada_;
};

}  // namespace eng
