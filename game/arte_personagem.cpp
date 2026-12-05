#include "game/arte_personagem.h"

#include "engine/animador.h"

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

}  // namespace jogo
