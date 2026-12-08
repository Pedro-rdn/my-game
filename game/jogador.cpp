#include "game/jogador.h"
#include "engine/cena.h"
#include "engine/projetil.h"
#include "game/arte_personagem.h"
#include "game/config_jogo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#ifndef ASSETS_PATH
#define ASSETS_PATH "assets/"
#endif

namespace jogo {

namespace {

eng::Bitmap carregarAtlasHeroina() {
    Image imagem = LoadImage(ASSETS_PATH "heroina_atlas.png");
    if (!imagem.data || imagem.width != 512 || imagem.height != 512) {
        if (imagem.data) UnloadImage(imagem);
        return gerarAtlasHeroina();
    }

    ImageFormat(&imagem, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    eng::Bitmap atlas(imagem.width, imagem.height);
    const Color* pixels = static_cast<const Color*>(imagem.data);
    for (int y = 0; y < imagem.height; ++y)
        for (int x = 0; x < imagem.width; ++x) {
            const Color p = pixels[static_cast<std::size_t>(y) * imagem.width + x];
            atlas.colocar(x, y, eng::Rgba{p.r, p.g, p.b, p.a});
        }
    UnloadImage(imagem);
    return atlas;
}

// A pistola vive numa camada própria no plano do jogo. O eixo acompanha o mouse
// continuamente; por isso não fica preso às oito poses do atlas da personagem.
void desenharPistola(Vector3 centro, col::Vec2 direcao, bool disparou) {
    direcao = col::normalizado(direcao);
    if (col::comprimento(direcao) < 0.05f) return;
    const col::Vec2 lateral{-direcao.y, direcao.x};
    auto ponto = [&](float frente, float lado, float altura) {
        return Vector3{centro.x + direcao.x * frente + lateral.x * lado,
                       altura,
                       centro.z + direcao.y * frente + lateral.y * lado};
    };
    auto caixa = [&](float inicio, float fim, float meiaLargura, float altura, Color cor) {
        // Faixas estreitas preenchem a silhueta sem depender da orientação do mundo.
        constexpr int faixas = 8;
        for (int i = 0; i <= faixas; ++i) {
            const float lado = -meiaLargura + 2.0f * meiaLargura * i / faixas;
            DrawLine3D(ponto(inicio, lado, altura), ponto(fim, lado, altura), cor);
        }
        const Color contorno{12, 19, 30, 255};
        DrawLine3D(ponto(inicio, -meiaLargura, altura), ponto(inicio, meiaLargura, altura), contorno);
        DrawLine3D(ponto(fim, -meiaLargura, altura), ponto(fim, meiaLargura, altura), contorno);
        DrawLine3D(ponto(inicio, -meiaLargura, altura), ponto(fim, -meiaLargura, altura), contorno);
        DrawLine3D(ponto(inicio, meiaLargura, altura), ponto(fim, meiaLargura, altura), contorno);
    };
    // Cano, ferrolho e empunhadura formam uma pistola separada do sprite.
    caixa(0.16f, 0.66f, 0.045f, centro.y, Color{177, 204, 214, 255});
    caixa(-0.12f, 0.34f, 0.105f, centro.y + 0.025f, Color{37, 46, 62, 255});
    caixa(-0.24f, -0.04f, 0.065f, centro.y + 0.035f, Color{25, 33, 48, 255});
    caixa(0.25f, 0.31f, 0.055f, centro.y + 0.045f, Color{46, 224, 205, 255});
    if (disparou) {
        const Vector3 ponta = ponto(0.72f, 0.0f, centro.y + 0.02f);
        DrawSphere(ponta, 0.12f, Color{255, 196, 75, 230});
        DrawSphere(ponta, 0.065f, Color{255, 245, 190, 255});
    }
}

}  // namespace

eng::Character::Config Jogador::criarConfig() {
    Config c;
    c.vida = cfg::JOGADOR_VIDA;
    c.raio = cfg::JOGADOR_RAIO;
    c.velocidade = cfg::JOGADOR_VELOCIDADE;
    c.tempoInvulneravel = cfg::JOGADOR_INVULNERAVEL;
    c.corSprite = SKYBLUE;
    c.atlas = carregarAtlasHeroina();
    c.atlasOitoDirecoes = true;
    c.atlasQuadrosPorDirecao = 8;  // parado, passos, impacto, katana e tiro
    c.atlasQuadroAtaque = 4;
    c.atlasQuadroTiro = 6;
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

float Jogador::prontidaKatana() const {
    return 1.0f - std::min(1.0f, golpeRecarga_ / cfg::CATANA_CADENCIA);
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
        if (col::comprimento(p.pos() - centro) > cfg::CATANA_REFLETIR_RAIO) return;
        // devolve para onde o mouse aponta; sem mira, volta por onde veio
        col::Vec2 d = col::comprimento(paraMira) > 0.05f ? paraMira : -p.direcao();
        if (p.refletir(d, camada::PAREDE | camada::INIMIGO,
                       cfg::CATANA_REFLETIR_MULT_DANO,
                       cfg::CATANA_REFLETIR_MULT_VEL, Color{120, 230, 255, 255}))
            ++n;
    });
    return n;
}

// Golpe em arco: consulta os inimigos num círculo e filtra os que estão no ângulo.
int Jogador::golpear(col::Vec2 direcao) {
    golpeDir_ = direcao;
    golpeVisual_ = cfg::CATANA_VISUAL;
    animarAtaque(cfg::CATANA_ANIMACAO);

    int acertos = 0;
    std::vector<col::Id> ids;
    cena()->colisao().consultarCirculo(pos_, cfg::CATANA_ALCANCE, camada::INIMIGO, ids);
    const float cossenoDoArco = std::cos(cfg::CATANA_ARCO * 0.5f);
    for (col::Id id : ids) {
        const col::Corpo* corpo = cena()->colisao().obter(id);
        if (!corpo || !corpo->usuario) continue;
        const col::Vec2 para = corpo->pos - pos_;
        const float dist = col::comprimento(para);
        if (dist > 1e-4f) {
            if (col::dot(para / dist, direcao) < cossenoDoArco) continue;  // fora do arco
            // não corta através da parede
            if (cena()->colisao().raycast(pos_, para, dist, camada::PAREDE).acertou) continue;
        }
        static_cast<eng::Entidade*>(corpo->usuario)->receberDano(cfg::CATANA_DANO,
                                                                col::normalizado(para));
        ++acertos;
    }
    // A katana reflete tiros proximos: o tiro voltado machuca quem atirou.
    const int tirosRefletidos = refletirTirosProximos(direcao);
    refletidos_ += tirosRefletidos;
    if (acertos > 0 || tirosRefletidos > 0) {
        estaminaKatana_ = std::min(1.0f, estaminaKatana_ + cfg::CATANA_REGEN_ACERTO);
        impulsoEstaminaKatana_ = cfg::CATANA_TEMPO_REGEN_RAPIDA;
    }
    return acertos;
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
    desenharPistola(Vector3{p.x, 0.86f, p.y}, mira_ - pos_, recargaTiro_ > cfg::ARMA_CADENCIA - 0.16f);

    // Corte da catana: um arco que se abre e some.
    if (golpeVisual_ > 0.0f) {
        const float t = 1.0f - golpeVisual_ / cfg::CATANA_VISUAL;  // 0 -> 1
        const float base = std::atan2(golpeDir_.y, golpeDir_.x);
        const float meia = cfg::CATANA_ARCO * 0.5f;
        const float raio = 0.7f + (cfg::CATANA_ALCANCE - 0.7f) * t;
        const unsigned char alfa = static_cast<unsigned char>(255.0f * (1.0f - t));
        const Color cor{198, 247, 255, alfa};
        const Color brilho{70, 204, 255, static_cast<unsigned char>(alfa * 0.62f)};
        const int segmentos = 18;
        col::Vec2 anterior{}, anteriorRastro{};
        for (int i = 0; i <= segmentos; ++i) {
            const float a = base - meia + 2.0f * meia * (static_cast<float>(i) / segmentos);
            const col::Vec2 ponto = p + col::Vec2{std::cos(a), std::sin(a)} * raio;
            const col::Vec2 rastro = p + col::Vec2{std::cos(a), std::sin(a)} * (raio * 0.78f);
            if (i > 0) {
                DrawLine3D(Vector3{anterior.x, 0.6f, anterior.y},
                           Vector3{ponto.x, 0.6f, ponto.y}, cor);
                DrawLine3D(Vector3{anteriorRastro.x, 0.57f, anteriorRastro.y},
                           Vector3{rastro.x, 0.57f, rastro.y}, brilho);
            }
            if (i % 3 == 0)
                DrawSphere(Vector3{ponto.x, 0.62f, ponto.y}, 0.035f + 0.025f * (1.0f - t),
                           Color{175, 245, 255, alfa});
            anterior = ponto;
            anteriorRastro = rastro;
        }
    }
}

void Jogador::atualizar(float dt) {
    Character::atualizar(dt);  // timers e empurrão
    dashTempo_ = std::max(0.0f, dashTempo_ - dt);
    dashRecarga_ = std::max(0.0f, dashRecarga_ - dt);
    golpeRecarga_ = std::max(0.0f, golpeRecarga_ - dt);
    impulsoEstaminaKatana_ = std::max(0.0f, impulsoEstaminaKatana_ - dt);
    const float regenKatana = impulsoEstaminaKatana_ > 0.0f
        ? cfg::CATANA_REGEN_RAPIDA : cfg::CATANA_REGEN_ESTAMINA;
    estaminaKatana_ = std::min(1.0f, estaminaKatana_ + regenKatana * dt);
    golpeVisual_ = std::max(0.0f, golpeVisual_ - dt);
    recargaTiro_ = std::max(0.0f, recargaTiro_ - dt);
    if (morto()) return;

    // Andar
    col::Vec2 dir{0.0f, 0.0f};
    if (IsKeyDown(KEY_W)) dir.y -= 1.0f;
    if (IsKeyDown(KEY_S)) dir.y += 1.0f;
    if (IsKeyDown(KEY_A)) dir.x -= 1.0f;
    if (IsKeyDown(KEY_D)) dir.x += 1.0f;
    float len = col::comprimento(dir);
    col::Vec2 dirEntrada = len > 0.0f ? dir / len : col::Vec2{0.0f, 0.0f};

    // A arma mira em 360 graus; o corpo escolhe a pose de oito direções mais próxima.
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

    paraMira = mira_ - pos_;
    olharPara(paraMira);
    if (col::comprimento(paraMira) > 0.05f) {
        const int estado = sprite_.frame % cfg_.atlasQuadrosPorDirecao;
        sprite_.frame = animador_.frameOitoDirecoes() * cfg_.atlasQuadrosPorDirecao + estado;
        sprite_.espelhar = false;
    }

    // Catana: golpe em arco na direção da mira (segurar repete no ritmo da cadência)
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && golpeRecarga_ <= 0.0f &&
        estaminaKatana_ >= cfg::CATANA_CUSTO_ESTAMINA &&
        col::comprimento(paraMira) > 0.05f) {
        golpear(col::normalizado(paraMira));
        estaminaKatana_ = std::max(0.0f, estaminaKatana_ - cfg::CATANA_CUSTO_ESTAMINA);
        golpeRecarga_ = cfg::CATANA_CADENCIA;
    }

    // Arma: tiro reto na direção da mira (segurar repete no ritmo da cadência)
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && recargaTiro_ <= 0.0f &&
        col::comprimento(paraMira) > 0.05f) {
        const float erro = cena()->sorteio(-1.0f, 1.0f) * cfg::ARMA_ESPALHAMENTO;
        atirar(col::girar(col::normalizado(paraMira), erro), tiro_);
        animarTiro(0.16f);
        recargaTiro_ = cfg::ARMA_CADENCIA;
    }
}

}  // namespace jogo
