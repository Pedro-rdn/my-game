// Testes da lógica do framework (entidades, Character, projéteis, Cena) e do conteúdo do
// jogo (jogador, inimigos, ondas), sem janela: usam o raylib falso de tests/stub.
// Compilar à mão (da raiz do projeto, tudo numa linha):
//   g++ -std=c++17 -O1 -Itests/stub -I. tests/test_jogo.cpp engine/*.cpp game/jogador.cpp
//       game/inimigo.cpp game/fase.cpp game/meu_jogo.cpp tests/stub/raylib_stub.cpp -o teste_jogo
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "engine/aplicacao.h"
#include "engine/bloco.h"
#include "engine/cena.h"
#include "engine/character.h"
#include "engine/projetil.h"
#include "game/config_jogo.h"
#include "game/fase.h"
#include "game/inimigo.h"
#include "game/jogador.h"
#include "game/meu_jogo.h"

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

static const float DT = 1.0f / 60.0f;

// ------------------------------------------------------------ entidades de teste
// Personagem parado, sem IA, na camada dos inimigos: alvo previsível para os tiros.
class Alvo : public eng::Character {
public:
    Alvo(col::Vec2 pos, float vida) : Character(criarConfig(vida), pos) {}

private:
    static Config criarConfig(float vida) {
        Config c;
        c.vida = vida;
        c.camada = jogo::camada::INIMIGO;
        return c;
    }
};

// Entidade que cria outra durante a própria atualização.
class Semente : public eng::Entidade {
public:
    explicit Semente(bool gera) : Entidade(col::Vec2{0, 0}), gera_(gera) {}
    void atualizar(float) override {
        ++atualizacoes;
        if (gera_ && !filha) filha = cena()->criar<Semente>(false);
    }
    int      atualizacoes = 0;
    Semente* filha = nullptr;

private:
    bool gera_;
};

// Zona sensora que registra os contatos recebidos.
class Zona : public eng::Entidade {
public:
    Zona(col::Vec2 pos, float raio) : Entidade(pos), raio_(raio) {}
    void aoColidir(Entidade& outro, col::Evento::Tipo t) override {
        ++n[static_cast<int>(t)];
        ultimo = &outro;
    }
    int       n[3] = {0, 0, 0};  // Entrou, Ficou, Saiu
    Entidade* ultimo = nullptr;

protected:
    void aoEntrar() override {
        col::Corpo c;
        c.forma = col::Forma::circulo(raio_);
        c.camada = 1u << 5;
        c.mascara = jogo::camada::JOGADOR;
        c.sensor = true;
        c.notificar = true;
        corpo_ = criarCorpo(c);
    }

private:
    float raio_;
};

// Cena + fase + jogador prontos.
struct Mundo {
    eng::Cena   cena;
    jogo::Fase  fase;
    jogo::Jogador* j;
    explicit Mundo(unsigned semente = 1) : cena(semente) {
        j = fase.iniciar(cena);
        cena.atualizar(DT);  // as entidades criadas entram na cena
    }
};

static void rodar(Mundo& m, int quadros, bool comFase = false) {
    for (int i = 0; i < quadros; ++i) {
        if (comFase) m.fase.atualizar(DT);
        m.cena.atualizar(DT);
    }
}

static void limparEntrada() {
    for (bool& t : stub::teclas) t = false;
    for (bool& t : stub::toques) t = false;
    for (bool& t : stub::mouse) t = false;
}

static void comecar() {
    stub::reiniciar();
    limparEntrada();
}

static void matarInimigos(Mundo& m) {
    m.cena.paraCada<jogo::Inimigo>([](jogo::Inimigo& i) { i.receberDano(1000.0f, col::Vec2{}); });
}

