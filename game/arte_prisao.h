#pragma once
// Texturas do tema prisão, desenhadas por código (sem arquivos), no mesmo estilo
// pixel art de `arte_personagem.h`. Todas são quadradas, opacas e se repetem sem
// emenda (o padrão dá a volta nas bordas), prontas para preencher paredes e chão.
#include <vector>

#include "engine/pixelart.h"

namespace jogo {

// Lado de cada textura, em pixels.
constexpr int kTamanhoTextura = 32;

// Tijolos de pedra com argamassa escura e musgo perto do chão.
eng::Bitmap texturaParedePrisao(unsigned semente);
// Ladrilhos de pedra com rejunte, manchas e sujeira.
eng::Bitmap texturaChaoPrisao(unsigned semente);
// Grade de ferro (barras verticais e travessas) com ferrugem.
eng::Bitmap texturaPortaPrisao(unsigned semente);

}  // namespace jogo
