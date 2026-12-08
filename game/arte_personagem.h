#pragma once
// Arte minimalista dos personagens, desenhada por código (16x16 por quadro, sem arquivos).
// Não usa o raylib: só devolve um bitmap no formato de atlas de engine/animador.h.
#include "engine/pixelart.h"

namespace jogo {

enum class Acessorio { Nenhum, Mascara, Coroa, Chifres };

struct EstiloPersonagem {
    eng::Rgba cabelo{70, 45, 30, 255};
    eng::Rgba pele{235, 190, 150, 255};
    eng::Rgba roupa{80, 150, 230, 255};
    eng::Rgba detalhe{60, 40, 30, 255};   // cinto
    eng::Rgba calca{50, 60, 90, 255};
    eng::Rgba bota{30, 25, 25, 255};
    eng::Rgba acessorio{240, 200, 60, 255};  // cor da máscara, coroa ou chifres
    Acessorio tipo = Acessorio::Nenhum;
};

constexpr int kTamanhoQuadro = 16;

// Atlas de 3x3 quadros (48x48 px): linhas de frente, de costas e de lado (olhando para a
// direita); colunas parado, passo A, passo B.
eng::Bitmap gerarAtlasPersonagem(const EstiloPersonagem& estilo);

// Cada desenho do atlas como texto (16 linhas de 16 letras). Exposto para os testes.
std::vector<std::string> desenhoQuadro(int vista, int quadro, Acessorio acessorio);

EstiloPersonagem estiloJogador();
EstiloPersonagem estiloHeroina();
EstiloPersonagem estiloBandido();
EstiloPersonagem estiloBrutamontes();
EstiloPersonagem estiloChefe();

// Atlas 8x8 da heroína em vista superior: oito direções e estados de caminhada, dano, katana e tiro.
eng::Bitmap gerarAtlasHeroina();

}  // namespace jogo
