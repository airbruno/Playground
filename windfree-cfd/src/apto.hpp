// Geometria do apartamento (metros), medida em escala na planta de arquitetura.
// x: esquerda->direita da planta; z: da fachada das janelas/varanda (z~1,6) para os fundos; y: altura.
#pragma once
#include <cstdint>
namespace apto {
constexpr float PXM = 102.f;                       // pixels da planta por metro (janela de 1,41 m)
constexpr float mx(float px) { return (px-8)/PXM; }
constexpr float mz(float py) { return (py-8)/PXM+1.6f; }   // 1,6 m de exterior à frente da fachada
constexpr float LX = 9.6f, LZ = 9.6f, LY = 2.56f;
struct R { float x0,x1,z0,z1,y0,y1; int zone; };   // em pixels da planta; y em metros
enum { SALA=1, COZ=2, HALL=3, DORM=4, SUITE=5, VAR=6, EXT=7, VAO=8 };
constexpr R AREAS[] = {
  {568,815,163,765,0,LY,SALA}, {815,987,514,765,0,LY,SALA}, {832,987,163,514,0,LY,COZ},
  {436,550,450,628,0,LY,HALL}, {550,568,514,628,0,LY,HALL},
  {297,550,26,433,0,LY,DORM}, {26,280,26,362,0,LY,SUITE}, {165,280,362,450,0,LY,SUITE}, {165,419,450,628,0,LY,SUITE},
  {568,989,26,147,0,LY,VAR},
  // vãos: portas internas abertas; uma folha de cada esquadria de correr aberta
  {419,436,465,547,0,2.10f,VAO}, {454,536,433,450,0,2.10f,VAO},
  {725,797,147,163,0,2.20f,VAO}, {842,893,147,163,0,2.20f,VAO},
  {629,929,8,26,1.10f,2.40f,VAO}, {104,176,8,26,1.20f,2.35f,VAO}, {347,419,8,26,1.20f,2.35f,VAO},
  {185,226,628,645,1.20f,2.35f,VAO},
  {-9,1200,-200,8,0,9,EXT}, {-9,276,645,1200,0,9,EXT} };
constexpr R BLOCKS[] = { {953,987,163,225,0,LY,0}, {900,987,299,306,0,LY,0}, {905,987,640,655,0,LY,0} }; // shaft e muretas
constexpr int zone(float x,float y,float z) {      // 0 = sólido
  auto in=[&](const R& r){ return x>mx(r.x0)&&x<mx(r.x1)&&z>mz(r.z0)&&z<mz(r.z1)&&y>r.y0&&y<r.y1; };
  if(x<0||x>LX||z<0||z>LZ||y<0||y>LY) return 0;
  for(auto& b:BLOCKS) if(in(b)) return 0;
  for(auto& a:AREAS) if(in(a)) return a.zone;
  return 0; }
constexpr bool front(float z) { return z<0.8f; }   // reservatório de ar externo
constexpr bool back(float x,float z) { return z>8.8f && x<mx(276); }
}
struct AptHeader { int32_t nx,nz; float t,Tsala,Tsala18,Tapt,Tout,Usala,fanQ,Qeff,flux; };  // + T,u,w em y=1,1 m
