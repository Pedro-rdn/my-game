#pragma once

#include "raylib.h"

#include <array>

namespace eng {

// Iluminação 3D compartilhada pelo framework. Usa luz ambiente e até dezesseis
// fontes pontuais com alcance e cor; deve ser inicializada após abrir a janela.
class Iluminacao {
public:
    static constexpr int kMaxLuzes = 16;

    Iluminacao() = default;
    ~Iluminacao();
    Iluminacao(const Iluminacao&) = delete;
    Iluminacao& operator=(const Iluminacao&) = delete;

    bool iniciar();
    void encerrar();

    void definirAmbiente(Vector3 cor) { ambiente_ = cor; }
    void limparLuzes() { quantidadeLuzes_ = 0; }
    bool adicionarLuzPontual(Vector3 posicao, Color cor, float intensidade, float alcance);

    void comecar(const Camera3D& camera);
    void terminar();
    bool disponivel() const { return inicializada_; }

private:
    struct LuzPontual {
        Vector3 posicao{};
        Color cor{255, 255, 255, 255};
        float intensidade = 1.0f;
        float alcance = 10.0f;
    };

    Shader shader_{};
    int locPosicoes_ = -1;
    int locCores_ = -1;
    int locIntensidades_ = -1;
    int locAlcances_ = -1;
    int locQuantidade_ = -1;
    int locAmbiente_ = -1;
    int locCamera_ = -1;
    Vector3 ambiente_{0.32f, 0.33f, 0.38f};
    std::array<LuzPontual, kMaxLuzes> luzes_{};
    int quantidadeLuzes_ = 0;
    bool inicializada_ = false;
    bool ativa_ = false;
};

}  // namespace eng
