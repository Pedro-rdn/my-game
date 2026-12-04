#include "engine/camera.h"
#include <cmath>

namespace eng {

Camera3DInclinada::Camera3DInclinada(const ConfigCamera& cfg) : cfg_(cfg) {
    foco_ = {0.0f, 0.0f, 0.0f};
    cam_.up = {0.0f, 1.0f, 0.0f};
    cam_.fovy = cfg_.fov;
    cam_.projection = CAMERA_PERSPECTIVE;
    posicionar();
}

void Camera3DInclinada::posicionar() {
    cam_.target = foco_;
    cam_.position = {foco_.x, cfg_.altura, foco_.z + cfg_.distancia};
}

void Camera3DInclinada::seguir(Vector3 alvo, float dt) {
    // Suavização exponencial independente de framerate
    float t = 1.0f - std::exp(-cfg_.suavizacao * dt);
    foco_.x += (alvo.x - foco_.x) * t;
    foco_.z += (alvo.z - foco_.z) * t;
    posicionar();
}

void Camera3DInclinada::teletransportar(Vector3 alvo) {
    foco_ = {alvo.x, 0.0f, alvo.z};
    posicionar();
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

}  // namespace eng
