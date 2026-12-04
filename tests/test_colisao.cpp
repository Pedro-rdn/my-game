// Testes do sistema de colisão. Não precisa do raylib.
// Compilar à mão:  g++ -std=c++17 -O2 -I. tests/test_colisao.cpp engine/colisao.cpp -o teste_colisao
#include "engine/colisao.h"

#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using namespace col;

// Camadas só para os testes (o framework não define camadas de jogo)
namespace cam {
constexpr Mascara NENHUMA      = 0;
constexpr Mascara PAREDE       = 1u << 0;
constexpr Mascara JOGADOR      = 1u << 1;
constexpr Mascara INIMIGO      = 1u << 2;
constexpr Mascara TIRO_JOGADOR = 1u << 3;
constexpr Mascara GATILHO      = 1u << 5;
constexpr Mascara ITEM         = 1u << 6;
constexpr Mascara TODAS        = 0xFFFFFFFFu;
}  // namespace cam

static int g_total = 0;
static int g_falhas = 0;

#define VERIFICAR(cond)                                                      \
    do {                                                                     \
        ++g_total;                                                           \
        if (!(cond)) {                                                       \
            ++g_falhas;                                                      \
            std::printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                    \
    } while (0)

static bool perto(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) <= eps; }

static Corpo parede(Forma f, Vec2 pos) {
    Corpo c;
    c.forma = f;
    c.pos = pos;
    c.camada = cam::PAREDE;
    c.mascara = cam::NENHUMA;
    return c;
}

static Corpo jogador(float raio, Vec2 pos) {
    Corpo c;
    c.forma = Forma::circulo(raio);
    c.pos = pos;
    c.camada = cam::JOGADOR;
    c.mascara = cam::PAREDE;
    return c;
}

// ------------------------------------------------------------------------ formas
static void teste_formas() {
    std::printf("formas\n");
    Contato k;
    const Forma caixa = Forma::caixa(2, 2);  // meias-medidas 1
    const Forma circ = Forma::circulo(0.5f);

    // círculo encostando na lateral
    VERIFICAR(testarContato(circ, {1.3f, 0}, caixa, {0, 0}, k));
    VERIFICAR(perto(k.normal.x, 1) && perto(k.normal.y, 0) && perto(k.profundidade, 0.2f));

    // a ordem inversa inverte a normal (sempre aponta de B para A)
    VERIFICAR(testarContato(caixa, {0, 0}, circ, {1.3f, 0}, k));
    VERIFICAR(perto(k.normal.x, -1) && perto(k.profundidade, 0.2f));

    // canto: normal diagonal
    VERIFICAR(testarContato(circ, {1.3f, 1.3f}, caixa, {0, 0}, k));
    VERIFICAR(perto(k.normal.x, 0.7071f) && perto(k.normal.y, 0.7071f));
    VERIFICAR(perto(k.profundidade, 0.5f - std::sqrt(0.18f)));

    // sem contato (e encostar sem penetrar não conta)
    VERIFICAR(!testarContato(circ, {1.6f, 0}, caixa, {0, 0}, k));
    VERIFICAR(!testarContato(circ, {1.5f, 0}, caixa, {0, 0}, k));
    VERIFICAR(!testarContato(circ, {1.5f, 1.5f}, caixa, {0, 0}, k));

    // centro dentro da caixa: sai pelo lado mais curto
    VERIFICAR(testarContato(circ, {0.8f, 0.1f}, caixa, {0, 0}, k));
    VERIFICAR(perto(k.normal.x, 1) && perto(k.normal.y, 0) && perto(k.profundidade, 0.7f));
    VERIFICAR(testarContato(circ, {0.0f, -0.9f}, caixa, {0, 0}, k));
    VERIFICAR(perto(k.normal.y, -1) && perto(k.profundidade, 0.6f));

    // círculo x círculo
    VERIFICAR(testarContato(circ, {0.8f, 0}, circ, {0, 0}, k));
    VERIFICAR(perto(k.normal.x, 1) && perto(k.profundidade, 0.2f));
    VERIFICAR(!testarContato(circ, {1.0f, 0}, circ, {0, 0}, k));
    VERIFICAR(testarContato(circ, {0, 0}, circ, {0, 0}, k));  // mesma posição: não dá NaN
    VERIFICAR(perto(k.profundidade, 1.0f) && std::fabs(k.normal.x) == 1.0f);

    // caixa x caixa
    VERIFICAR(testarContato(caixa, {1.5f, 0.2f}, caixa, {0, 0}, k));
    VERIFICAR(perto(k.normal.x, 1) && perto(k.profundidade, 0.5f));
    VERIFICAR(!testarContato(caixa, {2.0f, 0}, caixa, {0, 0}, k));
}

