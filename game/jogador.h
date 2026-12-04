#pragma once
#include "engine/character.h"

namespace jogo {

// O personagem controlado pelo jogador: WASD anda, o mouse mira, botão esquerdo atira.
class Jogador : public eng::Character {
public:
    explicit Jogador(col::Vec2 pos);

    // Ponto do chão para onde o mouse aponta (quem tem a câmera calcula e informa).
    void definirMira(col::Vec2 alvo) { mira_ = alvo; }

    void atualizar(float dt) override;

protected:
    // Morrer não remove o jogador da cena: ele fica caído e o jogo decide o que fazer.
    void aoMorrer() override {}

private:
    static Config criarConfig();

    eng::ConfigTiro tiro_;
    col::Vec2       mira_;
    float           recarga_ = 0.0f;
};

}  // namespace jogo
