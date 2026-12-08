#pragma once
#include "engine/colisao.h"

// Constantes do conteúdo do jogo. Mexa aqui para ajustar o balanceamento.
namespace jogo {

// Camadas de colisão do jogo (o framework não conhece estas)
namespace camada {
constexpr col::Mascara PAREDE  = 1u << 0;   // paredes, portas fechadas e obstáculos
constexpr col::Mascara JOGADOR = 1u << 1;
constexpr col::Mascara INIMIGO = 1u << 2;
}  // namespace camada

namespace cfg {

// Jogador
constexpr float JOGADOR_VIDA         = 6.0f;
constexpr float JOGADOR_VELOCIDADE   = 6.5f;
constexpr float JOGADOR_RAIO         = 0.4f;
constexpr float JOGADOR_INVULNERAVEL = 0.8f;   // segundos sem dano depois de ser acertado

// Dash: SHIFT dá um arranque rápido na direção em que se anda (parado, na direção da mira).
constexpr float DASH_MULT_VEL = 3.4f;   // velocidade do dash = JOGADOR_VELOCIDADE * isto
constexpr float DASH_DURACAO  = 0.16f;  // segundos de arranque
constexpr float DASH_RECARGA  = 0.9f;   // segundos até poder dar outro

// Arma de fogo do jogador (botão esquerdo, para onde o mouse aponta)
constexpr float ARMA_CADENCIA     = 0.14f;  // segundos entre tiros
constexpr float ARMA_VELOCIDADE   = 24.0f;
constexpr float ARMA_DANO         = 1.0f;
constexpr float ARMA_ALCANCE      = 40.0f;
constexpr float ARMA_ESPALHAMENTO = 0.04f;  // radianos de imprecisão para cada lado

// Catana do jogador: golpe em arco na frente (botão direito, para onde o mouse aponta).
// O golpe também reflete tiros inimigos próximos (o antigo parry fundido na katana).
constexpr float CATANA_DANO          = 3.0f;
constexpr float CATANA_ALCANCE       = 2.2f;   // do centro do jogador até o inimigo
constexpr float CATANA_ARCO          = 2.0f;   // abertura total do golpe (radianos, ~115 graus)
constexpr float CATANA_CADENCIA      = 0.35f;  // segundos entre golpes
constexpr float CATANA_CUSTO_ESTAMINA = 0.34f; // estamina consumida por golpe
constexpr float CATANA_REGEN_ESTAMINA = 0.22f; // estamina por segundo sem acertos
constexpr float CATANA_REGEN_ACERTO   = 0.48f; // recarga imediata ao acertar inimigo ou bala
constexpr float CATANA_REGEN_RAPIDA   = 2.0f;  // estamina/s por 0,5 s após um acerto
constexpr float CATANA_TEMPO_REGEN_RAPIDA = 0.5f;
constexpr float CATANA_VISUAL        = 0.18f;  // quanto tempo o rastro do corte fica desenhado
constexpr float CATANA_ANIMACAO      = 0.24f;  // duração dos dois quadros do golpe da heroína
constexpr float CATANA_REFLETIR_RAIO = 1.9f;   // distancia do centro que conta como "perto" pra refletir tiro
constexpr float CATANA_REFLETIR_MULT_DANO = 2.0f;  // o tiro devolvido machuca mais
constexpr float CATANA_REFLETIR_MULT_VEL  = 1.3f;

// Salas. O interior de uma sala vai de -LARGURA/2 a +LARGURA/2 (e o mesmo em
// profundidade); as paredes ficam em volta e são compartilhadas entre salas vizinhas.
constexpr float SALA_LARGURA      = 22.0f;  // eixo X
constexpr float SALA_PROFUNDIDADE = 16.0f;  // eixo Z
constexpr float PAREDE_ESPESSURA  = 0.8f;
constexpr float PAREDE_ALTURA     = 2.5f;
constexpr float PORTA_LARGURA     = 4.0f;   // o vão da porta (cabe até o chefe)
// Distância entre os centros de duas salas vizinhas
constexpr float PASSO_X = SALA_LARGURA + PAREDE_ESPESSURA;
constexpr float PASSO_Z = SALA_PROFUNDIDADE + PAREDE_ESPESSURA;
// A sala "ativa" (portas trancam, inimigos surgem) quando o jogador passa desta
// distância da parede para dentro: assim ele já está longe da porta que fecha.
constexpr float MARGEM_ATIVACAO = 1.5f;

// Andares
constexpr int   SALAS_ANDAR_BASE = 6;   // salas no andar 1 (+1 por andar)
constexpr int   SALAS_ANDAR_MAX  = 12;
constexpr int   MAX_INIMIGOS_SALA = 8;
constexpr float VIDA_INIMIGO_POR_ANDAR = 0.2f;  // +20% de vida por andar
constexpr float CURA_POR_SALA     = 1.0f;       // vida recuperada ao limpar uma sala
constexpr float CURA_NOVO_ANDAR   = 2.0f;
constexpr float DISTANCIA_MIN_SPAWN = 6.5f;     // inimigos não surgem colados no jogador

}  // namespace cfg
}  // namespace jogo