// ------------------------------------------------------------------------- testes
static void teste_ciclo_de_vida() {
    std::printf("cena: ciclo de vida\n");
    comecar();
    {
        eng::Cena c;
        auto* b = c.criar<eng::Bloco>(col::Vec2{0, 0}, 2.0f, 2.0f, 2.0f, GRAY, jogo::camada::PAREDE);
        VERIFICAR(c.contar<eng::Bloco>() == 1);  // a recém-criada já aparece nas consultas
        col::Id corpo = b->corpo();
        VERIFICAR(c.colisao().obter(corpo) != nullptr);
        VERIFICAR(c.colisao().obter(corpo)->usuario == static_cast<void*>(b));
        c.atualizar(DT);

        b->destruir();
        VERIFICAR(c.contar<eng::Bloco>() == 0);  // destruída some das consultas na hora
        VERIFICAR(c.colisao().obter(corpo) != nullptr);
        c.atualizar(DT);
        VERIFICAR(c.colisao().obter(corpo) == nullptr);  // e o corpo sai no fim do passo

        // criar durante atualizar(): a nova só entra no fim do passo e só roda no seguinte
        auto* s = c.criar<Semente>(true);
        c.atualizar(DT);  // s entra na cena
        VERIFICAR(s->atualizacoes == 0 && s->filha == nullptr);
        c.atualizar(DT);  // s roda e cria a filha
        VERIFICAR(s->atualizacoes == 1 && s->filha != nullptr);
        VERIFICAR(s->filha->atualizacoes == 0);
        VERIFICAR(c.contar<Semente>() == 2);
        c.atualizar(DT);
        VERIFICAR(s->filha->atualizacoes == 1);

        // personagem morto: some e libera a textura
        auto* a = c.criar<Alvo>(col::Vec2{5, 5}, 1.0f);
        VERIFICAR(stub::texturasVivas == 1);
        a->receberDano(10.0f, col::Vec2{1, 0});
        c.atualizar(DT);
        VERIFICAR(c.contar<Alvo>() == 0);
        VERIFICAR(stub::texturasVivas == 0);
    }
    VERIFICAR(stub::texturasVivas == 0);
}

static void teste_interpolacao() {
    std::printf("posicao interpolada\n");
    comecar();
    Mundo m;
    stub::teclas[KEY_D] = true;
    m.cena.atualizar(DT);
    float passo = jogo::cfg::JOGADOR_VELOCIDADE * DT;
    VERIFICAR(perto(m.j->pos().x, passo, 1e-4f));
    VERIFICAR(perto(m.j->posInterpolada(0.0f).x, 0.0f));
    VERIFICAR(perto(m.j->posInterpolada(1.0f).x, passo, 1e-4f));
    VERIFICAR(perto(m.j->posInterpolada(0.5f).x, passo * 0.5f, 1e-4f));
}

static void teste_jogador_andar() {
    std::printf("jogador: anda, para na parede e desliza\n");
    comecar();
    Mundo m;
    stub::teclas[KEY_S] = true;      // +z: a cobertura baixa está em z = 5.5 .. 6.5
    rodar(m, 180);
    VERIFICAR(perto(m.j->pos().y, 5.5f - jogo::cfg::JOGADOR_RAIO, 0.01f));
    VERIFICAR(perto(m.j->pos().x, 0.0f, 0.01f));

    stub::teclas[KEY_D] = true;      // diagonal contra a parede: desliza para a direita
    rodar(m, 20);
    float esperado = 20 * (0.70710678f * jogo::cfg::JOGADOR_VELOCIDADE * DT);
    VERIFICAR(perto(m.j->pos().x, esperado, 0.05f));
    VERIFICAR(perto(m.j->pos().y, 5.5f - jogo::cfg::JOGADOR_RAIO, 0.01f));
}

static void teste_tiro_acerta_alvo() {
    std::printf("tiro: acerta o alvo e some\n");
    comecar();
    Mundo m;
    m.cena.criar<Alvo>(col::Vec2{0, -3}, 3.0f);
    m.j->definirMira(col::Vec2{0, -10});
    stub::mouse[MOUSE_BUTTON_LEFT] = true;
    rodar(m, 100);
    VERIFICAR(m.cena.contar<Alvo>() == 0);   // 3 de vida, 1 de dano por tiro
    stub::mouse[MOUSE_BUTTON_LEFT] = false;
    rodar(m, 120);
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);
}

