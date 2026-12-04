#include "engine/colisao.h"

#include <algorithm>

namespace col {

namespace {

constexpr float kFolga = 1e-4f;  // folga após empurrar, para não ficar "grudado"
constexpr int   kMaxPassos = 512;
constexpr int   kIteracoes = 4;

inline float sinalDe(float v) { return v < 0.0f ? -1.0f : 1.0f; }
inline float limitar(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

Aabb unir(const Aabb& a, const Aabb& b) {
    return {{std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y)},
            {std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y)}};
}

bool circuloCirculo(Vec2 pa, float ra, Vec2 pb, float rb, Contato& k) {
    Vec2  d = pa - pb;
    float r = ra + rb;
    float d2 = dot(d, d);
    if (d2 >= r * r) return false;
    float dist = std::sqrt(d2);
    k.normal = dist > 1e-6f ? d / dist : Vec2{1.0f, 0.0f};
    k.profundidade = r - dist;
    return true;
}

// Círculo (centro pc) contra caixa (centro pb, meias-medidas h).
// A normal aponta da caixa para o círculo.
bool circuloCaixa(Vec2 pc, float r, Vec2 pb, Vec2 h, Contato& k) {
    Vec2 d = pc - pb;
    Vec2 maisPerto{limitar(d.x, -h.x, h.x), limitar(d.y, -h.y, h.y)};
    Vec2 diff = d - maisPerto;
    float d2 = dot(diff, diff);

    if (d2 > 1e-12f) {  // centro fora da caixa
        if (d2 >= r * r) return false;
        float dist = std::sqrt(d2);
        k.normal = diff / dist;
        k.profundidade = r - dist;
        return true;
    }

    // Centro dentro da caixa (ou na borda): sai pelo lado mais curto.
    float px = h.x - std::fabs(d.x);
    float py = h.y - std::fabs(d.y);
    if (px < py) {
        k.normal = {sinalDe(d.x), 0.0f};
        k.profundidade = px + r;
    } else {
        k.normal = {0.0f, sinalDe(d.y)};
        k.profundidade = py + r;
    }
    return k.profundidade > 0.0f;
}

bool caixaCaixa(Vec2 pa, Vec2 ha, Vec2 pb, Vec2 hb, Contato& k) {
    Vec2  d = pa - pb;
    float ox = ha.x + hb.x - std::fabs(d.x);
    float oy = ha.y + hb.y - std::fabs(d.y);
    if (ox <= 0.0f || oy <= 0.0f) return false;
    if (ox < oy) {
        k.normal = {sinalDe(d.x), 0.0f};
        k.profundidade = ox;
    } else {
        k.normal = {0.0f, sinalDe(d.y)};
        k.profundidade = oy;
    }
    return true;
}

// Raio (origem o, deslocamento d) contra círculo (centro c, raio R).
// Se já começa dentro, devolve t = 0.
bool raioContraCirculo(Vec2 o, Vec2 d, Vec2 c, float R, float& t) {
    float a = dot(d, d);
    if (a < 1e-12f) return false;
    Vec2  m = o - c;
    float cc = dot(m, m) - R * R;
    if (cc <= 0.0f) {
        t = 0.0f;
        return true;
    }
    float b = dot(m, d);
    if (b >= 0.0f) return false;  // afastando-se
    float disc = b * b - a * cc;
    if (disc < 0.0f) return false;
    t = (-b - std::sqrt(disc)) / a;
    return t <= 1.0f;
}

}  // namespace

// ------------------------------------------------------------------ geometria
Aabb aabbDe(const Forma& f, Vec2 p) {
    if (f.tipo == Forma::Tipo::Circulo) {
        return {{p.x - f.raio, p.y - f.raio}, {p.x + f.raio, p.y + f.raio}};
    }
    return {{p.x - f.meio.x, p.y - f.meio.y}, {p.x + f.meio.x, p.y + f.meio.y}};
}

