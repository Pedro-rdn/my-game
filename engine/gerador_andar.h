#pragma once
// Gerador procedural do mapa de um andar: decide ONDE ficam as salas e QUAIS estão
// ligadas por porta. Não desenha nem cria nada (e não usa o raylib): quem constrói as
// salas de verdade é o jogo.
//
// As salas ficam numa grade (gx, gy). gy cresce para o Sul (+Z do mundo), então
// Norte = -Z. O resultado é uma árvore: sempre existe um caminho entre quaisquer duas
// salas e nunca há dois caminhos diferentes. Duas salas vizinhas na grade SEMPRE estão
// ligadas (não existe sala encostada na outra sem porta entre elas).
#include <vector>

namespace eng {

enum Lado { Norte = 0, Leste = 1, Sul = 2, Oeste = 3 };
constexpr int kLados = 4;

inline int ladoDx(int lado) {
    static const int d[kLados] = {0, 1, 0, -1};
    return d[lado];
}
inline int ladoDy(int lado) {
    static const int d[kLados] = {-1, 0, 1, 0};
    return d[lado];
}
inline int ladoOposto(int lado) { return (lado + 2) % kLados; }

enum class TipoSala {
    Inicio,  // onde o jogador nasce (sempre a sala 0, em (0, 0))
    Comum,
    Final,   // a mais distante do início (sempre um beco sem saída)
};

struct SalaLayout {
    int      gx = 0, gy = 0;
    TipoSala tipo = TipoSala::Comum;
    int      distancia = 0;  // quantas portas separam esta sala do início
    bool     conexao[kLados] = {false, false, false, false};  // há porta neste lado?
};

struct LayoutAndar {
    std::vector<SalaLayout> salas;  // salas[0] é o início

    // Índice da sala na célula (gx, gy), ou -1 se não há sala ali.
    int indiceEm(int gx, int gy) const;
    // Sala vizinha no lado dado (ligada ou não), ou -1.
    int vizinho(int indice, int lado) const;
    // Índice da sala final, ou -1 se o andar tem só uma sala.
    int indiceFinal() const;
};

// Gera um andar com `numeroDeSalas` salas (mínimo 2). A mesma semente dá sempre o mesmo
// andar. Se o espaço acabar antes (não acontece em tamanhos razoáveis), devolve menos salas.
LayoutAndar gerarAndar(int numeroDeSalas, unsigned semente);

}  // namespace eng