static void teste_tiro_para_na_parede() {
    std::printf("tiro: nunca atravessa a parede\n");
    comecar();
    Mundo m;
    m.j->definirMira(col::Vec2{0, -10});     // cobertura em z = -6.5 .. -5.5
    stub::mouse[MOUSE_BUTTON_LEFT] = true;
    float minZ = 1e9f;
    int vistos = 0;
    for (int i = 0; i < 150; ++i) {
        rodar(m, 1);
        m.cena.paraCada<eng::Projetil>([&](eng::Projetil& p) {
            minZ = std::min(minZ, p.pos().y);
            ++vistos;
        });
    }
    VERIFICAR(vistos > 50);
    VERIFICAR(minZ > -5.5f);   // o centro do tiro nunca passa da face da parede
    VERIFICAR(minZ < -5.0f);   // mas chega perto dela
    stub::mouse[MOUSE_BUTTON_LEFT] = false;
    rodar(m, 30);
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);
}

static void teste_dano() {
    std::printf("personagem: dano, invulnerabilidade e cura\n");
    comecar();
    Mundo m;
    float v0 = m.j->vida();
    m.j->receberDano(1.0f, col::Vec2{1, 0});
    m.j->receberDano(1.0f, col::Vec2{1, 0});  // dentro da invulnerabilidade: ignorado
    VERIFICAR(perto(m.j->vida(), v0 - 1.0f));
    rodar(m, 60);                             // 1 s > 0.8 s
    m.j->receberDano(1.0f, col::Vec2{1, 0});
    VERIFICAR(perto(m.j->vida(), v0 - 2.0f));
    m.j->curar(100.0f);
    VERIFICAR(perto(m.j->vida(), m.j->vidaMaxima()));  // cura não passa do máximo
    m.j->receberDano(-5.0f, col::Vec2{});               // dano negativo não cura nem fere
    VERIFICAR(perto(m.j->vida(), m.j->vidaMaxima()));
}

static void teste_inimigo_ataca() {
    std::printf("inimigo: se aproxima, mantem distancia e atira\n");
    comecar();
    Mundo m;
    auto* e = m.cena.criar<jogo::Inimigo>(col::Vec2{12, 0}, jogo::bandido());
    float v0 = m.j->vida();
    int maxProj = 0;
    for (int i = 0; i < 600; ++i) {
        rodar(m, 1);
        maxProj = std::max(maxProj, m.cena.contar<eng::Projetil>());
    }
    VERIFICAR(maxProj > 0);
    VERIFICAR(m.j->vida() < v0);
    float d = col::comprimento(e->pos() - m.j->pos());
    VERIFICAR(d > 3.5f && d < 9.0f);
}

static void teste_jogador_morre() {
    std::printf("jogador: morre sem sumir, para de agir e os inimigos o deixam em paz\n");
    comecar();
    Mundo m;
    m.cena.criar<jogo::Inimigo>(col::Vec2{12, 0}, jogo::bandido());
    for (int i = 0; i < 20 && !m.j->morto(); ++i) {
        m.j->receberDano(1.0f, col::Vec2{0, 0});
        rodar(m, 60);
    }
    VERIFICAR(m.j->morto());
    VERIFICAR(m.cena.contar<jogo::Jogador>() == 1);

    rodar(m, 180);  // acaba o que estava no ar
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);
    col::Vec2 p0 = m.j->pos();
    stub::teclas[KEY_D] = true;
    stub::mouse[MOUSE_BUTTON_LEFT] = true;
    int maxProj = 0;
    for (int i = 0; i < 300; ++i) {
        rodar(m, 1);
        maxProj = std::max(maxProj, m.cena.contar<eng::Projetil>());
    }
    VERIFICAR(perto(m.j->pos().x, p0.x) && perto(m.j->pos().y, p0.y));  // não anda caído
    VERIFICAR(maxProj == 0);  // nem ele nem os inimigos atiram
}

