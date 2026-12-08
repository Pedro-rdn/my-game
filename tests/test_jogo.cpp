// Testes da lógica do framework (entidades, Character, projéteis, Cena, portas) e do
// conteúdo do jogo (jogador, inimigos, andares gerados), sem janela: usam o raylib falso
// de tests/stub.
// Compilar à mão (da raiz do projeto, tudo numa linha):
//   g++ -std=c++17 -O1 -Itests/stub -I. tests/test_jogo.cpp engine/*.cpp game/jogador.cpp
//       game/inimigo.cpp game/andar.cpp game/meu_jogo.cpp tests/stub/raylib_stub.cpp -o teste_jogo
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>

#include "rlgl.h"

#include "engine/aplicacao.h"
#include "engine/bloco.h"
#include "engine/cena.h"
#include "engine/character.h"
#include "engine/porta.h"
#include "engine/projetil.h"
#include "game/andar.h"
#include "game/config_jogo.h"
#include "game/inimigo.h"
#include "game/jogador.h"
#include "game/meu_jogo.h"

static int g_total = 0;
static int g_falhas = 0;

#define VERIFICAR(cond)                                                          \
    do {                                                                         \
        ++g_total;                                                               \
        if (!(cond)) {                                                           \
            ++g_falhas;                                                          \
            if (g_falhas <= 25)                                                  \
                std::printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                        \
    } while (0)

static bool perto(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) <= eps; }

static const float DT = 1.0f / 60.0f;

using jogo::Andar;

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

// Cena + andar + jogador prontos.
struct Mundo {
    eng::Cena      cena;
    Andar          andar;
    jogo::Jogador* j;
    explicit Mundo(unsigned semente = 1, int numeroDoAndar = 1) : cena(semente) {
        j = andar.iniciar(cena, numeroDoAndar, semente);
        cena.atualizar(DT);  // as entidades criadas entram na cena
    }
};

