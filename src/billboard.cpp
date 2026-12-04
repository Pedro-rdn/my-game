#include "billboard.h"

void Billboard::desenhar(const Camera3D& cam, Vector3 pos, Color tint) const {
    if (textura.id == 0) return;

    float larg = static_cast<float>(textura.width)  / colunas;
    float alt  = static_cast<float>(textura.height) / linhas;
    int   col  = frame % colunas;
    int   lin  = frame / colunas;

    Rectangle origem = {col * larg, lin * alt, espelhar ? -larg : larg, alt};
    // Âncora nos pés: pos é o ponto no chão, o sprite cresce para cima.
    Vector3 centro = {pos.x, pos.y + tamanho.y * 0.5f, pos.z};
    DrawBillboardRec(cam, textura, origem, centro, tamanho, tint);
}

Texture2D criarTexturaPlaceholder() {
    Image img = GenImageColor(16, 16, BLANK);
    // corpo
    ImageDrawRectangle(&img, 4, 6, 8, 9, SKYBLUE);
    // cabeça
    ImageDrawRectangle(&img, 5, 1, 6, 5, BEIGE);
    // olhos
    ImageDrawPixel(&img, 6, 3, BLACK);
    ImageDrawPixel(&img, 9, 3, BLACK);
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_POINT);  // pixel art nítido
    return t;
}
