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
    if (!visivel() || (!fechada() && !ocultarOutroLado_)) return;

    const Vector3 centro{pos_.x, altura_ * 0.5f, pos_.y};
    if (textura_ && textura_->valida()) {
        desenharCaixaTexturizada(*textura_, centro, {largura_, altura_, profundidade_},
                                 repeticao_, cor_);
    } else {
        DrawCube(centro, largura_, altura_, profundidade_, Color{47, 56, 70, 255});
    }

    // Relevos e puxadores em ambos os lados fazem a folha ler como porta sólida.
    const bool faceX = largura_ < profundidade_;
    const float vao = faceX ? profundidade_ : largura_;
    const float meiaVao = vao * 0.5f;
    const float alturaPainel = altura_ - 0.22f;
    const float larguraFace = vao - 0.22f;
    const Color painel{78, 91, 108, 255};
    const Color moldura{37, 45, 58, 255};
    const Color brilho{132, 146, 164, 255};
    const Color metal{176, 184, 193, 255};

    for (float lado : {-1.0f, 1.0f}) {
        if (faceX) {
            const float x = pos_.x + lado * (largura_ * 0.5f + 0.035f);
            DrawCube({x, altura_ * 0.5f, pos_.y}, 0.045f, alturaPainel, larguraFace, painel);
            for (float zSinal : {-1.0f, 1.0f})
                DrawCube({x + lado * 0.075f, altura_ * 0.5f,
                          pos_.y + zSinal * (meiaVao - 0.11f)},
                         0.05f, altura_ - 0.12f, 0.07f, moldura);
            for (float y : {0.10f, altura_ - 0.10f})
                DrawCube({x + lado * 0.075f, y, pos_.y}, 0.05f, 0.07f, larguraFace,
                         brilho);
            const float puxadorZ = pos_.y + meiaVao * 0.48f;
            DrawCube({x + lado * 0.06f, altura_ * 0.5f, puxadorZ},
                     0.10f, 0.28f, 0.12f, moldura);
            DrawCube({x + lado * 0.115f, altura_ * 0.5f, puxadorZ},
                     0.08f, 0.055f, 0.22f, metal);
        } else {
            const float z = pos_.y + lado * (profundidade_ * 0.5f + 0.035f);
            DrawCube({pos_.x, altura_ * 0.5f, z}, larguraFace, alturaPainel, 0.045f, painel);
            for (float xSinal : {-1.0f, 1.0f})
                DrawCube({pos_.x + xSinal * (meiaVao - 0.11f), altura_ * 0.5f,
                          z + lado * 0.075f},
                         0.07f, altura_ - 0.12f, 0.05f, moldura);
            for (float y : {0.10f, altura_ - 0.10f})
                DrawCube({pos_.x, y, z + lado * 0.075f}, larguraFace, 0.07f, 0.05f,
                         brilho);
            const float puxadorX = pos_.x + meiaVao * 0.48f;
            DrawCube({puxadorX, altura_ * 0.5f, z + lado * 0.06f},
                     0.12f, 0.28f, 0.10f, moldura);
            DrawCube({puxadorX, altura_ * 0.5f, z + lado * 0.115f},
                     0.22f, 0.055f, 0.08f, metal);
        }
    }
}

}  // namespace eng