static void teste_inimigos_nao_se_sobrepoem() {
    std::printf("inimigos: nao se sobrepoem\n");
    comecar();
    Mundo m;
    const col::Vec2 pontos[] = {{14, 10}, {15, 10}, {14, 11}, {15, 11}, {13, 10}, {13, 11}};
    for (const col::Vec2& p : pontos) m.cena.criar<jogo::Inimigo>(p, jogo::bandido());
    float menor = 1e9f;
    for (int i = 0; i < 300; ++i) {
        rodar(m, 1);
        std::vector<col::Vec2> ps;
        m.cena.paraCada<jogo::Inimigo>([&](jogo::Inimigo& e) { ps.push_back(e.pos()); });
        for (size_t a = 0; a < ps.size(); ++a)
            for (size_t b = a + 1; b < ps.size(); ++b)
                menor = std::min(menor, col::comprimento(ps[a] - ps[b]));
    }
    VERIFICAR(menor >= 0.9f - 0.01f);  // 2 raios de 0.45
}

static void teste_ondas() {
    std::printf("fase: ondas, brutamontes, cura e limite\n");
    comecar();
    Mundo m;
    rodar(m, 70, true);  // a primeira onda vem depois de 1 s
    VERIFICAR(m.fase.onda() == 1);
    VERIFICAR(m.fase.inimigosRestantes() == 3);  // 2 + onda

    m.j->receberDano(2.0f, col::Vec2{});
    float vida = m.j->vida();
    matarInimigos(m);
    m.cena.atualizar(DT);
    VERIFICAR(m.fase.inimigosRestantes() == 0);
    m.fase.atualizar(DT);                         // onda limpa: cura
    VERIFICAR(perto(m.j->vida(), vida + jogo::cfg::CURA_POR_ONDA));
    m.fase.atualizar(DT);
    VERIFICAR(perto(m.j->vida(), vida + jogo::cfg::CURA_POR_ONDA));  // só uma vez

    rodar(m, 160, true);  // espera entre ondas
    VERIFICAR(m.fase.onda() == 2 && m.fase.inimigosRestantes() == 4);

    matarInimigos(m);
    rodar(m, 160, true);
    VERIFICAR(m.fase.onda() == 3 && m.fase.inimigosRestantes() == 5);
    int brutos = 0;
    m.cena.paraCada<jogo::Inimigo>([&](jogo::Inimigo& e) {
        if (e.config().vida == 8.0f) ++brutos;
    });
    VERIFICAR(brutos == 1);  // a cada 3 ondas, um brutamontes

    for (int k = 0; k < 7; ++k) {
        matarInimigos(m);
        rodar(m, 160, true);
    }
    VERIFICAR(m.fase.onda() >= 9);
    VERIFICAR(m.fase.inimigosRestantes() == jogo::cfg::MAX_INIMIGOS);  // limite
}

static void teste_jogador_morto_para_as_ondas() {
    std::printf("fase: sem ondas novas com o jogador morto\n");
    comecar();
    Mundo m;
    rodar(m, 70, true);
    VERIFICAR(m.fase.onda() == 1);
    for (int i = 0; i < 20 && !m.j->morto(); ++i) {
        m.j->receberDano(1.0f, col::Vec2{});
        rodar(m, 60, true);
    }
    VERIFICAR(m.j->morto());
    matarInimigos(m);
    int onda = m.fase.onda();
    rodar(m, 400, true);
    VERIFICAR(m.fase.onda() == onda && m.fase.inimigosRestantes() == 0);
}

