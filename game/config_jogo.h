#pragma once
#include "engine/colisao.h"

// Constantes do conteúdo do jogo. Mexa aqui para ajustar o balanceamento.
namespace jogo {

// Camadas de colisão do jogo (o framework não conhece estas)
namespace camada {
constexpr col::Mascara PAREDE  = 1u << 0;
constexpr col::Mascara JOGADOR = 1u << 1;
constexpr col::Mascara INIMIGO = 1u << 2;
}  // namespace camada

namespace cfg {

constexpr float TAMANHO_CHAO = 40.0f;  // o chão vai de -20 a +20 nos dois eixos

// Jogador
constexpr float JOGADOR_VIDA         = 6.0f;
constexpr float JOGADOR_VELOCIDADE   = 6.5f;
constexpr float JOGADOR_RAIO         = 0.4f;
constexpr float JOGADOR_INVULNERAVEL = 0.8f;   // segundos sem dano depois de ser acertado

// Arma do jogador
constexpr float ARMA_CADENCIA     = 0.14f;  // segundos entre tiros
constexpr float ARMA_VELOCIDADE   = 24.0f;
constexpr float ARMA_DANO         = 1.0f;
constexpr float ARMA_ALCANCE      = 40.0f;
constexpr float ARMA_ESPALHAMENTO = 0.04f;  // radianos de imprecisão para cada lado

// Fase
constexpr float TEMPO_ENTRE_ONDAS = 2.5f;
constexpr float CURA_POR_ONDA     = 1.0f;
constexpr int   MAX_INIMIGOS      = 10;

}  // namespace cfg
}  // namespace jogo
