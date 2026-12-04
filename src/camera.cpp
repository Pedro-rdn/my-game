#include "camera.h"
#include "config.h"
#include <cmath>

Camera3DInclinada::Camera3DInclinada() {
    foco_ = {0.0f, 0.0f, 0.0f};
    cam_.position   = {0.0f, cfg::CAM_ALTURA, cfg::CAM_DISTANCIA};
    cam_.target     = foco_;
    cam_.up         = {0.0f, 1.0f, 0.0f};
    cam_.fovy       = cfg::CAM_FOV;
    cam_.projection = CAMERA_PERSPECTIVE;
}

void Camera3DInclinada::seguir(Vector3 alvo, float dt) {
    // Suavização exponencial independente de framerate
    float t = 1.0f - std::exp(-cfg::CAM_SUAVIZACAO * dt);
    foco_.x += (alvo.x - foco_.x) * t;
    foco_.z += (alvo.z - foco_.z) * t;

    cam_.target   = foco_;
    cam_.position = {foco_.x, cfg::CAM_ALTURA, foco_.z + cfg::CAM_DISTANCIA};
}

bool Camera3DInclinada::mouseNoChao(Vector3& saida) const {
    Ray raio = GetMouseRay(GetMousePosition(), cam_);
    if (std::fabs(raio.direction.y) < 1e-6f) return false;
    float t = -raio.position.y / raio.direction.y;  // interseção com y = 0
    if (t < 0.0f) return false;
    saida = {raio.position.x + raio.direction.x * t, 0.0f,
             raio.position.z + raio.direction.z * t};
    return true;
}
