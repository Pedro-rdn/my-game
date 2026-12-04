#include "engine/bloco.h"
#include "engine/cena.h"

namespace eng {

Bloco::Bloco(col::Vec2 pos, float largura, float profundidade, float altura, Color cor,
             col::Mascara camada)
    : Entidade(pos),
      largura_(largura),
      profundidade_(profundidade),
      altura_(altura),
      cor_(cor),
      camada_(camada) {}

void Bloco::aoEntrar() {
    col::Corpo c;
    c.forma = col::Forma::caixa(largura_, profundidade_);
    c.camada = camada_;
    c.mascara = col::camada::NENHUMA;  // não se move: não precisa enxergar ninguém
    corpo_ = criarCorpo(c);
}

void Bloco::desenhar(const Camera3D& /*cam*/, float /*alpha*/) const {
    Vector3 centro{pos_.x, altura_ * 0.5f, pos_.y};
    DrawCube(centro, largura_, altura_, profundidade_, cor_);
    DrawCubeWires(centro, largura_, altura_, profundidade_, LIGHTGRAY);
}

}  // namespace eng
