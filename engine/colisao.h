#pragma once
// Sistema de colisão 2D no plano do chão. Não depende do raylib.
//
// Convenção: Vec2.x = X do mundo, Vec2.y = Z do mundo (o chão é o plano XZ).
//
// Visão geral:
//   - Corpo = forma (círculo ou caixa alinhada aos eixos) + posição + camadas.
//   - Colisao guarda os corpos numa grade espacial (broad phase) e oferece:
//       mover()          move um corpo com resolução de colisão e deslize
//       varrerCirculo()  varredura de um círculo (tiros rápidos, sem atravessar paredes)
//       raycast()        raio (mira, linha de visão)
//       consultar*()     quem está numa área / dentro de um raio (explosões)
//       atualizarEventos() eventos Entrou / Ficou / Saiu (gatilhos, tiro acertou inimigo)
//
// Camadas: cada corpo tem `camada` (o que ele É) e `mascara` (com o que ele
// QUER colidir). Em mover(), varreduras e consultas, quem decide é a máscara de
// quem está agindo. Nos eventos, basta uma das máscaras bater com a camada do outro.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace col {

// ---------------------------------------------------------------- matemática
struct Vec2 {
    float x = 0.0f, y = 0.0f;
    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}
    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float k) const { return {x * k, y * k}; }
    constexpr Vec2 operator/(float k) const { return {x / k, y / k}; }
    constexpr Vec2 operator-() const { return {-x, -y}; }
    Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(Vec2 o) { x -= o.x; y -= o.y; return *this; }
};

inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float comprimento(Vec2 v) { return std::sqrt(dot(v, v)); }
inline Vec2 normalizado(Vec2 v) {
    float c = comprimento(v);
    return c > 1e-8f ? v / c : Vec2{0.0f, 0.0f};
}

