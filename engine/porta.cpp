#include "engine/porta.h"
#include "engine/cena.h"

namespace eng {

Porta::Porta(col::Vec2 pos, float largura, float profundidade, float altura, Color cor,
             col::Mascara camada)
    : Entidade(pos),
      largura_(largura),
      profundidade_(profundidade),
      altura_(altura),
      cor_(cor),
      camada_(camada) {}

void Porta::fechar() {
    if (fechada() || !cena()) return;
    col::Corpo c;
    c.forma = col::Forma::caixa(largura_, profundidade_);
    c.camada = camada_;
    c.mascara = col::camada::NENHUMA;  // não se move: não precisa enxergar ninguém
    corpo_ = criarCorpo(c);
}

void Porta::abrir() {
    if (!fechada()) return;
    cena()->colisao().remover(corpo_);
    corpo_ = col::Id{};
}

void Porta::definirTextura(const Textura* textura, float unidadesPorRepeticao) {
    textura_ = textura;
    repeticao_ = unidadesPorRepeticao;
}

void Porta::desenhar(const Camera3D& /*cam*/, float /*alpha*/) const {
    if (fechada()) {
        Vector3 centro{pos_.x, altura_ * 0.5f, pos_.y};
        if (textura_ && textura_->valida()) {
            desenharCaixaTexturizada(*textura_, centro, {largura_, altura_, profundidade_},
                                     repeticao_, cor_);
        } else {
            DrawCube(centro, largura_, altura_, profundidade_, cor_);
            DrawCubeWires(centro, largura_, altura_, profundidade_, LIGHTGRAY);
        }
    } else {
        // vão aberto: faixa baixa no chão para marcar a passagem
        DrawCube(Vector3{pos_.x, 0.02f, pos_.y}, largura_, 0.04f, profundidade_,
                 Color{90, 96, 110, 255});
    }
}

}  // namespace eng
