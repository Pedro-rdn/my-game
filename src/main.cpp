#include "raylib.h"
#include "config.h"
#include "mundo.h"

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(cfg::LARGURA_JANELA, cfg::ALTURA_JANELA, cfg::TITULO);
    InitAudioDevice();

    {
        Mundo mundo;

        // Loop com passo fixo + interpolação ("Fix Your Timestep")
        double acumulador = 0.0;
        double anterior   = GetTime();

        while (!WindowShouldClose()) {
            double agora = GetTime();
            double frame = agora - anterior;
            anterior = agora;
            if (frame > cfg::MAX_FRAME) frame = cfg::MAX_FRAME;
            acumulador += frame;

            while (acumulador >= cfg::PASSO_FIXO) {
                mundo.atualizar(static_cast<float>(cfg::PASSO_FIXO));
                acumulador -= cfg::PASSO_FIXO;
            }

            mundo.desenhar(static_cast<float>(acumulador / cfg::PASSO_FIXO));
        }
    }  // Mundo destruído aqui, antes de fechar a janela (libera texturas)

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