// ---------------------------------------------------------------------- movimento
static void teste_mover() {
    std::printf("mover\n");
    {  // para na parede, informa normal e quem foi tocado
        Colisao w;
        Id p = w.criar(parede(Forma::caixa(1, 10), {5, 0}));
        Id j = w.criar(jogador(0.5f, {0, 0}));
        ResultadoMovimento r = w.mover(j, {10, 0});
        VERIFICAR(r.colidiu);
        VERIFICAR(perto(r.posFinal.x, 4.0f, 2e-3f));
        VERIFICAR(perto(r.posFinal.y, 0.0f));
        VERIFICAR(perto(r.normal.x, -1) && perto(r.normal.y, 0));
        VERIFICAR(r.outro == p);
        VERIFICAR(w.obter(j)->pos.x == r.posFinal.x);
    }
    {  // deslize: o componente paralelo à parede é mantido
        Colisao w;
        w.criar(parede(Forma::caixa(1, 10), {5, 0}));
        Id j = w.criar(jogador(0.5f, {0, 0}));
        ResultadoMovimento r = w.mover(j, {10, 3});
        VERIFICAR(r.colidiu);
        VERIFICAR(perto(r.posFinal.x, 4.0f, 2e-3f));
        VERIFICAR(perto(r.posFinal.y, 3.0f, 1e-2f));
    }
    {  // sem colisão: anda tudo
        Colisao w;
        w.criar(parede(Forma::caixa(1, 1), {50, 50}));
        Id j = w.criar(jogador(0.5f, {0, 0}));
        ResultadoMovimento r = w.mover(j, {3, -2});
        VERIFICAR(!r.colidiu && !r.outro.valido());
        VERIFICAR(perto(r.posFinal.x, 3) && perto(r.posFinal.y, -2));
        VERIFICAR(r.normal.x == 0.0f && r.normal.y == 0.0f);
    }
    {  // não atravessa parede fina, mesmo com deslocamento enorme
        Colisao w;
        w.criar(parede(Forma::caixa(0.1f, 20), {5, 0}));
        Id j = w.criar(jogador(0.3f, {0, 0}));
        ResultadoMovimento r = w.mover(j, {100, 0});
        VERIFICAR(r.colidiu);
        VERIFICAR(r.posFinal.x < 5.0f);
        // e na direção contrária
        Id k = w.criar(jogador(0.3f, {10, 0}));
        r = w.mover(k, {-100, 0});
        VERIFICAR(r.posFinal.x > 5.0f);
    }
    {  // parede formada por vários blocos: desliza sem "agarrar" nas emendas
        Colisao w;
        for (int i = 0; i < 20; ++i) w.criar(parede(Forma::caixa(2, 1), {i * 2.0f, 5.0f}));
        Id j = w.criar(jogador(0.5f, {0, 0}));
        float yMax = 0;
        for (int i = 0; i < 200; ++i) {  // empurra para cima e para a direita
            ResultadoMovimento r = w.mover(j, {0.1f, 0.2f});
            yMax = std::max(yMax, r.posFinal.y);
        }
        const Corpo* c = w.obter(j);
        VERIFICAR(yMax < 4.0f);        // nunca entrou na parede
        VERIFICAR(c->pos.x > 15.0f);   // e continuou deslizando para a direita
    }
    {  // máscara: quem não enxerga a parede passa por ela
        Colisao w;
        w.criar(parede(Forma::caixa(1, 10), {5, 0}));
        Corpo fantasma = jogador(0.5f, {0, 0});
        fantasma.mascara = cam::INIMIGO;
        Id f = w.criar(fantasma);
        VERIFICAR(perto(w.mover(f, {10, 0}).posFinal.x, 10.0f));
    }
    {  // sensor não bloqueia, e um sensor que se move não é empurrado
        Colisao w;
        Corpo zona = parede(Forma::circulo(2), {5, 0});
        zona.sensor = true;
        w.criar(zona);
        Id j = w.criar(jogador(0.5f, {0, 0}));
        VERIFICAR(perto(w.mover(j, {10, 0}).posFinal.x, 10.0f));

        Colisao w2;
        w2.criar(parede(Forma::caixa(1, 10), {5, 0}));
        Corpo s = jogador(0.5f, {0, 0});
        s.sensor = true;
        Id sj = w2.criar(s);
        VERIFICAR(perto(w2.mover(sj, {10, 0}).posFinal.x, 10.0f));
    }
    {  // corpo em forma de caixa também colide
        Colisao w;
        w.criar(parede(Forma::caixa(1, 10), {5, 0}));
        Corpo c = jogador(0.5f, {0, 0});
        c.forma = Forma::caixa(1, 1);
        Id j = w.criar(c);
        ResultadoMovimento r = w.mover(j, {10, 0});
        VERIFICAR(r.colidiu && perto(r.posFinal.x, 4.0f, 2e-3f));
    }
    {  // nasceu dentro da parede: é empurrado para fora
        Colisao w;
        w.criar(parede(Forma::caixa(4, 4), {0, 0}));
        Id j = w.criar(jogador(0.5f, {1.5f, 0}));
        ResultadoMovimento r = w.mover(j, {0, 0});
        VERIFICAR(r.colidiu && r.posFinal.x >= 2.5f - 1e-3f);
    }
    {  // Id inválido ou removido não quebra
        Colisao w;
        Id j = w.criar(jogador(0.5f, {0, 0}));
        w.remover(j);
        VERIFICAR(!w.mover(j, {1, 0}).colidiu);
        VERIFICAR(w.obter(j) == nullptr);
        VERIFICAR(w.obter(Id{}) == nullptr);
    }
}

