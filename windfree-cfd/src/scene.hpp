// Geometria compartilhada entre o solver e o renderizador (metros).
// x: distância da parede do ar-condicionado, y: altura, z: distância do plano de simetria.
#pragma once
#include <cstdint>
namespace scene {
struct Box { float x0, x1, y0, y1, zh; };  // zh = meia-largura em z
constexpr float LX = 5.12f, LY = 2.72f, LZH = 1.76f;
constexpr Box UNIT   {0.00f, 0.24f, 2.20f, 2.52f, 0.42f};
constexpr float SLOT_TOP = 2.28f;             // fenda da aleta: y 2.20..2.28
constexpr Box SEAT   {3.00f, 3.68f, 0.00f, 0.44f, 0.72f};
constexpr Box BACK   {3.68f, 3.88f, 0.00f, 0.88f, 0.72f};
constexpr Box SHIN   {2.84f, 3.00f, 0.00f, 0.48f, 0.20f};
constexpr Box THIGH  {2.84f, 3.44f, 0.44f, 0.60f, 0.20f};
constexpr Box TORSO  {3.40f, 3.64f, 0.44f, 1.08f, 0.20f};
constexpr Box HEAD   {3.40f, 3.60f, 1.08f, 1.36f, 0.08f};
// Sonda: ar logo à frente do rosto e do peito
constexpr Box PROBE  {3.08f, 3.36f, 0.80f, 1.36f, 0.16f};
constexpr float DRAFT = 0.15f;                // m/s, limite de "ar parado" (ASHRAE)
}
// Quadro gravado pelo solver, seguido de nx*ny floats de T, u, v (plano central).
struct FrameHeader {
  int32_t nx, ny, phase;                      // phase: 0 = resfriamento rápido, 1 = manutenção
  float t, meanT, probeU, probeT, draftFrac, flow, supplyT, power, headFootDT;
};
