#pragma once

// Configurações globais do esqueleto.
namespace cfg {
constexpr int   LARGURA_JANELA = 1280;
constexpr int   ALTURA_JANELA  = 720;
constexpr const char* TITULO   = "Base do Jogo";

// Passo fixo da simulação (60 atualizações por segundo)
constexpr double PASSO_FIXO = 1.0 / 60.0;
// Evita "espiral da morte" se o frame demorar demais
constexpr double MAX_FRAME  = 0.25;

// Câmera inclinada (estilo Octopath / Paper Mario)
constexpr float CAM_ALTURA    = 14.0f;
constexpr float CAM_DISTANCIA = 10.0f;  // recuo no eixo Z
constexpr float CAM_FOV       = 45.0f;
constexpr float CAM_SUAVIZACAO = 8.0f;  // maior = segue mais rápido

constexpr float TAMANHO_CHAO = 40.0f;
}
