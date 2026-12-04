#pragma once
#include "raylib.h"
#include "camera.h"
#include "billboard.h"
#include "colisao.h"

// Ponto central do esqueleto: simulação (atualizar) separada do desenho.
// Aqui entram depois: entidades, salas, projéteis, etc.
class Mundo {
public:
    Mundo();
    ~Mundo();

    void atualizar(float dt);              // passo fixo
    void desenhar(float alpha);            // alpha = interpolação [0,1)

private:
    void criarColisores();
    void desenharCenario() const;
    void desenharDebugColisao(Vector3 posJogador) const;

    Camera3DInclinada camera_;
    Billboard         sprite_;

    // Colisão (plano XZ do mundo -> Vec2{x, z})
    col::Colisao colisao_{2.0f};
    col::Id      jogador_;
    col::Id      gatilho_;
    bool         dentroDoGatilho_ = false;
    bool         debug_ = true;   // F1 liga/desliga o desenho das colisões

    // Posição anterior/atual para interpolar entre passos fixos
    Vector3 posAnt_{0, 0, 0};
    Vector3 pos_{0, 0, 0};
};
