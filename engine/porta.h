#pragma once
#include "engine/entidade.h"

namespace eng {

// Porta que pode ser fechada (bloqueia como uma parede) e aberta (vira passagem livre).
// Começa aberta. Fechada, tem corpo de colisão; aberta, o corpo é removido.
class Porta : public Entidade {
public:
    // `pos` é o centro no chão; largura/profundidade são as medidas do vão (x e z).
    Porta(col::Vec2 pos, float largura, float profundidade, float altura, Color cor,
          col::Mascara camada);

    void fechar();
    void abrir();
    bool fechada() const { return corpo_.valido(); }

    void desenhar(const Camera3D& cam, float alpha) const override;

private:
    float        largura_, profundidade_, altura_;
    Color        cor_;
    col::Mascara camada_;
};

}  // namespace eng
