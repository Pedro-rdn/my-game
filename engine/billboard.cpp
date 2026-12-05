#include "engine/billboard.h"

namespace eng {

void Billboard::desenhar(const Camera3D& cam, Vector3 pos, Color tint) const {
    if (!textura.valida()) return;
    const Texture2D& t = textura.get();

    float larg = static_cast<float>(t.width) / colunas;
    float alt  = static_cast<float>(t.height) / linhas;
    int   col  = frame % colunas;
    int   lin  = frame / colunas;

    Rectangle origem = {col * larg, lin * alt, espelhar ? -larg : larg, alt};
    // Âncora nos pés: pos é o ponto no chão, o sprite cresce para cima.
    Vector3 centro = {pos.x, pos.y + tamanho.y * 0.5f, pos.z};
    DrawBillboardRec(cam, t, origem, centro, tamanho, tint);
}

Textura criarTexturaDeBitmap(const Bitmap& bmp) {
    if (bmp.vazio()) return Textura();
    Image img = GenImageColor(bmp.largura, bmp.altura, BLANK);
    for (int y = 0; y < bmp.altura; ++y) {
        for (int x = 0; x < bmp.largura; ++x) {
            const Rgba p = bmp.pegar(x, y);
            if (p.a != 0) ImageDrawPixel(&img, x, y, Color{p.r, p.g, p.b, p.a});
        }
    }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return Textura(t);
}

Textura criarTexturaPlaceholder(Color corpo) {
    Image img = GenImageColor(16, 16, BLANK);
    ImageDrawRectangle(&img, 4, 6, 8, 9, corpo);    // corpo
    ImageDrawRectangle(&img, 5, 1, 6, 5, BEIGE);    // cabeça
    ImageDrawPixel(&img, 6, 3, BLACK);              // olhos
    ImageDrawPixel(&img, 9, 3, BLACK);
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_POINT);      // pixel art nítido
    return Textura(t);
}

}  // namespace eng
