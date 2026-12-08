#pragma once
#include "engine/pixelart.h"
#include "raylib.h"

namespace eng {

// Textura na GPU com liberação automática (RAII).
// Só pode existir com a janela aberta e deve ser destruída antes de fechá-la.
class Textura {
public:
    Textura() = default;
    explicit Textura(Texture2D t) : tex_(t) {}
    ~Textura() { liberar(); }

    Textura(const Textura&) = delete;
    Textura& operator=(const Textura&) = delete;
    Textura(Textura&& o) noexcept : tex_(o.tex_) { o.tex_ = Texture2D{}; }
    Textura& operator=(Textura&& o) noexcept {
        if (this != &o) {
            liberar();
            tex_ = o.tex_;
            o.tex_ = Texture2D{};
        }
        return *this;
    }

    bool valida() const { return tex_.id != 0; }
    const Texture2D& get() const { return tex_; }

private:
    void liberar() {
        if (tex_.id != 0) UnloadTexture(tex_);
        tex_ = Texture2D{};
    }
    Texture2D tex_{};
};

// Sprite 2D desenhado no mundo 3D, sempre virado para a câmera.
// Suporta atlas (grade de frames).
struct Billboard {
    Textura textura;
    int     colunas = 1;
    int     linhas  = 1;
    int     frame   = 0;                 // índice do frame no atlas
    Vector2 tamanho = {1.0f, 1.0f};      // tamanho no mundo
    bool    espelhar = false;

    // `pos` é o ponto no chão; o sprite cresce para cima a partir dele.
    void desenhar(const Camera3D& cam, Vector3 pos, Color tint = WHITE) const;
};

// Sobe um bitmap (pixel art em memória) para a GPU, com filtro de pixel nítido.
Textura criarTexturaDeBitmap(const Bitmap& bmp);

// Boneco 16x16 gerado por código, para testar sem nenhum arquivo de arte.
Textura criarTexturaPlaceholder(Color corpo);

// Desenha uma caixa com a textura repetida: uma repetição a cada
// `unidadesPorRepeticao` unidades do mundo (nada de textura esticada).
// `centro` é o centro da caixa; `tamanho` é largura (X), altura (Y) e comprimento (Z).
void desenharCaixaTexturizada(const Textura& textura, Vector3 centro, Vector3 tamanho,
                             float unidadesPorRepeticao, Color tinta = WHITE);

}  // namespace eng
