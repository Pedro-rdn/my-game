#pragma once
#include <memory>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

#include "engine/colisao.h"
#include "engine/entidade.h"

namespace eng {

// Mundo de jogo: guarda as entidades e o sistema de colisão e cuida do ciclo de vida.
//
//   atualizar(dt)  -> um passo fixo: atualiza as entidades, despacha contatos,
//                     adiciona as novas e remove as destruídas
//   desenhar(...)  -> 3D (opacos primeiro, sprites de trás para frente)
//
// Criar e destruir entidades durante atualizar() é seguro: as novas só entram no fim
// do passo e as destruídas só saem nele.
class Cena {
public:
    explicit Cena(unsigned semente = 1);
    Cena(const Cena&) = delete;
    Cena& operator=(const Cena&) = delete;

    col::Colisao&       colisao() { return colisao_; }
    const col::Colisao& colisao() const { return colisao_; }

    // Cria a entidade T (construída com `args`) e devolve um ponteiro para ela.
    // A Cena é dona do objeto. O ponteiro vale até a entidade ser destruída.
    template <class T, class... Args>
    T* criar(Args&&... args) {
        static_assert(std::is_base_of<Entidade, T>::value, "T precisa herdar de eng::Entidade");
        std::unique_ptr<T> p(new T(std::forward<Args>(args)...));
        T* cru = p.get();
        registrar(std::move(p));
        return cru;
    }

    void atualizar(float dt);
    void desenhar(const Camera3D& cam, float alpha) const;
    void desenharHud(const Camera3D& cam) const;
    void desenharColisoes() const;  // formas de colisão (debug)

    // Consultas por tipo (incluem entidades recém-criadas e ignoram as destruídas).
    template <class T>
    int contar() const {
        int n = 0;
        paraCada<T>([&n](T&) { ++n; });
        return n;
    }
    template <class T>
    T* primeiro() const {
        T* achada = nullptr;
        paraCada<T>([&achada](T& t) {
            if (!achada) achada = &t;
        });
        return achada;
    }
    // Não crie entidades dentro de `f` (destruir é permitido).
    template <class T, class F>
    void paraCada(F&& f) const {
        for (const auto& e : entidades_)
            if (e->viva())
                if (T* t = dynamic_cast<T*>(e.get())) f(*t);
        for (const auto& e : pendentes_)
            if (e->viva())
                if (T* t = dynamic_cast<T*>(e.get())) f(*t);
    }

    // Sorteios reproduzíveis (a semente vem do construtor).
    std::mt19937& aleatorio() { return rng_; }
    float sorteio(float min, float max);

private:
    void registrar(std::unique_ptr<Entidade> e);

    col::Colisao colisao_;
    std::vector<std::unique_ptr<Entidade>> entidades_;
    std::vector<std::unique_ptr<Entidade>> pendentes_;
    mutable std::vector<const Entidade*>   ordem_;  // reaproveitado a cada desenho
    std::mt19937 rng_;
};

}  // namespace eng
