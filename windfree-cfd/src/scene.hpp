// Geometria compartilhada entre o solver e o renderizador (metros).
// Suíte medida em escala na planta do apartamento (referência: janela de 1,41 m).
//   x: da parede do ar-condicionado (x=0) até a janela; x<0 é a passagem e o closet
//   y: altura
//   z: da parede da cabeceira (z=0) até a parede da TV
#pragma once
#include <cstdint>
namespace scene {
struct Box { float x0, x1, y0, y1, z0, z1; };
constexpr bool in(const Box& b, float x, float y, float z) {
  return x > b.x0 && x < b.x1 && y > b.y0 && y < b.y1 && z > b.z0 && z < b.z1; }
constexpr float RX = 3.28f, RZ = 2.48f;       // quarto
constexpr float LY = 2.56f;                   // pé-direito (hipótese: não consta na planta)
constexpr float WC_Z = 1.36f;                 // largura do banheiro; dali até RZ é a passagem
constexpr float NECK_X = -0.88f;              // fim da passagem estreita
constexpr float CL_X = -2.60f, CL_Z = 3.84f;  // fundo e largura do closet
// Aparelho na posição da planta; altura é hipótese
constexpr Box UNIT   {0.00f, 0.20f, 2.04f, 2.36f, 0.28f, 1.08f};
constexpr float SLOT_TOP = 2.12f;             // fenda da aleta: y 2,04..2,12
// Cama de casal 1,40 x 1,88 m, centrada entre as duas tomadas baixas da planta
constexpr Box BED    {0.84f, 2.24f, 0.00f, 0.56f, 0.00f, 1.88f};
constexpr float PC[2] = {1.18f, 1.90f};       // eixo de cada pessoa em x
constexpr Box PILLOW(int p) { return {PC[p]-.28f, PC[p]+.28f, .56f, .66f, .04f, .44f}; }
constexpr Box HEAD(int p)   { return {PC[p]-.08f, PC[p]+.08f, .66f, .86f, .12f, .34f}; }
constexpr Box TORSO(int p)  { return {PC[p]-.22f, PC[p]+.22f, .56f, .80f, .40f, 1.04f}; }
constexpr Box LEGS(int p)   { return {PC[p]-.18f, PC[p]+.18f, .56f, .72f, 1.04f, 1.80f}; }
constexpr Box PROBE(int p)  { return {PC[p]-.16f, PC[p]+.16f, .86f, 1.06f, .08f, .40f}; } // ar sobre o rosto
constexpr Box OVERBED {0.84f, 2.24f, 0.56f, 1.20f, 0.00f, 1.88f};
constexpr float SIDE_Z = 0.68f;               // corte lateral: centro do aparelho
constexpr float PLAN_Y = 0.98f;               // corte horizontal: logo acima das pessoas
constexpr float DRAFT = 0.15f;                // m/s, limite de "ar parado" (ASHRAE)
constexpr bool wall(float x, float y, float z) {
  if (y < 0 || y > LY || z < 0 || x > RX || x < CL_X) return true;
  if (x > 0) return z > RZ;
  if (x > NECK_X) return z < WC_Z || z > RZ;
  return z < WC_Z || z > CL_Z; }
constexpr bool person(float x, float y, float z) {
  for (int p = 0; p < 2; p++) if (in(HEAD(p),x,y,z) || in(TORSO(p),x,y,z) || in(LEGS(p),x,y,z)) return true;
  return false; }
constexpr bool solid(float x, float y, float z) {
  return wall(x,y,z) || in(UNIT,x,y,z) || in(BED,x,y,z) || person(x,y,z) || in(PILLOW(0),x,y,z) || in(PILLOW(1),x,y,z); }
}
// Quadro: cabeçalho + corte lateral (nx*ny: T,u,v) + corte horizontal (nx*nz: T,u,w), só o quarto (x>0).
struct FrameHeader {
  int32_t nx, ny, nz, phase;                  // phase: 0 = resfriamento rápido, 1 = manutenção
  float t, meanT, faceU[2], faceT[2], faceMean, bedDraft, flow, supplyT, power;
};
