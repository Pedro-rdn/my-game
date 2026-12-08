// Implementação do raylib falso (ver tests/stub/raylib.h).
#include "raylib.h"
#include "rlgl.h"

#include <cstdio>
#include <cstring>

namespace stub {
bool teclas[512];
bool toques[512];
bool mouse[8];
Vector3 mouseRayDir{0.3f, -1.0f, -0.2f};
int  texturasVivas = 0;
int  texturasVivasAoFechar = -1;
int  janelaAberta = 0;
long quadros = 0;
long maxQuadros = 600;
long chamadasDeDesenho = 0;
long verticesDesenhados = 0;
Vector3 verticesRlgl[kMaxVerticesRlgl];
Vector2 texcoordsRlgl[kMaxVerticesRlgl];
int     nVerticesRlgl = 0;

void reiniciar() {
    std::memset(teclas, 0, sizeof teclas);
    std::memset(toques, 0, sizeof toques);
    std::memset(mouse, 0, sizeof mouse);
    mouseRayDir = {0.3f, -1.0f, -0.2f};
    texturasVivas = 0;
    texturasVivasAoFechar = -1;
    janelaAberta = 0;
    quadros = 0;
    maxQuadros = 600;
    chamadasDeDesenho = 0;
    verticesDesenhados = 0;
    nVerticesRlgl = 0;
}
}  // namespace stub

static const double kPasso = 1.0 / 60.0;

void SetConfigFlags(unsigned int) {}
void InitWindow(int, int, const char*) { stub::janelaAberta = 1; }
void CloseWindow() {
    stub::texturasVivasAoFechar = stub::texturasVivas;
    stub::janelaAberta = 0;
}
void InitAudioDevice() {}
void CloseAudioDevice() {}
bool WindowShouldClose() { return stub::quadros >= stub::maxQuadros; }
double GetTime() { return static_cast<double>(stub::quadros) * kPasso; }
float GetFrameTime() { return static_cast<float>(kPasso); }
int GetScreenWidth() { return 1280; }
int GetScreenHeight() { return 720; }
bool IsKeyDown(int k) { return k >= 0 && k < 512 && stub::teclas[k]; }
bool IsKeyPressed(int k) {
    if (k < 0 || k >= 512 || !stub::toques[k]) return false;
    stub::toques[k] = false;
    return true;
}
bool IsMouseButtonDown(int b) { return b >= 0 && b < 8 && stub::mouse[b]; }
Vector2 GetMousePosition() { return {640.0f, 360.0f}; }
Ray GetMouseRay(Vector2, Camera3D) { return Ray{{0.0f, 10.0f, 0.0f}, stub::mouseRayDir}; }
Vector2 GetWorldToScreen(Vector3, Camera3D) { return {640.0f, 300.0f}; }

void BeginDrawing() {}
void EndDrawing() { ++stub::quadros; }
void ClearBackground(Color) {}
void BeginMode3D(Camera3D) {}
void EndMode3D() {}
void DrawGrid(int, float) { ++stub::chamadasDeDesenho; }
void DrawPlane(Vector3, Vector2, Color) { ++stub::chamadasDeDesenho; }
void DrawCube(Vector3, float, float, float, Color) { ++stub::chamadasDeDesenho; }
void DrawCubeWires(Vector3, float, float, float, Color) { ++stub::chamadasDeDesenho; }
void DrawCylinder(Vector3, float, float, float, int, Color) { ++stub::chamadasDeDesenho; }
void DrawSphere(Vector3, float, Color) { ++stub::chamadasDeDesenho; }
void DrawCircle3D(Vector3, float, Vector3, float, Color) { ++stub::chamadasDeDesenho; }
void DrawLine3D(Vector3, Vector3, Color) { ++stub::chamadasDeDesenho; }
void DrawBillboardRec(Camera3D, Texture2D, Rectangle, Vector3, Vector2, Color) {
    ++stub::chamadasDeDesenho;
}
void DrawRectangle(int, int, int, int, Color) { ++stub::chamadasDeDesenho; }
void DrawFPS(int, int) {}
void DrawText(const char*, int, int, int, Color) { ++stub::chamadasDeDesenho; }
int MeasureText(const char* t, int tamanho) { return static_cast<int>(std::strlen(t)) * tamanho / 2; }
const char* TextFormat(const char* fmt, ...) {
    static char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return buf;
}

Image GenImageColor(int w, int h, Color) { return Image{nullptr, w, h, 1, 1}; }
Image LoadImage(const char*) { return Image{}; }
void ImageFormat(Image*, int) {}
void ImageDrawRectangle(Image*, int, int, int, int, Color) {}
void ImageDrawPixel(Image*, int, int, Color) {}
Texture2D LoadTextureFromImage(Image img) {
    ++stub::texturasVivas;
    return Texture2D{1u, img.width, img.height, 1, 1};
}
void UnloadImage(Image) {}
void UnloadTexture(Texture2D) { --stub::texturasVivas; }
void SetTextureFilter(Texture2D, int) {}
Shader LoadShaderFromMemory(const char*, const char*) { return Shader{1u, nullptr}; }
int GetShaderLocation(Shader, const char*) { return 1; }
void SetShaderValue(Shader, int, const void*, int) {}
void SetShaderValueV(Shader, int, const void*, int, int) {}
void BeginShaderMode(Shader) {}
void EndShaderMode() {}
void UnloadShader(Shader) {}

// ---- rlgl falso (ver tests/stub/rlgl.h) ----
void rlSetTexture(unsigned int) {}
void rlDisableDepthMask() {}
void rlEnableDepthMask() {}
void rlBegin(int) {}
void rlEnd() {}
void rlColor4ub(unsigned char, unsigned char, unsigned char, unsigned char) {}
void rlNormal3f(float, float, float) {}
void rlTexCoord2f(float u, float v) {
    if (stub::nVerticesRlgl < stub::kMaxVerticesRlgl) stub::texcoordsRlgl[stub::nVerticesRlgl] = {u, v};
}
void rlVertex3f(float x, float y, float z) {
    ++stub::verticesDesenhados;
    if (stub::nVerticesRlgl < stub::kMaxVerticesRlgl) stub::verticesRlgl[stub::nVerticesRlgl++] = {x, y, z};
}
