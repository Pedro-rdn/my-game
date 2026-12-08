// RAYLIB FALSO, SÓ PARA OS TESTES. Não é o raylib de verdade.
// Declara só as funções que o projeto usa (com as assinaturas do raylib 5.5) e deixa os
// testes simularem teclado/mouse e contarem texturas. Nunca entra no executável do jogo.
#pragma once
#include <cstdarg>

struct Vector2 { float x, y; };
struct Vector3 { float x, y, z; };
struct Color { unsigned char r, g, b, a; };
struct Rectangle { float x, y, width, height; };
struct Image { void* data; int width, height, mipmaps, format; };
struct Texture { unsigned int id; int width, height, mipmaps, format; };
typedef Texture Texture2D;
struct Shader { unsigned int id; int* locs; };
constexpr int PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 = 7;
struct Camera3D { Vector3 position, target, up; float fovy; int projection; };
struct Ray { Vector3 position, direction; };

#define CLITERAL(type) type
#define LIGHTGRAY CLITERAL(Color){ 200, 200, 200, 255 }
#define GRAY      CLITERAL(Color){ 130, 130, 130, 255 }
#define DARKGRAY  CLITERAL(Color){ 80, 80, 80, 255 }
#define YELLOW    CLITERAL(Color){ 253, 249, 0, 255 }
#define RED       CLITERAL(Color){ 230, 41, 55, 255 }
#define GREEN     CLITERAL(Color){ 0, 228, 48, 255 }
#define SKYBLUE   CLITERAL(Color){ 102, 191, 255, 255 }
#define BEIGE     CLITERAL(Color){ 211, 176, 131, 255 }
#define BLACK     CLITERAL(Color){ 0, 0, 0, 255 }
#define BLANK     CLITERAL(Color){ 0, 0, 0, 0 }
#define WHITE     CLITERAL(Color){ 255, 255, 255, 255 }
#define RAYWHITE  CLITERAL(Color){ 245, 245, 245, 255 }

enum { FLAG_VSYNC_HINT = 0x40, FLAG_MSAA_4X_HINT = 0x20, FLAG_WINDOW_RESIZABLE = 4 };
enum { KEY_SPACE = 32, KEY_A = 65, KEY_D = 68, KEY_E = 69, KEY_R = 82, KEY_S = 83, KEY_W = 87, KEY_F1 = 290,
       KEY_LEFT_SHIFT = 340, KEY_RIGHT_SHIFT = 344 };
enum { MOUSE_BUTTON_LEFT = 0, MOUSE_BUTTON_RIGHT = 1 };
enum { CAMERA_PERSPECTIVE = 0 };
enum { TEXTURE_FILTER_POINT = 0 };
enum { SHADER_UNIFORM_FLOAT = 0, SHADER_UNIFORM_VEC3 = 2, SHADER_UNIFORM_INT = 4 };

void SetConfigFlags(unsigned int);
void InitWindow(int, int, const char*);
void CloseWindow();
void InitAudioDevice();
void CloseAudioDevice();
bool WindowShouldClose();
double GetTime();
float GetFrameTime();
int GetScreenWidth();
int GetScreenHeight();
bool IsKeyDown(int);
bool IsKeyPressed(int);
bool IsMouseButtonDown(int);
Vector2 GetMousePosition();
Ray GetMouseRay(Vector2, Camera3D);
Vector2 GetWorldToScreen(Vector3, Camera3D);
void BeginDrawing();
void EndDrawing();
void ClearBackground(Color);
void BeginMode3D(Camera3D);
void EndMode3D();
void DrawGrid(int, float);
void DrawPlane(Vector3, Vector2, Color);
void DrawCube(Vector3, float, float, float, Color);
void DrawCubeWires(Vector3, float, float, float, Color);
void DrawCylinder(Vector3, float, float, float, int, Color);
void DrawSphere(Vector3, float, Color);
void DrawCircle3D(Vector3, float, Vector3, float, Color);
void DrawLine3D(Vector3, Vector3, Color);
void DrawBillboardRec(Camera3D, Texture2D, Rectangle, Vector3, Vector2, Color);
void DrawRectangle(int, int, int, int, Color);
void DrawFPS(int, int);
void DrawText(const char*, int, int, int, Color);
int MeasureText(const char*, int);
const char* TextFormat(const char*, ...);
Image GenImageColor(int, int, Color);
Image LoadImage(const char*);
void ImageFormat(Image*, int);
void ImageDrawRectangle(Image*, int, int, int, int, Color);
void ImageDrawPixel(Image*, int, int, Color);
Texture2D LoadTextureFromImage(Image);
void UnloadImage(Image);
void UnloadTexture(Texture2D);
void SetTextureFilter(Texture2D, int);
Shader LoadShaderFromMemory(const char*, const char*);
int GetShaderLocation(Shader, const char*);
void SetShaderValue(Shader, int, const void*, int);
void SetShaderValueV(Shader, int, const void*, int, int);
void BeginShaderMode(Shader);
void EndShaderMode();
void UnloadShader(Shader);

// ---- só existe no falso: controle e contadores para os testes ----
namespace stub {
extern bool teclas[512];          // teclas seguradas
extern bool toques[512];          // teclas "apertadas agora" (consumidas ao ler)
extern bool mouse[8];             // botões do mouse segurados
extern Vector3 mouseRayDir;       // direção do raio do mouse (a partir de y = 10)
extern int  texturasVivas;        // texturas carregadas e ainda não liberadas
extern int  texturasVivasAoFechar;
extern int  janelaAberta;
extern long quadros;              // EndDrawing chamados
extern long maxQuadros;           // WindowShouldClose vira true depois disso
extern long chamadasDeDesenho;
extern long verticesDesenhados;   // rlVertex3f chamados (desenho texturizado)
void reiniciar();
}
