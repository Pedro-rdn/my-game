#include "engine/animador.h"

#include <cmath>

namespace eng {

namespace {
constexpr float kPreferencia = 1.2f;  // um eixo precisa vencer o outro por 20% para virar
}

void Animador::apontar(col::Vec2 d) {
    const float ax = std::fabs(d.x), ay = std::fabs(d.y);
    if (ax < 1e-4f && ay < 1e-4f) return;
    if (ax > ay * kPreferencia) {
        vista_ = Vista::Lado;
        espelhar_ = d.x < 0.0f;
    } else if (ay > ax * kPreferencia) {
        vista_ = d.y > 0.0f ? Vista::Frente : Vista::Costas;
        espelhar_ = false;
    }
    // diagonal quase perfeita: mantém a vista atual (evita ficar trocando)
}

void Animador::atualizar(col::Vec2 deslocamento, float dt, float velocidadeMinima) {
    if (dt <= 0.0f) return;
    const float dist = col::comprimento(deslocamento);
    if (dist / dt < velocidadeMinima) {
        andando_ = false;
        parado_ += dt;
        if (parado_ >= kTempoParaParar) fase_ = 0.0f;  // a pausa curta (encostar numa parede) não pisca
        return;
    }
    andando_ = true;
    parado_ = 0.0f;
    apontar(deslocamento);
    fase_ += dist / kDistanciaPorPose;
    if (fase_ > 1.0e6f) fase_ = 0.0f;
}

int Animador::quadro() const {
    if (!andando_ && parado_ >= kTempoParaParar) return 0;
    static const int ciclo[4] = {1, 0, 2, 0};
    return ciclo[static_cast<int>(fase_) & 3];
}

}  // namespace eng
