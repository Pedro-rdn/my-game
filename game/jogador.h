#pragma once
#include "engine/character.h"

namespace jogo {

// WASD move sem girar o corpo; a mira do mouse orienta a heroína em oito direções e
// a pistola numa camada independente de 360 graus. Esquerdo atira, direito corta, SHIFT dá dash.
class Jogador : public eng::Character {
public:
    explicit Jogador(col::Vec2 pos);

    // Ponto do chão para onde o mouse aponta (quem tem a câmera calcula e informa).
    void definirMira(col::Vec2 alvo) { mira_ = alvo; }

    void atualizar(float dt) override;
    void desenhar(const Camera3D& cam, float alpha) const override;

    // Quanto da recarga da katana ja passou (0..1; 1 = pronta).
    float prontidaKatana() const;
    // Estamina disponível para golpes da katana (0..1).
    float estaminaKatana() const { return estaminaKatana_; }
    int   tirosRefletidos() const { return refletidos_; }

    // Dash: arranque rápido na direção em que anda (parado, na direção da mira).
    bool  dashando() const { return dashTempo_ > 0.0f; }
    float prontidaDash() const;

protected:
    // Morrer não remove o jogador da cena: ele fica caído e o jogo decide o que fazer.
    void aoMorrer() override {}
    Color tinta() const override;  // azulado enquanto dá o dash

private:
    static Config criarConfig();

    // Corta tudo o que está no arco (alcance e ângulo) na frente, sem atravessar parede,
    // e reflete tiros inimigos próximos (fundido com o antigo parry).
    // Devolve quantos inimigos acertou com o corte.
    int golpear(col::Vec2 direcao);

    // Reflete todo tiro inimigo que esteja perto o bastante. Devolve quantos foram.
    int  refletirTirosProximos(col::Vec2 paraMira);

    col::Vec2     mira_;
    eng::ConfigTiro tiro_;
    float         recargaTiro_ = 0.0f;

    int   refletidos_ = 0;  // tiros refletidos pela katana

    float     dashTempo_ = 0.0f;  // quanto falta do arranque
    float     dashRecarga_ = 0.0f;
    col::Vec2 dashDir_;

    float     golpeRecarga_ = 0.0f;
    float     estaminaKatana_ = 1.0f;
    float     impulsoEstaminaKatana_ = 0.0f;
    float     golpeVisual_ = 0.0f;  // quanto falta do corte desenhado
    col::Vec2 golpeDir_;
};

}  // namespace jogo
