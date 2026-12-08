#pragma once
#include "engine/billboard.h"
#include "engine/entidade.h"

namespace eng {

// Bloco sólido e imóvel (parede, pilar, caixote): um cubo que bloqueia quem o enxerga.
class Bloco : public Entidade {
public:
    // `pos` é o centro no chão. `camada` é a camada de colisão que ele ocupa.
    Bloco(col::Vec2 pos, float largura, float profundidade, float altura, Color cor,
          col::Mascara camada);

    // Textura opcional, repetida nas faces. `textura` precisa viver mais que o bloco
    // (quem cria o bloco cuida disso). Sem textura, desenha o cubo na cor `cor`.
    void definirTextura(const Textura* textura, float unidadesPorRepeticao = 2.0f);
    void definirOpacidade(unsigned char opacidade) { opacidade_ = opacidade; }
    bool transparente() const override { return opacidade_ < 255; }
    float largura() const { return largura_; }

    void desenhar(const Camera3D& cam, float alpha) const override;

protected:
    void aoEntrar() override;

private:
    float         largura_, profundidade_, altura_;
    Color         cor_;
    col::Mascara  camada_;
    const Textura* textura_ = nullptr;
    float         repeticao_ = 2.0f;
    unsigned char opacidade_ = 255;
};

}  // namespace eng