static void rodar(Mundo& m, int quadros, bool comAndar = false) {
    for (int i = 0; i < quadros; ++i) {
        if (comAndar) m.andar.atualizar();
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

// Derrota tudo e deixa o andar processar (portas abrem, sala vira Limpa).
static void liberarSala(Mundo& m) {
    for (int k = 0; k < 6; ++k) {
        if (m.andar.inimigosRestantes() > 0) matarInimigos(m);
        rodar(m, 2, true);
    }
}

static int vizinhoDe(const Andar& a, int i, int lado) {
    const auto& s = a.salas();
    for (std::size_t k = 0; k < s.size(); ++k)
        if (s[k].layout.gx == s[i].layout.gx + eng::ladoDx(lado) &&
            s[k].layout.gy == s[i].layout.gy + eng::ladoDy(lado))
            return static_cast<int>(k);
    return -1;
}

static int primeiroLado(const Andar::Sala& s) {
    for (int l = 0; l < eng::kLados; ++l)
        if (s.layout.conexao[l]) return l;
    return -1;
}

static bool livre(eng::Cena& c, col::Vec2 p) {
    std::vector<col::Id> v;
    c.colisao().consultarCirculo(p, 0.45f, jogo::camada::PAREDE, v);
    return v.empty();
}

static int contarPortasFechadas(const Andar& a) {
    int n = 0;
    for (const Andar::Sala& s : a.salas())
        for (int l = 0; l < eng::kLados; ++l)
            if (s.portas[l] && s.portas[l]->fechada()) ++n;
    return n;  // cada porta aparece uma vez por sala que a usa
}

static const char* const kNomesLado[] = {"Norte", "Leste", "Sul", "Oeste"};
static const int kTeclaDoLado[] = {KEY_W, KEY_D, KEY_S, KEY_A};

// ------------------------------------------------------------- framework: cena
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

static void teste_porta() {
    std::printf("porta: fecha bloqueando, abre liberando\n");
    comecar();
    eng::Cena c;
    auto* p = c.criar<eng::Porta>(col::Vec2{5, 0}, 2.0f, 4.0f, 2.5f, GRAY, jogo::camada::PAREDE);
    VERIFICAR(!p->fechada());  // nasce aberta
    VERIFICAR(c.colisao().raycast({0, 0}, {1, 0}, 20, jogo::camada::PAREDE).acertou == false);

    p->fechar();
    VERIFICAR(p->fechada());
    col::Impacto i = c.colisao().raycast({0, 0}, {1, 0}, 20, jogo::camada::PAREDE);
    VERIFICAR(i.acertou && perto(i.distancia, 4.0f));  // face em x = 4
    p->fechar();                                        // repetir não duplica o corpo
    int corpos = 0;
    c.colisao().paraCadaCorpo([&](col::Id, const col::Corpo&) { ++corpos; });
    VERIFICAR(corpos == 1);

    p->abrir();
    VERIFICAR(!p->fechada());
    VERIFICAR(!c.colisao().raycast({0, 0}, {1, 0}, 20, jogo::camada::PAREDE).acertou);
    p->abrir();                                          // abrir de novo não quebra
    p->fechar();
    VERIFICAR(c.colisao().raycast({0, 0}, {1, 0}, 20, jogo::camada::PAREDE).acertou);

    // projétil que está no vão quando a porta fecha é detido por ela
    p->abrir();
    c.criar<eng::Projetil>(col::Vec2{5, 0}, col::Vec2{1, 0},
                           eng::ConfigTiro{1.0f, 20.0f, 0.12f, 30.0f, jogo::camada::PAREDE, RED});
    c.atualizar(DT);                                // o projétil entra na cena
    VERIFICAR(c.contar<eng::Projetil>() == 1);
    p->fechar();
    c.atualizar(DT);                                // bate na porta e some (a Cena o apaga)
    VERIFICAR(c.contar<eng::Projetil>() == 0);
}

static void teste_teletransportar() {
    std::printf("entidade: teletransportar move corpo e posicao sem interpolar\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{3.0f, -2.0f});
    VERIFICAR(perto(m.j->pos().x, 3.0f) && perto(m.j->pos().y, -2.0f));
    VERIFICAR(perto(m.j->posInterpolada(0.0f).x, 3.0f));  // sem "deslizar" desde a posição antiga
    VERIFICAR(perto(m.cena.colisao().obter(m.j->corpo())->pos.x, 3.0f));
    m.j->definirVida(2.5f);
    VERIFICAR(perto(m.j->vida(), 2.5f));
    m.j->definirVida(999.0f);
    VERIFICAR(perto(m.j->vida(), m.j->vidaMaxima()));
    m.j->definirVida(-3.0f);
    VERIFICAR(perto(m.j->vida(), 0.0f));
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

// ------------------------------------------------------------- jogador e combate
static void teste_jogador_andar() {
    std::printf("jogador: anda, para na parede e desliza\n");
    comecar();
    Mundo m;
    const float parede = jogo::cfg::SALA_PROFUNDIDADE * 0.5f;  // face interna da parede Sul
    stub::teclas[KEY_D] = true;
    rodar(m, 55);  // sai do eixo da porta (centro da parede) para bater em parede cheia
    stub::teclas[KEY_D] = false;
    const float x0 = m.j->pos().x;
    VERIFICAR(x0 > 5.0f);

    stub::teclas[KEY_S] = true;
    rodar(m, 180);
    VERIFICAR(perto(m.j->pos().y, parede - jogo::cfg::JOGADOR_RAIO, 0.01f));
    VERIFICAR(perto(m.j->pos().x, x0, 0.01f));

    stub::teclas[KEY_D] = true;  // diagonal contra a parede: desliza para a direita
    rodar(m, 20);
    float esperado = 20 * (0.70710678f * jogo::cfg::JOGADOR_VELOCIDADE * DT);
    VERIFICAR(perto(m.j->pos().x, x0 + esperado, 0.05f));
    VERIFICAR(perto(m.j->pos().y, parede - jogo::cfg::JOGADOR_RAIO, 0.01f));
}

// Linha do atlas (0 frente, 1 costas, 2 lado) do sprite que está sendo mostrado.
static int vistaDoSprite(const eng::Character& c) {
    const int direcao = c.sprite().frame / c.config().atlasQuadrosPorDirecao;
    if (!c.config().atlasOitoDirecoes) return direcao;
    if (direcao == 0 || direcao == 1 || direcao == 7) return 0;
    if (direcao == 2 || direcao == 6) return 2;
    return 1;
}
static int direcaoOitoDoSprite(const eng::Character& c) {
    return c.sprite().frame / c.config().atlasQuadrosPorDirecao;
}
static int quadroDoSprite(const eng::Character& c) {
    return c.sprite().frame % c.config().atlasQuadrosPorDirecao;
}

static void teste_sprite_muda_com_a_direcao() {
    std::printf("sprites: o corpo do jogador segue a mira em oito direcoes\n");
    comecar();
    Mundo m;
    VERIFICAR(m.j->sprite().colunas == 8 && m.j->sprite().linhas == 8);  // oito ângulos
    VERIFICAR(vistaDoSprite(*m.j) == 0 && quadroDoSprite(*m.j) == 0);   // nasce de frente, parado

    struct Caso { int direcao; col::Vec2 vetor; };
    const Caso casos[] = {
        {0, {0, 1}}, {1, {-1, 1}}, {2, {-1, 0}}, {3, {-1, -1}},
        {4, {0, -1}}, {5, {1, -1}}, {6, {1, 0}}, {7, {1, 1}},
    };
    for (const Caso& c : casos) {
        limparEntrada();
        stub::teclas[KEY_D] = true;  // movimento não controla a orientação
        m.j->definirMira(m.j->pos() + c.vetor * 1000.0f);
        std::set<int> quadros;
        for (int i = 0; i < 40; ++i) {
            rodar(m, 1);
            quadros.insert(quadroDoSprite(*m.j));
        }
        VERIFICAR(direcaoOitoDoSprite(*m.j) == c.direcao && !m.j->sprite().espelhar);
        VERIFICAR(quadros.size() == 3);  // andando, passa pelos tres quadros
        // solta a tecla: para de pe, mesma direcao
        limparEntrada();
        rodar(m, 15);
        VERIFICAR(quadroDoSprite(*m.j) == 0);
        VERIFICAR(direcaoOitoDoSprite(*m.j) == c.direcao);
        // volta ao centro da sala para a proxima direcao
        m.j->teletransportar(col::Vec2{0, 0});
        rodar(m, 2);
    }
}

static void teste_sprite_segue_a_mira_ao_andar() {
    std::printf("sprites: o corpo segue a mira mesmo andando em outra direcao\n");
    comecar();
    Mundo m;
    m.j->definirMira(m.j->pos() + col::Vec2{-2000, 0});
    stub::teclas[KEY_D] = true;
    rodar(m, 20);
    VERIFICAR(direcaoOitoDoSprite(*m.j) == 2 && !m.j->sprite().espelhar);
    limparEntrada();
}

static void teste_sprite_parado_na_parede() {
    std::printf("sprites: empurrar a parede nao anima; empurrao de dano tambem nao\n");
    comecar();
    Mundo m;
    stub::teclas[KEY_D] = true;
    rodar(m, 55);  // sai do eixo da porta
    stub::teclas[KEY_D] = false;
    stub::teclas[KEY_S] = true;
    m.j->definirMira(m.j->pos() + col::Vec2{0, 10});
    rodar(m, 180);  // chegou na parede Sul e continua apertando
    VERIFICAR(!m.j->animador().andando());
    VERIFICAR(quadroDoSprite(*m.j) == 0);
    VERIFICAR(vistaDoSprite(*m.j) == 0);  // ainda olha para onde tentou ir

    limparEntrada();
    m.j->teletransportar(col::Vec2{0, 0});
    rodar(m, 20);
    m.j->definirMira(m.j->pos() + col::Vec2{0, 10});
    const float x0 = m.j->pos().x;
    m.j->receberDano(1.0f, col::Vec2{1, 0});  // leva um empurrao para a direita
    rodar(m, 12);
    VERIFICAR(m.j->pos().x > x0 + 0.1f);       // foi empurrado de verdade
    VERIFICAR(!m.j->animador().andando() && quadroDoSprite(*m.j) == 0);
    VERIFICAR(direcaoOitoDoSprite(*m.j) == 0); // continua orientado pela mira
}

static void teste_sprite_dos_inimigos() {
    std::printf("sprites: inimigos viram para onde andam (inclusive de re)\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    // longe, a esquerda: anda para a direita; perto, a esquerda: recua para a esquerda
    auto* longe = m.cena.criar<jogo::Inimigo>(col::Vec2{-9, 0}, jogo::bandido());
    auto* perto_ = m.cena.criar<jogo::Inimigo>(col::Vec2{-3.5f, 0.0f}, jogo::bandido());
    auto* direita = m.cena.criar<jogo::Inimigo>(col::Vec2{9, -3}, jogo::bandido());
    VERIFICAR(longe && perto_ && direita);
    rodar(m, 12);
    VERIFICAR(longe->sprite().colunas == 6 && longe->sprite().linhas == 8);
    VERIFICAR(longe->sprite().frame / 6 == 6 && !longe->sprite().espelhar);
    VERIFICAR(longe->animador().andando());
    VERIFICAR(direita->sprite().frame / 6 == 2 && !direita->sprite().espelhar);
    // o que recua (afasta-se do jogador, que esta a direita dele) olha para a esquerda
    VERIFICAR(perto_->animador().andando());
    VERIFICAR(perto_->sprite().frame / 6 == 2 && !perto_->sprite().espelhar);
}

static void teste_animacoes_heroina_e_bandido() {
    std::printf("sprites: caminhada, ataque da heroina e pancada no bandido\n");
    comecar();
    Mundo m;
    m.j->definirMira(col::Vec2{8, 0});
    stub::mouse[MOUSE_BUTTON_RIGHT] = true;
    rodar(m, 1);
    stub::mouse[MOUSE_BUTTON_RIGHT] = false;
    rodar(m, 1);
    VERIFICAR(m.j->sprite().frame % 8 == 4);  // preparação do corte
    rodar(m, 8);
    VERIFICAR(m.j->sprite().frame % 8 == 5);  // lâmina em movimento

    auto* bandido = m.cena.criar<jogo::Inimigo>(col::Vec2{-8, 0}, jogo::bandido());
    rodar(m, 12);
    VERIFICAR(bandido->animador().andando());
    bandido->receberDano(1.0f, col::Vec2{1, 0});
    rodar(m, 1);
    VERIFICAR(bandido->sprite().frame % 6 == 3);  // pose de impacto
    rodar(m, 20);
    VERIFICAR(bandido->sprite().frame % 6 != 3);  // volta à caminhada
}

// Tiro inimigo (acerta o jogador e as paredes) saindo de `de`, indo para `para`.
static eng::Projetil* tiroInimigo(Mundo& m, col::Vec2 de, col::Vec2 para, float dano = 1.0f,
                                  float vel = 10.0f) {
    eng::ConfigTiro t;
    t.dano = dano;
    t.velocidade = vel;
    t.raio = 0.14f;
    t.mascaraImpacto = jogo::camada::PAREDE | jogo::camada::JOGADOR;
    auto* p = m.cena.criar<eng::Projetil>(de, para - de, t);
    m.cena.atualizar(DT);  // entra na cena (e anda um passo)
    return p;
}

static void apertarGolpe() { stub::mouse[MOUSE_BUTTON_RIGHT] = true; }

static void teste_katana_reflete_tiro_proximo() {
    std::printf("katana: o golpe reflete o tiro proximo e machuca quem atirou\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    rodar(m, 2);
    const float vida = m.j->vida();
    auto* alvo = m.cena.criar<Alvo>(col::Vec2{-8, 0}, 10.0f);
    m.j->definirMira(col::Vec2{-8, 0});
    rodar(m, 1);

    // tiro vindo da direita, a 1,6 do jogador, apontando para ele
    tiroInimigo(m, col::Vec2{3.0f, 0}, col::Vec2{0, 0}, 1.0f, 10.0f);
    rodar(m, 8);  // chega perto (~1,7 de distancia, dentro do raio de 1,9) mas ainda nao bateu
    VERIFICAR(perto(m.j->vida(), vida));
    apertarGolpe();
    rodar(m, 1);
    VERIFICAR(m.j->tirosRefletidos() == 1);
    VERIFICAR(m.j->estaminaKatana() > 0.65f);  // refletir a bala recarrega a estamina
    float refletidoDano = 0.0f;
    m.cena.paraCada<eng::Projetil>([&](eng::Projetil& p) {
        VERIFICAR(p.refletido());
        VERIFICAR(p.direcao().x < -0.99f);  // vai para onde o mouse esta
        refletidoDano = 1.0f;
    });
    VERIFICAR(refletidoDano == 1.0f);
    rodar(m, 60);
    VERIFICAR(perto(m.j->vida(), vida));                       // o jogador nao levou nada
    VERIFICAR(perto(alvo->vida(), 8.0f, 0.01f));  // dano do tiro (1) x 2 = 2
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);            // o tiro sumiu ao acertar
}

static void teste_katana_tiro_longe_nao_reflete() {
    std::printf("katana: tiro longe nao e refletido e acerta o jogador\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    rodar(m, 2);
    const float vida = m.j->vida();
    tiroInimigo(m, col::Vec2{8, 0}, col::Vec2{0, 0});
    apertarGolpe();
    rodar(m, 1);
    VERIFICAR(m.j->tirosRefletidos() == 0);
    rodar(m, 60);
    VERIFICAR(m.j->vida() < vida);
}

static void teste_katana_acerto_recarrega_estamina() {
    std::printf("katana: acertar inimigo devolve estamina\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    auto* alvo = m.cena.criar<Alvo>(col::Vec2{-1.5f, 0}, 10.0f);
    m.j->definirMira(col::Vec2{-1.5f, 0});
    rodar(m, 2);
    apertarGolpe();
    rodar(m, 1);
    VERIFICAR(perto(alvo->vida(), 7.0f));
    VERIFICAR(m.j->estaminaKatana() > 0.65f);  // consome 0,34 e recupera 0,48 no acerto
}

static void teste_katana_tiro_proprio_nao_reflete() {
    std::printf("katana: nao reflete tiro proprio nem o mesmo tiro duas vezes; morto nao corta\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    rodar(m, 2);
    m.j->definirMira(col::Vec2{6, 0});
    // tiro do proprio jogador (mascara de inimigo, nao acerta o jogador) perto dele
    eng::ConfigTiro t;
    t.velocidade = 2.0f;
    t.mascaraImpacto = jogo::camada::PAREDE | jogo::camada::INIMIGO;
    auto* meu = m.cena.criar<eng::Projetil>(col::Vec2{1.0f, 0}, col::Vec2{1, 0}, t);
    rodar(m, 1);
    apertarGolpe();
    rodar(m, 3);
    stub::mouse[MOUSE_BUTTON_RIGHT] = false;  // para de gastar estamina enquanto o teste espera
    VERIFICAR(m.j->tirosRefletidos() == 0 && !meu->refletido());

    // o mesmo tiro inimigo so e refletido uma vez
    rodar(m, 30);
    auto* inimigo = tiroInimigo(m, col::Vec2{3.0f, 0}, col::Vec2{0, 0}, 1.0f, 4.0f);
    VERIFICAR(inimigo != nullptr);
    rodar(m, 30);
    apertarGolpe();
    rodar(m, 1);
    const int antes = m.j->tirosRefletidos();
    VERIFICAR(antes == 1);
    rodar(m, 5);
    VERIFICAR(m.j->tirosRefletidos() == antes);

    // jogador morto nao reflete
    comecar();
    Mundo n;
    n.j->receberDano(1000.0f, col::Vec2{});
    rodar(n, 2);
    apertarGolpe();
    rodar(n, 2);
    VERIFICAR(n.j->tirosRefletidos() == 0);
}

static void teste_katana_sem_mira_nao_golpea() {
    std::printf("katana: sem mira (mouse em cima) nao golpeia e nao reflete\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    rodar(m, 2);
    const float vida = m.j->vida();
    m.j->definirMira(col::Vec2{0, 0});  // mouse em cima do jogador: sem mira
    tiroInimigo(m, col::Vec2{0, 3.0f}, col::Vec2{0, 0});
    rodar(m, 8);
    apertarGolpe();
    rodar(m, 1);
    VERIFICAR(m.j->tirosRefletidos() == 0);  // nao houve golpe
    rodar(m, 30);
    VERIFICAR(m.j->vida() < vida);           // o tiro acerta
}

static void teste_arma_do_jogador() {
    std::printf("arma: botao esquerdo atira e o tiro acerta o alvo; direito nao atira\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    m.j->definirMira(col::Vec2{0, -15});
    rodar(m, 2);
    m.cena.criar<Alvo>(col::Vec2{0, -6}, 3.0f);
    stub::mouse[MOUSE_BUTTON_LEFT] = true;
    int maxProj = 0;
    bool animouTiro = false;
    for (int i = 0; i < 120 && m.cena.contar<Alvo>() > 0; ++i) {
        rodar(m, 1);
        maxProj = std::max(maxProj, m.cena.contar<eng::Projetil>());
        animouTiro = animouTiro || m.j->sprite().frame % 8 >= 6;
    }
    VERIFICAR(animouTiro);  // a pistola aparece junto com o clarão do disparo
    stub::mouse[MOUSE_BUTTON_LEFT] = false;
    VERIFICAR(maxProj > 0);
    VERIFICAR(m.cena.contar<Alvo>() == 0);  // 3 de vida, 1 de dano por tiro
    rodar(m, 60);
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);
    stub::mouse[MOUSE_BUTTON_RIGHT] = true;  // o direito e da catana, nao atira
    rodar(m, 10);
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);
    stub::mouse[MOUSE_BUTTON_RIGHT] = false;
}

static void apertarDash() { stub::toques[KEY_LEFT_SHIFT] = true; }

static void teste_dash() {
    std::printf("dash: arranque rapido, direcao travada, mira como fallback e recarga\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    m.j->definirMira(col::Vec2{0, -15});
    rodar(m, 2);
    VERIFICAR(!m.j->dashando());
    VERIFICAR(perto(m.j->prontidaDash(), 1.0f));

    const float x0 = m.j->pos().x, y0 = m.j->pos().y;
    stub::teclas[KEY_D] = true;
    apertarDash();
    rodar(m, 1);
    VERIFICAR(m.j->dashando());
    VERIFICAR(m.j->prontidaDash() < 0.5f);  // a recarga comecou

    // Trocar a tecla no meio do dash nao muda a direcao (o arranque e travado).
    stub::teclas[KEY_D] = false;
    stub::teclas[KEY_A] = true;
    rodar(m, 5);
    stub::teclas[KEY_A] = false;
    rodar(m, 7);
    VERIFICAR(!m.j->dashando());
    const float andou = m.j->pos().x - x0;
    VERIFICAR(andou > 3.2f && andou < 4.2f);  // bem mais que andar (~1,1 no mesmo tempo)
    VERIFICAR(perto(m.j->pos().y, y0, 0.01f));
    VERIFICAR(direcaoOitoDoSprite(*m.j) == 4 && !m.j->sprite().espelhar);  // segue mirando para cima

    // Em recarga, apertar de novo nao da outro dash.
    rodar(m, 2);
    apertarDash();
    rodar(m, 1);
    VERIFICAR(!m.j->dashando());

    // Depois da recarga, parado, o dash vai na direcao da mira (mouse).
    rodar(m, 50);
    VERIFICAR(perto(m.j->prontidaDash(), 1.0f));
    const col::Vec2 antes = m.j->pos();
    m.j->definirMira(antes + col::Vec2{0, -15});
    apertarDash();
    rodar(m, 12);
    VERIFICAR(!m.j->dashando());
    VERIFICAR(antes.y - m.j->pos().y > 3.2f);   // foi para a mira (y negativo)
    VERIFICAR(perto(m.j->pos().x, antes.x, 0.01f));
    VERIFICAR(vistaDoSprite(*m.j) == 1);        // de costas
}

static void teste_dash_nao_atravessa_parede() {
    std::printf("dash: respeita a colisao e para na parede\n");
    comecar();
    Mundo m;
    const float parede = jogo::cfg::SALA_PROFUNDIDADE * 0.5f;  // face interna da parede Sul
    m.j->teletransportar(col::Vec2{5.0f, parede - 2.0f});      // longe do vao da porta
    rodar(m, 2);
    stub::teclas[KEY_S] = true;
    apertarDash();
    rodar(m, 20);
    stub::teclas[KEY_S] = false;
    VERIFICAR(m.j->pos().y <= parede - jogo::cfg::JOGADOR_RAIO + 0.02f);
    VERIFICAR(m.j->pos().y > parede - 1.0f);  // chegou perto da parede
}

static void teste_catana() {
    std::printf("catana: corta em arco na frente, com alcance, recarga e sem mira\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    m.j->definirMira(col::Vec2{15, 0});  // mira para +x
    rodar(m, 2);
    auto* frente     = m.cena.criar<Alvo>(col::Vec2{1.5f, 0.0f}, 100.0f);
    auto* diagonal   = m.cena.criar<Alvo>(col::Vec2{1.2f, 1.0f}, 100.0f);  // ~40 graus: dentro
    auto* tras       = m.cena.criar<Alvo>(col::Vec2{-1.5f, 0.0f}, 100.0f);
    auto* longe      = m.cena.criar<Alvo>(col::Vec2{3.5f, 0.0f}, 100.0f);  // fora do alcance
    auto* foraDoArco = m.cena.criar<Alvo>(col::Vec2{0.3f, 1.5f}, 100.0f);  // ~79 graus: fora
    m.cena.criar<Alvo>(col::Vec2{1.6f, -0.6f}, 3.0f);                     // morre num corte só
    rodar(m, 1);

    stub::mouse[MOUSE_BUTTON_RIGHT] = true;
    rodar(m, 1);
    VERIFICAR(perto(frente->vida(), 97.0f));
    VERIFICAR(perto(diagonal->vida(), 97.0f));
    VERIFICAR(perto(tras->vida(), 100.0f));
    VERIFICAR(perto(longe->vida(), 100.0f));
    VERIFICAR(perto(foraDoArco->vida(), 100.0f));
    VERIFICAR(m.cena.contar<Alvo>() == 5);  // 6 criados, o fraco morreu

    // recarga: segurando o botao, nao corta de novo em 10 quadros...
    rodar(m, 10);
    VERIFICAR(perto(frente->vida(), 97.0f));
    // ...mas corta depois da cadencia (0,35 s = 21 quadros)
    rodar(m, 12);
    VERIFICAR(perto(frente->vida(), 94.0f));
    stub::mouse[MOUSE_BUTTON_RIGHT] = false;

    // sem mira (mouse em cima do jogador) nao corta
    m.j->definirMira(m.j->pos());
    rodar(m, 30);
    const float vidaAntes = frente->vida();
    stub::mouse[MOUSE_BUTTON_RIGHT] = true;
    rodar(m, 5);
    VERIFICAR(perto(frente->vida(), vidaAntes));
    stub::mouse[MOUSE_BUTTON_RIGHT] = false;
}

static void teste_catana_nao_corta_pela_parede() {
    std::printf("catana: nao corta inimigo atras da parede\n");
    comecar();
    Mundo m;
    m.j->teletransportar(col::Vec2{0, 0});
    m.j->definirMira(col::Vec2{15, 0});
    rodar(m, 2);
    m.cena.criar<eng::Bloco>(col::Vec2{1.0f, 0.0f}, 0.4f, 2.0f, 2.0f, GRAY, jogo::camada::PAREDE);
    auto* atras = m.cena.criar<Alvo>(col::Vec2{1.8f, 0.0f}, 100.0f);
    rodar(m, 1);
    stub::mouse[MOUSE_BUTTON_RIGHT] = true;
    rodar(m, 1);
    VERIFICAR(perto(atras->vida(), 100.0f));
    stub::mouse[MOUSE_BUTTON_RIGHT] = false;
}

static void teste_tiro_acerta_alvo() {
    std::printf("tiro: acerta o alvo e some\n");
    comecar();
    Mundo m;
    m.cena.criar<Alvo>(col::Vec2{0, -3}, 1.0f);
    eng::ConfigTiro t;
    t.dano = 1.0f;
    t.velocidade = 24.0f;
    t.raio = 0.12f;
    t.mascaraImpacto = jogo::camada::PAREDE | jogo::camada::INIMIGO;
    m.cena.criar<eng::Projetil>(col::Vec2{0, 0}, col::Vec2{0, -1}, t);
    m.cena.atualizar(DT);
    VERIFICAR(m.cena.contar<eng::Projetil>() == 1);
    rodar(m, 30);
    VERIFICAR(m.cena.contar<Alvo>() == 0);       // 1 de vida, 1 de dano
    VERIFICAR(m.cena.contar<eng::Projetil>() == 0);
}

static void teste_tiro_para_na_parede() {
    std::printf("tiro: nunca atravessa a parede\n");
    comecar();
    Mundo m;
    stub::teclas[KEY_D] = true;
    rodar(m, 60);  // fora do eixo da porta
    stub::teclas[KEY_D] = false;
    const float x = m.j->pos().x;
    eng::ConfigTiro t;
    t.dano = 1.0f;
    t.velocidade = 24.0f;
    t.raio = 0.12f;
    t.alcance = 40.0f;
    t.mascaraImpacto = jogo::camada::PAREDE;
    m.cena.criar<eng::Projetil>(col::Vec2{x, m.j->pos().y}, col::Vec2{0, 1}, t);  // rumo ao Sul
    float maxZ = -1e9f;
    int vistos = 0;
    for (int i = 0; i < 150; ++i) {
        rodar(m, 1);
        m.cena.paraCada<eng::Projetil>([&](eng::Projetil& p) {
            maxZ = std::max(maxZ, p.pos().y);
            ++vistos;
        });
    }
    VERIFICAR(vistos > 10);
    VERIFICAR(maxZ < 8.0f);   // o centro do tiro nunca passa da face da parede
    VERIFICAR(maxZ > 7.0f);   // mas chega perto dela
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
    auto* e = m.cena.criar<jogo::Inimigo>(col::Vec2{8, 3}, jogo::bandido());
    float v0 = m.j->vida();
    int maxProj = 0;
    bool animouTiro = false;
    for (int i = 0; i < 600; ++i) {
        rodar(m, 1);
        maxProj = std::max(maxProj, m.cena.contar<eng::Projetil>());
        animouTiro = animouTiro || e->sprite().frame % 6 >= 4;
    }
    VERIFICAR(maxProj > 0);
    VERIFICAR(animouTiro);  // mira o revólver e mostra o clarão
    VERIFICAR(m.j->vida() < v0);
    float d = col::comprimento(e->pos() - m.j->pos());
    VERIFICAR(d > 3.5f && d < 9.0f);
}

static void teste_jogador_morre() {
    std::printf("jogador: morre sem sumir, para de agir e os inimigos o deixam em paz\n");
    comecar();
    Mundo m;
    m.cena.criar<jogo::Inimigo>(col::Vec2{8, 3}, jogo::bandido());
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
    const col::Vec2 pontos[] = {{7, 3}, {8, 3}, {7, 4}, {8, 4}, {6, 3}, {6, 4}};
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

static void teste_eventos_de_contato() {
    std::printf("cena: contatos chegam em aoColidir\n");
    comecar();
    Mundo m;
    auto* z = m.cena.criar<Zona>(col::Vec2{5, 0}, 1.5f);
    m.cena.atualizar(DT);
    VERIFICAR(z->n[0] == 0);
    stub::teclas[KEY_D] = true;
    rodar(m, 100);  // o jogador atravessa a zona e para depois dela
    VERIFICAR(z->n[0] == 1 && z->n[2] == 1);
    VERIFICAR(z->n[1] > 0);
    VERIFICAR(dynamic_cast<jogo::Jogador*>(z->ultimo) != nullptr);
    stub::teclas[KEY_D] = false;
    stub::teclas[KEY_A] = true;
    rodar(m, 200);  // volta atravessando a zona de novo
    VERIFICAR(z->n[0] == 2 && z->n[2] == 2);
}

static void teste_desenho() {
    std::printf("cena e andar: desenho nao quebra\n");
    comecar();
    Mundo m;
    m.cena.criar<jogo::Inimigo>(col::Vec2{8, 3}, jogo::bandido());
    rodar(m, 30);
    Camera3D cam{};
    cam.position = {0, 14, 10};
    stub::chamadasDeDesenho = 0;
    stub::verticesDesenhados = 0;
    m.andar.desenharChao();
    VERIFICAR(stub::verticesDesenhados == 24 * static_cast<long>(m.andar.salas().size()));  // chão texturizado
    m.cena.desenhar(cam, 0.5f);
    m.cena.desenharHud(cam);
    m.cena.desenharColisoes();
    m.andar.desenharMinimapa(1260, 20);
    VERIFICAR(stub::chamadasDeDesenho > 30);
}

static void teste_desenho_texturizado() {
    std::printf("desenho: bloco e porta com textura\n");
    comecar();
    eng::Bitmap bmp(8, 8);
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            bmp.colocar(x, y, eng::Rgba{static_cast<std::uint8_t>(x * 20),
                                       static_cast<std::uint8_t>(y * 20), 90, 255});
    eng::Textura tex = eng::criarTexturaDeBitmap(bmp);
    VERIFICAR(stub::texturasVivas == 1);
    {
        eng::Cena cena(1);
        eng::Bloco* b = cena.criar<eng::Bloco>(col::Vec2{0, 0}, 2.0f, 2.0f, 2.0f, WHITE, 1u);
        cena.atualizar(0.0f);  // a entidade criada entra na cena
        Camera3D cam{};
        stub::verticesDesenhados = 0;
        cena.desenhar(cam, 0.0f);  // sem textura: cubo colorido
        VERIFICAR(stub::verticesDesenhados == 0);

        b->definirTextura(&tex, 2.0f);
        stub::verticesDesenhados = 0;
        cena.desenhar(cam, 0.0f);
        VERIFICAR(stub::verticesDesenhados == 24);  // 6 faces x 4 vértices

        eng::Porta* p = cena.criar<eng::Porta>(col::Vec2{5, 0}, 4.0f, 2.0f, 2.5f, WHITE, 1u);
        p->definirTextura(&tex, 2.0f);
        p->fechar();
        stub::verticesDesenhados = 0;
        p->desenhar(cam, 0.0f);
        VERIFICAR(stub::verticesDesenhados == 24);
        p->abrir();
        stub::verticesDesenhados = 0;
        p->desenhar(cam, 0.0f);
        VERIFICAR(stub::verticesDesenhados == 0);  // aberta: só a faixa no chão
    }
    VERIFICAR(stub::texturasVivas == 1);  // a cena não é dona da textura
}

static float ponto3(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vector3 menos3(Vector3 a, Vector3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vector3 cruz3(Vector3 a, Vector3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static void teste_caixa_texturizada() {
    std::printf("desenho: caixa texturizada tem as 6 faces viradas para fora\n");
    comecar();
    eng::Bitmap bmp(4, 4);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x) bmp.colocar(x, y, eng::Rgba{40, 60, 80, 255});
    eng::Textura tex = eng::criarTexturaDeBitmap(bmp);

    const Vector3 centro{2.0f, 1.0f, -3.0f};
    const Vector3 tamanho{4.0f, 2.0f, 6.0f};
    eng::desenharCaixaTexturizada(tex, centro, tamanho, 2.0f);
    VERIFICAR(stub::nVerticesRlgl == 24);  // 6 faces x 4 vértices

    for (int f = 0; f < 6; ++f) {
        const Vector3 a = stub::verticesRlgl[f * 4 + 0];
        const Vector3 b = stub::verticesRlgl[f * 4 + 1];
        const Vector3 c = stub::verticesRlgl[f * 4 + 2];
        const Vector3 d = stub::verticesRlgl[f * 4 + 3];
        const Vector3 normal = cruz3(menos3(b, a), menos3(c, a));
        const Vector3 meioDaFace{(a.x + b.x + c.x + d.x) * 0.25f - centro.x,
                                 (a.y + b.y + c.y + d.y) * 0.25f - centro.y,
                                 (a.z + b.z + c.z + d.z) * 0.25f - centro.z};
        // Sentido anti-horário visto de fora: a normal aponta para fora da caixa
        // (o raylib usa backface culling, uma face invertida some).
        VERIFICAR(ponto3(normal, meioDaFace) > 0.0f);

        // A textura cobre a face toda: as coordenadas de textura variam nos dois eixos.
        float minU = stub::texcoordsRlgl[f * 4].x, maxU = minU;
        float minV = stub::texcoordsRlgl[f * 4].y, maxV = minV;
        for (int k = 1; k < 4; ++k) {
            const Vector2 uv = stub::texcoordsRlgl[f * 4 + k];
            minU = std::min(minU, uv.x); maxU = std::max(maxU, uv.x);
            minV = std::min(minV, uv.y); maxV = std::max(maxV, uv.y);
        }
        VERIFICAR(maxU - minU > 1e-4f);
        VERIFICAR(maxV - minV > 1e-4f);
    }
}

static void teste_texturas_do_andar() {
    std::printf("andar: texturas do tema e liberacao antes da janela\n");
    comecar();
    {
        Mundo m;
        VERIFICAR(stub::texturasVivas >= 4);  // parede, chão, porta e jogador
        m.andar.encerrar();
        VERIFICAR(stub::texturasVivas == 1);  // só a textura do jogador
    }
    VERIFICAR(stub::texturasVivas == 0);
}

// ------------------------------------------------------------------- andares
static void teste_estrutura_do_andar() {
    std::printf("andar: salas, portas e paredes batem com o layout\n");
    for (int numero = 1; numero <= 8; ++numero) {
        for (unsigned semente = 1; semente <= 25; ++semente) {
            comecar();
            Mundo m(semente, numero);
            const auto& salas = m.andar.salas();
            const int n = static_cast<int>(salas.size());
            VERIFICAR(n == Andar::quantidadeDeSalas(numero));
            VERIFICAR(salas[0].estado == Andar::Estado::Limpa);
            VERIFICAR(perto(m.j->pos().x, 0.0f) && perto(m.j->pos().y, 0.0f));
            VERIFICAR(m.andar.salaDoJogador() == 0);
            VERIFICAR(m.andar.totalSalas() == n - 1 && m.andar.salasLimpas() == 0);

            int arestas = 0;
            for (int i = 0; i < n; ++i) {
                for (int lado = 0; lado < eng::kLados; ++lado) {
                    eng::Porta* p = salas[i].portas[lado];
                    VERIFICAR((p != nullptr) == salas[i].layout.conexao[lado]);
                    if (!p) continue;
                    ++arestas;
                    VERIFICAR(!p->fechada());
                    const int j = vizinhoDe(m.andar, i, lado);
                    VERIFICAR(j >= 0 && salas[j].portas[eng::ladoOposto(lado)] == p);  // dividida
                    if (j >= 0) {  // a porta fica na metade do caminho entre as duas salas
                        VERIFICAR(perto(p->pos().x, (salas[i].centro.x + salas[j].centro.x) * 0.5f));
                        VERIFICAR(perto(p->pos().y, (salas[i].centro.y + salas[j].centro.y) * 0.5f));
                    }
                }
            }
            VERIFICAR(arestas == 2 * (n - 1));
            VERIFICAR(m.cena.contar<eng::Porta>() == n - 1);
            VERIFICAR(contarPortasFechadas(m.andar) == 0);

            // o início é a única sala sem inimigos e sem obstáculos; as outras ficam em volta
            VERIFICAR(m.andar.inimigosRestantes() == 0);
        }
    }
}

static void teste_determinismo_do_andar() {
    std::printf("andar: mesma semente, mesmo mundo\n");
    auto impressao = [](unsigned semente, int numero) {
        comecar();
        Mundo m(semente, numero);
        double soma = 0.0;
        int corpos = 0;
        m.cena.colisao().paraCadaCorpo([&](col::Id, const col::Corpo& c) {
            ++corpos;
            soma += c.pos.x * 1.37 + c.pos.y * 2.11 + (c.forma.tipo == col::Forma::Tipo::Caixa
                                                           ? c.forma.meio.x * 0.7 + c.forma.meio.y * 0.3
                                                           : c.forma.raio);
        });
        return std::make_pair(corpos, soma);
    };
    for (unsigned s = 1; s <= 10; ++s) VERIFICAR(impressao(s, 3) == impressao(s, 3));
    int diferentes = 0;
    for (unsigned s = 1; s <= 10; ++s) diferentes += (impressao(s, 3) != impressao(s + 100, 3));
    VERIFICAR(diferentes >= 8);
}

// Marca como alcançável tudo o que dá para andar (em passos de 0,5) a partir de `origem`.
static std::vector<bool> inundar(eng::Cena& cena, col::Vec2 centro, col::Vec2 origem, int& nx,
                                 int& nz) {
    const float passo = 0.5f;
    const int meioX = static_cast<int>((jogo::cfg::SALA_LARGURA * 0.5f - 0.5f) / passo);        // 21
    const int meioZ = static_cast<int>((jogo::cfg::SALA_PROFUNDIDADE * 0.5f - 0.5f) / passo);   // 15
    nx = 2 * meioX + 1;
    nz = 2 * meioZ + 1;
    std::vector<bool> visto(static_cast<std::size_t>(nx * nz), false);
    auto indice = [&](int ix, int iz) { return static_cast<std::size_t>((iz + meioZ) * nx + (ix + meioX)); };
    auto ponto = [&](int ix, int iz) { return centro + col::Vec2{ix * passo, iz * passo}; };

    const int ox = static_cast<int>(std::lround((origem.x - centro.x) / passo));
    const int oz = static_cast<int>(std::lround((origem.y - centro.y) / passo));
    if (std::abs(ox) > meioX || std::abs(oz) > meioZ || !livre(cena, ponto(ox, oz))) return visto;

    std::vector<std::pair<int, int>> pilha{{ox, oz}};
    visto[indice(ox, oz)] = true;
    while (!pilha.empty()) {
        auto [x, z] = pilha.back();
        pilha.pop_back();
        const int dx[] = {1, -1, 0, 0}, dz[] = {0, 0, 1, -1};
        for (int k = 0; k < 4; ++k) {
            const int a = x + dx[k], b = z + dz[k];
            if (std::abs(a) > meioX || std::abs(b) > meioZ || visto[indice(a, b)]) continue;
            if (!livre(cena, ponto(a, b))) continue;
            visto[indice(a, b)] = true;
            pilha.push_back({a, b});
        }
    }
    return visto;
}

static void teste_alcance_das_salas() {
    std::printf("andar: de qualquer porta se chega a todas as outras portas e pontos de spawn\n");
    int salasVerificadas = 0, pontosVerificados = 0;
    for (int numero : {1, 4, 8}) {
        for (unsigned semente = 1; semente <= 30; ++semente) {
            comecar();
            Mundo m(semente, numero);
            for (const Andar::Sala& s : m.andar.salas()) {
                const int lado0 = primeiroLado(s);
                VERIFICAR(lado0 >= 0);
                if (lado0 < 0) continue;

                int nx = 0, nz = 0;
                const col::Vec2 origem = Andar::pontoDentroDaPorta(s, lado0);
                std::vector<bool> visto = inundar(m.cena, s.centro, origem, nx, nz);
                auto alcancou = [&](col::Vec2 p) {
                    const int ix = static_cast<int>(std::lround((p.x - s.centro.x) / 0.5f)) + 21;
                    const int iz = static_cast<int>(std::lround((p.y - s.centro.y) / 0.5f)) + 15;
                    return ix >= 0 && ix < nx && iz >= 0 && iz < nz &&
                           visto[static_cast<std::size_t>(iz * nx + ix)];
                };
                for (int lado = 0; lado < eng::kLados; ++lado) {
                    if (!s.layout.conexao[lado]) continue;
                    ++pontosVerificados;
                    VERIFICAR(alcancou(Andar::pontoDentroDaPorta(s, lado)));
                }
                if (s.layout.tipo != eng::TipoSala::Inicio) {
                    VERIFICAR(s.spawns.size() >= 6);  // sempre há onde pôr os inimigos
                    for (const col::Vec2& p : s.spawns) {
                        ++pontosVerificados;
                        VERIFICAR(alcancou(p));
                    }
                }
                ++salasVerificadas;
            }
        }
    }
    std::printf("  %d salas, %d pontos verificados\n", salasVerificadas, pontosVerificados);
}

static void teste_atravessar_portas() {
    std::printf("andar: cada porta deixa passar andando; cada parede sem porta segura\n");
    comecar();
    Mundo m(5, 4);
    int atravessadas = 0, barradas = 0;
    const int n = static_cast<int>(m.andar.salas().size());
    for (int i = 0; i < n; ++i) {
        for (int lado = 0; lado < eng::kLados; ++lado) {
            const Andar::Sala& s = m.andar.salas()[i];
            const int j = s.layout.conexao[lado] ? vizinhoDe(m.andar, i, lado) : -1;

            // começa junto da porta (ou da parede cheia), por dentro da sala i
            m.j->teletransportar(Andar::pontoDentroDaPorta(s, lado));
            m.j->definirVida(m.j->vidaMaxima());
            liberarSala(m);
            m.j->definirVida(m.j->vidaMaxima());
            stub::teclas[kTeclaDoLado[lado]] = true;
            rodar(m, 70, true);
            stub::teclas[kTeclaDoLado[lado]] = false;

            if (j >= 0) {
                ++atravessadas;
                VERIFICAR(m.andar.salaDoJogador() == j);
                if (m.andar.salaDoJogador() != j)
                    std::printf("    sala %d lado %s nao levou a sala %d\n", i, kNomesLado[lado], j);
            } else {
                ++barradas;
                VERIFICAR(m.andar.salaDoJogador() == i);
                if (m.andar.salaDoJogador() != i)
                    std::printf("    parede da sala %d lado %s deixou passar\n", i, kNomesLado[lado]);
            }
            m.j->definirVida(m.j->vidaMaxima());
            liberarSala(m);
        }
    }
    std::printf("  %d portas atravessadas, %d paredes testadas\n", atravessadas, barradas);
    VERIFICAR(atravessadas >= 2 * (n - 1));  // cada ligação, nos dois sentidos
}

static void teste_trancar_e_liberar() {
    std::printf("andar: entrar tranca as portas e faz surgir inimigos; limpar abre e cura\n");
    comecar();
    Mundo m(3, 1);
    const auto& salas = m.andar.salas();
    const int lado0 = primeiroLado(salas[0]);
    const int j = vizinhoDe(m.andar, 0, lado0);
    VERIFICAR(j > 0);

    m.j->teletransportar(Andar::pontoDentroDaPorta(salas[j], eng::ladoOposto(lado0)));
    m.j->definirVida(3.0f);
    rodar(m, 1, true);

    VERIFICAR(salas[j].estado == Andar::Estado::Ativa);
    for (int l = 0; l < eng::kLados; ++l)
        if (salas[j].portas[l]) VERIFICAR(salas[j].portas[l]->fechada());
    VERIFICAR(salas[0].portas[lado0]->fechada());  // a porta por onde entrou também
    const int quantos = m.andar.inimigosRestantes();
    VERIFICAR(quantos >= 1 && quantos <= jogo::cfg::MAX_INIMIGOS_SALA);

    float menor = 1e9f;
    m.cena.paraCada<jogo::Inimigo>([&](jogo::Inimigo& e) {
        menor = std::min(menor, col::comprimento(e.pos() - m.j->pos()));
        VERIFICAR(m.andar.salaDoJogador() == j);
    });
    VERIFICAR(menor >= jogo::cfg::DISTANCIA_MIN_SPAWN - 0.01f);  // não surgem em cima dele

    // tentar sair pelo lado da porta trancada não funciona
    stub::teclas[kTeclaDoLado[lado0]] = true;
    m.j->definirVida(m.j->vidaMaxima());
    rodar(m, 80, true);
    stub::teclas[kTeclaDoLado[lado0]] = false;
    VERIFICAR(m.andar.salaDoJogador() == j);
    VERIFICAR(salas[j].estado == Andar::Estado::Ativa);

    // não há uma segunda sala ativa nem inimigos nas outras
    int ativas = 0;
    for (const Andar::Sala& s : salas) ativas += (s.estado == Andar::Estado::Ativa) ? 1 : 0;
    VERIFICAR(ativas == 1);

    m.j->definirVida(3.0f);
    matarInimigos(m);
    rodar(m, 1, true);
    VERIFICAR(salas[j].estado == Andar::Estado::Limpa);
    for (int l = 0; l < eng::kLados; ++l)
        if (salas[j].portas[l]) VERIFICAR(!salas[j].portas[l]->fechada());
    VERIFICAR(perto(m.j->vida(), 3.0f + jogo::cfg::CURA_POR_SALA));
    VERIFICAR(m.andar.salasLimpas() == 1 && !m.andar.concluido());

    rodar(m, 60, true);  // limpa não ativa de novo, mesmo com o jogador dentro
    VERIFICAR(m.andar.inimigosRestantes() == 0);
}

static void teste_spawn_longe_do_jogador() {
    std::printf("andar: inimigos nunca surgem colados no jogador (cada sala, cada porta de entrada)\n");
    int entradas = 0;
    float menorDistancia = 1e9f;
    for (unsigned semente = 1; semente <= 30; ++semente) {
        int n = 0;
        {
            comecar();
            Mundo m(semente, 2);
            n = static_cast<int>(m.andar.salas().size());
        }
        for (int i = 1; i < n; ++i) {
            for (int lado = 0; lado < eng::kLados; ++lado) {
                comecar();
                Mundo m(semente, 2);  // mundo novo: cada sala só ativa uma vez
                const Andar::Sala& s = m.andar.salas()[i];
                if (!s.layout.conexao[lado] || s.layout.tipo == eng::TipoSala::Final) continue;
                m.j->teletransportar(Andar::pontoDentroDaPorta(s, lado));
                rodar(m, 1, true);
                VERIFICAR(s.estado == Andar::Estado::Ativa);
                m.cena.paraCada<jogo::Inimigo>([&](jogo::Inimigo& e) {
                    menorDistancia = std::min(menorDistancia, col::comprimento(e.pos() - m.j->pos()));
                });
                ++entradas;
            }
        }
    }
    std::printf("  %d entradas, menor distancia ao jogador: %.2f\n", entradas, menorDistancia);
    VERIFICAR(entradas > 100);
    VERIFICAR(menorDistancia >= jogo::cfg::DISTANCIA_MIN_SPAWN - 0.01f);
}

static void teste_sala_final_conclui() {
    std::printf("andar: o chefe guarda a sala final; derrota-lo conclui o andar\n");
    comecar();
    Mundo m(7, 3);
    const auto& salas = m.andar.salas();
    int final = -1;
    for (int i = 0; i < static_cast<int>(salas.size()); ++i)
        if (salas[i].layout.tipo == eng::TipoSala::Final) final = i;
    VERIFICAR(final > 0);

    // limpa todas as salas comuns, na ordem do índice
    for (int i = 1; i < static_cast<int>(salas.size()); ++i) {
        if (i == final) continue;
        m.j->teletransportar(Andar::pontoDentroDaPorta(salas[i], primeiroLado(salas[i])));
        m.j->definirVida(m.j->vidaMaxima());
        rodar(m, 1, true);
        VERIFICAR(salas[i].estado == Andar::Estado::Ativa);
        VERIFICAR(m.andar.inimigosRestantes() >= 1);
        liberarSala(m);
        VERIFICAR(salas[i].estado == Andar::Estado::Limpa);
    }
    VERIFICAR(!m.andar.concluido());
    VERIFICAR(m.andar.salasLimpas() == m.andar.totalSalas() - 1);

    m.j->teletransportar(Andar::pontoDentroDaPorta(salas[final], primeiroLado(salas[final])));
    m.j->definirVida(m.j->vidaMaxima());
    rodar(m, 1, true);
    VERIFICAR(salas[final].estado == Andar::Estado::Ativa);
    float maiorVida = 0.0f;
    float raioChefe = 0.0f;
    int capangas = 0;
    m.cena.paraCada<jogo::Inimigo>([&](jogo::Inimigo& e) {
        if (e.vida() > maiorVida) {
            maiorVida = e.vida();
            raioChefe = e.raio();
        }
        ++capangas;
    });
    VERIFICAR(maiorVida >= 30.0f);       // o chefe (com bônus do andar)
    VERIFICAR(raioChefe > 0.8f);
    VERIFICAR(capangas >= 3);            // e os capangas
    VERIFICAR(!m.andar.concluido());     // ainda não

    liberarSala(m);
    VERIFICAR(m.andar.concluido());
    VERIFICAR(m.andar.salasLimpas() == m.andar.totalSalas());
    VERIFICAR(contarPortasFechadas(m.andar) == 0);
}

static void teste_dificuldade_cresce() {
    std::printf("andar: inimigos mais fortes e mais numerosos nos andares seguintes\n");
    int contagem[2] = {0, 0};
    float vida[2] = {0, 0};
    const int andares[2] = {1, 6};
    for (int k = 0; k < 2; ++k) {
        comecar();
        Mundo m(11, andares[k]);
        const auto& salas = m.andar.salas();
        // primeira sala comum que não é a final, ativada de dentro
        int i = 1;
        while (i < static_cast<int>(salas.size()) && salas[i].layout.tipo == eng::TipoSala::Final) ++i;
        m.j->teletransportar(Andar::pontoDentroDaPorta(salas[i], primeiroLado(salas[i])));
        rodar(m, 1, true);
        contagem[k] = m.andar.inimigosRestantes();
        m.cena.paraCada<jogo::Inimigo>([&](jogo::Inimigo& e) {
            if (e.config().raio < 0.5f) vida[k] = e.vidaMaxima();  // um bandido
        });
    }
    VERIFICAR(contagem[1] > contagem[0]);
    VERIFICAR(vida[0] > 0.0f && vida[1] > vida[0]);
    VERIFICAR(perto(vida[0], 3.0f));
    VERIFICAR(perto(vida[1], 3.0f * (1.0f + jogo::cfg::VIDA_INIMIGO_POR_ANDAR * 5.0f), 0.01f));
}

static void teste_jogador_morto_nao_ativa_salas() {
    std::printf("andar: com o jogador morto nada acontece\n");
    comecar();
    Mundo m(4, 1);
    const auto& salas = m.andar.salas();
    m.j->definirVida(1.0f);
    m.j->receberDano(5.0f, col::Vec2{});
    VERIFICAR(m.j->morto());
    const int lado0 = primeiroLado(salas[0]);
    const int j = vizinhoDe(m.andar, 0, lado0);
    m.j->teletransportar(Andar::pontoDentroDaPorta(salas[j], eng::ladoOposto(lado0)));
    rodar(m, 30, true);
    VERIFICAR(salas[j].estado == Andar::Estado::Pendente);
    VERIFICAR(m.andar.inimigosRestantes() == 0);
}

// ---------------------------------------------------------- o jogo, pelo loop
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
        stub::toques[KEY_E] = true;  // desce assim que puder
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

// Limpa o andar inteiro por dentro (teletransportando de sala em sala) e desce com E.
class JogoDescida : public jogo::MeuJogo {
public:
    bool  concluiuAntes = false, concluiuDepois = true;
    int   andarAntes = 0, andarDepois = 0, salasDepois = 0, salasEsperadas = 0;
    float vidaDepois = 0, vidaMaxima = 0;
    bool  inicioNovo = false;
    bool  descidaFeita = false;

    void aoQuadro() override {
        if (stub::quadros == 3) {
            andarAntes = numeroDoAndar();
            const auto& salas = andar().salas();
            for (std::size_t i = 1; i < salas.size(); ++i) {
                jogador()->teletransportar(Andar::pontoDentroDaPorta(salas[i], primeiroLado(salas[i])));
                andar().atualizar();  // ativa
                cena().paraCada<jogo::Inimigo>([](jogo::Inimigo& e) { e.receberDano(1000.0f, col::Vec2{}); });
                andar().atualizar();  // limpa
            }
            concluiuAntes = andar().concluido();
            jogador()->definirVida(3.0f);
            stub::toques[KEY_E] = true;
            descidaFeita = true;
        }
        MeuJogo::aoQuadro();
        if (descidaFeita && stub::quadros == 3) {
            andarDepois = numeroDoAndar();
            salasDepois = static_cast<int>(andar().salas().size());
            salasEsperadas = Andar::quantidadeDeSalas(andarDepois);
            concluiuDepois = andar().concluido();
            vidaDepois = jogador()->vida();
            vidaMaxima = jogador()->vidaMaxima();
            inicioNovo = andar().salas()[0].estado == Andar::Estado::Limpa && andar().salasLimpas() == 0 &&
                         perto(jogador()->pos().x, 0.0f) && perto(jogador()->pos().y, 0.0f);
        }
    }
};

static void teste_descer_de_andar() {
    std::printf("jogo completo: concluir o andar e descer com E\n");
    comecar();
    stub::maxQuadros = 20;
    JogoDescida jg;
    eng::ConfigJanela cfg;
    eng::executar(cfg, jg);
    VERIFICAR(jg.andarAntes == 1);
    VERIFICAR(jg.concluiuAntes);
    VERIFICAR(jg.andarDepois == 2);
    VERIFICAR(jg.salasDepois == jg.salasEsperadas && jg.salasDepois > Andar::quantidadeDeSalas(1) - 1);
    VERIFICAR(!jg.concluiuDepois);
    VERIFICAR(jg.inicioNovo);
    VERIFICAR(perto(jg.vidaDepois, std::min(jg.vidaMaxima, 3.0f + jogo::cfg::CURA_NOVO_ANDAR)));
    VERIFICAR(stub::texturasVivasAoFechar == 0);  // a cena do andar antigo foi liberada
}

int main() {
    teste_ciclo_de_vida();
    teste_porta();
    teste_teletransportar();
    teste_interpolacao();
    teste_jogador_andar();
    teste_sprite_muda_com_a_direcao();
    teste_sprite_segue_a_mira_ao_andar();
    teste_sprite_parado_na_parede();
    teste_sprite_dos_inimigos();
    teste_animacoes_heroina_e_bandido();
    teste_katana_reflete_tiro_proximo();
    teste_katana_tiro_longe_nao_reflete();
    teste_katana_acerto_recarrega_estamina();
    teste_katana_tiro_proprio_nao_reflete();
    teste_katana_sem_mira_nao_golpea();
    teste_dash();
    teste_dash_nao_atravessa_parede();
    teste_catana();
    teste_catana_nao_corta_pela_parede();
    teste_arma_do_jogador();
    teste_tiro_acerta_alvo();
    teste_tiro_para_na_parede();
    teste_dano();
    teste_inimigo_ataca();
    teste_jogador_morre();
    teste_inimigos_nao_se_sobrepoem();
    teste_eventos_de_contato();
    teste_desenho();
    teste_desenho_texturizado();
    teste_caixa_texturizada();
    teste_texturas_do_andar();
    teste_estrutura_do_andar();
    teste_determinismo_do_andar();
    teste_alcance_das_salas();
    teste_atravessar_portas();
    teste_trancar_e_liberar();
    teste_spawn_longe_do_jogador();
    teste_sala_final_conclui();
    teste_dificuldade_cresce();
    teste_jogador_morto_nao_ativa_salas();
    teste_jogo_completo();
    teste_descer_de_andar();

    std::printf("\n%d verificacoes, %d falhas\n", g_total, g_falhas);
    return g_falhas == 0 ? 0 : 1;
}
