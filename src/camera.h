#pragma once
#include "raylib.h"

// Câmera 3D inclinada que segue um alvo no plano do chão (XZ).
class Camera3DInclinada {
public:
    Camera3DInclinada();

    void seguir(Vector3 alvo, float dt);
    const Camera3D& raw() const { return cam_; }

    // Raio do mouse -> ponto no plano do chão (y = 0). Útil para mirar.
    bool mouseNoChao(Vector3& saida) const;

private:
    Camera3D cam_;
    Vector3  foco_;
};