bool testarContato(const Forma& fa, Vec2 pa, const Forma& fb, Vec2 pb, Contato& k) {
    using T = Forma::Tipo;
    if (fa.tipo == T::Circulo) {
        if (fb.tipo == T::Circulo) return circuloCirculo(pa, fa.raio, pb, fb.raio, k);
        return circuloCaixa(pa, fa.raio, pb, fb.meio, k);
    }
    if (fb.tipo == T::Circulo) {
        if (!circuloCaixa(pb, fb.raio, pa, fa.meio, k)) return false;
        k.normal = -k.normal;  // a função calculou a normal da caixa para o círculo
        return true;
    }
    return caixaCaixa(pa, fa.meio, pb, fb.meio, k);
}

// ----------------------------------------------------------------------- grade
Colisao::Colisao(float tamanhoCelula) : inv_(1.0f / (tamanhoCelula > 0.1f ? tamanhoCelula : 0.1f)) {}

std::uint64_t Colisao::chave(int cx, int cy) {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32) |
           static_cast<std::uint32_t>(cy);
}

Celulas Colisao::celulasDe(const Aabb& a) const {
    Celulas c;
    c.x0 = static_cast<int>(std::floor(a.min.x * inv_));
    c.y0 = static_cast<int>(std::floor(a.min.y * inv_));
    c.x1 = static_cast<int>(std::floor(a.max.x * inv_));
    c.y1 = static_cast<int>(std::floor(a.max.y * inv_));
    return c;
}

void Colisao::inserirNaGrade(std::uint32_t slot) {
    const Celulas& c = corpos_[slot].celulas;
    for (int y = c.y0; y <= c.y1; ++y)
        for (int x = c.x0; x <= c.x1; ++x) grade_[chave(x, y)].push_back(slot);
}

void Colisao::removerDaGrade(std::uint32_t slot) {
    const Celulas& c = corpos_[slot].celulas;
    for (int y = c.y0; y <= c.y1; ++y) {
        for (int x = c.x0; x <= c.x1; ++x) {
            auto it = grade_.find(chave(x, y));
            if (it == grade_.end()) continue;
            std::vector<std::uint32_t>& v = it->second;
            auto pos = std::find(v.begin(), v.end(), slot);
            if (pos != v.end()) {
                *pos = v.back();
                v.pop_back();
            }
            if (v.empty()) grade_.erase(it);
        }
    }
}

void Colisao::reinserir(std::uint32_t slot) {
    Corpo&  c = corpos_[slot];
    Celulas n = celulasDe(aabbDe(c.forma, c.pos));
    if (n == c.celulas) return;
    removerDaGrade(slot);
    c.celulas = n;
    inserirNaGrade(slot);
}

// Junta os índices (sem repetição) dos corpos que ocupam as células de `area`.
void Colisao::coletar(const Aabb& area, std::vector<std::uint32_t>& saida) const {
    saida.clear();
    if (++carimbo_ == 0) {  // estouro do contador: zera os carimbos
        for (const Corpo& c : corpos_) c.carimbo = 0;
        carimbo_ = 1;
    }
    Celulas c = celulasDe(area);
    for (int y = c.y0; y <= c.y1; ++y) {
        for (int x = c.x0; x <= c.x1; ++x) {
            auto it = grade_.find(chave(x, y));
            if (it == grade_.end()) continue;
            for (std::uint32_t s : it->second) {
                const Corpo& o = corpos_[s];
                if (o.carimbo == carimbo_) continue;
                o.carimbo = carimbo_;
                saida.push_back(s);
            }
        }
    }
}

// ---------------------------------------------------------------------- corpos
Id Colisao::criar(const Corpo& corpo) {
    std::uint32_t slot;
    if (!livres_.empty()) {
        slot = livres_.back();
        livres_.pop_back();
    } else {
        slot = static_cast<std::uint32_t>(corpos_.size());
        corpos_.emplace_back();
    }
    std::uint32_t geracao = corpos_[slot].geracao;  // preserva a geração do espaço
    corpos_[slot] = corpo;
    Corpo& c = corpos_[slot];
    c.ativo = true;
    c.geracao = geracao;
    c.carimbo = 0;
    c.celulas = celulasDe(aabbDe(c.forma, c.pos));
    inserirNaGrade(slot);
    return Id{slot, geracao};
}

