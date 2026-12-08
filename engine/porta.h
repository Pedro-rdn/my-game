#pragma once
#include "engine/billboard.h"
#include "engine/entidade.h"

namespace eng {

// Porta metálica: fechada, bloqueia a passagem; aberta, remove a colisão.
// A folha pode continuar opaca quando a sala além da porta ainda não foi descoberta.
class Porta : public Entidade {
public:
    // `pos` é o centro no chão; largura/profundidade são as medidas do vão (x e z).
    Porta(col::Vec2 pos, float largura, float profundidade, float altura, Color cor,
          col::Mascara camada);

    // Textura opaca da folha metálica. `textura` precisa viver mais que a porta.
    void definirTextura(const Textura* textura, float unidadesPorRepeticao = 2.0f);
    // Mantém a folha desenhada, sem colisão, para esconder uma sala ainda desconhecida.
    void definirOcultarOutroLado(bool ocultar) { ocultarOutroLado_ = ocultar; }

    void fechar();
    void abrir();
    bool fechada() const { return corpo_.valido(); }

    void desenhar(const Camera3D& cam, float alpha) const override;

private:
    float          largura_, profundidade_, altura_;
    Color          cor_;
    col::Mascara   camada_;
    const Textura* textura_ = nullptr;
    float          repeticao_ = 2.0f;
    bool           ocultarOutroLado_ = false;
};

}  // namespace eng
