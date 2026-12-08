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
    const eng::Rgba contorno{20, 23, 35, 255}, cabelo{43, 31, 63, 255};
    const eng::Rgba cabeloLuz{132, 92, 164, 255}, pele{226, 162, 128, 255};
    const eng::Rgba roupa{37, 74, 91, 255}, roupaLuz{77, 144, 159, 255};
    const eng::Rgba roupaEscura{25, 47, 67, 255}, metalEscuro{36, 52, 70, 255};
    const eng::Rgba metal{131, 174, 193, 255}, metalLuz{214, 230, 233, 255};
    const eng::Rgba neon{45, 234, 213, 255}, ouro{233, 174, 83, 255};
    const eng::Rgba cabo{48, 34, 50, 255}, fio{217, 232, 237, 255};
    const eng::Rgba sombra{9, 14, 25, 130};

    auto ponto = [](eng::Bitmap& b, int x, int y, eng::Rgba cor) { b.colocar(x, y, cor); };
    auto retangulo = [&](eng::Bitmap& b, int x, int y, int w, int h, eng::Rgba cor) {
        for (int py = y; py < y + h; ++py)
            for (int px = x; px < x + w; ++px) ponto(b, px, py, cor);
    };
    auto oval = [&](eng::Bitmap& b, int cx, int cy, int rx, int ry, eng::Rgba cor) {
        for (int y = -ry; y <= ry; ++y) {
            const float f = 1.0f - static_cast<float>(y * y) / (ry * ry);
            if (f < 0.0f) continue;
            const int half = static_cast<int>(rx * std::sqrt(f));
            for (int x = -half; x <= half; ++x) ponto(b, cx + x, cy + y, cor);
        }
    };
    auto linha = [&](eng::Bitmap& b, int x0, int y0, int x1, int y1, eng::Rgba cor) {
        const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        for (int i = 0; i <= steps; ++i) {
            const float t = steps ? static_cast<float>(i) / steps : 0.0f;
            ponto(b, static_cast<int>(std::round(x0 + (x1 - x0) * t)),
                  static_cast<int>(std::round(y0 + (y1 - y0) * t)), cor);
        }
    };

    for (int direcao = 0; direcao < 8; ++direcao) {
        const int vista = (direcao == 2 || direcao == 6) ? 2
                        : (direcao >= 3 && direcao <= 5) ? 1 : 0;
        const bool espelhar = direcao == 2 || direcao == 5 || direcao == 7;
        for (int estado = 0; estado < 8; ++estado) {
            eng::Bitmap pose(quadro, quadro);
            const int passoA = estado == 1 ? -2 : estado == 2 ? 2 : 0;
            oval(pose, 16, 30, 8, 2, sombra);

            if (vista == 2) {
                // Perfil: nariz, rabo de cabelo e pernas aparecem de lado.
                retangulo(pose, 13, 20 + passoA, 7, 8, contorno);
                retangulo(pose, 14, 21 + passoA, 5, 6, roupaEscura);
                retangulo(pose, 13, 27 + passoA, 8, 3, metalEscuro);
                linha(pose, 15, 22 + passoA, 18, 22 + passoA, metalLuz);
                retangulo(pose, 12, 12, 11, 10, contorno);
                retangulo(pose, 13, 13, 9, 8, roupa);
                linha(pose, 14, 14, 20, 14, roupaLuz);
                retangulo(pose, 20, 13, 6, 5, metalEscuro);
                retangulo(pose, 23, 14, 4, 3, metalLuz);
                ponto(pose, 24, 16, neon);
                oval(pose, 19, 7, 6, 6, contorno);
                oval(pose, 18, 6, 5, 5, cabelo);
                retangulo(pose, 18, 7, 6, 4, pele);
                ponto(pose, 22, 8, contorno);
                linha(pose, 15, 4, 20, 3, cabeloLuz);
            } else {
                // Frente/costas: cabeça, jaqueta blindada, braços e duas pernas bem separados.
                retangulo(pose, 10, 20 + passoA, 5, 8, contorno);
                retangulo(pose, 11, 21 + passoA, 3, 6, roupaEscura);
                retangulo(pose, 9, 27 + passoA, 7, 3, contorno);
                retangulo(pose, 10, 28 + passoA, 5, 1, metalLuz);
                retangulo(pose, 17, 20 - passoA, 5, 8, contorno);
                retangulo(pose, 18, 21 - passoA, 3, 6, metalEscuro);
                retangulo(pose, 16, 27 - passoA, 7, 3, contorno);
                retangulo(pose, 18, 28 - passoA, 4, 1, neon);

                // Braços com luva esquerda e antebraço protético direito.
                retangulo(pose, 5, 12, 7, 7, contorno);
                retangulo(pose, 6, 13, 5, 5, roupa);
                retangulo(pose, 5, 16, 4, 3, pele);
                retangulo(pose, 20, 12, 7, 7, contorno);
                retangulo(pose, 21, 13, 5, 5, metal);
                retangulo(pose, 23, 14, 4, 3, metalLuz);
                ponto(pose, 22, 17, neon);

                // Jaqueta angular com gola, placas e núcleo luminoso.
                retangulo(pose, 9, 10, 14, 13, contorno);
                retangulo(pose, 10, 11, 12, 10, roupa);
                retangulo(pose, 11, 12, 10, 2, roupaLuz);
                retangulo(pose, 12, 15, 8, 4, roupaEscura);
                retangulo(pose, 13, 15, 6, 3, metalEscuro);
                retangulo(pose, 15, 15, 2, 2, neon);
                retangulo(pose, 10, 20, 12, 2, ouro);

                oval(pose, 16, 6, 6, 6, contorno);
                if (vista == 0) {
                    oval(pose, 16, 6, 5, 5, cabelo);
                    retangulo(pose, 12, 6, 8, 4, pele);
                    retangulo(pose, 12, 5, 8, 2, cabelo);
                    ponto(pose, 14, 8, contorno); ponto(pose, 18, 8, contorno);
                    ponto(pose, 15, 9, metalLuz); ponto(pose, 17, 9, metalLuz);
                    linha(pose, 11, 4, 14, 2, cabeloLuz);
                    ponto(pose, 20, 7, neon);
                } else {
                    oval(pose, 16, 6, 5, 5, cabelo);
                    retangulo(pose, 11, 6, 10, 3, cabelo);
                    linha(pose, 12, 4, 15, 2, cabeloLuz);
                    retangulo(pose, 13, 12, 6, 4, roupaEscura);
                    ponto(pose, 15, 13, neon); ponto(pose, 16, 13, neon);
                }
            }

            if (estado <= 3 || estado >= 6) {
                // Bainha e empunhadura nas costas, visíveis também ao caminhar.
                linha(pose, 7, 13, 5, 24, contorno);
                linha(pose, 8, 13, 6, 23, fio);
                linha(pose, 7, 16, 10, 17, ouro);
                retangulo(pose, 4, 11, 3, 4, cabo);
            } else if (estado == 4) {
                linha(pose, 22, 15, 27, 8, cabo);
                linha(pose, 21, 14, 25, 9, ouro);
                linha(pose, 25, 9, 29, 3, contorno);
                linha(pose, 26, 8, 30, 2, fio);
                linha(pose, 27, 8, 31, 2, metalLuz);
            } else if (estado == 5) {
                linha(pose, 22, 16, 27, 9, cabo);
                linha(pose, 21, 15, 25, 10, ouro);
                linha(pose, 25, 10, 29, 4, fio);
                for (int x = 8; x <= 24; ++x) {
                    const int y = 24 - ((x - 16) * (x - 16)) / 18;
                    ponto(pose, x, y, neon);
                    if (x % 2 == 0) ponto(pose, x, y + 1, metalLuz);
                }
                ponto(pose, 7, 19, ouro); ponto(pose, 25, 20, ouro);
            }
            if (estado == 3) {
                ponto(pose, 6, 10, ouro); ponto(pose, 8, 8, metalLuz);
                ponto(pose, 25, 11, ouro); ponto(pose, 27, 9, metalLuz);
            }
            if (estado == 6 || estado == 7) {
                retangulo(pose, 24, 11, 6, 3, contorno);
                retangulo(pose, 25, 10, 5, 2, metalEscuro);
                retangulo(pose, 28, 9, 2, 2, metalLuz);
                ponto(pose, 27, 12, neon);
                if (estado == 7) {
                    ponto(pose, 31, 10, ouro); ponto(pose, 30, 9, metalLuz);
                    ponto(pose, 31, 12, ouro);
                }
            }

            if (espelhar) {
                for (int y = 0; y < quadro; ++y)
                    for (int x = 0; x < quadro / 2; ++x) {
                        const eng::Rgba a = pose.pegar(x, y), b = pose.pegar(quadro - 1 - x, y);
                        pose.colocar(x, y, b); pose.colocar(quadro - 1 - x, y, a);
                    }
            }
            for (int y = 0; y < quadro; ++y)
                for (int x = 0; x < quadro; ++x)
                    atlas.colocar(estado * quadro + x, direcao * quadro + y, pose.pegar(x, y));
        }
    }
    return atlas;
}

}  // namespace jogo
