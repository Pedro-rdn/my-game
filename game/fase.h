#pragma once
#include "engine/cena.h"

namespace jogo {

class Jogador;

// A arena: monta o cenário, cria o jogador e comanda as ondas de inimigos.
class Fase {
public:
    // Constrói o cenário e o jogador em `cena` e devolve o jogador.
    Jogador* iniciar(eng::Cena& cena);

    // Passo fixo: quando a onda acaba, espera um pouco e lança a próxima.
    void atualizar(float dt);

    void desenharChao() const;

    int  onda() const { return onda_; }
    int  inimigosRestantes() const;
    // Posições onde os inimigos podem aparecer (livres de obstáculos).
    static const std::vector<col::Vec2>& pontosDeSpawn();

private:
    void lancarOnda();

    eng::Cena* cena_ = nullptr;
    Jogador*   jogador_ = nullptr;
    int        onda_ = 0;
    float      espera_ = 1.0f;  // tempo até a próxima onda (a primeira vem após 1 s)
    bool       recompensaPendente_ = false;  // cura o jogador quando a onda for limpa
};

}  // namespace jogo
