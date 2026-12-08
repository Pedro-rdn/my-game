#include "game/arte_personagem.h"

#include "engine/animador.h"

#include <algorithm>
#include <cmath>

namespace jogo {

namespace {

using Linhas = std::vector<std::string>;

// Letras: H cabelo, S pele, E olho, B roupa, A cinto, L calça, D bota, M acessório.
// Cada vista tem cabeça (linhas 0-5), tronco (6-11) e pernas (12-15).

// -------------------------------------------------------------------- de frente
const Linhas kCabecaFrente = {
    ".....HHHHHH.....",
    "....HHHHHHHH....",
    "....HHSSSSHH....",
    "....SSESSESS....",
    "....SSSSSSSS....",
    ".....SSSSSS.....",
};
const Linhas kCabecaCostas = {
    ".....HHHHHH.....",
    "....HHHHHHHH....",
    "....HHHHHHHH....",
    "....HHHHHHHH....",
    "....HHHHHHHH....",
    ".....SSSSSS.....",
};
const Linhas kCabecaLado = {  // olhando para a direita
    ".....HHHHHH.....",
    "....HHHHHHHH....",
    "....HHHHSSSH....",
    "....HHHHSSES....",
    "....HHHHSSSSS...",
    ".....HHSSSS.....",
};
const Linhas kTroncoFrente = {
    "....BBBBBBBB....",
    "...BBBBBBBBBB...",
    "...BBBBBBBBBB...",
    "...BBBBBBBBBB...",
    "...SBBBBBBBBS...",
    "....AAAAAAAA....",
};
const Linhas kTroncoLado = {
    ".....BBBBBB.....",
    ".....BBBBBB.....",
    ".....BBBBBB.....",
    ".....BBSSBB.....",
    ".....BBSSBB.....",
    ".....AAAAAA.....",
};

// Pernas: parado, passo A, passo B (4 linhas cada)
const Linhas kPernasFrente[3] = {
    {"....LLL..LLL....", "....LLL..LLL....", "....LLL..LLL....", "....DDD..DDD...."},
    {"....LLL..LLL....", "....LLL..LLL....", "....DDD..LLL....", ".........DDD...."},
    {"....LLL..LLL....", "....LLL..LLL....", "....LLL..DDD....", "....DDD........."},
};
const Linhas kPernasLado[3] = {
    {"......LLLL......", "......LLLL......", "......LLLL......", "......DDDDD....."},
    {"......LLL.......", ".....LL.LL......", "....LL...LL.....", "....DD...DDD...."},
    {".......LL.......", ".......LL.......", "......LLL.......", "......DDD......."},
};

// ------------------------------------------------------------------ acessórios
// Linhas que substituem as da cabeça (índice da linha -> texto), por vista.
struct Sobreposicao {
    int linha;
    const char* texto;
};

const std::vector<Sobreposicao>& sobreposicoes(Acessorio a, int vista) {
    static const std::vector<Sobreposicao> nada;
    static const std::vector<Sobreposicao> mascara[3] = {
        {{3, "....MMEMMEMM...."}},
        {{3, "....MMMMMMMM...."}},
        {{3, "....HHHHMMEM...."}},
    };
    static const std::vector<Sobreposicao> coroa[3] = {
        {{0, "....M.MMMM.M...."}, {1, "....MMMMMMMM...."}},
        {{0, "....M.MMMM.M...."}, {1, "....MMMMMMMM...."}},
        {{0, "....M.MMMM.M...."}, {1, "....MMMMMMMM...."}},
    };
    static const std::vector<Sobreposicao> chifres[3] = {
        {{0, "...M.HHHHHH.M..."}, {1, "...MHHHHHHHHM..."}},
        {{0, "...M.HHHHHH.M..."}, {1, "...MHHHHHHHHM..."}},
        {{0, "....M.HHHH.M...."}, {1, "....MHHHHHHM...."}},
    };
    switch (a) {
        case Acessorio::Mascara: return mascara[vista];
        case Acessorio::Coroa: return coroa[vista];
        case Acessorio::Chifres: return chifres[vista];
        default: return nada;
    }
}

}  // namespace

std::vector<std::string> desenhoQuadro(int vista, int quadro, Acessorio acessorio) {
    if (vista < 0 || vista >= eng::kVistas) vista = 0;
    if (quadro < 0 || quadro >= eng::kQuadrosPorVista) quadro = 0;
    const bool lado = vista == static_cast<int>(eng::Vista::Lado);

    Linhas l;
    const Linhas& cabeca = vista == 0 ? kCabecaFrente : vista == 1 ? kCabecaCostas : kCabecaLado;
    l.insert(l.end(), cabeca.begin(), cabeca.end());
    const Linhas& tronco = lado ? kTroncoLado : kTroncoFrente;
    l.insert(l.end(), tronco.begin(), tronco.end());
    const Linhas& pernas = lado ? kPernasLado[quadro] : kPernasFrente[quadro];
    l.insert(l.end(), pernas.begin(), pernas.end());

    for (const Sobreposicao& s : sobreposicoes(acessorio, vista)) l[static_cast<size_t>(s.linha)] = s.texto;
    return l;
}

eng::Bitmap gerarAtlasPersonagem(const EstiloPersonagem& e) {
    eng::Paleta p;
    p.definir('H', e.cabelo);
    p.definir('S', e.pele);
    p.definir('E', eng::Rgba{20, 20, 25, 255});
    p.definir('B', e.roupa);
    p.definir('A', e.detalhe);
    p.definir('L', e.calca);
    p.definir('D', e.bota);
    p.definir('M', e.acessorio);

    eng::Bitmap atlas(kTamanhoQuadro * eng::kQuadrosPorVista, kTamanhoQuadro * eng::kVistas);
    for (int v = 0; v < eng::kVistas; ++v)
        for (int q = 0; q < eng::kQuadrosPorVista; ++q)
            eng::desenharTexto(atlas, q * kTamanhoQuadro, v * kTamanhoQuadro,
                               desenhoQuadro(v, q, e.tipo), p);
    return atlas;
}

// ------------------------------------------------------------------ personagens
EstiloPersonagem estiloJogador() {
    EstiloPersonagem e;  // azul, cabelo castanho
    return e;
}

EstiloPersonagem estiloHeroina() {
    EstiloPersonagem e;
    e.cabelo = {48, 35, 66, 255};
    e.roupa = {42, 76, 92, 255};
    e.detalhe = {40, 210, 198, 255};
    e.calca = {45, 52, 68, 255};
    e.bota = {24, 29, 41, 255};
    return e;
}

EstiloPersonagem estiloBandido() {
    EstiloPersonagem e;
    e.cabelo = {40, 40, 45, 255};
    e.roupa = {200, 60, 55, 255};
    e.calca = {70, 45, 40, 255};
    e.acessorio = {225, 215, 190, 255};  // bandana clara (deixa os olhos aparecerem)
    e.tipo = Acessorio::Mascara;
    return e;
}

EstiloPersonagem estiloBrutamontes() {
    EstiloPersonagem e;
    e.cabelo = {90, 60, 110, 255};
    e.pele = {190, 160, 190, 255};
    e.roupa = {150, 40, 160, 255};
    e.calca = {60, 35, 70, 255};
    e.acessorio = {235, 230, 210, 255};  // chifres de osso
    e.tipo = Acessorio::Chifres;
    return e;
}

EstiloPersonagem estiloChefe() {
    EstiloPersonagem e;
    e.cabelo = {30, 20, 20, 255};
    e.pele = {210, 160, 130, 255};
    e.roupa = {200, 30, 30, 255};
    e.detalhe = {240, 200, 60, 255};
    e.calca = {80, 20, 25, 255};
    e.acessorio = {250, 210, 60, 255};  // coroa
    e.tipo = Acessorio::Coroa;
    return e;
}

eng::Bitmap gerarAtlasHeroina() {
    constexpr int quadro = 32;
    eng::Bitmap atlas(quadro * 8, quadro * 8);
    const eng::Rgba sombra{9, 14, 25, 150};
    const eng::Rgba contorno{20, 23, 35, 255};
    const eng::Rgba cabelo{43, 31, 63, 255};
    const eng::Rgba cabeloLuz{132, 92, 164, 255};
    const eng::Rgba pele{226, 162, 128, 255};
    const eng::Rgba roupa{37, 74, 91, 255};
    const eng::Rgba roupaLuz{77, 144, 159, 255};
    const eng::Rgba roupaEscura{25, 47, 67, 255};
    const eng::Rgba metalEscuro{36, 52, 70, 255};
    const eng::Rgba metal{131, 174, 193, 255};
    const eng::Rgba metalLuz{214, 230, 233, 255};
    const eng::Rgba neon{45, 234, 213, 255};
    const eng::Rgba ouro{233, 174, 83, 255};
    const eng::Rgba cabo{48, 34, 50, 255};
    const eng::Rgba fio{217, 232, 237, 255};
    const eng::Rgba brilhoFio{115, 228, 255, 255};

    for (int direcao = 0; direcao < 8; ++direcao) {
        for (int estado = 0; estado < 8; ++estado) {
            eng::Bitmap pose(quadro, quadro);
            auto pixel = [&](int x, int y, eng::Rgba cor) {
                pose.colocar(x, y, cor);
            };
            auto retangulo = [&](int x, int y, int largura, int altura, eng::Rgba cor) {
                for (int py = y; py < y + altura; ++py)
                    for (int px = x; px < x + largura; ++px) pixel(px, py, cor);
            };
            auto oval = [&](int cx, int cy, int rx, int ry, eng::Rgba cor) {
                for (int y = -ry; y <= ry; ++y) {
                    const float f = 1.0f - static_cast<float>(y * y) / (ry * ry);
                    if (f < 0.0f) continue;
                    const int meiaLargura = static_cast<int>(rx * std::sqrt(f));
                    for (int x = -meiaLargura; x <= meiaLargura; ++x)
                        pixel(cx + x, cy + y, cor);
                }
            };
            auto linha = [&](int x0, int y0, int x1, int y1, eng::Rgba cor) {
                const int passos = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
                for (int i = 0; i <= passos; ++i) {
                    const float t = passos ? static_cast<float>(i) / passos : 0.0f;
                    pixel(static_cast<int>(std::round(x0 + (x1 - x0) * t)),
                          static_cast<int>(std::round(y0 + (y1 - y0) * t)), cor);
                }
            };
            auto arco = [&](int cx, int cy, int raio, int inicio, int fim, eng::Rgba cor) {
                for (int a = inicio; a <= fim; a += 7) {
                    const float rad = static_cast<float>(a) * 0.01745329252f;
                    pixel(cx + static_cast<int>(std::round(std::cos(rad) * raio)),
                          cy + static_cast<int>(std::round(std::sin(rad) * raio)), cor);
                }
            };

            // Sombra oval e botas ficam atrás do corpo visto de cima.
            oval(16, 17, 12, 13, sombra);
            const int passo = estado == 1 ? -2 : estado == 2 ? 2 : 0;
            retangulo(9, 5 + passo, 6, 7, contorno);
            retangulo(17, 5 - passo, 6, 7, contorno);
            retangulo(10, 6 + passo, 4, 5, roupaEscura);
            retangulo(18, 6 - passo, 4, 5, metalEscuro);
            linha(10, 7 + passo, 13, 7 + passo, metal);
            linha(18, 7 - passo, 21, 7 - passo, metalLuz);
            pixel(11, 10 + passo, neon);
            pixel(20, 10 - passo, neon);

            // Jaqueta blindada, cotoveleiras e braços abertos no plano do chão.
            oval(16, 15, 10, 9, contorno);
            oval(16, 15, 8, 8, roupa);
            retangulo(12, 10, 8, 3, roupaEscura);
            retangulo(11, 13, 10, 7, roupa);
            linha(12, 13, 19, 13, roupaLuz);
            linha(12, 18, 19, 18, roupaEscura);
            retangulo(14, 14, 4, 4, metalEscuro);
            pixel(15, 15, neon); pixel(16, 15, neon);
            pixel(15, 16, ouro);

            // Braço esquerdo de tecido e braço direito protético articulado.
            retangulo(5, 12, 8, 5, contorno);
            retangulo(6, 13, 6, 3, roupaLuz);
            oval(6, 15, 3, 3, pele);
            retangulo(19, 12, 8, 6, metalEscuro);
            retangulo(21, 13, 5, 3, metal);
            retangulo(23, 14, 5, 3, metalLuz);
            pixel(22, 16, neon); pixel(25, 15, neon);
            retangulo(24, 17, 4, 3, pele);  // luva/palma articulada

            // Cabeça e cabelo são vistos pelo topo; a face só aparece na borda da direção.
            oval(16, 23, 7, 7, contorno);
            oval(16, 22, 6, 6, cabelo);
            oval(14, 20, 3, 3, cabeloLuz);
            oval(17, 25, 4, 3, pele);
            linha(14, 25, 18, 25, cabelo);
            pixel(15, 26, contorno); pixel(18, 26, contorno);
            pixel(15, 27, metalLuz); pixel(18, 27, metalLuz);
            retangulo(12, 19, 8, 2, cabelo);
            pixel(12, 20, neon); pixel(20, 20, neon);

            // Juntas, cabos e painéis do quadril reforçam os membros tecnológicos.
            retangulo(19, 18, 4, 4, metalEscuro);
            retangulo(20, 19, 2, 2, metal);
            pixel(20, 19, neon);
            linha(12, 20, 12, 23, ouro);
            linha(19, 20, 19, 23, ouro);

            if (estado <= 2 || estado == 3 || estado == 6 || estado == 7) {
                // Katana embainhada ao lado do corpo: bainha, guarda dourada e fio claro.
                linha(7, 10, 5, 21, contorno);
                linha(8, 10, 6, 20, cabo);
                linha(9, 10, 7, 19, fio);
                pixel(9, 10, brilhoFio);
                linha(7, 17, 11, 18, ouro);
                retangulo(4, 21, 3, 3, cabo);
            } else if (estado == 4) {
                // Preparação: lâmina levantada à frente do corpo.
                linha(24, 19, 27, 15, cabo);
                linha(22, 19, 26, 15, ouro);
                linha(26, 15, 26, 5, contorno);
                linha(27, 14, 27, 5, fio);
                linha(28, 13, 28, 5, brilhoFio);
                pixel(27, 4, metalLuz);
            } else if (estado == 5) {
                // Corte em arco no plano, com katana, faíscas e rastro ciano.
                linha(22, 20, 27, 12, cabo);
                linha(21, 20, 26, 12, ouro);
                linha(25, 13, 17, 5, contorno);
                linha(26, 12, 18, 5, fio);
                linha(27, 12, 19, 5, brilhoFio);
                arco(16, 19, 14, 205, 335, neon);
                arco(16, 19, 12, 210, 330, brilhoFio);
                pixel(5, 13, ouro); pixel(7, 9, metalLuz); pixel(26, 8, neon);
            }

            if (estado == 3) {
                // Reação de dano: inclina o tronco e solta faíscas âmbar.
                linha(7, 12, 10, 10, ouro);
                pixel(6, 10, metalLuz); pixel(8, 9, ouro);
                pixel(25, 20, ouro); pixel(27, 18, metalLuz);
            }

            // Gira o boneco inteiro para cada rumo, mantendo a mesma leitura de cima.
            eng::Bitmap girado(quadro, quadro);
            const float angulo = static_cast<float>(direcao) * 0.7853981633974483f;
            const float c = std::cos(angulo), s = std::sin(angulo), centro = 15.5f;
            for (int y = 0; y < quadro; ++y)
                for (int x = 0; x < quadro; ++x) {
                    const float rx = x - centro, ry = y - centro;
                    const int sx = static_cast<int>(std::round(c * rx + s * ry + centro));
                    const int sy = static_cast<int>(std::round(-s * rx + c * ry + centro));
                    if (pose.dentro(sx, sy)) girado.colocar(x, y, pose.pegar(sx, sy));
                }
            for (int y = 0; y < quadro; ++y)
                for (int x = 0; x < quadro; ++x)
                    atlas.colocar(estado * quadro + x, direcao * quadro + y,
                                  girado.pegar(x, y));
        }
    }
    return atlas;
}

}  // namespace jogo
