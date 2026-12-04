#pragma once
#include "raylib.h"

namespace eng {

struct ConfigCamera {
    float altura      = 14.0f;
    float distancia   = 10.0f;  // recuo no eixo Z
    float fov         = 45.0f;
    float suavizacao  = 8.0f;   // maior = segue mais rápido
};

// Câmera 3D inclinada (estilo Octopath / Paper Mario) que segue um alvo no plano XZ.
class Camera3DInclinada {
public:
    explicit Camera3DInclinada(const ConfigCamera& cfg = ConfigCamera());

    void seguir(Vector3 alvo, float dt);
    void teletransportar(Vector3 alvo);  // sem suavização (nova partida, troca de sala)
    const Camera3D& raw() const { return cam_; }

    // Raio do mouse -> ponto no plano do chão (y = 0). Útil para mirar.
    bool mouseNoChao(Vector3& saida) const;

private:
    void posicionar();

    ConfigCamera cfg_;
    Camera3D     cam_;
    Vector3      foco_;
};

}  // namespace eng
