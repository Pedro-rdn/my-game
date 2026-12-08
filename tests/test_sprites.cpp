// Testes da animação e da arte dos sprites. Não precisa do raylib.
// Compilar à mão (da raiz do projeto):
//   g++ -std=c++17 -O2 -I. tests/test_sprites.cpp game/arte_personagem.cpp engine/animador.cpp
//       engine/pixelart.cpp engine/colisao.cpp -o teste_sprites
// Para ver o atlas: PREVIEW_PPM=atlas.ppm ./teste_sprites
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

#include "engine/animador.h"
#include "engine/pixelart.h"
#include "game/arte_personagem.h"
#include "game/arte_prisao.h"

using namespace eng;
using namespace jogo;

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

static const float DT = 1.0f / 60.0f;

// anda `passos` passos de fixos na direção d com velocidade v
static void andar(Animador& a, col::Vec2 d, float v, int passos) {
    for (int i = 0; i < passos; ++i) a.atualizar(d * (v * DT), DT, v * 0.2f);
}

static void teste_direcoes() {
    std::printf("animador: a vista segue a direcao em que anda\n");
    struct Caso { col::Vec2 d; Vista v; bool esp; };
    const Caso casos[] = {
        {{0, 1}, Vista::Frente, false},   // y positivo = para a camera
        {{0, -1}, Vista::Costas, false},
        {{1, 0}, Vista::Lado, false},
        {{-1, 0}, Vista::Lado, true},
        {{0.3f, 1}, Vista::Frente, false},
        {{0.3f, -1}, Vista::Costas, false},
        {{1, 0.3f}, Vista::Lado, false},
        {{-1, -0.3f}, Vista::Lado, true},
    };
    for (const Caso& c : casos) {
        Animador a;
        andar(a, col::normalizado(c.d), 4.0f, 3);
        VERIFICAR(a.vista() == c.v);
        VERIFICAR(a.espelhar() == c.esp);
        VERIFICAR(a.andando());
    }
    // diagonal exata: mantém a vista anterior, nos dois sentidos
    Animador a;
    andar(a, {0, -1}, 4.0f, 3);
    andar(a, col::normalizado(col::Vec2{1, 1}), 4.0f, 10);
    VERIFICAR(a.vista() == Vista::Costas);
    andar(a, {1, 0}, 4.0f, 3);
    andar(a, col::normalizado(col::Vec2{-1, 1}), 4.0f, 10);
    VERIFICAR(a.vista() == Vista::Lado && !a.espelhar());
    // quase diagonal (diferenca menor que 20%) tambem nao troca a vista: sem tremedeira
    Animador n;
    andar(n, {0, -1}, 4.0f, 3);
    andar(n, col::normalizado(col::Vec2{1.1f, -1.0f}), 4.0f, 10);
    VERIFICAR(n.vista() == Vista::Costas);
    andar(n, col::normalizado(col::Vec2{1.5f, -1.0f}), 4.0f, 10);  // agora o lado vence com folga
    VERIFICAR(n.vista() == Vista::Lado);
    // virar de lado para frente solta o espelho
    andar(a, {-1, 0}, 4.0f, 3);
    VERIFICAR(a.espelhar());
    andar(a, {0, 1}, 4.0f, 3);
    VERIFICAR(a.vista() == Vista::Frente && !a.espelhar());
}

static void teste_direcoes_oito_vistas() {
    std::printf("animador: seleciona as oito vistas do atlas\n");
    const col::Vec2 direcoes[] = {
        {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}, {1, 0}, {1, 1},
    };
    for (int i = 0; i < 8; ++i) {
        Animador a;
        a.apontar(direcoes[i]);
        VERIFICAR(a.frameOitoDirecoes() == i);
    }
}

