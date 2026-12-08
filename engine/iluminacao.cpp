#include "engine/iluminacao.h"

namespace eng {

namespace {

constexpr char kVertexShader[] = R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;

out vec3 fragPosition;
out vec2 fragTexCoord;
out vec3 fragNormal;
out vec4 fragColor;

void main() {
    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));
    fragTexCoord = vertexTexCoord;
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

constexpr char kFragmentShader[] = R"GLSL(#version 330
in vec3 fragPosition;
in vec2 fragTexCoord;
in vec3 fragNormal;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 ambientColor;
uniform vec3 lightPositions[16];
uniform vec3 lightColors[16];
uniform float lightIntensities[16];
uniform float lightRanges[16];
uniform int lightCount;
uniform vec3 viewPos;

out vec4 finalColor;

void main() {
    vec4 texel = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 normal = fragNormal;
    if (dot(normal, normal) < 0.001) normal = vec3(0.0, 1.0, 0.0);
    normal = normalize(normal);

    vec3 illumination = ambientColor;
    for (int i = 0; i < lightCount; ++i) {
        vec3 toLight = lightPositions[i] - fragPosition;
        float distanceToLight = length(toLight);
        float range = max(lightRanges[i], 0.001);
        float attenuation = 1.0 / (1.0 + pow(distanceToLight / (range * 0.55), 2.0));
        float diffuse = 0.42 + 0.58 * max(dot(normal, normalize(toLight)), 0.0);
        vec3 viewDirection = normalize(viewPos - fragPosition);
        vec3 halfVector = normalize(normalize(toLight) + viewDirection);
        float specular = pow(max(dot(normal, halfVector), 0.0), 20.0) * 0.06;
        illumination += lightColors[i] * lightIntensities[i] * attenuation * (diffuse + specular);
    }

    finalColor = vec4(texel.rgb * illumination, texel.a);
}
)GLSL";

}  // namespace

Iluminacao::~Iluminacao() { encerrar(); }

bool Iluminacao::iniciar() {
    encerrar();
    shader_ = LoadShaderFromMemory(kVertexShader, kFragmentShader);
    inicializada_ = shader_.id != 0;
    if (!inicializada_) return false;

    locPosicoes_ = GetShaderLocation(shader_, "lightPositions[0]");
    locCores_ = GetShaderLocation(shader_, "lightColors[0]");
    locIntensidades_ = GetShaderLocation(shader_, "lightIntensities[0]");
    locAlcances_ = GetShaderLocation(shader_, "lightRanges[0]");
    locQuantidade_ = GetShaderLocation(shader_, "lightCount");
    locAmbiente_ = GetShaderLocation(shader_, "ambientColor");
    locCamera_ = GetShaderLocation(shader_, "viewPos");
    return true;
}

void Iluminacao::encerrar() {
    if (ativa_) terminar();
    if (shader_.id != 0) UnloadShader(shader_);
    shader_ = Shader{};
    inicializada_ = false;
    quantidadeLuzes_ = 0;
}

bool Iluminacao::adicionarLuzPontual(Vector3 posicao, Color cor, float intensidade,
                                     float alcance) {
    if (quantidadeLuzes_ >= kMaxLuzes || intensidade <= 0.0f || alcance <= 0.0f) return false;
    luzes_[static_cast<std::size_t>(quantidadeLuzes_++)] = {posicao, cor, intensidade, alcance};
    return true;
}

void Iluminacao::comecar(const Camera3D& camera) {
    if (!inicializada_ || ativa_) return;

    std::array<float, kMaxLuzes * 3> posicoes{};
    std::array<float, kMaxLuzes * 3> cores{};
    std::array<float, kMaxLuzes> intensidades{};
    std::array<float, kMaxLuzes> alcances{};
    for (int i = 0; i < quantidadeLuzes_; ++i) {
        const LuzPontual& luz = luzes_[static_cast<std::size_t>(i)];
        const std::size_t j = static_cast<std::size_t>(i) * 3;
        posicoes[j] = luz.posicao.x;
        posicoes[j + 1] = luz.posicao.y;
        posicoes[j + 2] = luz.posicao.z;
        cores[j] = luz.cor.r / 255.0f;
        cores[j + 1] = luz.cor.g / 255.0f;
        cores[j + 2] = luz.cor.b / 255.0f;
        intensidades[static_cast<std::size_t>(i)] = luz.intensidade;
        alcances[static_cast<std::size_t>(i)] = luz.alcance;
    }

    const int quantidade = quantidadeLuzes_;
    const float ambiente[3] = {ambiente_.x, ambiente_.y, ambiente_.z};
    const float cameraPos[3] = {camera.position.x, camera.position.y, camera.position.z};
    SetShaderValue(shader_, locQuantidade_, &quantidade, SHADER_UNIFORM_INT);
    SetShaderValue(shader_, locAmbiente_, ambiente, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locCamera_, cameraPos, SHADER_UNIFORM_VEC3);
    SetShaderValueV(shader_, locPosicoes_, posicoes.data(), SHADER_UNIFORM_VEC3, kMaxLuzes);
    SetShaderValueV(shader_, locCores_, cores.data(), SHADER_UNIFORM_VEC3, kMaxLuzes);
    SetShaderValueV(shader_, locIntensidades_, intensidades.data(), SHADER_UNIFORM_FLOAT, kMaxLuzes);
    SetShaderValueV(shader_, locAlcances_, alcances.data(), SHADER_UNIFORM_FLOAT, kMaxLuzes);
    BeginShaderMode(shader_);
    ativa_ = true;
}

void Iluminacao::terminar() {
    if (!ativa_) return;
    EndShaderMode();
    ativa_ = false;
}

}  // namespace eng
