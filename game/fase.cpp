#include "game/fase.h"
#include "engine/bloco.h"
#include "game/config_jogo.h"
#include "game/inimigo.h"
#include "game/jogador.h"

#include <algorithm>

namespace jogo {

namespace {

struct BlocoDeCenario {
    float x, z, largura, profundidade, altura;
    Color cor;
};

const Color PAREDE_PERIMETRO{70, 74, 84, 255};

const BlocoDeCenario kBlocos[] = {
    // paredes do perímetro (o chão vai de -20 a 20)
    {0.0f, -21.0f, 44.0f, 2.0f, 2.5f, PAREDE_PERIMETRO},
    {0.0f,  21.0f, 44.0f, 2.0f, 2.5f, PAREDE_PERIMETRO},
    {-21.0f, 0.0f, 2.0f, 40.0f, 2.5f, PAREDE_PERIMETRO},
    { 21.0f, 0.0f, 2.0f, 40.0f, 2.5f, PAREDE_PERIMETRO},
    // pilares
    {-8.0f, -8.0f, 2.5f, 2.5f, 3.0f, GRAY},
    { 8.0f, -8.0f, 2.5f, 2.5f, 3.0f, GRAY},
    {-8.0f,  8.0f, 2.5f, 2.5f, 3.0f, GRAY},
    { 8.0f,  8.0f, 2.5f, 2.5f, 3.0f, GRAY},
    // cobertura baixa no centro
    { 0.0f, -6.0f, 6.0f, 1.0f, 1.2f, DARKGRAY},
    { 0.0f,  6.0f, 6.0f, 1.0f, 1.2f, DARKGRAY},
};

}  // namespace

const std::vector<col::Vec2>& Fase::pontosDeSpawn() {
    static const std::vector<col::Vec2> pontos = {
        {-16, -16}, {16, -16}, {-16, 16}, {16, 16}, {0, -17},  {0, 17},
        {-17, 0},   {17, 0},   {-14, -10}, {14, 10}, {-14, 10}, {14, -10},
    };
    return pontos;
}

Jogador* Fase::iniciar(eng::Cena& cena) {
    cena_ = &cena;
    onda_ = 0;
    espera_ = 1.0f;
    recompensaPendente_ = false;

    for (const BlocoDeCenario& b : kBlocos) {
        cena.criar<eng::Bloco>(col::Vec2{b.x, b.z}, b.largura, b.profundidade, b.altura, b.cor,
                               camada::PAREDE);
    }
    jogador_ = cena.criar<Jogador>(col::Vec2{0.0f, 0.0f});
    return jogador_;
}

int Fase::inimigosRestantes() const { return cena_ ? cena_->contar<Inimigo>() : 0; }

void Fase::atualizar(float dt) {
    if (!cena_ || !jogador_ || jogador_->morto()) return;
    if (inimigosRestantes() > 0) return;

    if (recompensaPendente_) {  // acabou de limpar a onda: recompensa com um pouco de vida
        jogador_->curar(cfg::CURA_POR_ONDA);
        recompensaPendente_ = false;
    }
    espera_ -= dt;
    if (espera_ > 0.0f) return;
    lancarOnda();
}

void Fase::lancarOnda() {
    ++onda_;
    espera_ = cfg::TEMPO_ENTRE_ONDAS;
    recompensaPendente_ = true;

    const int quantidade = std::min(2 + onda_, cfg::MAX_INIMIGOS);

    // pontos de spawn longe do jogador, em ordem aleatória
    std::vector<col::Vec2> pontos;
    for (const col::Vec2& p : pontosDeSpawn())
        if (col::comprimento(p - jogador_->pos()) >= 9.0f) pontos.push_back(p);
    std::shuffle(pontos.begin(), pontos.end(), cena_->aleatorio());

    for (int i = 0; i < quantidade && i < static_cast<int>(pontos.size()); ++i) {
        // a cada 3 ondas, o primeiro inimigo é um brutamontes
        bool bruto = (onda_ % 3 == 0 && i == 0);
        cena_->criar<Inimigo>(pontos[i], bruto ? brutamontes() : bandido());
    }
}

void Fase::desenharChao() const {
    DrawGrid(static_cast<int>(cfg::TAMANHO_CHAO), 1.0f);
    DrawPlane(Vector3{0.0f, 0.0f, 0.0f}, Vector2{cfg::TAMANHO_CHAO, cfg::TAMANHO_CHAO},
              Color{40, 44, 52, 255});
}

}  // namespace jogo
