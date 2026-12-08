#include "engine/billboard.h"

#include "rlgl.h"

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

void desenharCaixaTexturizada(const Textura& textura, Vector3 centro, Vector3 tamanho,
                             float unidadesPorRepeticao, Color tinta) {
    if (!textura.valida() || unidadesPorRepeticao <= 0.0f) return;

    const float hx = tamanho.x * 0.5f, hy = tamanho.y * 0.5f, hz = tamanho.z * 0.5f;
    const float rep = unidadesPorRepeticao;

    rlSetTexture(textura.get().id);
    rlBegin(RL_QUADS);
    rlColor4ub(tinta.r, tinta.g, tinta.b, tinta.a);

    auto vertice = [rep](Vector3 p, float u, float v) {
        rlTexCoord2f(u / rep, v / rep);
        rlVertex3f(p.x, p.y, p.z);
    };

    // +X e -X (plano ZY), em sentido anti-horário visto de fora (o raylib usa culling)
    rlNormal3f(1.0f, 0.0f, 0.0f);
    vertice({centro.x + hx, centro.y - hy, centro.z + hz}, centro.z + hz, centro.y - hy);
    vertice({centro.x + hx, centro.y - hy, centro.z - hz}, centro.z - hz, centro.y - hy);
    vertice({centro.x + hx, centro.y + hy, centro.z - hz}, centro.z - hz, centro.y + hy);
    vertice({centro.x + hx, centro.y + hy, centro.z + hz}, centro.z + hz, centro.y + hy);

    rlNormal3f(-1.0f, 0.0f, 0.0f);
    vertice({centro.x - hx, centro.y - hy, centro.z - hz}, centro.z - hz, centro.y - hy);
    vertice({centro.x - hx, centro.y - hy, centro.z + hz}, centro.z + hz, centro.y - hy);
    vertice({centro.x - hx, centro.y + hy, centro.z + hz}, centro.z + hz, centro.y + hy);
    vertice({centro.x - hx, centro.y + hy, centro.z - hz}, centro.z - hz, centro.y + hy);

    // +Z e -Z (plano XY)
    rlNormal3f(0.0f, 0.0f, 1.0f);
    vertice({centro.x - hx, centro.y - hy, centro.z + hz}, centro.x - hx, centro.y - hy);
    vertice({centro.x + hx, centro.y - hy, centro.z + hz}, centro.x + hx, centro.y - hy);
    vertice({centro.x + hx, centro.y + hy, centro.z + hz}, centro.x + hx, centro.y + hy);
    vertice({centro.x - hx, centro.y + hy, centro.z + hz}, centro.x - hx, centro.y + hy);

    rlNormal3f(0.0f, 0.0f, -1.0f);
    vertice({centro.x + hx, centro.y - hy, centro.z - hz}, centro.x + hx, centro.y - hy);
    vertice({centro.x - hx, centro.y - hy, centro.z - hz}, centro.x - hx, centro.y - hy);
    vertice({centro.x - hx, centro.y + hy, centro.z - hz}, centro.x - hx, centro.y + hy);
    vertice({centro.x + hx, centro.y + hy, centro.z - hz}, centro.x + hx, centro.y + hy);

    // +Y e -Y (plano XZ)
    rlNormal3f(0.0f, 1.0f, 0.0f);
    vertice({centro.x - hx, centro.y + hy, centro.z + hz}, centro.x - hx, centro.z + hz);
    vertice({centro.x + hx, centro.y + hy, centro.z + hz}, centro.x + hx, centro.z + hz);
    vertice({centro.x + hx, centro.y + hy, centro.z - hz}, centro.x + hx, centro.z - hz);
    vertice({centro.x - hx, centro.y + hy, centro.z - hz}, centro.x - hx, centro.z - hz);

    rlNormal3f(0.0f, -1.0f, 0.0f);
    vertice({centro.x - hx, centro.y - hy, centro.z - hz}, centro.x - hx, centro.z - hz);
    vertice({centro.x + hx, centro.y - hy, centro.z - hz}, centro.x + hx, centro.z - hz);
    vertice({centro.x + hx, centro.y - hy, centro.z + hz}, centro.x + hx, centro.z + hz);
    vertice({centro.x - hx, centro.y - hy, centro.z + hz}, centro.x - hx, centro.z + hz);

    rlEnd();
    rlSetTexture(0);
}

}  // namespace eng
