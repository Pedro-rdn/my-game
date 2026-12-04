#include "engine/aplicacao.h"

namespace eng {

int executar(const ConfigJanela& cfg, Jogo& jogo) {
    unsigned flags = FLAG_VSYNC_HINT;
    if (cfg.msaa) flags |= FLAG_MSAA_4X_HINT;
    if (cfg.redimensionavel) flags |= FLAG_WINDOW_RESIZABLE;
    SetConfigFlags(flags);
    InitWindow(cfg.largura, cfg.altura, cfg.titulo);
    InitAudioDevice();

    jogo.iniciar();

    // Loop com passo fixo + interpolação ("Fix Your Timestep")
    double acumulador = 0.0;
    double anterior = GetTime();
    while (!WindowShouldClose()) {
        double agora = GetTime();
        double frame = agora - anterior;
        anterior = agora;
        if (frame > cfg.maxFrame) frame = cfg.maxFrame;
        acumulador += frame;

        jogo.aoQuadro();
        while (acumulador >= cfg.passoFixo) {
            jogo.atualizar(static_cast<float>(cfg.passoFixo));
            acumulador -= cfg.passoFixo;
        }

        BeginDrawing();
        ClearBackground(cfg.fundo);
        jogo.desenhar(static_cast<float>(acumulador / cfg.passoFixo));
        EndDrawing();
    }

    jogo.encerrar();  // a GPU ainda existe aqui
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

}  // namespace eng