// -------------------------------------------------------------------- ids / corpos
static void teste_ids() {
    std::printf("ids\n");
    Colisao w;
    Id a = w.criar(jogador(0.5f, {0, 0}));
    w.remover(a);
    VERIFICAR(w.obter(a) == nullptr);
    Id b = w.criar(jogador(0.5f, {3, 0}));  // reaproveita o espaço de `a`
    VERIFICAR(b.indice == a.indice);
    VERIFICAR(b != a);
    VERIFICAR(w.obter(a) == nullptr);       // o Id antigo continua inválido
    VERIFICAR(w.obter(b) != nullptr && perto(w.obter(b)->pos.x, 3));

    w.teletransportar(b, {100, 100});
    std::vector<Id> achados;
    w.consultarArea({{99, 99}, {101, 101}}, cam::TODAS, achados);
    VERIFICAR(achados.size() == 1 && achados[0] == b);
    w.consultarArea({{-1, -1}, {1, 1}}, cam::TODAS, achados);
    VERIFICAR(achados.empty());

    w.limpar();
    VERIFICAR(w.obter(b) == nullptr);
    Id c = w.criar(jogador(0.5f, {0, 0}));
    VERIFICAR(w.obter(c) != nullptr);
}

// ----------------------------------------------------------------------- raycast
static void teste_raycast() {
    std::printf("raycast / varredura\n");
    Colisao w;
    Id p = w.criar(parede(Forma::caixa(1, 10), {5, 0}));  // face em x = 4.5
    Corpo zona = parede(Forma::circulo(1), {2, 0});
    zona.sensor = true;
    Id z = w.criar(zona);

    Impacto i = w.raycast({0, 0}, {1, 0}, 20, cam::PAREDE);
    VERIFICAR(i.acertou && i.id == p);
    VERIFICAR(perto(i.distancia, 4.5f) && perto(i.ponto.x, 4.5f));
    VERIFICAR(perto(i.normal.x, -1) && perto(i.normal.y, 0));
    VERIFICAR(perto(i.t, 4.5f / 20.0f));

    i = w.raycast({0, 0}, {2, 0}, 20, cam::PAREDE);  // direção não normalizada
    VERIFICAR(i.acertou && perto(i.distancia, 4.5f));

    i = w.raycast({0, 0}, {1, 0}, 3, cam::PAREDE);   // curto demais
    VERIFICAR(!i.acertou && perto(i.distancia, 3.0f) && perto(i.ponto.x, 3.0f));

    i = w.raycast({0, 0}, {1, 0}, 20, cam::PAREDE, p);  // ignorando a parede
    VERIFICAR(!i.acertou);

    i = w.raycast({0, 0}, {1, 0}, 20, cam::INIMIGO);    // máscara não enxerga paredes
    VERIFICAR(!i.acertou);

    i = w.raycast({0, 0}, {1, 0}, 20, cam::TODAS);      // sensores são ignorados
    VERIFICAR(i.acertou && i.id == p);
    i = w.raycast({0, 0}, {1, 0}, 20, cam::TODAS, {}, true);
    VERIFICAR(i.acertou && i.id == z && perto(i.distancia, 1.0f));

    i = w.raycast({0, 0}, {-1, 0}, 20, cam::PAREDE);    // para o outro lado
    VERIFICAR(!i.acertou);

    i = w.raycast({4.8f, 0}, {1, 0}, 5, cam::PAREDE);   // origem dentro da parede
    VERIFICAR(i.acertou && i.t == 0.0f && i.id == p);

    // varredura de círculo: centro para em x = 4.5 - raio
    i = w.varrerCirculo({0, 0}, {10, 0}, 0.5f, cam::PAREDE);
    VERIFICAR(i.acertou && perto(i.ponto.x, 4.0f) && perto(i.distancia, 4.0f));
    VERIFICAR(perto(i.normal.x, -1));

    // passando raspando no canto (arredondado): y = 1.3 está a 0.3 do canto, dentro do raio
    Colisao c;
    c.criar(parede(Forma::caixa(2, 2), {0, 0}));  // canto em (1, 1)
    i = c.varrerCirculo({3, 1.3f}, {-6, 0}, 0.5f, cam::PAREDE);
    VERIFICAR(i.acertou && perto(i.ponto.x, 1.4f) && perto(i.normal.x, 0.8f) && perto(i.normal.y, 0.6f));
    // y = 1.6 passa a 0.6 do canto, fora do raio: não acerta
    i = c.varrerCirculo({3, 1.6f}, {-6, 0}, 0.5f, cam::PAREDE);
    VERIFICAR(!i.acertou);
    // y = 1.45 passa por cima da face (dentro da faixa 1.5): acerta o canto, não a face
    i = c.varrerCirculo({3, 1.45f}, {-6, 0}, 0.5f, cam::PAREDE);
    VERIFICAR(i.acertou && i.ponto.x > 1.0f);
    // vindo de cima, acerta a face de cima
    i = c.varrerCirculo({0, 5}, {0, -10}, 0.5f, cam::PAREDE);
    VERIFICAR(i.acertou && perto(i.ponto.y, 1.5f) && perto(i.normal.y, 1));

    // contra círculos
    Colisao d;
    Id alvo = d.criar(parede(Forma::circulo(1), {5, 0}));
    i = d.varrerCirculo({0, 0}, {10, 0}, 0.5f, cam::PAREDE);
    VERIFICAR(i.acertou && i.id == alvo && perto(i.ponto.x, 3.5f) && perto(i.normal.x, -1));
    i = d.varrerCirculo({0, 1.4f}, {10, 0}, 0.5f, cam::PAREDE);  // y=1.4 < 1.5: raspa
    VERIFICAR(i.acertou);
    i = d.varrerCirculo({0, 1.6f}, {10, 0}, 0.5f, cam::PAREDE);
    VERIFICAR(!i.acertou);

    // vários alvos: devolve o mais próximo
    Colisao e;
    e.criar(parede(Forma::caixa(1, 4), {8, 0}));
    Id perto1 = e.criar(parede(Forma::caixa(1, 4), {3, 0}));
    e.criar(parede(Forma::caixa(1, 4), {12, 0}));
    i = e.raycast({0, 0}, {1, 0}, 50, cam::PAREDE);
    VERIFICAR(i.acertou && i.id == perto1 && perto(i.distancia, 2.5f));
}