static void teste_parado() {
    std::printf("animador: parado, encostado e apontar\n");
    Animador a;
    VERIFICAR(a.quadro() == 0 && a.frame() == 0 && !a.andando());  // nasce em descanso
    andar(a, {1, 0}, 4.0f, 30);
    VERIFICAR(a.andando() && a.frame() >= 6 && a.frame() <= 8);   // linha de lado
    // para: depois de um instante volta ao quadro de descanso, ainda olhando para a direita
    for (int i = 0; i < 20; ++i) a.atualizar({0, 0}, DT, 0.8f);
    VERIFICAR(!a.andando() && a.quadro() == 0 && a.frame() == 6);
    // pausa curtissima (1 passo) nao faz o sprite piscar
    andar(a, {0, 1}, 4.0f, 10);
    const int q = a.quadro();
    a.atualizar({0, 0}, DT, 0.8f);
    VERIFICAR(a.quadro() == q);
    // movimento lento demais (empurrando a parede) conta como parado
    Animador b;
    andar(b, {1, 0}, 4.0f, 10);
    for (int i = 0; i < 20; ++i) b.atualizar(col::Vec2{0.001f, 0}, DT, 0.8f);
    VERIFICAR(!b.andando() && b.quadro() == 0);
    // apontar vira sem andar; vetor nulo e dt invalido sao ignorados
    Animador c;
    c.apontar({-3, 0});
    VERIFICAR(c.vista() == Vista::Lado && c.espelhar() && c.quadro() == 0);
    c.apontar({0, 0});
    VERIFICAR(c.vista() == Vista::Lado && c.espelhar());
    c.atualizar({1, 0}, 0.0f, 0.1f);
    c.atualizar({1, 0}, -1.0f, 0.1f);
    VERIFICAR(!c.andando());
}

static void teste_ciclo_de_passos() {
    std::printf("animador: os pes avancam pela distancia andada\n");
    // andando devagar ou rapido, a mesma distancia dá o mesmo numero de poses
    auto poses = [](float v, float distancia) {
        Animador a;
        std::set<int> vistos;
        int trocas = 0, anterior = -1;
        const int passos = static_cast<int>(distancia / (v * DT));
        for (int i = 0; i < passos; ++i) {
            a.atualizar(col::Vec2{v * DT, 0}, DT, v * 0.2f);
            if (a.quadro() != anterior) ++trocas;
            anterior = a.quadro();
            vistos.insert(a.quadro());
        }
        VERIFICAR(vistos.size() == 3);  // usa os tres quadros
        return trocas;
    };
    const int lento = poses(2.0f, 9.0f), rapido = poses(6.0f, 9.0f);
    std::printf("  trocas de pose em 9 unidades: lento=%d rapido=%d\n", lento, rapido);
    VERIFICAR(std::abs(lento - rapido) <= 1);
    VERIFICAR(lento >= 19 && lento <= 21);  // 9 / 0.45 = 20

    // a ordem e: passo A, descanso, passo B, descanso
    Animador a;
    std::string seq;
    int anterior = -1;
    for (int i = 0; i < 400; ++i) {
        a.atualizar(col::Vec2{0.05f, 0}, DT, 0.1f);
        if (a.quadro() != anterior) seq += static_cast<char>('0' + a.quadro());
        anterior = a.quadro();
    }
    VERIFICAR(seq.rfind("1020", 0) == 0);
    VERIFICAR(seq.find("11") == std::string::npos && seq.find("22") == std::string::npos);
    VERIFICAR(a.frame() == 6 + a.quadro());
}

static void teste_paleta_e_bitmap() {
    std::printf("pixelart: bitmap, paleta e desenho em texto\n");
    Paleta p;
    p.definir('R', Rgba{255, 0, 0, 255});
    p.definir('V', Rgba{0, 255, 0, 255});
    VERIFICAR(p.tem('R') && !p.tem('Z') && p.cor('Z').a == 0);
    Bitmap b(4, 3);
    VERIFICAR(!b.vazio() && b.pixels.size() == 12 && b.pegar(0, 0).a == 0);
    VERIFICAR(b.pegar(-1, 0).a == 0 && b.pegar(4, 0).a == 0 && b.pegar(0, 3).a == 0);
    b.colocar(9, 9, Rgba{1, 2, 3, 4});  // fora: ignora
    b.colocar(-1, 0, Rgba{1, 2, 3, 4});
    for (const Rgba& c : b.pixels) VERIFICAR(c.a == 0);

    VERIFICAR(desenharTexto(b, 0, 0, {"R..V", ".RV."}, p));
    VERIFICAR(b.pegar(0, 0) == (Rgba{255, 0, 0, 255}) && b.pegar(3, 0) == (Rgba{0, 255, 0, 255}));
    VERIFICAR(b.pegar(1, 0).a == 0 && b.pegar(1, 1).r == 255 && b.pegar(2, 1).g == 255);
    // transparente nao apaga o que ja existe
    VERIFICAR(desenharTexto(b, 0, 0, {".   "}, p));
    VERIFICAR(b.pegar(0, 0).a == 255);
    // letra desconhecida: devolve false e ignora so ela
    Bitmap c(3, 1);
    VERIFICAR(!desenharTexto(c, 0, 0, {"RxV"}, p));
    VERIFICAR(c.pegar(0, 0).a == 255 && c.pegar(1, 0).a == 0 && c.pegar(2, 0).a == 255);
    // espelhado
    Bitmap d(4, 1);
    desenharTexto(d, 0, 0, {"RV.."}, p, true);
    VERIFICAR(d.pegar(3, 0).r == 255 && d.pegar(2, 0).g == 255 && d.pegar(0, 0).a == 0);
    // desenho que passa da borda e cortado sem estragar a memoria
    Bitmap e(2, 2);
    VERIFICAR(desenharTexto(e, 1, 1, {"RRR", "RRR", "RRR"}, p));
    VERIFICAR(e.pegar(1, 1).a == 255 && e.pegar(0, 0).a == 0);

    // cores derivadas
    const Rgba base{100, 200, 50, 255};
    VERIFICAR(escurecer(base, 0.0f) == base && escurecer(base, 1.0f) == (Rgba{0, 0, 0, 255}));
    VERIFICAR(clarear(base, 1.0f) == (Rgba{255, 255, 255, 255}));
    VERIFICAR(misturar(base, Rgba{0, 0, 0, 0}, 0.5f).a == 255);
    VERIFICAR(misturar(Rgba{0, 0, 0, 255}, Rgba{200, 100, 50, 255}, 0.5f).r == 100);
}

