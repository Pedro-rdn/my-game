// Testes do gerador de andares (engine/gerador_andar). Não precisa do raylib.
// Compilar à mão (da raiz do projeto):
//   g++ -std=c++17 -O2 -I. tests/test_gerador.cpp engine/gerador_andar.cpp -o teste_gerador
#include <cstdio>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "engine/gerador_andar.h"

using namespace eng;

static int g_total = 0;
static int g_falhas = 0;

#define VERIFICAR(cond)                                                      \
    do {                                                                     \
        ++g_total;                                                           \
        if (!(cond)) {                                                       \
            ++g_falhas;                                                      \
            if (g_falhas <= 15)                                              \
                std::printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                    \
    } while (0)

// Descreve o layout inteiro num texto: serve para comparar dois andares.
static std::string assinatura(const LayoutAndar& l) {
    std::string s;
    for (const SalaLayout& r : l.salas) {
        s += std::to_string(r.gx) + "," + std::to_string(r.gy) + ":" +
             std::to_string(static_cast<int>(r.tipo)) + ":" + std::to_string(r.distancia) + ":";
        for (int i = 0; i < kLados; ++i) s += r.conexao[i] ? '1' : '0';
        s += ";";
    }
    return s;
}

// Confere todas as regras de um andar; devolve quantas regras falharam.
static int verificarLayout(const LayoutAndar& l, int esperadas) {
    const int antes = g_falhas;
    const int n = static_cast<int>(l.salas.size());

    VERIFICAR(n == esperadas);
    if (n == 0) return g_falhas - antes;

    // início em (0, 0)
    VERIFICAR(l.salas[0].gx == 0 && l.salas[0].gy == 0);
    VERIFICAR(l.salas[0].tipo == TipoSala::Inicio && l.salas[0].distancia == 0);

    // células únicas
    std::set<std::pair<int, int>> celulas;
    for (const SalaLayout& s : l.salas) celulas.insert({s.gx, s.gy});
    VERIFICAR(static_cast<int>(celulas.size()) == n);

    int ligacoes = 0;
    for (int i = 0; i < n; ++i) {
        int conexoes = 0, vizinhas = 0;
        for (int lado = 0; lado < kLados; ++lado) {
            const int j = l.vizinho(i, lado);
            if (j >= 0) ++vizinhas;
            if (!l.salas[i].conexao[lado]) continue;
            ++conexoes;
            ++ligacoes;
            // a porta leva a uma sala que existe e que também tem a porta do outro lado
            VERIFICAR(j >= 0);
            if (j >= 0) VERIFICAR(l.salas[j].conexao[ladoOposto(lado)]);
        }
        // sala encostada na outra SEMPRE tem porta (nada de paredes sem uso)
        VERIFICAR(vizinhas == conexoes);
        VERIFICAR(conexoes >= 1);
    }
    VERIFICAR(ligacoes == 2 * (n - 1));  // é uma árvore

    // todas alcançáveis a partir do início, com a distância certa
    std::vector<int> dist(n, -1);
    std::queue<int> fila;
    dist[0] = 0;
    fila.push(0);
    while (!fila.empty()) {
        int i = fila.front();
        fila.pop();
        for (int lado = 0; lado < kLados; ++lado) {
            if (!l.salas[i].conexao[lado]) continue;
            int j = l.vizinho(i, lado);
            if (j >= 0 && dist[j] < 0) {
                dist[j] = dist[i] + 1;
                fila.push(j);
            }
        }
    }
    int maior = 0;
    for (int i = 0; i < n; ++i) {
        VERIFICAR(dist[i] >= 0);
        VERIFICAR(l.salas[i].distancia == dist[i]);
        if (dist[i] > maior) maior = dist[i];
    }

    // sala final: uma só, a mais distante, e sem saída (folha)
    int finais = 0;
    for (int i = 0; i < n; ++i)
        if (l.salas[i].tipo == TipoSala::Final) ++finais;
    VERIFICAR(finais == 1);
    const int f = l.indiceFinal();
    VERIFICAR(f > 0);
    if (f > 0) {
        VERIFICAR(l.salas[f].distancia == maior);
        int c = 0;
        for (int lado = 0; lado < kLados; ++lado) c += l.salas[f].conexao[lado] ? 1 : 0;
        VERIFICAR(c == 1);
    }
    for (int i = 1; i < n; ++i)
        VERIFICAR(l.salas[i].tipo != TipoSala::Inicio);
    return g_falhas - antes;
}

static void teste_regras() {
    std::printf("gerador: regras em muitas sementes e tamanhos\n");
    const int tamanhos[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 15, 20, 30};
    int andares = 0;
    for (int tam : tamanhos) {
        for (unsigned semente = 1; semente <= 300; ++semente) {
            LayoutAndar l = gerarAndar(tam, semente);
            verificarLayout(l, tam);
            ++andares;
        }
    }
    std::printf("  %d andares gerados\n", andares);
}

static void teste_tamanho_minimo() {
    std::printf("gerador: tamanho minimo\n");
    VERIFICAR(gerarAndar(0, 1).salas.size() == 2);
    VERIFICAR(gerarAndar(1, 1).salas.size() == 2);
    VERIFICAR(gerarAndar(-5, 1).salas.size() == 2);
    LayoutAndar l = gerarAndar(2, 7);
    VERIFICAR(l.salas.size() == 2 && l.indiceFinal() == 1 && l.salas[1].distancia == 1);
}

static void teste_determinismo() {
    std::printf("gerador: mesma semente, mesmo andar; sementes diferentes, andares diferentes\n");
    for (unsigned s = 1; s <= 50; ++s) {
        VERIFICAR(assinatura(gerarAndar(9, s)) == assinatura(gerarAndar(9, s)));
    }
    std::set<std::string> distintos;
    for (unsigned s = 1; s <= 200; ++s) distintos.insert(assinatura(gerarAndar(8, s)));
    std::printf("  %zu andares distintos em 200 sementes (8 salas)\n", distintos.size());
    VERIFICAR(distintos.size() > 150);
}

static void teste_variedade_de_formato() {
    std::printf("gerador: ha andares retos, ramificados e dobrados\n");
    int comRamo = 0, reto = 0, comCurva = 0;
    const int total = 300;
    for (unsigned s = 1; s <= total; ++s) {
        LayoutAndar l = gerarAndar(8, s);
        int maxConexoes = 0;
        bool curva = false;
        for (const SalaLayout& r : l.salas) {
            int c = 0;
            for (int i = 0; i < kLados; ++i) c += r.conexao[i] ? 1 : 0;
            if (c > maxConexoes) maxConexoes = c;
            // curva: sala com 2 portas que não são lados opostos
            if (c == 2 && !((r.conexao[Norte] && r.conexao[Sul]) || (r.conexao[Leste] && r.conexao[Oeste])))
                curva = true;
        }
        if (maxConexoes >= 3) ++comRamo;
        if (curva) ++comCurva;
        if (l.salas[l.indiceFinal()].distancia == 7) ++reto;  // corredor sem nenhum ramo
    }
    std::printf("  com ramo: %d | com curva: %d | corredor unico: %d (de %d)\n", comRamo, comCurva,
                reto, total);
    VERIFICAR(comRamo > total / 5);
    VERIFICAR(comCurva > total / 2);
    VERIFICAR(reto < total / 2);
}

static void teste_ocupa_o_espaco() {
    std::printf("gerador: o andar nao fica espremido numa linha so\n");
    int largos = 0;
    const int total = 200;
    for (unsigned s = 1; s <= total; ++s) {
        LayoutAndar l = gerarAndar(10, s);
        int minX = 0, maxX = 0, minY = 0, maxY = 0;
        for (const SalaLayout& r : l.salas) {
            if (r.gx < minX) minX = r.gx;
            if (r.gx > maxX) maxX = r.gx;
            if (r.gy < minY) minY = r.gy;
            if (r.gy > maxY) maxY = r.gy;
        }
        if (maxX - minX >= 2 && maxY - minY >= 2) ++largos;
    }
    VERIFICAR(largos > total / 2);
}

int main() {
    teste_regras();
    teste_tamanho_minimo();
    teste_determinismo();
    teste_variedade_de_formato();
    teste_ocupa_o_espaco();
    std::printf("\n%d verificacoes, %d falhas\n", g_total, g_falhas);
    return g_falhas == 0 ? 0 : 1;
}