// ------------------------------------------------------------------------ eventos
static void teste_eventos() {
    std::printf("eventos\n");
    Colisao w;
    Corpo zona = parede(Forma::circulo(2), {10, 0});
    zona.camada = cam::GATILHO;
    zona.mascara = cam::JOGADOR;
    zona.sensor = true;
    zona.notificar = true;
    Id z = w.criar(zona);
    Corpo pj = jogador(0.5f, {0, 0});
    pj.notificar = true;
    Id j = w.criar(pj);

    VERIFICAR(w.atualizarEventos().empty());

    w.teletransportar(j, {9, 0});
    {
        const std::vector<Evento>& ev = w.atualizarEventos();
        VERIFICAR(ev.size() == 1);
        if (ev.size() == 1) {
            VERIFICAR(ev[0].tipo == Evento::Tipo::Entrou);
            VERIFICAR((ev[0].a == z && ev[0].b == j) || (ev[0].a == j && ev[0].b == z));
        }
    }
    {
        const std::vector<Evento>& ev = w.atualizarEventos();
        VERIFICAR(ev.size() == 1 && ev[0].tipo == Evento::Tipo::Ficou);
    }
    w.teletransportar(j, {0, 0});
    {
        const std::vector<Evento>& ev = w.atualizarEventos();
        VERIFICAR(ev.size() == 1 && ev[0].tipo == Evento::Tipo::Saiu);
    }
    VERIFICAR(w.atualizarEventos().empty());

    // remover o corpo dentro da zona gera Saiu
    w.teletransportar(j, {9, 0});
    w.atualizarEventos();
    w.remover(j);
    {
        const std::vector<Evento>& ev = w.atualizarEventos();
        VERIFICAR(ev.size() == 1 && ev[0].tipo == Evento::Tipo::Saiu);
        VERIFICAR(w.obter(ev[0].b) == nullptr || w.obter(ev[0].a) == nullptr);
    }

    // só um lado notifica; o outro não precisa ligar nada
    Colisao v;
    Corpo tiro = jogador(0.2f, {0, 0});
    tiro.camada = cam::TIRO_JOGADOR;
    tiro.mascara = cam::INIMIGO;
    tiro.notificar = true;
    Id t = v.criar(tiro);
    Corpo inimigo = jogador(0.5f, {0.4f, 0});
    inimigo.camada = cam::INIMIGO;
    inimigo.mascara = cam::NENHUMA;
    Id i = v.criar(inimigo);
    const std::vector<Evento>& ev = v.atualizarEventos();
    VERIFICAR(ev.size() == 1 && ev[0].tipo == Evento::Tipo::Entrou && ev[0].a == t && ev[0].b == i);

    // camadas que não se enxergam em nenhum dos lados não geram evento
    Colisao u;
    Corpo x = jogador(0.5f, {0, 0});
    x.notificar = true;
    x.mascara = cam::NENHUMA;
    u.criar(x);
    Corpo y = jogador(0.5f, {0.2f, 0});
    y.camada = cam::ITEM;
    y.mascara = cam::NENHUMA;
    u.criar(y);
    VERIFICAR(u.atualizarEventos().empty());
}