Corpo* Colisao::obter(Id id) {
    if (id.indice >= corpos_.size()) return nullptr;
    Corpo& c = corpos_[id.indice];
    return (c.ativo && c.geracao == id.geracao) ? &c : nullptr;
}

const Corpo* Colisao::obter(Id id) const {
    if (id.indice >= corpos_.size()) return nullptr;
    const Corpo& c = corpos_[id.indice];
    return (c.ativo && c.geracao == id.geracao) ? &c : nullptr;
}

void Colisao::remover(Id id) {
    if (!obter(id)) return;
    removerDaGrade(id.indice);
    Corpo& c = corpos_[id.indice];
    c.ativo = false;
    c.celulas = Celulas{};
    ++c.geracao;  // invalida os Ids antigos
    livres_.push_back(id.indice);
}

void Colisao::limpar() {
    grade_.clear();
    livres_.clear();
    for (std::uint32_t i = 0; i < corpos_.size(); ++i) {
        Corpo& c = corpos_[i];
        if (c.ativo) ++c.geracao;
        c.ativo = false;
        c.celulas = Celulas{};
        livres_.push_back(i);
    }
    anteriores_.clear();
    atuais_.clear();
    eventos_.clear();
}

void Colisao::teletransportar(Id id, Vec2 pos) {
    Corpo* c = obter(id);
    if (!c) return;
    c->pos = pos;
    reinserir(id.indice);
}

// ------------------------------------------------------------------- movimento
void Colisao::resolverPenetracao(std::uint32_t slot, ResultadoMovimento& res, Vec2& somaNormais) {
    for (int it = 0; it < kIteracoes; ++it) {
        bool corrigiu = false;
        coletar(aabbDe(corpos_[slot].forma, corpos_[slot].pos), tmp_);
        for (std::uint32_t s : tmp_) {
            if (s == slot) continue;
            Corpo&       c = corpos_[slot];
            const Corpo& o = corpos_[s];
            if (!o.ativo || o.sensor) continue;
            if ((c.mascara & o.camada) == 0) continue;
            Contato k;
            if (!testarContato(c.forma, c.pos, o.forma, o.pos, k)) continue;
            c.pos += k.normal * (k.profundidade + kFolga);
            somaNormais += k.normal;
            corrigiu = true;
            res.colidiu = true;
            if (!res.outro.valido()) res.outro = idDe(s);
        }
        if (!corrigiu) break;
    }
}

ResultadoMovimento Colisao::mover(Id id, Vec2 delta) {
    ResultadoMovimento res;
    Corpo* c = obter(id);
    if (!c) return res;
    const std::uint32_t slot = id.indice;

    float menor = c->forma.tipo == Forma::Tipo::Circulo
                      ? c->forma.raio
                      : std::min(c->forma.meio.x, c->forma.meio.y);
    float maxPasso = std::max(menor * 0.5f, 0.01f);
    float dist = comprimento(delta);
    int   passos = static_cast<int>(std::ceil(dist / maxPasso));
    passos = std::max(1, std::min(passos, kMaxPassos));
    Vec2 passo = delta / static_cast<float>(passos);

    Vec2 somaNormais;
    for (int i = 0; i < passos; ++i) {
        c->pos += passo;
        if (!c->sensor) resolverPenetracao(slot, res, somaNormais);
    }
    res.normal = normalizado(somaNormais);
    res.posFinal = c->pos;
    reinserir(slot);
    return res;
}

