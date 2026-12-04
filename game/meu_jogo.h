#pragma once
#include <memory>

#include "engine/aplicacao.h"
#include "engine/camera.h"
#include "engine/cena.h"
#include "game/fase.h"

namespace jogo {

class Jogador;

// O jogo em si: liga o framework (janela, loop, cena, câmera) ao conteúdo
// (fase, jogador, inimigos) e desenha o HUD.
class MeuJogo : public eng::Jogo {
public:
    void iniciar() override;
    void aoQuadro() override;
    void atualizar(float dt) override;
    void desenhar(float alpha) override;
    void encerrar() override;

private:
    void novaPartida();
    void desenharHud() const;

    // A cena (e as texturas das entidades) precisa morrer antes da janela: ver encerrar().
    std::unique_ptr<eng::Cena> cena_;
    Fase                       fase_;
    Jogador*                   jogador_ = nullptr;  // vale enquanto cena_ viver
    eng::Camera3DInclinada     camera_;
    bool                       debug_ = false;
    bool                       mouseNoChao_ = false;
    Vector3                    alvoMouse_{0, 0, 0};
};

}  // namespace jogo