// -------------------------------------------------------------- testes aleatórios
// Cenário: obstáculos espalhados numa grade de células de 4x4, com tamanho máximo
// de 3, então sempre sobra uma folga de pelo menos 1 entre eles.
static void montarCenario(Colisao& w, std::vector<Corpo>& obstaculos, std::mt19937& rng) {
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    for (int gx = -5; gx < 5; ++gx) {
        for (int gy = -5; gy < 5; ++gy) {
            if (U(rng) > 0.55f) continue;
            Vec2 c{gx * 4.0f + 2.0f, gy * 4.0f + 2.0f};
            Forma f = U(rng) < 0.5f ? Forma::caixa(0.5f + U(rng) * 2.5f, 0.5f + U(rng) * 2.5f)
                                    : Forma::circulo(0.25f + U(rng) * 1.15f);
            Corpo o = parede(f, c);
            obstaculos.push_back(o);
            w.criar(o);
        }
    }
}

static bool livre(const std::vector<Corpo>& obstaculos, const Forma& f, Vec2 p) {
    Contato k;
    for (const Corpo& o : obstaculos)
        if (testarContato(f, p, o.forma, o.pos, k)) return false;
    return true;
}

static void teste_aleatorio_mover() {
    std::printf("aleatorio: mover nunca penetra\n");
    std::mt19937 rng(12345);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    Colisao w(2.0f);
    std::vector<Corpo> obst;
    montarCenario(w, obst, rng);

    std::vector<Id> ids;
    const Forma f = Forma::circulo(0.4f);
    while (ids.size() < 60) {
        Vec2 p{U(rng) * 40.0f - 20.0f, U(rng) * 40.0f - 20.0f};
        if (!livre(obst, f, p)) continue;
        Corpo c = jogador(0.4f, p);
        c.camada = cam::INIMIGO;
        ids.push_back(w.criar(c));
    }

    int penetracoes = 0;
    float pior = 0.0f;
    for (int rodada = 0; rodada < 3000; ++rodada) {
        for (Id id : ids) {
            float ang = U(rng) * 6.2831853f;
            float len = U(rng) * 2.5f;
            ResultadoMovimento r = w.mover(id, {std::cos(ang) * len, std::sin(ang) * len});
            Contato k;
            for (const Corpo& o : obst) {
                if (testarContato(f, r.posFinal, o.forma, o.pos, k) && k.profundidade > 1e-3f) {
                    ++penetracoes;
                    pior = std::max(pior, k.profundidade);
                }
            }
        }
    }
    std::printf("  penetracao maxima: %.6f\n", pior);
    VERIFICAR(penetracoes == 0);
}

