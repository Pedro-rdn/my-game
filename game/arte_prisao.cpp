#include "game/arte_prisao.h"

#include <algorithm>
#include <random>

namespace jogo {

namespace {

// Sorteio determinístico e independente de biblioteca: usa a saída crua do
// mt19937 (igual em qualquer compilador), como o gerador de andares.
struct Sorteio {
    std::mt19937 rng;
    explicit Sorteio(unsigned semente) : rng(semente) {}
    int inteiro(int n) { return n > 0 ? static_cast<int>(rng() % static_cast<unsigned>(n)) : 0; }
};

eng::Rgba tom(eng::Rgba c, int delta) {
    auto canal = [delta](std::uint8_t v) {
        int n = static_cast<int>(v) + delta;
        return static_cast<std::uint8_t>(std::max(0, std::min(255, n)));
    };
    return eng::Rgba{canal(c.r), canal(c.g), canal(c.b), c.a};
}

// Distância na textura que dá a volta (para manchas não cortarem na emenda).
int distanciaQueDaVolta(int a, int b, int lado) {
    int d = std::abs(a - b);
    return std::min(d, lado - d);
}

void mancha(eng::Bitmap& b, int cx, int cy, int raio, eng::Rgba cor) {
    for (int y = 0; y < b.altura; ++y)
        for (int x = 0; x < b.largura; ++x)
            if (distanciaQueDaVolta(x, cx, b.largura) + distanciaQueDaVolta(y, cy, b.altura) <= raio)
                b.colocar(x, y, cor);
}

}  // namespace

eng::Bitmap texturaParedePrisao(unsigned semente) {
    Sorteio r(semente);
    eng::Bitmap b(kTamanhoTextura, kTamanhoTextura);

    const eng::Rgba argamassa{24, 26, 30, 255};
    const eng::Rgba pedra{64, 68, 76, 255};
    const eng::Rgba musgo{48, 66, 44, 255};

    // Um tom por fileira e por tijolo, para os tijolos não ficarem todos iguais.
    constexpr int kFileiras = 4, kTijolos = 2;
    eng::Rgba tons[kFileiras][kTijolos];
    for (int f = 0; f < kFileiras; ++f)
        for (int t = 0; t < kTijolos; ++t) tons[f][t] = tom(pedra, r.inteiro(15) - 7);

    for (int y = 0; y < b.altura; ++y) {
        const int fileira = y / 8;
        const int dentroY = y % 8;
        const int desloc = (fileira % 2) * 8;
        for (int x = 0; x < b.largura; ++x) {
            const int tijolo = ((x + desloc) / 16) % kTijolos;
            const int dentroX = (x + desloc) % 16;

            if (dentroY == 0 || dentroX == 0) {  // argamassa
                b.colocar(x, y, tom(argamassa, r.inteiro(7) - 3));
                continue;
            }

            eng::Rgba c = tom(tons[fileira][tijolo], r.inteiro(9) - 4);
            if (dentroY == 1) c = tom(c, 12);   // brilho no topo do tijolo
            if (dentroY == 7) c = tom(c, -14);  // sombra na base

            // Musgo: mais provável perto do chão e da argamassa.
            const int chance = (y > 20 ? (y - 20) * 3 : 0) + (dentroY == 7 || dentroX == 15 ? 8 : 0);
            if (chance > 0 && r.inteiro(100) < chance) c = tom(musgo, r.inteiro(13) - 6);

            b.colocar(x, y, c);
        }
    }

    // Rachaduras: alguns pontos escuros descendo.
    for (int k = 0; k < 3; ++k) {
        int x = r.inteiro(b.largura), y = r.inteiro(b.altura);
        const int passos = 4 + r.inteiro(7);
        for (int i = 0; i < passos; ++i) {
            b.colocar(x, y, tom(argamassa, 4));
            x = (x + (r.inteiro(3) - 1) + b.largura) % b.largura;
            y = (y + 1) % b.altura;
        }
    }
    return b;
}

eng::Bitmap texturaChaoPrisao(unsigned semente) {
    Sorteio r(semente);
    eng::Bitmap b(kTamanhoTextura, kTamanhoTextura);

    const eng::Rgba rejunte{25, 26, 30, 255};
    const eng::Rgba pedra{52, 54, 60, 255};
    const eng::Rgba sujeira{38, 36, 32, 255};

    eng::Rgba tons[4] = {tom(pedra, 5), tom(pedra, -4), tom(pedra, 1), tom(pedra, -8)};

    for (int y = 0; y < b.altura; ++y) {
        for (int x = 0; x < b.largura; ++x) {
            if (x % 16 < 2 || y % 16 < 2) {  // rejunte
                b.colocar(x, y, tom(rejunte, r.inteiro(6) - 3));
                continue;
            }
            const int ladrilho = ((x / 16) + 2 * (y / 16)) % 4;
            eng::Rgba c = tom(tons[ladrilho], r.inteiro(7) - 3);
            if (x % 16 == 2 || y % 16 == 2) c = tom(c, 8);  // brilho junto ao rejunte
            b.colocar(x, y, c);
        }
    }

    // Manchas de sujeira e um resto de líquido seco.
    for (int k = 0; k < 5; ++k)
        mancha(b, r.inteiro(b.largura), r.inteiro(b.altura), 1 + r.inteiro(3),
               tom(sujeira, r.inteiro(7) - 3));
    mancha(b, r.inteiro(b.largura), r.inteiro(b.altura), 3, eng::Rgba{56, 40, 34, 255});
    for (int k = 0; k < 20; ++k) {
        const int x = r.inteiro(b.largura), y = r.inteiro(b.altura);
        b.colocar(x, y, tom(b.pegar(x, y), -10));
    }
    return b;
}

eng::Bitmap texturaPortaPrisao(unsigned semente) {
    Sorteio r(semente);
    eng::Bitmap b(kTamanhoTextura, kTamanhoTextura);

    const eng::Rgba cela{15, 17, 21, 255};
    const eng::Rgba ferro{96, 102, 114, 255};
    const eng::Rgba ferrugem{112, 68, 44, 255};

    for (int y = 0; y < b.altura; ++y)
        for (int x = 0; x < b.largura; ++x)
            b.colocar(x, y, tom(cela, r.inteiro(9) - 4));

    // Barras verticais espaçadas de 8 em 8 (dá a volta sem emenda).
    for (int x0 = 3; x0 < b.largura; x0 += 8) {
        for (int y = 0; y < b.altura; ++y) {
            b.colocar(x0, y, tom(ferro, 24));       // brilho
            b.colocar(x0 + 1, y, ferro);            // corpo
            b.colocar(x0 + 2, y, tom(ferro, -28));  // sombra
        }
    }
    // Travessas horizontais por cima das barras.
    for (int y0 : {5, 23}) {
        for (int y = y0; y < y0 + 2; ++y)
            for (int x = 0; x < b.largura; ++x)
                b.colocar(x, y, tom(ferro, y == y0 ? 18 : -18));
    }
    // Rebites nos cruzamentos.
    for (int x0 = 3; x0 < b.largura; x0 += 8)
        for (int y0 : {5, 23}) b.colocar(x0 + 1, y0, tom(ferro, 45));

    // Ferrugem em volta das barras.
    for (int k = 0; k < 40; ++k) {
        const int x = r.inteiro(b.largura), y = r.inteiro(b.altura);
        const bool pertoDeBarra = (x % 8) <= 4 || (y >= 5 && y <= 7) || (y >= 23 && y <= 25);
        if (pertoDeBarra) b.colocar(x, y, tom(ferrugem, r.inteiro(17) - 8));
    }
    return b;
}

}  // namespace jogo
