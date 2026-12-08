#include "game/andar.h"

#include <algorithm>
#include <cmath>

#include "engine/bloco.h"
#include "game/arte_prisao.h"
#include "game/config_jogo.h"
#include "game/inimigo.h"
#include "game/jogador.h"

#ifndef ASSETS_PATH
#define ASSETS_PATH "assets/"
#endif

namespace jogo {

namespace {

eng::Bitmap carregarTexturaChao(unsigned semente) {
    Image imagem = LoadImage(ASSETS_PATH "prisao_chao_quadriculado.png");
    if (!imagem.data) return texturaChaoPrisao(semente);

    ImageFormat(&imagem, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    eng::Bitmap bitmap(imagem.width, imagem.height);
    const Color* pixels = static_cast<const Color*>(imagem.data);
    for (int y = 0; y < imagem.height; ++y)
        for (int x = 0; x < imagem.width; ++x) {
            const Color p = pixels[static_cast<std::size_t>(y) * imagem.width + x];
            bitmap.colocar(x, y, eng::Rgba{p.r, p.g, p.b, p.a});
        }
    UnloadImage(imagem);
    return bitmap;
}

// ------------------------------------------------------------------------ modelos
// Obstáculos de uma sala, em coordenadas locais (0, 0 = centro). Ficam longe das
// faixas de entrada (o meio de cada parede) para nunca bloquear uma porta. Cada sala
// sorteia um modelo e o espelha em X e/ou Z.
struct Obstaculo {
    float x, z, largura, profundidade, altura;
};
struct Modelo {
    int       n;
    Obstaculo obs[5];
};

const Modelo kModelos[] = {
    {0, {}},  // vazia
    {4, {{-6, -4, 2, 2, 3}, {6, -4, 2, 2, 3}, {-6, 4, 2, 2, 3}, {6, 4, 2, 2, 3}}},  // pilares
    {4, {{-5, -3, 4, 1, 1.2f}, {5, -3, 4, 1, 1.2f}, {-5, 3, 4, 1, 1.2f}, {5, 3, 4, 1, 1.2f}}},  // coberturas
    {5, {{0, 0, 3, 3, 3}, {-7.5f, -5, 1.5f, 1.5f, 3}, {7.5f, -5, 1.5f, 1.5f, 3},
         {-7.5f, 5, 1.5f, 1.5f, 3}, {7.5f, 5, 1.5f, 1.5f, 3}}},  // pilar central
    {2, {{-4, 0, 1, 6, 2}, {4, 0, 1, 6, 2}}},  // dois muros
};
constexpr int kNumModelos = static_cast<int>(sizeof(kModelos) / sizeof(kModelos[0]));

// Pontos candidatos para surgir inimigos (locais). Os que caírem em cima de um
// obstáculo são descartados depois de espelhar.
const col::Vec2 kSpawnsLocais[] = {
    {-8, -5}, {8, -5}, {-8, 5}, {8, 5}, {0, -5.5f}, {0, 5.5f},
    {-8, 0},  {8, 0},  {-4, -6}, {4, 6}, {-4, 6},  {4, -6},
};

// Gaveta com as medidas de uma parede: centro, largura (X) e profundidade (Z).
struct Parede {
    col::Vec2 centro;
    float     largura, profundidade;
};

}  // namespace

// ----------------------------------------------------------------------- estáticos
int Andar::quantidadeDeSalas(int numeroDoAndar) {
    return std::min(cfg::SALAS_ANDAR_BASE + std::max(0, numeroDoAndar - 1), cfg::SALAS_ANDAR_MAX);
}

col::Vec2 Andar::centroDaSala(int gx, int gy) {
    return col::Vec2{gx * cfg::PASSO_X, gy * cfg::PASSO_Z};
}

col::Vec2 Andar::pontoDentroDaPorta(const Sala& sala, int lado) {
    return sala.centro + col::Vec2{eng::ladoDx(lado) * (cfg::SALA_LARGURA * 0.5f - cfg::MARGEM_ATIVACAO),
                                   eng::ladoDy(lado) * (cfg::SALA_PROFUNDIDADE * 0.5f - cfg::MARGEM_ATIVACAO)};
}

// ------------------------------------------------------------------------ construção
Jogador* Andar::iniciar(eng::Cena& cena, int numero, unsigned semente) {
    cena_ = &cena;
    numero_ = numero;
    ativa_ = -1;
    concluido_ = false;

    const unsigned mistura = semente * 2654435761u + static_cast<unsigned>(numero) * 40503u;
    rng_.seed(mistura);
    layout_ = eng::gerarAndar(quantidadeDeSalas(numero), mistura);

    // Tema prisão: texturas geradas por código, uma vez por andar e compartilhadas.
    texturaParede_ = eng::criarTexturaDeBitmap(texturaParedePrisao(mistura));
    texturaChao_ = eng::criarTexturaDeBitmap(carregarTexturaChao(mistura + 1));
    texturaPorta_ = eng::criarTexturaDeBitmap(texturaPortaPrisao(mistura + 2));

    salas_.assign(layout_.salas.size(), Sala{});
    for (std::size_t i = 0; i < salas_.size(); ++i) {
        salas_[i].layout = layout_.salas[i];
        salas_[i].centro = centroDaSala(salas_[i].layout.gx, salas_[i].layout.gy);
    }
    salas_[0].estado = Estado::Limpa;  // a sala inicial não tem combate

    // Portas: uma por ligação, criada pelo lado Leste ou Sul e dividida com o vizinho.
    for (std::size_t i = 0; i < salas_.size(); ++i) {
        for (int lado : {eng::Leste, eng::Sul}) {
            if (!salas_[i].layout.conexao[lado]) continue;
            const int j = layout_.vizinho(static_cast<int>(i), lado);
            const bool horizontal = (lado == eng::Leste);  // porta numa parede que corre em Z
            const col::Vec2 pos = salas_[i].centro +
                col::Vec2{horizontal ? (cfg::SALA_LARGURA + cfg::PAREDE_ESPESSURA) * 0.5f : 0.0f,
                          horizontal ? 0.0f : (cfg::SALA_PROFUNDIDADE + cfg::PAREDE_ESPESSURA) * 0.5f};
            eng::Porta* p = cena.criar<eng::Porta>(
                pos, horizontal ? cfg::PAREDE_ESPESSURA : cfg::PORTA_LARGURA,
                horizontal ? cfg::PORTA_LARGURA : cfg::PAREDE_ESPESSURA, cfg::PAREDE_ALTURA,
                WHITE, camada::PAREDE);
            p->definirTextura(&texturaPorta_, 2.0f);
            salas_[i].portas[lado] = p;
            Sala& vizinha = salas_[static_cast<std::size_t>(j)];
            vizinha.portas[eng::ladoOposto(lado)] = p;
            salas_[i].elementosVisuais.push_back(p);
            vizinha.elementosVisuais.push_back(p);
        }
    }

    for (int i = 0; i < static_cast<int>(salas_.size()); ++i) {
        construirParedes(i);
        construirObstaculos(i);
    }
    for (int i = 0; i < static_cast<int>(salas_.size()); ++i) calcularSpawns(i);

    atualizarVisibilidadeSalas();

    jogador_ = cena.criar<Jogador>(salas_[0].centro);
    return jogador_;
}

// Paredes de uma sala. Salas vizinhas dividem a parede: quem constrói é a sala do lado
// Sul/Leste; as do lado Norte/Oeste só constroem quando não há vizinho.
void Andar::construirParedes(int i) {
    const Sala& s = salas_[static_cast<std::size_t>(i)];
    const float meiaL = cfg::SALA_LARGURA * 0.5f, meiaP = cfg::SALA_PROFUNDIDADE * 0.5f;
    const float esp = cfg::PAREDE_ESPESSURA;

    for (int lado = 0; lado < eng::kLados; ++lado) {
        const bool dona = (lado == eng::Sul || lado == eng::Leste);
        if (!dona && layout_.vizinho(i, lado) >= 0) continue;

        const bool corrE = (lado == eng::Norte || lado == eng::Sul);  // parede que corre em X
        // Norte/Sul cobrem a largura + cantos; Leste/Oeste cobrem a profundidade + cantos
        const float comprimento = corrE ? cfg::SALA_LARGURA + esp : cfg::SALA_PROFUNDIDADE + 2.0f * esp;
        const col::Vec2 centro = s.centro + col::Vec2{eng::ladoDx(lado) * (meiaL + esp * 0.5f) * (corrE ? 0.0f : 1.0f),
                                                      eng::ladoDy(lado) * (meiaP + esp * 0.5f) * (corrE ? 1.0f : 0.0f)};

        std::vector<Parede> partes;
        if (s.layout.conexao[lado]) {  // com vão para a porta no meio
            const float seg = (comprimento - cfg::PORTA_LARGURA) * 0.5f;
            const float desloc = cfg::PORTA_LARGURA * 0.5f + seg * 0.5f;
            for (float sinal : {-1.0f, 1.0f}) {
                partes.push_back({centro + (corrE ? col::Vec2{sinal * desloc, 0.0f} : col::Vec2{0.0f, sinal * desloc}),
                                  corrE ? seg : esp, corrE ? esp : seg});
            }
        } else {
            partes.push_back({centro, corrE ? comprimento : esp, corrE ? esp : comprimento});
        }
        for (const Parede& p : partes) {
            eng::Bloco* b = cena_->criar<eng::Bloco>(p.centro, p.largura, p.profundidade,
                                                    cfg::PAREDE_ALTURA, WHITE, camada::PAREDE);
            b->definirTextura(&texturaParede_, 2.0f);
            salas_[static_cast<std::size_t>(i)].elementosVisuais.push_back(b);
            const int vizinha = layout_.vizinho(i, lado);
            if (vizinha >= 0)
                salas_[static_cast<std::size_t>(vizinha)].elementosVisuais.push_back(b);
            if (lado == eng::Sul) salas_[static_cast<std::size_t>(i)].paredesSul.push_back(b);
        }
    }
}

void Andar::construirObstaculos(int i) {
    const Sala& s = salas_[static_cast<std::size_t>(i)];
    if (s.layout.tipo == eng::TipoSala::Inicio) return;  // o início fica livre

    const Modelo& m = kModelos[rng_() % kNumModelos];
    const float sx = (rng_() % 2) ? 1.0f : -1.0f;
    const float sz = (rng_() % 2) ? 1.0f : -1.0f;
    for (int k = 0; k < m.n; ++k) {
        const Obstaculo& o = m.obs[k];
        eng::Bloco* b = cena_->criar<eng::Bloco>(s.centro + col::Vec2{o.x * sx, o.z * sz},
                                                 o.largura, o.profundidade, o.altura,
                                                 Color{170, 180, 170, 255}, camada::PAREDE);
        b->definirTextura(&texturaParede_, 1.5f);  // pedra mais graúda nos obstáculos
        salas_[static_cast<std::size_t>(i)].elementosVisuais.push_back(b);
    }
}

void Andar::calcularSpawns(int i) {
    Sala& s = salas_[static_cast<std::size_t>(i)];
    const float meiaL = cfg::SALA_LARGURA * 0.5f, meiaP = cfg::SALA_PROFUNDIDADE * 0.5f;
    for (const col::Vec2& local : kSpawnsLocais) {
        for (float sx : {1.0f, -1.0f}) {
            for (float sz : {1.0f, -1.0f}) {
                if ((sx < 0 && local.x == 0.0f) || (sz < 0 && local.y == 0.0f)) continue;  // sem duplicar
                const col::Vec2 p = s.centro + col::Vec2{local.x * sx, local.y * sz};
                if (std::fabs(p.x - s.centro.x) > meiaL - 2.0f || std::fabs(p.y - s.centro.y) > meiaP - 2.0f) continue;
                if (std::find_if(s.spawns.begin(), s.spawns.end(), [&](const col::Vec2& q) {
                        return col::comprimento(q - p) < 0.01f;
                    }) != s.spawns.end())
                    continue;
                std::vector<col::Id> achados;
                cena_->colisao().consultarCirculo(p, 1.1f, camada::PAREDE, achados);
                if (achados.empty()) s.spawns.push_back(p);
            }
        }
    }
}

// --------------------------------------------------------------------- consultas
int Andar::salaEm(col::Vec2 pos, float margem) const {
    const int gx = static_cast<int>(std::floor(pos.x / cfg::PASSO_X + 0.5f));
    const int gy = static_cast<int>(std::floor(pos.y / cfg::PASSO_Z + 0.5f));
    const int i = layout_.indiceEm(gx, gy);
    if (i < 0) return -1;
    const col::Vec2 local = pos - salas_[static_cast<std::size_t>(i)].centro;
    if (std::fabs(local.x) > cfg::SALA_LARGURA * 0.5f - margem) return -1;
    if (std::fabs(local.y) > cfg::SALA_PROFUNDIDADE * 0.5f - margem) return -1;
    return i;
}

int Andar::salaDoJogador() const {
    return jogador_ ? salaEm(jogador_->pos(), -cfg::PAREDE_ESPESSURA) : -1;
}

int Andar::totalSalas() const { return static_cast<int>(salas_.size()) - 1; }

int Andar::salasLimpas() const {
    int n = 0;
    for (std::size_t i = 1; i < salas_.size(); ++i)
        if (salas_[i].estado == Estado::Limpa) ++n;
    return n;
}

int Andar::inimigosRestantes() const { return cena_ ? cena_->contar<Inimigo>() : 0; }

// ------------------------------------------------------------------------ combate
void Andar::atualizar() {
    if (!cena_ || !jogador_) return;
    atualizarTransparenciaParedes();
    if (jogador_->morto()) return;

    if (ativa_ >= 0) {
        if (inimigosRestantes() == 0) limpar(ativa_);
        return;
    }
    const int i = salaEm(jogador_->pos(), cfg::MARGEM_ATIVACAO);
    if (i >= 0 && salas_[static_cast<std::size_t>(i)].estado == Estado::Pendente) ativar(i);
}

void Andar::atualizarVisibilidadeSalas() {
    // As paredes de divisa e as portas pertencem aos dois lados; primeiro ocultamos
    // tudo e depois revelamos os elementos ligados a pelo menos uma sala aberta.
    for (Sala& s : salas_)
        for (eng::Entidade* e : s.elementosVisuais)
            if (e) e->definirVisivel(false);
    for (Sala& s : salas_) {
        if (s.estado == Estado::Pendente) continue;
        for (eng::Entidade* e : s.elementosVisuais)
            if (e) e->definirVisivel(true);
    }

    // Uma folha aberta continua opaca se o cômodo do outro lado ainda não foi visitado.
    for (int i = 0; i < static_cast<int>(salas_.size()); ++i) {
        for (int lado = 0; lado < eng::kLados; ++lado) {
            eng::Porta* porta = salas_[static_cast<std::size_t>(i)].portas[lado];
            const int j = layout_.vizinho(i, lado);
            if (!porta || j < 0 || i > j) continue;
            const bool ladoAConhecido = salas_[static_cast<std::size_t>(i)].estado != Estado::Pendente;
            const bool ladoBConhecido = salas_[static_cast<std::size_t>(j)].estado != Estado::Pendente;
            porta->definirVisivel(ladoAConhecido || ladoBConhecido);
            porta->definirOcultarOutroLado(ladoAConhecido != ladoBConhecido);
        }
    }
}

void Andar::atualizarTransparenciaParedes() {
    for (Sala& s : salas_)
        for (eng::Bloco* parede : s.paredesSul)
            parede->definirOpacidade(255);

    if (!jogador_ || ativa_ < 0) return;
    const Sala& sala = salas_[static_cast<std::size_t>(ativa_)];
    const col::Vec2 jogador = jogador_->pos();
    const float cameraX = jogador.x;
    const float cameraZ = jogador.y + 10.0f;  // recuo padrão da Camera3DInclinada

    cena_->paraCada<Inimigo>([&](Inimigo& inimigo) {
        const col::Vec2 alvo = inimigo.pos();
        for (eng::Bloco* parede : sala.paredesSul) {
            const float paredeZ = parede->pos().y;
            const float denominador = alvo.y - cameraZ;
            if (std::fabs(denominador) < 1e-4f) continue;
            const float t = (paredeZ - cameraZ) / denominador;
            if (t <= 0.0f || t >= 1.0f) continue;  // parede entre câmera e inimigo
            const float xNaParede = cameraX + (alvo.x - cameraX) * t;
            if (std::fabs(xNaParede - parede->pos().x) <= parede->largura() * 0.5f)
                parede->definirOpacidade(90);
        }
    });
}

void Andar::ativar(int i) {
    Sala& s = salas_[static_cast<std::size_t>(i)];
    s.estado = Estado::Ativa;
    ativa_ = i;
    for (eng::Porta* p : s.portas)
        if (p) p->fechar();
    atualizarVisibilidadeSalas();

    const bool final = (s.layout.tipo == eng::TipoSala::Final);
    const float escala = 1.0f + cfg::VIDA_INIMIGO_POR_ANDAR * static_cast<float>(numero_ - 1);

    // Quem surge: na sala final, o chefe e alguns capangas; nas outras, uma leva que
    // cresce com o andar e com a distância até o início (a cada leva grande, um brutamontes).
    std::vector<ConfigInimigo> elenco;
    if (final) {
        elenco.push_back(chefe());
        const int capangas = std::min(2 + (numero_ - 1) / 2, 4);
        for (int k = 0; k < capangas; ++k) elenco.push_back(bandido());
    } else {
        const int n = std::min(2 + (numero_ - 1) + s.layout.distancia / 2, cfg::MAX_INIMIGOS_SALA);
        for (int k = 0; k < n; ++k) elenco.push_back(bandido());
        if (s.layout.distancia >= 3 && cena_->aleatorio()() % 100 < 35) elenco[0] = brutamontes();
    }

    // Pontos de surgimento em ordem aleatória, os longe do jogador primeiro.
    std::vector<col::Vec2> pontos = s.spawns;
    std::shuffle(pontos.begin(), pontos.end(), cena_->aleatorio());
    const col::Vec2 jogador = jogador_->pos();
    std::stable_partition(pontos.begin(), pontos.end(), [&](const col::Vec2& p) {
        return col::comprimento(p - jogador) >= cfg::DISTANCIA_MIN_SPAWN;
    });

    for (std::size_t k = 0; k < elenco.size() && k < pontos.size(); ++k) {
        elenco[k].vida *= escala;
        cena_->criar<Inimigo>(pontos[k], elenco[k]);
    }
}

void Andar::limpar(int i) {
    Sala& s = salas_[static_cast<std::size_t>(i)];
    s.estado = Estado::Limpa;
    ativa_ = -1;
    for (eng::Porta* p : s.portas)
        if (p) p->abrir();
    jogador_->curar(cfg::CURA_POR_SALA);
    if (s.layout.tipo == eng::TipoSala::Final) concluido_ = true;
}

// ------------------------------------------------------------------------ desenho
void Andar::desenharChao() const {
    for (const Sala& s : salas_) {
        // Salas pendentes, junto com paredes e portas, ainda não existem visualmente.
        if (s.estado == Estado::Pendente) continue;
        Color cor = WHITE;
        if (s.layout.tipo == eng::TipoSala::Inicio) cor = Color{200, 215, 240, 255};
        if (s.layout.tipo == eng::TipoSala::Final) cor = Color{240, 200, 200, 255};
        if (texturaChao_.valida()) {
            // Caixa fininha com o topo em y = 0, texturizada como o resto do chão.
            eng::desenharCaixaTexturizada(texturaChao_,
                                         Vector3{s.centro.x, -0.05f, s.centro.y},
                                         Vector3{cfg::SALA_LARGURA, 0.1f, cfg::SALA_PROFUNDIDADE},
                                         2.0f, cor);
        } else {
            DrawPlane(Vector3{s.centro.x, 0.0f, s.centro.y},
                      Vector2{cfg::SALA_LARGURA, cfg::SALA_PROFUNDIDADE}, cor);
        }
    }
}

void Andar::encerrar() {
    texturaParede_ = eng::Textura();
    texturaChao_ = eng::Textura();
    texturaPorta_ = eng::Textura();
}

bool Andar::revelada(int i) const {
    return salas_[static_cast<std::size_t>(i)].estado != Estado::Pendente;
}

void Andar::desenharMinimapa(int direita, int topo) const {
    if (salas_.empty()) return;
    const int cw = 16, ch = 11, folga = 5;
    const int sx = cw + folga, sy = ch + folga;

    int minX = 0, maxX = 0, minY = 0, maxY = 0;
    for (const Sala& s : salas_) {
        minX = std::min(minX, s.layout.gx);
        maxX = std::max(maxX, s.layout.gx);
        minY = std::min(minY, s.layout.gy);
        maxY = std::max(maxY, s.layout.gy);
    }
    const int largura = (maxX - minX + 1) * sx - folga;
    const int altura = (maxY - minY + 1) * sy - folga;
    const int x0 = direita - largura;
    const int y0 = topo;
    DrawRectangle(x0 - 8, y0 - 8, largura + 16, altura + 16, Color{0, 0, 0, 150});

    const int atual = salaDoJogador();
    for (std::size_t i = 0; i < salas_.size(); ++i) {
        if (!revelada(static_cast<int>(i))) continue;
        const Sala& s = salas_[i];
        const int px = x0 + (s.layout.gx - minX) * sx;
        const int py = y0 + (s.layout.gy - minY) * sy;

        // corredores até as vizinhas reveladas
        const Color liga{150, 150, 160, 255};
        for (int lado : {eng::Leste, eng::Sul}) {
            if (!s.layout.conexao[lado]) continue;
            const int j = layout_.vizinho(static_cast<int>(i), lado);
            if (j < 0 || !revelada(j)) continue;
            if (lado == eng::Leste) DrawRectangle(px + cw, py + ch / 2 - 1, folga, 2, liga);
            else DrawRectangle(px + cw / 2 - 1, py + ch, 2, folga, liga);
        }

        Color cor{70, 70, 84, 255};  // ainda não visitada
        if (s.layout.tipo == eng::TipoSala::Final) cor = Color{140, 50, 50, 255};
        if (s.estado == Estado::Ativa) cor = Color{230, 90, 50, 255};
        if (s.estado == Estado::Limpa) cor = Color{90, 160, 110, 255};
        if (s.layout.tipo == eng::TipoSala::Inicio) cor = Color{90, 140, 210, 255};

        if (static_cast<int>(i) == atual) DrawRectangle(px - 2, py - 2, cw + 4, ch + 4, WHITE);
        DrawRectangle(px, py, cw, ch, cor);
    }
}

}  // namespace jogo
