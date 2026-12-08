#pragma once
// Escolhe qual quadro do sprite mostrar a partir de como o personagem ANDA (sem raylib).
//
// Convenção do atlas (3 colunas x 3 linhas), usada por Character:
//   linha 0 = de frente (andando para a câmera)   coluna 0 = parado
//   linha 1 = de costas (andando para longe)      coluna 1 = passo com um pé
//   linha 2 = de lado, olhando para a DIREITA     coluna 2 = passo com o outro pé
// Olhar para a esquerda é a linha 2 espelhada.
#include "engine/colisao.h"

namespace eng {

enum class Vista { Frente = 0, Costas = 1, Lado = 2 };

constexpr int kVistas = 3;
constexpr int kQuadrosPorVista = 3;

class Animador {
public:
    // Vira para a direção dada sem andar (x positivo = direita, y positivo = para a câmera).
    // Vetor quase nulo é ignorado.
    void apontar(col::Vec2 direcao);

    // Chame uma vez por passo com o deslocamento que REALMENTE aconteceu (depois das
    // colisões) em `dt` segundos. Abaixo de `velocidadeMinima` (unidades/s) conta como parado.
    // Os pés avançam conforme a distância andada, não conforme o tempo.
    void atualizar(col::Vec2 deslocamento, float dt, float velocidadeMinima);

    Vista vista() const { return vista_; }
    bool  espelhar() const { return espelhar_; }
    bool  andando() const { return andando_; }
    int   quadro() const;                       // 0 parado, 1 e 2 passos
    int   frame() const { return static_cast<int>(vista_) * kQuadrosPorVista + quadro(); }
    int   frameOitoDirecoes() const { return direcao8_; }

    static constexpr float kDistanciaPorPose = 0.45f;  // unidades andadas a cada troca de pé
    static constexpr float kTempoParaParar = 0.1f;     // parado por tanto tempo = pose de descanso

private:
    Vista vista_ = Vista::Frente;
    bool  espelhar_ = false;
    int   direcao8_ = 0;
    bool  andando_ = false;
    float fase_ = 0.0f;       // poses percorridas
    float parado_ = kTempoParaParar;  // há quanto tempo está sem andar (começa descansando)
};

}  // namespace eng
