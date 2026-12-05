#include "engine/pixelart.h"

#include <algorithm>

namespace eng {

namespace {
std::uint8_t canal(float v) {
    return static_cast<std::uint8_t>(std::max(0.0f, std::min(255.0f, v + 0.5f)));
}
}  // namespace

Rgba misturar(Rgba a, Rgba b, float t) {
    t = std::max(0.0f, std::min(1.0f, t));
    return Rgba{canal(a.r + (b.r - a.r) * t), canal(a.g + (b.g - a.g) * t),
                canal(a.b + (b.b - a.b) * t), a.a};
}
Rgba escurecer(Rgba c, float quanto) { return misturar(c, Rgba{0, 0, 0, c.a}, quanto); }
Rgba clarear(Rgba c, float quanto) { return misturar(c, Rgba{255, 255, 255, c.a}, quanto); }

Rgba Bitmap::pegar(int x, int y) const {
    if (!dentro(x, y)) return Rgba{};
    return pixels[static_cast<size_t>(y) * largura + x];
}
void Bitmap::colocar(int x, int y, Rgba c) {
    if (!dentro(x, y)) return;
    pixels[static_cast<size_t>(y) * largura + x] = c;
}

void Paleta::definir(char letra, Rgba cor) {
    const unsigned char i = static_cast<unsigned char>(letra);
    cores_[i] = cor;
    definida_[i] = true;
}
bool Paleta::tem(char letra) const { return definida_[static_cast<unsigned char>(letra)]; }
Rgba Paleta::cor(char letra) const {
    const unsigned char i = static_cast<unsigned char>(letra);
    return definida_[i] ? cores_[i] : Rgba{};
}

bool desenharTexto(Bitmap& destino, int x, int y, const std::vector<std::string>& linhas,
                   const Paleta& paleta, bool espelhar) {
    bool ok = true;
    for (size_t j = 0; j < linhas.size(); ++j) {
        const std::string& l = linhas[j];
        const int n = static_cast<int>(l.size());
        for (int i = 0; i < n; ++i) {
            const char c = l[static_cast<size_t>(i)];
            if (c == '.' || c == ' ') continue;
            if (!paleta.tem(c)) {
                ok = false;
                continue;
            }
            const int px = espelhar ? x + (n - 1 - i) : x + i;
            destino.colocar(px, y + static_cast<int>(j), paleta.cor(c));
        }
    }
    return ok;
}

}  // namespace eng
