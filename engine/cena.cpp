#include "engine/cena.h"

#include <algorithm>

namespace eng {

// --------------------------------------------------------------------- Entidade
col::Id Entidade::criarCorpo(col::Corpo c) {
    c.pos = pos_;
    c.usuario = static_cast<void*>(this);
    return cena_->colisao().criar(c);
}

void Entidade::teletransportar(col::Vec2 destino) {
    pos_ = destino;
    posAnt_ = destino;
    if (corpo_.valido() && cena_) cena_->colisao().teletransportar(corpo_, destino);
}

// ------------------------------------------------------------------------ Cena
Cena::Cena(unsigned semente) : colisao_(2.0f), rng_(semente) {}

float Cena::sorteio(float min, float max) {
    return std::uniform_real_distribution<float>(min, max)(rng_);
}

void Cena::registrar(std::unique_ptr<Entidade> e) {
    e->cena_ = this;
    e->aoEntrar();
    e->posAnt_ = e->pos_;
    pendentes_.push_back(std::move(e));
}

void Cena::atualizar(float dt) {
    // 1) guarda a posição anterior (para interpolar o desenho)
    for (auto& e : entidades_) e->posAnt_ = e->pos_;

    // 2) atualiza (índice, não iterador: criar() só mexe em `pendentes_`)
    for (std::size_t i = 0; i < entidades_.size(); ++i) {
        Entidade* e = entidades_[i].get();
        if (e->viva()) e->atualizar(dt);
    }

    // 3) contatos entre corpos
    for (const col::Evento& ev : colisao_.atualizarEventos()) {
        const col::Corpo* a = colisao_.obter(ev.a);
        const col::Corpo* b = colisao_.obter(ev.b);
        if (!a || !b || !a->usuario || !b->usuario) continue;
        Entidade* ea = static_cast<Entidade*>(a->usuario);
        Entidade* eb = static_cast<Entidade*>(b->usuario);
        if (!ea->viva() || !eb->viva()) continue;
        ea->aoColidir(*eb, ev.tipo);
        eb->aoColidir(*ea, ev.tipo);
    }

    // 4) as criadas neste passo entram; as destruídas saem (junto com o corpo)
    for (auto& p : pendentes_) entidades_.push_back(std::move(p));
    pendentes_.clear();

    for (auto& e : entidades_) {
        if (!e->viva() && e->corpo_.valido()) colisao_.remover(e->corpo_);
    }
    entidades_.erase(std::remove_if(entidades_.begin(), entidades_.end(),
                                    [](const std::unique_ptr<Entidade>& e) { return !e->viva(); }),
                     entidades_.end());
}

void Cena::desenhar(const Camera3D& cam, float alpha) const {
    // Opacos primeiro; depois os sprites (com transparência) de trás para frente,
    // senão a parte transparente de um sprite esconderia o que está atrás dele.
    ordem_.clear();
    for (const auto& e : entidades_) {
        if (!e->viva() || !e->visivel()) continue;
        if (e->transparente()) ordem_.push_back(e.get());
        else e->desenhar(cam, alpha);
    }
    auto dist2 = [&cam](const Entidade* e) {
        float dx = e->pos().x - cam.position.x;
        float dz = e->pos().y - cam.position.z;
        return dx * dx + dz * dz;
    };
    std::sort(ordem_.begin(), ordem_.end(),
              [&dist2](const Entidade* a, const Entidade* b) { return dist2(a) > dist2(b); });
    for (const Entidade* e : ordem_) e->desenhar(cam, alpha);
}

void Cena::desenharHud(const Camera3D& cam) const {
    for (const auto& e : entidades_)
        if (e->viva() && e->visivel()) e->desenharHud(cam);
}

void Cena::desenharColisoes() const {
    colisao_.paraCadaCorpo([](col::Id, const col::Corpo& c) {
        Color cor = c.mascara == col::camada::NENHUMA ? RED : SKYBLUE;  // fixos x móveis
        if (c.sensor) cor = YELLOW;
        Vector3 centro{c.pos.x, 0.05f, c.pos.y};
        if (c.forma.tipo == col::Forma::Tipo::Circulo) {
            // DrawCircle3D desenha no plano XY; girar 90 graus em X deita o círculo no chão
            DrawCircle3D(centro, c.forma.raio, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, cor);
        } else {
            DrawCubeWires(centro, c.forma.meio.x * 2.0f, 0.1f, c.forma.meio.y * 2.0f, cor);
        }
    });
}

}  // namespace eng
