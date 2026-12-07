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
    void desenhar(const Camera3D& cam, float alpha) const override;

    // Defesa: janela ativa e quanto da recarga ja passou (0..1; 1 = pronta).
    bool  defendendo() const { return janelaParry_ > 0.0f; }
    float prontidaParry() const;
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

    eng::ConfigTiro tiro_;
    col::Vec2       mira_;
    float           recarga_ = 0.0f;

    void tentarDefesa(col::Vec2 paraMira);
    int  refletirTirosProximos(col::Vec2 paraMira);

    float janelaParry_ = 0.0f;
    float recargaParry_ = 0.0f;
    float brilhoParry_ = 0.0f;   // anel dourado depois de refletir
    int   refletidos_ = 0;
    bool  botaoDireitoAntes_ = false;

    float     dashTempo_ = 0.0f;  // quanto falta do arranque
    float     dashRecarga_ = 0.0f;
    col::Vec2 dashDir_;
};

}  // namespace jogo
