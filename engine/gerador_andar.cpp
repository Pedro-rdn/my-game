#include "engine/gerador_andar.h"

#include <queue>
#include <random>

namespace eng {

int LayoutAndar::indiceEm(int gx, int gy) const {
    for (std::size_t i = 0; i < salas.size(); ++i)
        if (salas[i].gx == gx && salas[i].gy == gy) return static_cast<int>(i);
    return -1;
}

int LayoutAndar::vizinho(int indice, int lado) const {
    const SalaLayout& s = salas[static_cast<std::size_t>(indice)];
    return indiceEm(s.gx + ladoDx(lado), s.gy + ladoDy(lado));
}

int LayoutAndar::indiceFinal() const {
    for (std::size_t i = 0; i < salas.size(); ++i)
        if (salas[i].tipo == TipoSala::Final) return static_cast<int>(i);
    return -1;
}

LayoutAndar gerarAndar(int numeroDeSalas, unsigned semente) {
    if (numeroDeSalas < 2) numeroDeSalas = 2;

    // Só usa a saída do mt19937 (idêntica em qualquer compilador) e não as
    // std::*_distribution (que variam entre compiladores): assim a mesma semente dá o
    // mesmo andar no Windows, Linux e macOS.
    std::mt19937 rng(semente);

    LayoutAndar layout;
    layout.salas.push_back(SalaLayout{});  // início em (0, 0)

    // Cresce como uma árvore: escolhe uma sala existente e tenta abrir uma nova ao lado.
    // A célula nova só vale se o ÚNICO vizinho dela for a sala-mãe; isso impede salas
    // coladas sem porta e mantém o andar com forma de árvore.
    const int maxTentativas = 20000;
    for (int tentativa = 0; tentativa < maxTentativas &&
                            static_cast<int>(layout.salas.size()) < numeroDeSalas;
         ++tentativa) {
        const int total = static_cast<int>(layout.salas.size());
        // 60%: continua a partir da última sala (caminhos longos); senão, ramifica de qualquer uma
        const int mae = (rng() % 100 < 60) ? total - 1 : static_cast<int>(rng() % total);
        const int lado = static_cast<int>(rng() % kLados);

        const int nx = layout.salas[mae].gx + ladoDx(lado);
        const int ny = layout.salas[mae].gy + ladoDy(lado);
        if (layout.indiceEm(nx, ny) >= 0) continue;

        int ocupados = 0;
        for (int l = 0; l < kLados; ++l)
            if (layout.indiceEm(nx + ladoDx(l), ny + ladoDy(l)) >= 0) ++ocupados;
        if (ocupados != 1) continue;

        SalaLayout nova;
        nova.gx = nx;
        nova.gy = ny;
        nova.conexao[ladoOposto(lado)] = true;
        layout.salas[mae].conexao[lado] = true;
        layout.salas.push_back(nova);
    }

    // Distância (em portas) de cada sala até o início: busca em largura.
    const int n = static_cast<int>(layout.salas.size());
    std::vector<int> dist(n, -1);
    std::queue<int> fila;
    dist[0] = 0;
    fila.push(0);
    while (!fila.empty()) {
        int i = fila.front();
        fila.pop();
        for (int l = 0; l < kLados; ++l) {
            if (!layout.salas[i].conexao[l]) continue;
            int j = layout.vizinho(i, l);
            if (j >= 0 && dist[j] < 0) {
                dist[j] = dist[i] + 1;
                fila.push(j);
            }
        }
    }
    for (int i = 0; i < n; ++i) layout.salas[i].distancia = dist[i] < 0 ? 0 : dist[i];

    // A sala final é a mais distante (em empate, a de menor índice). Numa árvore, a mais
    // distante é sempre uma folha.
    layout.salas[0].tipo = TipoSala::Inicio;
    if (n >= 2) {
        int melhor = 1;
        for (int i = 2; i < n; ++i)
            if (layout.salas[i].distancia > layout.salas[melhor].distancia) melhor = i;
        layout.salas[melhor].tipo = TipoSala::Final;
    }
    return layout;
}

}  // namespace eng