static const std::string kLetras = ".HSEBALDM";

static void teste_arte() {
    std::printf("arte: todos os quadros de todos os personagens\n");
    const Acessorio todos[] = {Acessorio::Nenhum, Acessorio::Mascara, Acessorio::Coroa,
                               Acessorio::Chifres};
    int quadros = 0;
    for (Acessorio acc : todos) {
        for (int v = 0; v < kVistas; ++v) {
            for (int q = 0; q < kQuadrosPorVista; ++q) {
                std::vector<std::string> d = desenhoQuadro(v, q, acc);
                ++quadros;
                VERIFICAR(d.size() == 16);
                int baixo = -1, alto = 99, esquerda = 99, direita = -1, opacos = 0;
                for (size_t y = 0; y < d.size(); ++y) {
                    VERIFICAR(d[y].size() == 16);
                    for (size_t x = 0; x < d[y].size(); ++x) {
                        VERIFICAR(kLetras.find(d[y][x]) != std::string::npos);
                        if (d[y][x] == '.') continue;
                        ++opacos;
                        baixo = std::max(baixo, static_cast<int>(y));
                        alto = std::min(alto, static_cast<int>(y));
                        esquerda = std::min(esquerda, static_cast<int>(x));
                        direita = std::max(direita, static_cast<int>(x));
                    }
                }
                VERIFICAR(opacos > 40);
                VERIFICAR(alto == 0);                 // a cabeça encosta no topo
                VERIFICAR(baixo >= 14 && baixo <= 15); // os pés ficam no chão da célula
                VERIFICAR(esquerda >= 2 && direita <= 13);  // sobra margem nos lados
                if (q == 0) VERIFICAR(baixo == 15);   // parado: os dois pés no chão
            }
        }
    }
    VERIFICAR(quadros == 36);

    // desenhos diferentes de verdade: vistas e quadros nao se repetem
    std::set<std::string> unicos;
    for (int v = 0; v < kVistas; ++v)
        for (int q = 0; q < kQuadrosPorVista; ++q) {
            std::string s;
            for (const std::string& l : desenhoQuadro(v, q, Acessorio::Nenhum)) s += l;
            unicos.insert(s);
        }
    VERIFICAR(unicos.size() == 9);

    // os passos mexem so nas pernas; a cabeca e o tronco ficam iguais
    for (int v = 0; v < kVistas; ++v)
        for (int q = 1; q < kQuadrosPorVista; ++q) {
            auto a = desenhoQuadro(v, 0, Acessorio::Nenhum), b = desenhoQuadro(v, q, Acessorio::Nenhum);
            for (int y = 0; y < 12; ++y) VERIFICAR(a[y] == b[y]);
            bool difere = false;
            for (int y = 12; y < 16; ++y) difere = difere || a[y] != b[y];
            VERIFICAR(difere);
        }

    // de frente o rosto aparece (olhos); de costas, não
    auto contem = [](const std::vector<std::string>& d, char c) {
        for (const std::string& l : d)
            if (l.find(c) != std::string::npos) return true;
        return false;
    };
    VERIFICAR(contem(desenhoQuadro(0, 0, Acessorio::Nenhum), 'E'));
    VERIFICAR(contem(desenhoQuadro(2, 0, Acessorio::Nenhum), 'E'));
    VERIFICAR(!contem(desenhoQuadro(1, 0, Acessorio::Nenhum), 'E'));
    // olho de lado fica do lado direito (o personagem olha para a direita)
    for (const std::string& l : desenhoQuadro(2, 0, Acessorio::Nenhum)) {
        const size_t i = l.find('E');
        if (i != std::string::npos) VERIFICAR(i > 8);
    }
    // acessorios mexem so na cabeca e sao visiveis
    for (Acessorio acc : {Acessorio::Mascara, Acessorio::Coroa, Acessorio::Chifres})
        for (int v = 0; v < kVistas; ++v) {
            auto a = desenhoQuadro(v, 0, Acessorio::Nenhum), b = desenhoQuadro(v, 0, acc);
            VERIFICAR(a != b && contem(b, 'M'));
            for (int y = 6; y < 16; ++y) VERIFICAR(a[y] == b[y]);
        }
    // fora do intervalo cai no quadro 0 em vez de estourar
    VERIFICAR(desenhoQuadro(-1, 9, Acessorio::Nenhum) == desenhoQuadro(0, 0, Acessorio::Nenhum));
}

