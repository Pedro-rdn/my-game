#pragma once
// Pixel art em memória (sem raylib): bitmaps RGBA, paletas e desenho a partir de texto.
// Serve para criar sprites minimalistas por código, sem nenhum arquivo de imagem.
#include <cstdint>
#include <string>
#include <vector>

namespace eng {

struct Rgba {
    std::uint8_t r = 0, g = 0, b = 0, a = 0;
};
inline bool operator==(const Rgba& x, const Rgba& y) {
    return x.r == y.r && x.g == y.g && x.b == y.b && x.a == y.a;
}
inline bool operator!=(const Rgba& x, const Rgba& y) { return !(x == y); }

// Mistura `a` e `b` (t = 0 devolve a, t = 1 devolve b). Mantém o alfa de `a`.
Rgba misturar(Rgba a, Rgba b, float t);
Rgba escurecer(Rgba c, float quanto);  // quanto 0..1 (1 = preto)
Rgba clarear(Rgba c, float quanto);    // quanto 0..1 (1 = branco)

struct Bitmap {
    int largura = 0;
    int altura = 0;
    std::vector<Rgba> pixels;

    Bitmap() = default;
    Bitmap(int l, int a) : largura(l), altura(a), pixels(static_cast<size_t>(l) * a) {}

    bool vazio() const { return largura <= 0 || altura <= 0; }
    bool dentro(int x, int y) const { return x >= 0 && y >= 0 && x < largura && y < altura; }
    Rgba pegar(int x, int y) const;               // fora do bitmap: transparente
    void colocar(int x, int y, Rgba c);           // fora do bitmap: ignora
};

// Cada letra é uma cor. '.' e ' ' são transparentes e não precisam ser definidos.
class Paleta {
public:
    void definir(char letra, Rgba cor);
    bool tem(char letra) const;
    Rgba cor(char letra) const;  // letra desconhecida: transparente

private:
    Rgba cores_[256];
    bool definida_[256] = {};
};

// Desenha um desenho em texto (uma string por linha) com o canto em (x, y).
// Pixels transparentes não apagam o que já existe. Devolve false se alguma letra não
// estiver na paleta (essa letra é ignorada); `espelhar` inverte o desenho na horizontal.
bool desenharTexto(Bitmap& destino, int x, int y, const std::vector<std::string>& linhas,
                   const Paleta& paleta, bool espelhar = false);

}  // namespace eng
