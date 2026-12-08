#pragma once
#include "raylib.h"
#include "engine/colisao.h"

namespace eng {

class Cena;

// Qualquer coisa que vive na Cena: personagem, projétil, bloco, item...
// Herde dela (ou de Character) e sobrescreva só o que precisar.
//
// Posição: `pos_` é a posição oficial (plano do chão: x = X, y = Z do mundo).
// Se a entidade tem corpo de colisão, quem mantém `pos_` em dia é você (ex.: Character).
class Entidade {
public:
    virtual ~Entidade() = default;
    Entidade(const Entidade&) = delete;
    Entidade& operator=(const Entidade&) = delete;

    // Passo fixo da simulação.
    virtual void atualizar(float /*dt*/) {}
    // Desenho 3D. `alpha` interpola entre o passo anterior e o atual.
    virtual void desenhar(const Camera3D& /*cam*/, float /*alpha*/) const {}
    // Desenho 2D por cima do 3D (barras de vida etc.).
    virtual void desenharHud(const Camera3D& /*cam*/) const {}
    // true se usa transparência (sprites): são desenhadas depois, de trás para frente.
    virtual bool transparente() const { return false; }
    bool visivel() const { return visivel_; }
    void definirVisivel(bool visivel) { visivel_ = visivel; }

    // Chamado por quem acerta esta entidade (projéteis, explosões...).
    virtual void receberDano(float /*dano*/, col::Vec2 /*direcao*/) {}
    // Contato detectado pelo sistema de eventos (só para corpos com `notificar`).
    virtual void aoColidir(Entidade& /*outro*/, col::Evento::Tipo /*tipo*/) {}

    col::Vec2 pos() const { return pos_; }
    col::Vec2 posInterpolada(float alpha) const { return posAnt_ + (pos_ - posAnt_) * alpha; }
    bool      viva() const { return viva_; }
    Cena*     cena() const { return cena_; }
    col::Id   corpo() const { return corpo_; }

    // Marca para remoção; a Cena apaga no fim do passo atual (é seguro chamar a qualquer hora).
    void destruir() { viva_ = false; }

    // Põe a entidade (e o corpo de colisão) em outra posição, sem colidir pelo caminho e
    // sem interpolar o desenho (nova sala, teleporte, spawn).
    void teletransportar(col::Vec2 destino);

protected:
    explicit Entidade(col::Vec2 pos) : pos_(pos), posAnt_(pos) {}

    // Chamado uma vez, logo que a entidade entra na Cena (cena() já é válido).
    // É aqui que se cria o corpo de colisão.
    virtual void aoEntrar() {}

    // Cria o corpo na Cena: usa `pos_` como posição e liga o corpo a esta entidade.
    col::Id criarCorpo(col::Corpo c);

    col::Vec2 pos_;
    col::Id   corpo_;

private:
    friend class Cena;
    col::Vec2 posAnt_;
    Cena*     cena_ = nullptr;
    bool      viva_ = true;
    bool      visivel_ = true;
};

}  // namespace eng