// -------------------------------------------------------------------- varredura
// Varre um círculo de raio `raio` contra um corpo. Equivale a lançar um raio
// contra o corpo "inflado" pelo raio (caixa com cantos arredondados, círculo maior).
bool Colisao::varrerContraCorpo(Vec2 origem, Vec2 delta, float raio, const Corpo& o,
                                float& t, Vec2& normal) const {
    if (o.forma.tipo == Forma::Tipo::Circulo) {
        if (!raioContraCirculo(origem, delta, o.pos, o.forma.raio + raio, t)) return false;
        normal = normalizado((origem + delta * t) - o.pos);
        if (normal.x == 0.0f && normal.y == 0.0f) normal = {1.0f, 0.0f};
        return true;
    }

    const Vec2 h = o.forma.meio;
    const Vec2 lo = o.pos - Vec2{h.x + raio, h.y + raio};
    const Vec2 hi = o.pos + Vec2{h.x + raio, h.y + raio};

    // Interseção do raio com a caixa inflada (método das "lajes").
    float t0 = 0.0f, t1 = 1.0f;
    int   eixo = -1;
    float sinal = 0.0f;
    const float org[2] = {origem.x, origem.y};
    const float dir[2] = {delta.x, delta.y};
    const float mn[2]  = {lo.x, lo.y};
    const float mx[2]  = {hi.x, hi.y};
    for (int i = 0; i < 2; ++i) {
        if (std::fabs(dir[i]) < 1e-12f) {
            if (org[i] < mn[i] || org[i] > mx[i]) return false;
            continue;
        }
        float inv = 1.0f / dir[i];
        float ta = (mn[i] - org[i]) * inv;
        float tb = (mx[i] - org[i]) * inv;
        float sg = -1.0f;  // entrando pela face "min": normal aponta para -eixo
        if (ta > tb) {
            std::swap(ta, tb);
            sg = 1.0f;
        }
        if (ta > t0) {
            t0 = ta;
            eixo = i;
            sinal = sg;
        }
        t1 = std::min(t1, tb);
        if (t0 > t1) return false;
    }

    // O ponto de entrada caiu na zona dos cantos? Aí o contorno real é um arco.
    Vec2 p = origem + delta * t0;
    bool foraX = p.x < o.pos.x - h.x || p.x > o.pos.x + h.x;
    bool foraY = p.y < o.pos.y - h.y || p.y > o.pos.y + h.y;
    if (raio > 0.0f && foraX && foraY) {
        Vec2 canto{p.x < o.pos.x ? o.pos.x - h.x : o.pos.x + h.x,
                   p.y < o.pos.y ? o.pos.y - h.y : o.pos.y + h.y};
        if (!raioContraCirculo(origem, delta, canto, raio, t)) return false;
        normal = normalizado((origem + delta * t) - canto);
        if (normal.x == 0.0f && normal.y == 0.0f) normal = {1.0f, 0.0f};
        return true;
    }

    if (eixo < 0) return false;  // já estava dentro: tratado pelo teste de contato
    t = t0;
    normal = eixo == 0 ? Vec2{sinal, 0.0f} : Vec2{0.0f, sinal};
    return true;
}

Impacto Colisao::varrerCirculo(Vec2 origem, Vec2 delta, float raio, Mascara mascara,
                               Id ignorar, bool incluirSensores) const {
    Impacto melhor;
    const float len = comprimento(delta);
    const Forma f = Forma::circulo(raio);
    const Aabb area = unir(aabbDe(f, origem), aabbDe(f, origem + delta));

    std::vector<std::uint32_t> cand;
    coletar(area, cand);

    for (std::uint32_t s : cand) {
        const Corpo& o = corpos_[s];
        if (!o.ativo) continue;
        if (ignorar.valido() && ignorar.indice == s) continue;
        if ((mascara & o.camada) == 0) continue;
        if (o.sensor && !incluirSensores) continue;

        float t = 0.0f;
        Vec2  n;
        Contato k;
        if (testarContato(f, origem, o.forma, o.pos, k)) {  // já começa encostado
            t = 0.0f;
            n = k.normal;
        } else if (!varrerContraCorpo(origem, delta, raio, o, t, n)) {
            continue;
        }
        if (!melhor.acertou || t < melhor.t) {
            melhor.acertou = true;
            melhor.t = t;
            melhor.normal = n;
            melhor.id = idDe(s);
        }
    }

    if (melhor.acertou) {
        melhor.distancia = melhor.t * len;
        melhor.ponto = origem + delta * melhor.t;
    } else {
        melhor.t = 1.0f;
        melhor.distancia = len;
        melhor.ponto = origem + delta;
    }
    return melhor;
}

