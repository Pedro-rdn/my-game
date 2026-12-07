#include "game/jogador.h"
#include "engine/cena.h"
#include "engine/projetil.h"
#include "game/arte_personagem.h"
#include "game/config_jogo.h"

#include <algorithm>

namespace jogo {

eng::Character::Config Jogador::criarConfig() {
    Config c;
    c.vida = cfg::JOGADOR_VIDA;
    c.raio = cfg::JOGADOR_RAIO;
    c.velocidade = cfg::JOGADOR_VELOCIDADE;
    c.tempoInvulneravel = cfg::JOGADOR_INVULNERAVEL;
    c.corSprite = SKYBLUE;
    c.atlas = gerarAtlasPersonagem(estiloJogador());  // muda conforme a direção em que anda
    c.camada = camada::JOGADOR;
    c.mascara = camada::PAREDE | camada::INIMIGO;  // esbarra em paredes e inimigos
    c.mostrarBarraDeVida = false;                  // a vida do jogador fica no HUD
    return c;
}

Jogador::Jogador(col::Vec2 pos) : Character(criarConfig(), pos), mira_(pos) {
    tiro_.dano = cfg::ARMA_DANO;
    tiro_.velocidade = cfg::ARMA_VELOCIDADE;
    tiro_.alcance = cfg::ARMA_ALCANCE;
    tiro_.raio = 0.12f;
    tiro_.cor = YELLOW;
    tiro_.mascaraImpacto = camada::PAREDE | camada::INIMIGO;
}

float Jogador::prontidaParry() const {
    return 1.0f - std::min(1.0f, recargaParry_ / cfg::PARRY_RECARGA);
}

float Jogador::prontidaDash() const {
    return 1.0f - std::min(1.0f, dashRecarga_ / cfg::DASH_RECARGA);
}

Color Jogador::tinta() const {
    if (dashando() && !morto()) return Color{150, 220, 255, 235};
    return Character::tinta();
}

// Reflete todo tiro inimigo que esteja perto o bastante. Devolve quantos foram.
int Jogador::refletirTirosProximos(col::Vec2 paraMira) {
    int n = 0;
    const col::Vec2 centro = pos_;
    cena()->paraCada<eng::Projetil>([&](eng::Projetil& p) {
        if (p.refletido() || !(p.mascaraImpacto() & camada::JOGADOR)) return;  // so tiros que me acertariam
        if (col::comprimento(p.pos() - centro) > cfg::PARRY_RAIO) return;
        // devolve para onde o mouse aponta; sem mira, volta por onde veio
        col::Vec2 d = col::comprimento(paraMira) > 0.05f ? paraMira : -p.direcao();
        if (p.refletir(d, camada::PAREDE | camada::INIMIGO, cfg::PARRY_MULT_DANO,
                       cfg::PARRY_MULT_VEL, Color{120, 230, 255, 255}))
            ++n;
    });
    return n;
}

void Jogador::tentarDefesa(col::Vec2 paraMira) {
    const bool direito = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    const bool apertou = IsKeyPressed(KEY_SPACE) || (direito && !botaoDireitoAntes_);
    botaoDireitoAntes_ = direito;

    if (apertou && recargaParry_ <= 0.0f) {
        janelaParry_ = cfg::PARRY_JANELA;
        recargaParry_ = cfg::PARRY_RECARGA;
    }
    if (janelaParry_ > 0.0f) {
        // a janela inteira vale: tiro que chega durante ela tambem e refletido
        const int n = refletirTirosProximos(paraMira);
        if (n > 0) {
            refletidos_ += n;
            brilhoParry_ = 0.25f;
            recargaParry_ = std::min(recargaParry_, cfg::PARRY_RECARGA_ACERTO);  // acertou: pode defender de novo logo
        }
    }
}

void Jogador::desenhar(const Camera3D& cam, float alpha) const {
    // Rastro do dash: fantasmas para trás, mais fracos quanto mais longe.
    if (dashando() && !morto()) {
        col::Vec2 p = posInterpolada(alpha);
        for (int i = 3; i >= 1; --i) {
            col::Vec2 fantasma = p - dashDir_ * (0.16f * static_cast<float>(i));
            sprite().desenhar(cam, Vector3{fantasma.x, 0.0f, fantasma.y},
                              Color{120, 200, 255, static_cast<unsigned char>(90 - i * 22)});
        }
    }
    Character::desenhar(cam, alpha);
    if (morto()) return;
    col::Vec2 p = posInterpolada(alpha);
    Vector3 centro{p.x, 0.05f, p.y};
    if (brilhoParry_ > 0.0f)
        DrawCircle3D(centro, cfg::PARRY_RAIO, Vector3{1, 0, 0}, 90.0f, Color{255, 220, 80, 255});
    else if (janelaParry_ > 0.0f)
        DrawCircle3D(centro, cfg::PARRY_RAIO, Vector3{1, 0, 0}, 90.0f, Color{120, 230, 255, 255});
}

void Jogador::atualizar(float dt) {
    Character::atualizar(dt);  // timers e empurrão
    janelaParry_ = std::max(0.0f, janelaParry_ - dt);
    recargaParry_ = std::max(0.0f, recargaParry_ - dt);
    brilhoParry_ = std::max(0.0f, brilhoParry_ - dt);
    dashTempo_ = std::max(0.0f, dashTempo_ - dt);
    dashRecarga_ = std::max(0.0f, dashRecarga_ - dt);
    if (morto()) return;

    // Andar
    col::Vec2 dir{0.0f, 0.0f};
    if (IsKeyDown(KEY_W)) dir.y -= 1.0f;
    if (IsKeyDown(KEY_S)) dir.y += 1.0f;
    if (IsKeyDown(KEY_A)) dir.x -= 1.0f;
    if (IsKeyDown(KEY_D)) dir.x += 1.0f;
    float len = col::comprimento(dir);
    col::Vec2 dirEntrada = len > 0.0f ? dir / len : col::Vec2{0.0f, 0.0f};

    // Mirar (o sprite vira para onde se ANDA, não para onde se mira)
    col::Vec2 paraMira = mira_ - pos_;

    // Dash: SHIFT dispara um arranque curto. Parado, ele vai na direção da mira.
    if ((IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT)) &&
        dashTempo_ <= 0.0f && dashRecarga_ <= 0.0f) {
        col::Vec2 d = len > 0.0f ? dirEntrada : col::normalizado(paraMira);
        if (col::comprimento(d) > 0.05f) {
            dashDir_ = d;
            dashTempo_ = cfg::DASH_DURACAO;
            dashRecarga_ = cfg::DASH_RECARGA;
        }
    }

    // Durante o dash, só o arranque move (e ele não pode ser reiniciado: a recarga segura).
    if (dashTempo_ > 0.0f) andar(dashDir_ * cfg::DASH_MULT_VEL, dt);
    else if (len > 0.0f) andar(dirEntrada, dt);

    // Defender (parry)
    tentarDefesa(paraMira);

    // Atirar
    recarga_ = std::max(0.0f, recarga_ - dt);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && recarga_ <= 0.0f &&
        col::comprimento(paraMira) > 0.05f) {
        float erro = cena()->sorteio(-1.0f, 1.0f) * cfg::ARMA_ESPALHAMENTO;
        atirar(col::girar(col::normalizado(paraMira), erro), tiro_);
        recarga_ = cfg::ARMA_CADENCIA;
    }
}

}  // namespace jogo