static void teste_pontos_de_spawn() {
    std::printf("fase: pontos de spawn livres\n");
    comecar();
    Mundo m;
    for (const col::Vec2& p : jogo::Fase::pontosDeSpawn()) {
        std::vector<col::Id> achados;
        m.cena.colisao().consultarCirculo(p, 1.0f, col::camada::TODAS, achados);
        VERIFICAR(achados.empty());
    }
    VERIFICAR(static_cast<int>(jogo::Fase::pontosDeSpawn().size()) >= jogo::cfg::MAX_INIMIGOS);
}

static void teste_eventos_de_contato() {
    std::printf("cena: contatos chegam em aoColidir\n");
    comecar();
    Mundo m;
    auto* z = m.cena.criar<Zona>(col::Vec2{10, 0}, 2.0f);
    m.cena.atualizar(DT);
    VERIFICAR(z->n[0] == 0);
    stub::teclas[KEY_D] = true;
    rodar(m, 100);  // o jogador entra na zona
    VERIFICAR(z->n[0] == 1);
    VERIFICAR(z->n[1] > 0);
    VERIFICAR(dynamic_cast<jogo::Jogador*>(z->ultimo) != nullptr);
    stub::teclas[KEY_D] = false;
    stub::teclas[KEY_A] = true;
    rodar(m, 200);  // atravessa e sai pelo outro lado
    VERIFICAR(z->n[2] == 1);
}

static void teste_desenho() {
    std::printf("cena: desenho nao quebra\n");
    comecar();
    Mundo m;
    m.cena.criar<jogo::Inimigo>(col::Vec2{12, 0}, jogo::bandido());
    rodar(m, 30);
    Camera3D cam{};
    cam.position = {0, 14, 10};
    stub::chamadasDeDesenho = 0;
    m.cena.desenhar(cam, 0.5f);
    m.cena.desenharHud(cam);
    m.cena.desenharColisoes();
    VERIFICAR(stub::chamadasDeDesenho > 10);
}

// Joga o jogo de verdade, pelo loop do framework, com input simulado.
class JogoDeTeste : public jogo::MeuJogo {
public:
    void aoQuadro() override {
        long q = stub::quadros;
        stub::teclas[KEY_D] = (q / 90) % 4 == 0;
        stub::teclas[KEY_A] = (q / 90) % 4 == 2;
        stub::teclas[KEY_W] = (q / 60) % 3 == 0;
        stub::teclas[KEY_S] = (q / 60) % 3 == 1;
        stub::mouse[MOUSE_BUTTON_LEFT] = (q / 200) % 2 == 0;
        stub::mouseRayDir = {std::sin(q * 0.05f), -1.0f, std::cos(q * 0.05f)};
        stub::toques[KEY_R] = true;  // reinicia assim que morrer
        if (q % 500 == 0) stub::toques[KEY_F1] = true;
        MeuJogo::aoQuadro();
    }
};

static void teste_jogo_completo() {
    std::printf("jogo completo: loop do framework por 60 s simulados\n");
    comecar();
    stub::maxQuadros = 3600;
    JogoDeTeste jg;
    eng::ConfigJanela cfg;
    int r = eng::executar(cfg, jg);
    VERIFICAR(r == 0);
    VERIFICAR(stub::quadros == 3600);
    VERIFICAR(stub::chamadasDeDesenho > 3600);
    VERIFICAR(stub::texturasVivasAoFechar == 0);  // nada vaza na GPU ao fechar a janela
    VERIFICAR(stub::janelaAberta == 0);
}

int main() {
    teste_ciclo_de_vida();
    teste_interpolacao();
    teste_jogador_andar();
    teste_tiro_acerta_alvo();
    teste_tiro_para_na_parede();
    teste_dano();
    teste_inimigo_ataca();
    teste_jogador_morre();
    teste_inimigos_nao_se_sobrepoem();
    teste_ondas();
    teste_jogador_morto_para_as_ondas();
    teste_pontos_de_spawn();
    teste_eventos_de_contato();
    teste_desenho();
    teste_jogo_completo();

    std::printf("\n%d verificacoes, %d falhas\n", g_total, g_falhas);
    return g_falhas == 0 ? 0 : 1;
}
