#pragma once
#include "raylib.h"

namespace eng {

struct ConfigJanela {
    int         largura   = 1280;
    int         altura    = 720;
    const char* titulo    = "Jogo";
    Color       fundo     = {18, 20, 26, 255};
    double      passoFixo = 1.0 / 60.0;  // segundos por atualização da simulação
    double      maxFrame  = 0.25;        // evita a "espiral da morte" se um frame demorar
    bool        msaa      = true;
    bool        redimensionavel = true;
};

// Interface entre o framework e o seu jogo. Herde dela e entregue a executar().
class Jogo {
public:
    virtual ~Jogo() = default;

    // Depois que a janela abriu: crie texturas, cena etc.
    virtual void iniciar() = 0;
    // Uma vez por quadro desenhado, antes das atualizações (bom para teclas de toque único).
    virtual void aoQuadro() {}
    // Passo fixo da simulação.
    virtual void atualizar(float dt) = 0;
    // Desenho (já dentro de BeginDrawing/EndDrawing, com o fundo limpo).
    // `alpha` (0..1) é quanto do próximo passo já passou, para interpolar.
    virtual void desenhar(float alpha) = 0;
    // Antes de fechar a janela: libere tudo que está na GPU (texturas, cena).
    virtual void encerrar() {}
};

// Abre a janela, roda o loop com passo fixo e interpolação e fecha tudo no fim.
int executar(const ConfigJanela& cfg, Jogo& jogo);

}  // namespace eng
