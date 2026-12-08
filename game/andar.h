#pragma once
#include <random>
#include <vector>

#include "engine/billboard.h"
#include "engine/cena.h"
#include "engine/gerador_andar.h"
#include "engine/porta.h"

namespace eng { class Bloco; }

namespace jogo {

class Jogador;

// Um andar do jogo: usa o gerador do framework para decidir o mapa e constrói cada
// sala (paredes, portas, obstáculos). Quando o jogador entra numa sala com inimigos,
// as portas trancam e os inimigos surgem; ao derrotá-los, as portas abrem.
// A sala mais distante do início guarda o chefe; derrotá-lo conclui o andar.
class Andar {
public:
    enum class Estado { Pendente, Ativa, Limpa };

    struct Sala {
        eng::SalaLayout         layout;
        col::Vec2               centro;
        Estado                  estado = Estado::Pendente;
        eng::Porta*             portas[eng::kLados] = {nullptr, nullptr, nullptr, nullptr};
        std::vector<eng::Entidade*> elementosVisuais;
        std::vector<col::Vec2>  spawns;  // pontos livres onde podem surgir inimigos
        std::vector<eng::Bloco*> paredesSul;
    };

    // Constrói o andar em `cena` e devolve o jogador (na sala inicial).
    // A mesma (numero, semente) dá sempre o mesmo andar.
    Jogador* iniciar(eng::Cena& cena, int numero, unsigned semente);

    // Libera as texturas do andar. Chame antes de fechar a janela (as texturas vivem na GPU).
    void encerrar();

    // Passo fixo: ativa a sala em que o jogador entrou e libera a que ele limpou.
    void atualizar();

    void desenharChao() const;
    // Mapa no canto da tela (2D). `direita` é a borda direita; `topo` a borda de cima.
    void desenharMinimapa(int direita, int topo) const;

    int  numero() const { return numero_; }
    bool concluido() const { return concluido_; }           // o chefe caiu
    int  totalSalas() const;                                 // salas com combate
    int  salasLimpas() const;
    int  inimigosRestantes() const;
    // Sala em que o jogador está agora (só pela posição), ou -1 se estiver fora de todas.
    int  salaDoJogador() const;
    const std::vector<Sala>& salas() const { return salas_; }

    static int quantidadeDeSalas(int numeroDoAndar);
    static col::Vec2 centroDaSala(int gx, int gy);
    // Posição (dentro da sala) logo depois da porta do lado dado.
    static col::Vec2 pontoDentroDaPorta(const Sala& sala, int lado);

private:
    void construirParedes(int i);
    void construirObstaculos(int i);
    void calcularSpawns(int i);
    void ativar(int i);
    void limpar(int i);
    void atualizarVisibilidadeSalas();
    void atualizarTransparenciaParedes();
    int  salaEm(col::Vec2 pos, float margem) const;
    bool revelada(int i) const;

    eng::Cena*          cena_ = nullptr;
    Jogador*            jogador_ = nullptr;
    int                 numero_ = 1;
    eng::LayoutAndar    layout_;
    std::vector<Sala>   salas_;
    int                 ativa_ = -1;  // sala em combate, ou -1
    bool                concluido_ = false;
    std::mt19937        rng_;  // decide só o desenho do andar; o combate usa o da Cena

    // Texturas do tema, compartilhadas por todos os blocos/portas deste andar.
    eng::Textura texturaParede_, texturaChao_, texturaPorta_;
};

}  // namespace jogo
