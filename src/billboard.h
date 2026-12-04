#pragma once
#include "raylib.h"

// Sprite 2D desenhado no mundo 3D, sempre virado para a câmera.
// Suporta atlas (grade de frames).
struct Billboard {
    Texture2D textura{};
    int       colunas = 1;
    int       linhas  = 1;
    int       frame   = 0;          // índice do frame no atlas
    Vector2   tamanho = {1.0f, 1.0f};  // tamanho no mundo
    bool      espelhar = false;

    void desenhar(const Camera3D& cam, Vector3 pos, Color tint = WHITE) const;
};

// Textura procedural 16x16 (para testar sem nenhum arquivo de arte).
Texture2D criarTexturaPlaceholder();