static void teste_aleatorio_varredura() {
    std::printf("aleatorio: varredura contra forca bruta\n");
    std::mt19937 rng(777);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    Colisao w(2.0f);
    std::vector<Corpo> obst;
    montarCenario(w, obst, rng);

    int casos = 0, acertos = 0, divergentes = 0, sohVarredura = 0, sohBruta = 0;
    for (int n = 0; n < 1500; ++n) {
        float raio = U(rng) < 0.3f ? 0.0f : 0.05f + U(rng) * 0.45f;
        Forma f = Forma::circulo(raio);
        Vec2 origem{U(rng) * 40.0f - 20.0f, U(rng) * 40.0f - 20.0f};
        float ang = U(rng) * 6.2831853f;
        float len = 0.5f + U(rng) * 6.0f;
        Vec2 delta{std::cos(ang) * len, std::sin(ang) * len};

        Impacto s = w.varrerCirculo(origem, delta, raio, cam::PAREDE);

        // força bruta: anda em passos pequenos e vê quando encosta
        const int N = static_cast<int>(len / 0.004f) + 1;
        float tBruto = -1.0f;
        for (int i = 0; i <= N && tBruto < 0.0f; ++i) {
            float t = static_cast<float>(i) / N;
            Vec2 p = origem + delta * t;
            Contato k;
            for (const Corpo& o : obst) {
                if (testarContato(f, p, o.forma, o.pos, k)) {
                    tBruto = t;
                    break;
                }
            }
        }

        ++casos;
        if (s.acertou && tBruto >= 0.0f) {
            ++acertos;
            if (std::fabs(s.t - tBruto) * len > 0.02f) {
                ++divergentes;
                if (divergentes <= 3)
                    std::printf("  divergencia: t=%.4f bruto=%.4f (len %.2f, raio %.2f)\n", s.t,
                                tBruto, len, raio);
            }
        } else if (s.acertou) {
            ++sohVarredura;  // raspões rasos que o passo da força bruta pode pular
        } else if (tBruto >= 0.0f) {
            ++sohBruta;
            if (sohBruta <= 3)
                std::printf("  varredura nao viu: bruto=%.4f (len %.2f, raio %.2f)\n", tBruto, len,
                            raio);
        }
    }
    std::printf("  %d casos | %d impactos concordantes | %d divergentes | so varredura %d | "
                "so bruta %d\n",
                casos, acertos, divergentes, sohVarredura, sohBruta);
    VERIFICAR(acertos > 100);          // o teste realmente exercitou colisões
    VERIFICAR(divergentes == 0);
    VERIFICAR(sohBruta == 0);          // a varredura nunca pode deixar passar um impacto
    VERIFICAR(sohVarredura <= casos / 100);
}

