#include "game/inimigo.h"
#include "engine/cena.h"
#include "game/arte_personagem.h"
#include "game/config_jogo.h"
#include "game/jogador.h"

#include <algorithm>

namespace jogo {

ConfigInimigo bandido() {
    ConfigInimigo c;
    c.estilo = estiloBandido();
    return c;
}

ConfigInimigo brutamontes() {
    ConfigInimigo c;
    c.estilo = estiloBrutamontes();
    c.vida = 8.0f;
    c.velocidade = 2.0f;
    c.raio = 0.6f;
    c.tamanhoSprite = 2.2f;
    c.cor = Color{150, 40, 160, 255};
    c.cadenciaTiro = 2.2f;
    c.danoTiro = 2.0f;
    c.velocidadeTiro = 8.0f;
    c.espalhamento = 0.05f;
    c.distanciaMinima = 3.0f;
    c.distanciaIdeal = 5.0f;
    return c;
}

ConfigInimigo chefe() {
    ConfigInimigo c;
    c.estilo = estiloChefe();
    c.vida = 30.0f;
    c.velocidade = 2.6f;
    c.raio = 0.9f;
    c.tamanhoSprite = 3.2f;
    c.cor = Color{200, 30, 30, 255};
    c.cadenciaTiro = 0.9f;
    c.danoTiro = 1.0f;
    c.velocidadeTiro = 11.0f;
    c.espalhamento = 0.12f;
    c.alcanceTiro = 18.0f;
    c.distanciaMinima = 4.0f;
    c.distanciaIdeal = 6.0f;
    return c;
}

eng::Character::Config Inimigo::criarConfig(const ConfigInimigo& c) {
    Config cfgChar;
    cfgChar.vida = c.vida;
    cfgChar.raio = c.raio;
    cfgChar.velocidade = c.velocidade;
    cfgChar.tamanhoSprite = c.tamanhoSprite;
    cfgChar.corSprite = c.cor;
    cfgChar.atlas = gerarAtlasPersonagem(c.estilo);
    cfgChar.camada = camada::INIMIGO;
    // esbarra em paredes, no jogador e nos outros inimigos (então não se sobrepõem)
    cfgChar.mascara = camada::PAREDE | camada::JOGADOR | camada::INIMIGO;
    return cfgChar;
}

Inimigo::Inimigo(col::Vec2 pos, const ConfigInimigo& cfg)
    : Character(criarConfig(cfg), pos), ia_(cfg), recarga_(cfg.cadenciaTiro * 0.6f) {
    tiro_.dano = ia_.danoTiro;
    tiro_.velocidade = ia_.velocidadeTiro;
    tiro_.alcance = 40.0f;
    tiro_.raio = 0.14f;
    tiro_.cor = Color{255, 120, 40, 255};
    tiro_.mascaraImpacto = camada::PAREDE | camada::JOGADOR;
}

bool Inimigo::temLinhaDeVisao(col::Vec2 alvo) const {
    col::Vec2 d = alvo - pos_;
    float dist = col::comprimento(d);
    if (dist < 1e-4f) return true;
    return !cena()->colisao().raycast(pos_, d, dist, camada::PAREDE).acertou;
}

void Inimigo::atualizar(float dt) {
    Character::atualizar(dt);  // timers e empurrão
    if (morto()) return;

    const Jogador* alvo = cena()->primeiro<Jogador>();
    if (!alvo || alvo->morto()) return;  // jogador caído: fica parado

    col::Vec2 paraAlvo = alvo->pos() - pos_;
    float dist = col::comprimento(paraAlvo);
    col::Vec2 dir = col::normalizado(paraAlvo);

    bool enxerga = temLinhaDeVisao(alvo->pos());

    // inverte o sentido de circulação de tempos em tempos
    trocaLado_ -= dt;
    if (trocaLado_ <= 0.0f) {
        lado_ = -lado_;
        trocaLado_ = cena()->sorteio(1.5f, 3.0f);
    }

    // Movimento
    col::Vec2 mov{0.0f, 0.0f};
    if (!enxerga) {
        // atrás de um obstáculo: vai na direção do alvo, desviando para um lado
        mov = col::normalizado(dir + col::perpendicular(dir) * (0.6f * lado_));
    } else if (dist > ia_.distanciaIdeal) {
        mov = dir;
    } else if (dist < ia_.distanciaMinima) {
        mov = -dir;
    } else {
        mov = col::perpendicular(dir) * (0.6f * lado_);  // circula em volta do alvo
    }
    andar(mov, dt);

    // Tiro
    recarga_ = std::max(0.0f, recarga_ - dt);
    if (enxerga && dist <= ia_.alcanceTiro && recarga_ <= 0.0f) {
        float erro = cena()->sorteio(-1.0f, 1.0f) * ia_.espalhamento;
        atirar(col::girar(dir, erro), tiro_);
        recarga_ = ia_.cadenciaTiro * cena()->sorteio(0.8f, 1.2f);
    }
}

}  // namespace jogo
