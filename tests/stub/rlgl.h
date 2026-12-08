#pragma once
#include "raylib.h"

// rlgl FALSO, SÓ PARA OS TESTES. Não desenha nada: guarda os vértices e as
// coordenadas de textura para os testes conferirem a geometria emitida.
enum { RL_QUADS = 0x0007 };

namespace stub {
constexpr int kMaxVerticesRlgl = 256;
extern Vector3 verticesRlgl[kMaxVerticesRlgl];
extern Vector2 texcoordsRlgl[kMaxVerticesRlgl];
extern int     nVerticesRlgl;
}  // namespace stub

void rlSetTexture(unsigned int id);
void rlDisableDepthMask();
void rlEnableDepthMask();
void rlBegin(int mode);
void rlEnd();
void rlColor4ub(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void rlNormal3f(float x, float y, float z);
void rlTexCoord2f(float u, float v);
void rlVertex3f(float x, float y, float z);