static void teste_aleatorio_consultas() {
    std::printf("aleatorio: grade contra forca bruta\n");
    std::mt19937 rng(99);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    Colisao w(2.0f);
    std::vector<Corpo> obst;
    montarCenario(w, obst, rng);

    int erros = 0;
    for (int n = 0; n < 2000; ++n) {
        Vec2 c{U(rng) * 44.0f - 22.0f, U(rng) * 44.0f - 22.0f};
        float r = 0.2f + U(rng) * 4.0f;
        std::vector<Id> achados;
        w.consultarCirculo(c, r, cam::PAREDE, achados);

        int esperado = 0;
        Contato k;
        for (const Corpo& o : obst)
            if (testarContato(Forma::circulo(r), c, o.forma, o.pos, k)) ++esperado;
        if (static_cast<int>(achados.size()) != esperado) ++erros;

        // sem repetições
        for (size_t i = 0; i < achados.size(); ++i)
            for (size_t j = i + 1; j < achados.size(); ++j)
                if (achados[i] == achados[j]) ++erros;

        Aabb area{{c.x - r, c.y - r}, {c.x + r, c.y + r}};
        w.consultarArea(area, cam::PAREDE, achados);
        int esperadoA = 0;
        for (const Corpo& o : obst) {
            Aabb b = aabbDe(o.forma, o.pos);
            if (!(b.max.x < area.min.x || b.min.x > area.max.x || b.max.y < area.min.y ||
                  b.min.y > area.max.y))
                ++esperadoA;
        }
        if (static_cast<int>(achados.size()) != esperadoA) ++erros;
    }
    VERIFICAR(erros == 0);
}

int main() {
    teste_formas();
    teste_mover();
    teste_ids();
    teste_raycast();
    teste_eventos();
    teste_aleatorio_mover();
    teste_aleatorio_varredura();
    teste_aleatorio_consultas();

    std::printf("\n%d verificacoes, %d falhas\n", g_total, g_falhas);
    return g_falhas == 0 ? 0 : 1;
}
