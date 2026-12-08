#pragma once
#include "engine/animador.h"
#include "engine/billboard.h"
#include "engine/entidade.h"
#include "engine/projetil.h"

namespace eng {

// Base de tudo que tem vida, anda e atira: jogador, inimigos, NPCs.
//
// Já resolve: corpo circular de colisão, movimento com deslize nas paredes, vida,
// dano com invulnerabilidade e empurrão, sprite billboard com sombra, barra de vida
// e disparo de projéteis. O comportamento (input, IA, armas) fica nas classes filhas.
class Character : public Entidade {
public:
    struct Config {
        float vida              = 3.0f;
        float raio              = 0.45f;   // corpo de colisão
        float velocidade        = 4.0f;    // unidades por segundo
        float tempoInvulneravel = 0.0f;    // segundos sem levar dano depois de ser ferido
        float tamanhoSprite     = 1.6f;
        Color corSprite         = SKYBLUE; // cor do boneco placeholder (se não houver atlas)
        // Atlas com vistas e estados (veja engine/animador.h). Vazio = boneco placeholder parado.
        Bitmap atlas;
        bool atlasOitoDirecoes = false;
        int atlasQuadrosPorDirecao = 3;
        int atlasQuadroDano = -1;
        int atlasQuadroAtaque = -1;
        int atlasQuadroTiro = -1;
        col::Mascara camada     = col::camada::NENHUMA;  // o que ele é
        col::Mascara mascara    = col::camada::NENHUMA;  // com o que esbarra ao andar
        bool notificar          = false;   // recebe aoColidir()
        bool mostrarBarraDeVida = true;
    };

    Character(const Config& cfg, col::Vec2 pos);

    void receberDano(float dano, col::Vec2 direcao) override;
    void animarAtaque(float duracao);
    void animarTiro(float duracao);
    void curar(float quantidade);
    // Define a vida diretamente (limitada a 0..máximo). Não dispara aoMorrer(); serve para
    // levar a vida de um andar para o outro.
    void definirVida(float vida);
    // Soma uma velocidade de empurrão (unidades/s) que vai sumindo sozinha.
    void empurrar(col::Vec2 velocidade) { impulso_ += velocidade; }

    float vida() const { return vida_; }
    float vidaMaxima() const { return cfg_.vida; }
    bool  morto() const { return vida_ <= 0.0f; }
    float raio() const { return cfg_.raio; }
    const Config& config() const { return cfg_; }
    const Animador& animador() const { return animador_; }
    const Billboard& sprite() const { return sprite_; }

    void atualizar(float dt) override;
    void desenhar(const Camera3D& cam, float alpha) const override;
    void desenharHud(const Camera3D& cam) const override;
    bool transparente() const override { return true; }

protected:
    void aoEntrar() override;

    // Anda na direção dada (módulo 0..1 escala a velocidade), respeitando as colisões.
    col::ResultadoMovimento andar(col::Vec2 direcao, float dt);
    // Move um deslocamento qualquer com colisão.
    col::ResultadoMovimento deslocar(col::Vec2 delta);
    // Vira o sprite para a direção dada sem andar. Andar já vira sozinho para onde se anda.
    void olharPara(col::Vec2 direcao) { animador_.apontar(direcao); }
    // Dispara um projétil a partir da borda do corpo.
    void atirar(col::Vec2 direcao, const ConfigTiro& tiro);
    // Chamado quando a vida chega a zero. Por padrão, destrói o personagem.
    virtual void aoMorrer() { destruir(); }

    // Cor aplicada ao sprite (pisca ao levar dano, some aos poucos ao morrer...).
    virtual Color tinta() const;

    Config    cfg_;
    Billboard sprite_;
    Animador  animador_;

private:
    float     vida_;
    float     invulneravel_ = 0.0f;
    float     flashDano_    = 0.0f;
    float     danoAnimacao_ = 0.0f;
    float     ataqueAnimacao_ = 0.0f;
    float     duracaoAtaqueAnimacao_ = 0.0f;
    float     tiroAnimacao_ = 0.0f;
    float     duracaoTiroAnimacao_ = 0.0f;
    col::Vec2 impulso_;
    col::Vec2 andou_;   // quanto andou (de verdade) desde o último atualizar()
};

}  // namespace eng
