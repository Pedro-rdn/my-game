#pragma once
#include "engine/character.h"
#include "game/arte_personagem.h"

namespace jogo {

// Tudo o que diferencia um tipo de inimigo de outro: é só dados.
struct ConfigInimigo {
    float vida           = 3.0f;
    float velocidade     = 3.0f;
    float raio           = 0.45f;
    float tamanhoSprite  = 1.6f;
    Color cor            = RED;      // só vale se não houver arte (estilo) própria
    EstiloPersonagem estilo;         // arte: cores e acessório do sprite
    bool spriteOitoDirecoes = false; // usa o atlas específico de oito vistas
    int atlasQuadrosPorDirecao = 3;
    int atlasQuadroDano = -1;
    int atlasQuadroTiro = -1;

    float cadenciaTiro   = 1.6f;   // segundos entre tiros
    float danoTiro       = 1.0f;
    float velocidadeTiro = 10.0f;
    float espalhamento   = 0.08f;  // imprecisão da mira (radianos)
    float alcanceTiro    = 14.0f;  // só atira se o jogador estiver mais perto que isso

    float distanciaMinima = 4.0f;  // mais perto que isso: recua
    float distanciaIdeal  = 7.0f;  // mais longe que isso: se aproxima
};

ConfigInimigo bandido();       // equilibrado
ConfigInimigo brutamontes();   // lento, resistente e de tiro pesado
ConfigInimigo chefe();         // o guardião da sala final de cada andar

// Inimigo que persegue o jogador, mantém distância e atira quando o enxerga.
// Não tem busca de caminho: contorna obstáculos só deslizando por eles.
class Inimigo : public eng::Character {
public:
    Inimigo(col::Vec2 pos, const ConfigInimigo& cfg);

    void atualizar(float dt) override;

private:
    static Config criarConfig(const ConfigInimigo& c);
    bool temLinhaDeVisao(col::Vec2 alvo) const;

    ConfigInimigo   ia_;
    eng::ConfigTiro tiro_;
    float           recarga_;
    float           lado_ = 1.0f;       // sentido da circulação em volta do alvo
    float           trocaLado_ = 2.0f;  // tempo até inverter o sentido
};

}  // namespace jogo