inline Vec2 perpendicular(Vec2 v) { return {-v.y, v.x}; }
inline Vec2 girar(Vec2 v, float radianos) {
    float c = std::cos(radianos), s = std::sin(radianos);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

struct Aabb {
    Vec2 min, max;
};

// ------------------------------------------------------------------ camadas
// O framework não conhece as camadas do seu jogo (parede, jogador, inimigo...):
// defina-as no jogo como bits de um Mascara, ex.: constexpr Mascara PAREDE = 1u << 0;
using Mascara = std::uint32_t;
namespace camada {
constexpr Mascara NENHUMA = 0;
constexpr Mascara TODAS   = 0xFFFFFFFFu;
}  // namespace camada

// -------------------------------------------------------------------- formas
struct Forma {
    enum class Tipo : std::uint8_t { Circulo, Caixa };

    Tipo  tipo = Tipo::Circulo;
    float raio = 0.5f;            // usado se Circulo
    Vec2  meio{0.5f, 0.5f};       // usado se Caixa: metade da largura e da altura

    static Forma circulo(float r) {
        Forma f;
        f.tipo = Tipo::Circulo;
        f.raio = r;
        return f;
    }
    // largura e altura TOTAIS (a caixa fica centrada na posição do corpo)
    static Forma caixa(float largura, float altura) {
        Forma f;
        f.tipo = Tipo::Caixa;
        f.meio = {largura * 0.5f, altura * 0.5f};
        return f;
    }
};

Aabb aabbDe(const Forma& f, Vec2 pos);

// Resultado do teste entre duas formas.
// `normal` aponta de B para A (é a direção em que A deve ser empurrado).
struct Contato {
    Vec2  normal;
    float profundidade = 0.0f;
};

// Testa a sobreposição de A (forma fa em pa) com B (forma fb em pb).
bool testarContato(const Forma& fa, Vec2 pa, const Forma& fb, Vec2 pb, Contato& saida);

// --------------------------------------------------------------------- corpos
// Identificador seguro: se o corpo for removido e o espaço reaproveitado,
// o Id antigo deixa de ser válido (obter() devolve nullptr).
struct Id {
    std::uint32_t indice  = 0xFFFFFFFFu;
    std::uint32_t geracao = 0;
    bool valido() const { return indice != 0xFFFFFFFFu; }
    bool operator==(const Id& o) const { return indice == o.indice && geracao == o.geracao; }
    bool operator!=(const Id& o) const { return !(*this == o); }
};

struct Celulas {  // intervalo de células da grade que o corpo ocupa
    int x0 = 0, y0 = 0, x1 = -1, y1 = -1;
    bool operator==(const Celulas& o) const {
        return x0 == o.x0 && y0 == o.y0 && x1 == o.x1 && y1 == o.y1;
    }
};

struct Corpo {
    Forma   forma = Forma::circulo(0.5f);
    Vec2    pos;
    Mascara camada  = camada::NENHUMA;  // o que este corpo é (defina no seu jogo)
    Mascara mascara = camada::TODAS;   // com o que ele quer colidir
    bool    sensor    = false;  // sem resposta física: só gera eventos (zonas, gatilhos)
    bool    notificar = false;  // participa de atualizarEventos()
    void*   usuario   = nullptr;  // ponteiro livre para o seu jogo (entidade, etc.)

    // --- interno: gerenciado pela Colisao, não mexa ---
    bool          ativo   = false;
    std::uint32_t geracao = 0;
    Celulas       celulas;
    mutable std::uint32_t carimbo = 0;
};

// ---------------------------------------------------------------- resultados
struct ResultadoMovimento {
    bool  colidiu = false;  // houve algum empurrão por colisão
    Vec2  normal;           // direção média do empurrão (zero se não colidiu)
    Id    outro;            // primeiro corpo tocado
    Vec2  posFinal;         // posição do corpo depois do movimento
};

struct Impacto {
    bool  acertou = false;
    float t = 1.0f;         // fração do deslocamento percorrida até o impacto (0..1)
    float distancia = 0.0f; // distância percorrida até o impacto
    Vec2  ponto;            // centro do círculo no momento do impacto
                            // (no raycast, raio 0, é o próprio ponto atingido)
    Vec2  normal;           // normal da superfície atingida
    Id    id;               // corpo atingido
};

struct Evento {
    enum class Tipo : std::uint8_t { Entrou, Ficou, Saiu };
    Tipo tipo;
    Id   a, b;  // `a` é quem notifica; se os dois notificam, `a` é o mais antigo
};

// -------------------------------------------------------------------- mundo
class Colisao {
public:
    explicit Colisao(float tamanhoCelula = 2.0f);

    Id     criar(const Corpo& corpo);
    void   remover(Id id);
    void   limpar();
    Corpo*       obter(Id id);
    const Corpo* obter(Id id) const;

    // Muda a posição sem checar colisão (spawn, teleporte).
    void teletransportar(Id id, Vec2 pos);

    // Move o corpo por `delta`, empurrando-o para fora de tudo o que sua máscara
    // enxerga. Em paredes, o componente paralelo é mantido (deslize).
    // Dividido em passos menores que o tamanho do corpo: não atravessa paredes finas.
    ResultadoMovimento mover(Id id, Vec2 delta);

    // Varre um círculo de `origem` até `origem + delta` e devolve o primeiro impacto.
    // Ideal para projéteis: nunca atravessa nada, mesmo muito rápido.
    Impacto varrerCirculo(Vec2 origem, Vec2 delta, float raio, Mascara mascara,
                          Id ignorar = {}, bool incluirSensores = false) const;

    // Raio de espessura zero. `direcao` não precisa estar normalizada.
    Impacto raycast(Vec2 origem, Vec2 direcao, float distancia, Mascara mascara,
                    Id ignorar = {}, bool incluirSensores = false) const;

    // Corpos cuja caixa envolvente toca `area` (rápido, aproximado).
    void consultarArea(const Aabb& area, Mascara mascara, std::vector<Id>& saida,
                       Id ignorar = {}) const;
    // Corpos que realmente tocam o círculo (exato). Bom para explosões.
    void consultarCirculo(Vec2 centro, float raio, Mascara mascara, std::vector<Id>& saida,
                          Id ignorar = {}) const;

    // Chame uma vez por passo de simulação, depois de mover tudo.
    // A lista devolvida vale até a próxima chamada.
    // Se um corpo é removido, o par aparece como Saiu no próximo chamado.
    const std::vector<Evento>& atualizarEventos();

    // Percorre todos os corpos ativos: f(Id, const Corpo&). Útil para desenho de debug.
    template <class F>
    void paraCadaCorpo(F&& f) const {
        for (std::uint32_t i = 0; i < corpos_.size(); ++i) {
            if (corpos_[i].ativo) f(Id{i, corpos_[i].geracao}, corpos_[i]);
        }
    }

private:
    using ParChave = std::pair<std::uint64_t, std::uint64_t>;

    Celulas celulasDe(const Aabb& a) const;
    static std::uint64_t chave(int cx, int cy);
    void inserirNaGrade(std::uint32_t slot);
    void removerDaGrade(std::uint32_t slot);
    void reinserir(std::uint32_t slot);
    void coletar(const Aabb& area, std::vector<std::uint32_t>& saida) const;
    void resolverPenetracao(std::uint32_t slot, ResultadoMovimento& res, Vec2& somaNormais);
    bool varrerContraCorpo(Vec2 origem, Vec2 delta, float raio, const Corpo& o,
                           float& t, Vec2& normal) const;
    Id idDe(std::uint32_t slot) const { return Id{slot, corpos_[slot].geracao}; }
    std::uint64_t chaveId(std::uint32_t slot) const {
        return (static_cast<std::uint64_t>(corpos_[slot].geracao) << 32) | slot;
    }

    float inv_;  // 1 / tamanho da célula
    std::vector<Corpo>          corpos_;
    std::vector<std::uint32_t>  livres_;
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> grade_;

    mutable std::uint32_t carimbo_ = 0;
    std::vector<std::uint32_t> tmp_;

    std::vector<ParChave> anteriores_, atuais_;
    std::vector<Evento>   eventos_;
};

}  // namespace col
