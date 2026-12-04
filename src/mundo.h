#pragma once
#include "raylib.h"
#include "camera.h"
#include "billboard.h"

// Ponto central do esqueleto: simulação (atualizar) separada do desenho.
// Aqui entram depois: entidades, colisão, salas, projéteis, etc.
class Mundo {
public:
    Mundo();
    ~Mundo();

    void atualizar(float dt);              // passo fixo
    void desenhar(float alpha);            // alpha = interpolação [0,1)

private:
    void desenharCenario() const;

    Camera3DInclinada camera_;
    Billboard         sprite_;

    // Posição anterior/atual para interpolar entre passos fixos
    Vector3 posAnt_{0, 0, 0};
    Vector3 pos_{0, 0, 0};
};