static void teste_atlas() {
    std::printf("arte: atlas montado\n");
    const EstiloPersonagem estilos[] = {estiloJogador(), estiloBandido(), estiloBrutamontes(),
                                        estiloChefe()};
    std::set<std::string> assinaturas;
    for (const EstiloPersonagem& e : estilos) {
        Bitmap a = gerarAtlasPersonagem(e);
        VERIFICAR(a.largura == 48 && a.altura == 48 && a.pixels.size() == 48u * 48u);
        // cada celula tem pixels opacos e nada vaza para a celula do lado
        for (int v = 0; v < 3; ++v)
            for (int q = 0; q < 3; ++q) {
                int opacos = 0;
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x)
                        if (a.pegar(q * 16 + x, v * 16 + y).a == 255) ++opacos;
                VERIFICAR(opacos > 40);
            }
        // so alfa 0 ou 255 (pixel art sem meio-tom)
        for (const Rgba& c : a.pixels) VERIFICAR(c.a == 0 || c.a == 255);
        std::string s;
        for (const Rgba& c : a.pixels) s += static_cast<char>(c.r ^ c.g ^ c.b ^ c.a);
        assinaturas.insert(s);
    }
    VERIFICAR(assinaturas.size() == 4);  // cada personagem tem aparencia propria
    // a cor da roupa do estilo aparece no atlas
    EstiloPersonagem e;
    e.roupa = Rgba{1, 2, 3, 255};
    Bitmap a = gerarAtlasPersonagem(e);
    bool achou = false;
    for (const Rgba& c : a.pixels) achou = achou || c == e.roupa;
    VERIFICAR(achou);
}

static void teste_atlas_heroina() {
    std::printf("arte: atlas detalhado da heroina tem oito direcoes, katana e pose de tiro\n");
    const Bitmap atlas = gerarAtlasHeroina();
    VERIFICAR(atlas.largura == 256 && atlas.altura == 256);
    for (int direcao = 0; direcao < 8; ++direcao) {
        for (int estado = 0; estado < 8; ++estado) {
            int opacos = 0;
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x)
                    if (atlas.pegar(estado * 32 + x, direcao * 32 + y).a != 0) ++opacos;
            VERIFICAR(opacos > 100);
        }
    }
    auto quadrosIguais = [&](int a, int b, int direcao) {
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x)
                if (atlas.pegar(a * 32 + x, direcao * 32 + y) !=
                    atlas.pegar(b * 32 + x, direcao * 32 + y)) return false;
        return true;
    };
    VERIFICAR(!quadrosIguais(0, 1, 0) && !quadrosIguais(1, 2, 0));
    VERIFICAR(!quadrosIguais(4, 5, 0) && !quadrosIguais(6, 7, 0));
}

static bool iguais(const Bitmap& a, const Bitmap& b) {
    return a.largura == b.largura && a.altura == b.altura && a.pixels == b.pixels;
}

static int brilho(Rgba c) { return c.r + c.g + c.b; }