Impacto Colisao::raycast(Vec2 origem, Vec2 direcao, float distancia, Mascara mascara,
                         Id ignorar, bool incluirSensores) const {
    return varrerCirculo(origem, normalizado(direcao) * distancia, 0.0f, mascara, ignorar,
                         incluirSensores);
}

// -------------------------------------------------------------------- consultas
void Colisao::consultarArea(const Aabb& area, Mascara mascara, std::vector<Id>& saida,
                            Id ignorar) const {
    saida.clear();
    std::vector<std::uint32_t> cand;
    coletar(area, cand);
    for (std::uint32_t s : cand) {
        const Corpo& o = corpos_[s];
        if (!o.ativo) continue;
        if (ignorar.valido() && ignorar.indice == s) continue;
        if ((mascara & o.camada) == 0) continue;
        Aabb b = aabbDe(o.forma, o.pos);
        if (b.max.x < area.min.x || b.min.x > area.max.x || b.max.y < area.min.y ||
            b.min.y > area.max.y)
            continue;
        saida.push_back(idDe(s));
    }
}

void Colisao::consultarCirculo(Vec2 centro, float raio, Mascara mascara, std::vector<Id>& saida,
                               Id ignorar) const {
    saida.clear();
    const Forma f = Forma::circulo(raio);
    std::vector<std::uint32_t> cand;
    coletar(aabbDe(f, centro), cand);
    for (std::uint32_t s : cand) {
        const Corpo& o = corpos_[s];
        if (!o.ativo) continue;
        if (ignorar.valido() && ignorar.indice == s) continue;
        if ((mascara & o.camada) == 0) continue;
        Contato k;
        if (testarContato(f, centro, o.forma, o.pos, k)) saida.push_back(idDe(s));
    }
}

// ----------------------------------------------------------------------- eventos
const std::vector<Evento>& Colisao::atualizarEventos() {
    eventos_.clear();
    atuais_.clear();

    for (std::uint32_t s = 0; s < corpos_.size(); ++s) {
        const Corpo& a = corpos_[s];
        if (!a.ativo || !a.notificar) continue;
        coletar(aabbDe(a.forma, a.pos), tmp_);
        for (std::uint32_t s2 : tmp_) {
            if (s2 == s) continue;
            const Corpo& b = corpos_[s2];
            if (!b.ativo) continue;
            if (b.notificar && s2 < s) continue;  // o par é tratado pelo lado de b
            if (!((a.mascara & b.camada) || (b.mascara & a.camada))) continue;
            Contato k;
            if (!testarContato(a.forma, a.pos, b.forma, b.pos, k)) continue;
            atuais_.emplace_back(chaveId(s), chaveId(s2));
        }
    }
    std::sort(atuais_.begin(), atuais_.end());

    auto paraId = [](std::uint64_t k) {
        return Id{static_cast<std::uint32_t>(k & 0xFFFFFFFFu), static_cast<std::uint32_t>(k >> 32)};
    };
    for (const ParChave& p : atuais_) {
        bool jaExistia = std::binary_search(anteriores_.begin(), anteriores_.end(), p);
        eventos_.push_back({jaExistia ? Evento::Tipo::Ficou : Evento::Tipo::Entrou,
                            paraId(p.first), paraId(p.second)});
    }
    for (const ParChave& p : anteriores_) {
        if (!std::binary_search(atuais_.begin(), atuais_.end(), p)) {
            eventos_.push_back({Evento::Tipo::Saiu, paraId(p.first), paraId(p.second)});
        }
    }
    anteriores_.swap(atuais_);
    return eventos_;
}

}  // namespace col
