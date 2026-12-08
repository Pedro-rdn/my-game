#pragma once
#include <memory>

#include "engine/aplicacao.h"
#include "engine/camera.h"
#include "engine/cena.h"
#include "engine/iluminacao.h"
#include "game/andar.h"

namespace jogo {

class Jogador;

// O jogo em si: liga o framework (janela, loop, cena, câmera) ao conteúdo
// (andares, jogador, inimigos) e desenha o HUD.
class MeuJogo : public eng::Jogo {
public:
    void iniciar() override;
    void aoQuadro() override;
    void atualizar(float dt) override;
    void desenhar(float alpha) override;
    void encerrar() override;

protected:  // protegidos para os testes poderem inspecionar e dirigir o jogo
    Andar&     andar() { return andar_; }
    eng::Cena& cena() { return *cena_; }
    Jogador*   jogador() { return jogador_; }
    int        numeroDoAndar() const { return numeroAndar_; }

private:
    void novaPartida();
    void construirAndar(float vidaAnterior);  // vidaAnterior < 0: jogador começa com a vida cheia
    void descerDeAndar();
    void desenharHud() const;

    // A cena (e as texturas das entidades) precisa morrer antes da janela: ver encerrar().
    std::unique_ptr<eng::Cena> cena_;
    Andar                      andar_;
    Jogador*                   jogador_ = nullptr;  // vale enquanto cena_ viver
    eng::Camera3DInclinada     camera_;
    eng::Iluminacao            iluminacao_;
    unsigned                   semente_ = 1;
    int                        numeroAndar_ = 1;
    bool                       debug_ = false;
    bool                       mouseNoChao_ = false;
    Vector3                    alvoMouse_{0, 0, 0};
};

}  // namespace jogo