static void teste_texturas_prisao() {
    std::printf("prisao: texturas de parede, chao e porta\n");
    struct Caso {
        const char* nome;
        Bitmap (*gerar)(unsigned);
    };
    const Caso casos[] = {
        {"parede", texturaParedePrisao},
        {"chao", texturaChaoPrisao},
        {"porta", texturaPortaPrisao},
    };
    std::set<std::string> assinaturas;
    for (const Caso& c : casos) {
        const Bitmap a = c.gerar(7);
        VERIFICAR(a.largura == kTamanhoTextura && a.altura == kTamanhoTextura);
        VERIFICAR(a.pixels.size() == static_cast<size_t>(kTamanhoTextura) * kTamanhoTextura);

        std::set<std::string> cores;
        std::string assinatura;
        for (const Rgba& px : a.pixels) {
            VERIFICAR(px.a == 255);  // textura opaca: cobre a parede inteira
            cores.insert(std::string{static_cast<char>(px.r), static_cast<char>(px.g),
                                     static_cast<char>(px.b)});
            assinatura += static_cast<char>(px.r ^ px.g ^ px.b);
        }
        VERIFICAR(cores.size() >= 12);  // variação suficiente para não parecer chapada
        assinaturas.insert(assinatura);

        // determinística e sensível à semente
        VERIFICAR(iguais(c.gerar(7), a));
        VERIFICAR(!iguais(c.gerar(8), a));
    }
    VERIFICAR(assinaturas.size() == 3);  // parede, chão e porta são diferentes entre si

    // A estrutura aparece onde deveria: argamassa escura na parede e no chão,
    // barra de ferro clara na porta.
    const Bitmap parede = texturaParedePrisao(1);
    VERIFICAR(brilho(parede.pegar(0, 5)) < brilho(parede.pegar(5, 5)));
    const Bitmap chao = texturaChaoPrisao(1);
    VERIFICAR(brilho(chao.pegar(0, 5)) < brilho(chao.pegar(5, 5)));
    const Bitmap porta = texturaPortaPrisao(1);
    VERIFICAR(brilho(porta.pegar(3, 12)) > brilho(porta.pegar(7, 12)));
}

// Salva o atlas (ampliado, com grade) para olhar a arte: PREVIEW_PPM=arquivo.ppm
static void salvarPreview(const char* arquivo) {
    const EstiloPersonagem estilos[] = {estiloJogador(), estiloBandido(), estiloBrutamontes(),
                                        estiloChefe()};
    const int esc = 8, margem = 2;
    const int celula = 16 * esc + margem;
    const int L = 4 * 3 * celula + 3 * 6, A = 3 * celula;
    std::FILE* f = std::fopen(arquivo, "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", L, A);
    for (int py = 0; py < A; ++py)
        for (int px = 0; px < L; ++px) {
            const int grupo = px / (3 * celula + 6);
            const int rx = px - grupo * (3 * celula + 6);
            unsigned char rgb[3] = {40, 44, 52};
            if (grupo < 4 && rx < 3 * celula) {
                const int cx = rx / celula, cy = py / celula;
                const int ix = (rx % celula) / esc, iy = (py % celula) / esc;
                const bool borda = (rx % celula) >= 16 * esc || (py % celula) >= 16 * esc;
                if (!borda) {
                    static Bitmap atlas[4];
                    static bool pronto = false;
                    if (!pronto) {
                        for (int i = 0; i < 4; ++i) atlas[i] = gerarAtlasPersonagem(estilos[i]);
                        pronto = true;
                    }
                    const Rgba c = atlas[grupo].pegar(cx * 16 + ix, cy * 16 + iy);
                    if (c.a) { rgb[0] = c.r; rgb[1] = c.g; rgb[2] = c.b; }
                    else if ((ix + iy) & 1) { rgb[0] = 46; rgb[1] = 50; rgb[2] = 60; }
                } else { rgb[0] = 20; rgb[1] = 22; rgb[2] = 28; }
            }
            std::fwrite(rgb, 1, 3, f);
        }
    std::fclose(f);
}

int main() {
    teste_direcoes();
    teste_direcoes_oito_vistas();
    teste_parado();
    teste_ciclo_de_passos();
    teste_paleta_e_bitmap();
    teste_arte();
    teste_atlas();
    teste_atlas_heroina();
    teste_texturas_prisao();
    if (const char* p = std::getenv("PREVIEW_PPM")) salvarPreview(p);
    std::printf("\n%d verificacoes, %d falhas\n", g_total, g_falhas);
    return g_falhas == 0 ? 0 : 1;
}
