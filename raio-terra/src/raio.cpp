// "Como mediram o raio da Terra pela primeira vez?": Short de 58 s no estilo de style-hd.md. Motor 3D em ../ar-condicionado/src/comum.
// Tempos = narração (voz/raio.mp3) + 0,3 s. O último trecho repete o primeiro lugar com tempo t - DUR: loop.
// A haste, a sombra, a curva do chão e a fatia do disco usam o ângulo verdadeiro: 7,2 graus = 1/50 de volta.
#ifndef DURACAO
#define DURACAO 58
#endif
#define QPS 60
#include "../../ar-condicionado/src/comum/hd.hpp"
using std::string;
float ease(float a, float b, float t) { return ss(a, b, t); }
constexpr float VAO = 8, TR = .5f, ANG = 7.2f * PI / 180; const float TAN = tanf(ANG);
string mil(int v) { string s = std::to_string(v); if (v >= 1000) s.insert(s.size() - 3, "."); return s; }

// ---------- trechos ----------
enum { GLOBO, SABIO, POCO, HASTE, CURVA, DISCO, PILARES };
struct Seg { float ini; int lug, tipo; float x, y, g0, g1, alt, esc, cy; };
const vector<Seg> SG = {{0, 0, GLOBO, 0, 1.55f, .2f, -.1f, .16f, 60, 266}, {4.75f, 1, SABIO, 0, 1.45f, -.3f, .25f, .16f, 58, 262}, {9.6f, 2, POCO, 0, 1.65f, .3f, .0f, .2f, 55, 266}, {16.7f, 3, HASTE, 0, 1.6f, -.25f, -.05f, .16f, 56, 266}, {19.3f, 3, HASTE, .1f, 1.15f, -.05f, .12f, .2f, 92, 262}, {23.0f, 4, CURVA, 0, 1.45f, -.12f, .12f, .1f, 58, 262}, {28.3f, 5, DISCO, 0, 1.75f, -.3f, -.05f, .08f, 53, 262}, {32.0f, 5, DISCO, 0, 1.75f, -.05f, .2f, .08f, 53, 262}, {39.5f, 5, DISCO, 0, 1.75f, .2f, -.15f, .08f, 55, 262}, {44.3f, 6, PILARES, 0, 1.45f, -.25f, .05f, .18f, 55, 262}, {50.5f, 6, PILARES, 0, 1.45f, .05f, .25f, .18f, 57, 262}, {54.1f, 7, GLOBO, 0, 1.55f, .45f, .2f, .16f, 60, 266}};
const int NS = SG.size(); float px(int l) { return l * VAO; } float fim(int e) { return e + 1 < NS ? SG[e + 1].ini : DUR; }
int etapa(float t) { int e = 0; while (e < NS - 1 && t >= SG[e + 1].ini) e++; return e; }
float tempo(int lug, float t) { return lug == SG.back().lug ? t - DUR : t; }

// ---------- estados do disco ----------
int fatias(float t) { return t < 28.9f ? 1 : 1 + int(49 * cl((t - 29.0f) / 2.2f)); }
int voltas(float t) { return t < 33.4f ? 0 : 1 + int(49 * cl((t - 35.3f) / 1.5f)); } // fatias do anel já medidas
float radianos(float t) { return 2 * PI * cl((t - 40.2f) / 1.7f); }
int estadios(float t) { return voltas(t) * 5000; }

// ---------- peças ----------
bool terra(float lon, float lat) { static const float E[][4] = {{8, 18, 26, 15}, {24, -10, 13, 24}, {36, 6, 14, 9}, {15, 50, 21, 9}, {-4, 41, 6, 5}, {18, 63, 9, 8}, {34, 39, 9, 3.5f}, {47, 24, 11, 10}, {85, 52, 52, 20}, {62, 33, 16, 10}, {78, 20, 9, 13}, {108, 30, 16, 14}, {104, 14, 7, 9}, {115, 0, 9, 6}, {134, -25, 19, 12}, {-100, 48, 30, 20}, {-92, 20, 9, 8}, {-60, -10, 17, 20}, {-68, -38, 7, 16}, {-42, 72, 14, 9}, {47, -19, 3, 7}, {-2, 54, 4, 5}}; float n = .25f * (noise(lon * .12f + 40, lat * .12f + 40) - .5f);
  for (auto &k : E) { float d = lon - k[0]; if (d > 180) d -= 360; if (d < -180) d += 360; if (hypotf(d / k[2], (lat - k[1]) / k[3]) < 1 + n) return true; } return lat < -72; }
constexpr float RG = 1.15f, YG = 1.62f; float balanco(float r) { return .5f + .16f * sinf(2 * PI * r / 14.5f); } // longitude no centro da tela (rad); período divide 58 s
P ponto_globo(float lon, float lat, float r) { lon = lon * PI / 180 - balanco(r); lat *= PI / 180; return {sinf(lon) * cosf(lat), sinf(lat), cosf(lon) * cosf(lat)}; }
Hit globo(P p, float r) { P c{0, YG, 0}; Hit h{esfera(p, c, RG), M_AZUL}; P e = ponto_globo(31, 27, r); h = h | Hit{tubo(p, c + e * RG, c + e * (RG + .62f), .035f, .03f), M_SANGUE} | Hit{esfera(p, c + e * (RG + .62f), .07f), M_OURO}; P q = rz(p - c, .41f); float a = len2(len2(q.x, q.y) - 1.36f, q.z) - .04f; if (q.x < -.3f) a = max(a, .05f); h = h | Hit{a, M_OURO}; h = h | Hit{cilindro(p, {0, 0, 0}, {0, .14f, 0}, .6f, .04f), M_OURO} | Hit{cilindro(p, {0, .1f, 0}, {0, .36f, 0}, .09f), M_OURO}; return h | Hit{esfera(p, {-1.75f, 3.05f, .2f}, .3f), M_NERVO}; }
Hit coluna(P p, float alt) { float r = len2(p.x, p.z), a = atan2f(p.z, p.x), s = PI / 6; a -= s * roundf(a / s); float f = max(r - .2f + .03f * p.y / alt + .018f * cosf(a * 12), fabsf(p.y - alt / 2) - alt / 2); return Hit{min(f * .8f, min(caixa(p, {0, .07f, 0}, {.3f, .07f, .3f}, .02f), caixa(p, {0, alt + .05f, 0}, {.3f, .08f, .3f}, .02f))), M_BRANCO}; }
Hit sabio(P p, float t, float r) { Hit h = coluna(p - P{-1.55f, 0, -.6f}, 2.5f) | coluna(p - P{1.55f, 0, -.6f}, 2.5f); h = h | Hit{caixa(p, {0, 2.72f, -.6f}, {1.95f, .12f, .36f}, .02f), M_OSSO}; P q = p - P{-.35f, 0, .1f}; // figura simbólica, sem rosto
  Hit m{smin(tubo(q, {0, .15f, 0}, {0, 1.35f, 0}, .42f, .2f), elipse(q, {0, 1.35f, 0}, {.36f, .2f, .22f}), .12f), M_BRANCO}; m.d = max(m.d, -q.y); h = h | m; h = h | Hit{tubo(q, {-.28f, 1.42f, .12f}, {.3f, .55f, .36f}, .085f, .1f), M_ROXO}; h = h | Hit{esfera(q, {0, 1.78f, .02f}, .2f), M_PELE} | Hit{smin(elipse(q, {0, 1.62f, .13f}, {.15f, .2f, .11f}), elipse(q, {0, 1.86f, -.05f}, {.215f, .17f, .2f}), .03f), M_ACO};
  float a = .1f * sinf(r * 2); P mao{.72f, 1.25f + a, .35f}; h = h | Hit{tubo(q, {.3f, 1.38f, .05f}, mao, .1f, .07f), M_BRANCO} | Hit{esfera(q, mao, .08f), M_PELE}; h = h | Hit{tubo(q, {.74f, .05f, .38f}, {.74f, 2.1f, .38f}, .035f, .03f), M_LARANJA}; // haste de medir
  P k = p - P{1.05f, 0, .45f}; h = h | Hit{cilindro(k, {0, 0, 0}, {0, .5f, 0}, .3f, .03f), M_LARANJA}; for (int i = 0; i < 4; i++) { P o = k - P{.14f * cosf(i * 1.6f), .5f, .14f * sinf(i * 1.6f)}; h = h | Hit{tubo(o, {0, -.1f, 0}, {.06f * cosf(i * 1.6f), .42f, .06f * sinf(i * 1.6f)}, .065f, .065f), M_DENTINA}; } (void)t; return h; }
Hit palmeira(P p) { Hit h{tubo(p, {0, 0, 0}, {.12f, .8f, 0}, .08f, .065f), M_LARANJA}; h = h | Hit{tubo(p, {.12f, .8f, 0}, {.1f, 1.35f, 0}, .065f, .05f), M_LARANJA}; for (int i = 0; i < 7; i++) { P q = ry(p - P{.1f, 1.37f, 0}, i * 2 * PI / 7); float c = q.x * q.x * .9f; h = h | Hit{max(caixa({q.x, q.y + c - .1f * q.x, q.z}, {.33f, 0, 0}, {.33f, .018f, .085f}), -1.f) * .6f, M_VERDE}; } return h; }
constexpr float YP = 1.15f; Hit poco(P p) { float g = caixa(p, {0, YP / 2, -.35f}, {1.95f, YP / 2, .75f}, .03f); float f = max(len2(p.x, p.z - .4f) - .42f, .14f - p.y); Hit h{max(g, -f), M_DENTINA}; float an = max(len2(len2(p.x, p.z - .4f) - .5f, fabsf(p.y - YP - .09f) - .05f) - .06f, p.z - .4f); h = h | Hit{an, M_ACO}; h = h | Hit{max(caixa(p, {0, .2f, .1f}, {.44f, .07f, .31f}), len2(p.x, p.z - .4f) - .43f), M_AZUL}; float w = max(fabsf(len2(p.x, p.z - .4f) - .44f) - .02f, max(p.z - .4f, max(p.y - YP, .1f - p.y))); h = h | Hit{w, M_OSSO}; return h | palmeira(p - P{-1.3f, YP, -.45f}) | Hit{esfera(p, {0, 3.2f, .1f}, .3f), M_NERVO}; }
constexpr float HH = 2.3f, YH = .2f; Hit haste(P p, float t) { Hit h{caixa(p, {0, .1f, 0}, {1.95f, .1f, 1.0f}, .03f), M_DENTINA}; h = h | coluna(p - P{-1.5f, YH, -.7f}, 1.6f) | coluna(p - P{1.5f, YH, -.7f}, 1.6f) | coluna(p - P{.95f, YH, -.75f}, 1.6f); h = h | Hit{caixa(p, {1.22f, YH + 1.78f, -.72f}, {.62f, .08f, .32f}, .02f), M_OSSO}; h = h | Hit{cilindro(p, {0, YH, .2f}, {0, YH + HH, .2f}, .045f), M_SANGUE};
  float L = HH * TAN * ease(17.2f, 19.6f, t); if (L > .02f) h = h | Hit{caixa(p, {L / 2, YH + .008f, .2f}, {L / 2 + .02f, .014f, .05f}), M_ESCURO}; float s = 3.1f; float k = 1 - ease(18.8f, 19.3f, t); if (k > .05f) h = h | Hit{esfera(p, {HH * TAN - s * TAN, YH + s, .2f}, .26f * k), M_NERVO}; return h; }
constexpr float RC = 9, XC = -.6f, YC = .75f; const P CC{XC, YC - RC, 0}; // arco de raio 9: as duas cidades ficam a 7,2 graus de verdade
P arco(float a, float r) { return CC + P{sinf(a) * r, cosf(a) * r, 0}; }
Hit curva(P p) { float d = max(len2(p.x - CC.x, p.y - CC.y) - RC, max(fabsf(p.z) - .6f, max(fabsf(p.x) - 2.05f, -p.y))); Hit h{d, M_DENTINA}; for (float a : {0.f, ANG}) h = h | Hit{tubo(p, arco(a, RC), arco(a, RC + 1.0f), .045f, .045f), a == 0 ? M_AZUL : M_SANGUE}; P b = arco(ANG, RC), c = arco(ANG, RC + 1); float L = c.x - b.x; h = h | Hit{caixa(p, {b.x + L / 2, b.y, 0}, {L / 2 + .01f, .022f, .06f}), M_ESCURO}; return h; }
constexpr float YD = 1.9f, RD = 1.42f; float volta(P p) { float a = atan2f(p.x, p.y - YD); return a < 0 ? a + 2 * PI : a; } // 0 no topo, sentido horário
Hit disco(P p, float t) { P q = p - P{0, YD, 0}; float r = len2(q.x, q.y); Hit h{max(r - RD, fabsf(q.z) - .1f), M_RESINA}; h = h | Hit{max(fabsf(r - RD - .12f) - .1f, fabsf(q.z) - .14f), M_ESCURO}; h = h | Hit{caixa(p, {0, .12f, 0}, {.9f, .12f, .35f}, .04f), M_OURO}; float k = ease(41.7f, 42.3f, t); if (k > .01f) h = h | Hit{tubo(p, {0, YD, .16f}, {0, YD + (RD + .1f) * k, .16f}, .055f, .055f), M_SANGUE} | Hit{esfera(p, {0, YD, .16f}, .11f), M_OURO}; return h; }
const float KM[3] = {6267, 7361, 6371}, QK[3] = {46.6f, 48.1f, 51.3f}; const int CK[3] = {M_LARANJA, M_ROXO, M_AZUL};
Hit pilares(P p, float t) { Hit h{1e9f, 0}; for (int i = 0; i < 3; i++) { float x = (i == 2 ? 0 : i ? 1.35f : -1.35f), a = 2.35f * KM[i] / 7361 * queda((t - QK[i]) / .7f) * (t > QK[i]); h = h | Hit{cilindro(p, {x, 0, 0}, {x, .1f, 0}, .5f, .03f), M_ACO}; if (a > .05f) h = h | Hit{caixa(p, {x, .1f + a / 2, 0}, {.36f, a / 2, .36f}, .04f), CK[i]}; } return h; }
Hit estacao(int tipo, P p, float t, float r) { float lim = caixa(p, {0, 1.9f, 0}, {2.9f, 2.6f, 2.0f}); if (lim > 1) return {lim, M_ESCURO}; Hit h{caixa(p, {0, -.16f, 0}, {2.15f, .16f, 1.15f}, .08f), M_ESCURO}; switch (tipo) { case GLOBO: return h | globo(p, r); case SABIO: return h | sabio(p, t, r); case POCO: return h | poco(p); case HASTE: return h | haste(p, t); case CURVA: return h | curva(p); case DISCO: return h | disco(p, t); default: return h | pilares(p, t); } }
void textura(int tipo, P p, P n, float t, float r, int &m, float &v) {
  if (m == M_ESCURO && p.y < 0) { if (n.z > .5f && fabsf(p.y + .16f) < .05f && fmodf(p.x + p.y + 20, .3f) >= .15f) m = M_OURO; return; }
  if (tipo == GLOBO && m == M_AZUL) { P q = (p - P{0, YG, 0}) * (1 / RG); float lat = asinf(cl(q.y, -1, 1)) * 180 / PI, lon = (atan2f(q.x, q.z) + balanco(r)) * 180 / PI; if (lon > 180) lon -= 360; if (lon < -180) lon += 360; if (terra(lon, lat)) m = lat > 74 || lat < -70 ? M_BRANCO : (lat > 13 && lat < 33 && lon > -18 && lon < 60) ? M_DENTINA : M_VERDE; return; }
  if (m == M_NERVO) { v = max(v, .72f); return; }
  if (tipo == POCO && m == M_DENTINA && n.z > .5f) { float y = p.y + .05f * sinf(p.x * 3); if (fmodf(y, .28f) < .03f) v -= .2f; if (y < .56f) m = M_LARANJA; return; }
  if ((tipo == POCO || tipo == HASTE || tipo == CURVA) && m == M_DENTINA) { if (rnd(floorf(p.x * 22), floorf(p.z * 22) + 99) > .93f) v -= .12f; if (tipo == CURVA && n.z > .5f) { float d = RC - len2(p.x - CC.x, p.y - CC.y); if (d > .12f) { m = M_LARANJA; if (fmodf(d, .2f) < .025f) v -= .2f; } } return; }
  if (m == M_OSSO && tipo == POCO) { if (fmodf(p.y, .16f) < .025f || fmodf(atan2f(p.x, .4f - p.z) + 9 + (int(p.y / .16f) % 2) * .2f, .4f) < .05f) v -= .22f; }
  if (tipo == DISCO && n.z > .5f) { float a = volta(p), q = len2(p.x, p.y - YD); int k = a / ANG; if (m == M_RESINA) { float b = a - k * ANG; if (k < fatias(t)) { m = k == 0 ? M_LARANJA : M_AZUL; } if (k % 2) v -= .13f; if (q > .25f && b * q < .018f) v -= .25f; }
    if (m == M_ESCURO) { if (a < radianos(t)) { int j = a; m = j == 6 ? M_LARANJA : j % 2 ? M_VERDE : M_NERVO; v = max(v, .6f); } else if (k < voltas(t)) { m = M_OURO; if (k % 2) v -= .12f; } } }
  if (tipo == PILARES && n.z > .6f && (m == M_LARANJA || m == M_ROXO || m == M_AZUL) && fmodf(p.y - .1f, 2.35f / 7.361f) < .025f) v -= .25f; // uma linha a cada 1.000 km
}
Hit linha(P p) { Hit h{tubo(p, {-60, -.5f, 1.72f}, {160, -.5f, 1.72f}, .09f, .09f), M_AZUL}; h = h | Hit{tubo(p, {-60, -.74f, 1.72f}, {160, -.74f, 1.72f}, .09f, .09f), M_LARANJA}; return h | Hit{caixa({p.x - roundf(p.x / 2) * 2, p.y, p.z}, {0, -.62f, 1.68f}, {.07f, .26f, .12f}, .02f), M_ACO}; }

struct Vista { P alvo; float giro, alt, esc, cy; };
Vista vista(float t) {
  auto um = [&](int e) { const Seg &s = SG[e]; float u = cl((t - s.ini) / (fim(e) - s.ini)); return Vista{{px(s.lug) + s.x, s.y, 0}, mix(s.g0, s.g1, u), s.alt, s.esc * (1 + .05f * sinf(u * PI)), s.cy}; };
  auto mis = [&](Vista p, Vista q, float k, bool longe) { return Vista{mix(p.alvo, q.alvo, k), mix(p.giro, q.giro, k), mix(p.alt, q.alt, k), mix(p.esc, q.esc, k) * (1 - (longe ? .22f : 0.f) * sinf(k * PI)), mix(p.cy, q.cy, k)}; };
  int e = etapa(t); if (e < NS - 1 && t > fim(e) - TR) return mis(um(e), um(e + 1), ease(fim(e) - TR, fim(e) + TR, t), SG[e].lug != SG[e + 1].lug); if (e > 0 && t < SG[e].ini + TR) return mis(um(e - 1), um(e), ease(SG[e].ini - TR, SG[e].ini + TR, t), SG[e].lug != SG[e - 1].lug); return um(e); }

// ---------- textos ----------
struct Pl { float a, b; int n; const char *l1, *l2; }; struct R { float a, b; const char *s; bool duas, faixa; };
const Pl PG[] = {{-1, 4.4f, 0, "MEDIR A *TERRA*", "COM UMA SOMBRA?"}, {4.9f, 9.3f, 0, "QUEM MEDIU?", ""}, {9.8f, 16.4f, 1, "E O SOL EM SIENA?", ""}, {16.9f, 22.7f, 2, "E EM ALEXANDRIA?", ""}, {23.1f, 28, 3, "POR QUE MUDA?", ""}, {28.5f, 31.8f, 4, "QUE FATIA É ESSA?", ""}, {32.1f, 39.2f, 5, "QUAL É A VOLTA?", ""}, {39.6f, 44, 6, "E O *RAIO*?", ""}, {44.5f, 50.2f, 7, "E EM KM?", ""}, {50.6f, 53.8f, 0, "E O VALOR ATUAL?", ""}, {54.3f, 60, 0, "UMA *SOMBRA*", "E UMA CONTA"}};
const R RS[] = {{.8f, 4.3f, "HÁ MAIS DE 2.000 ANOS", true, true}, {5.6f, 7.7f, "A PRIMEIRA COM MÉTODO CONHECIDO", false, false}, {7.9f, 9.2f, "ERATÓSTENES", false, false}, {11.5f, 13, "MEIO-DIA, SOLSTÍCIO DE JUNHO", false, false}, {13.2f, 15.2f, "O SOL ILUMINA O FUNDO", false, false}, {15.3f, 16.3f, "NENHUMA SOMBRA", false, false}, {17.4f, 20.2f, "NA MESMA HORA, HÁ SOMBRA", false, false}, {20.5f, 22.6f, "7,2° = 1/50 DE VOLTA", false, false}, {23.4f, 25.3f, "RAIOS PARALELOS", false, false}, {25.5f, 27.9f, "O CHÃO É QUE FAZ CURVA", false, false}, {28.6f, 30.0f, "MESMO ÂNGULO NO CENTRO", false, false}, {30.1f, 31.7f, "7,2° x 50 = 360°", false, false}, {33.3f, 35.1f, "5.000 ESTÁDIOS", false, false}, {35.3f, 39.1f, "5.000 x 50 = 250.000", false, false}, {40.3f, 42, "250.000 / (2 x PI)", false, false}, {42.2f, 43.9f, "QUASE 40.000 ESTÁDIOS", false, false}, {45.4f, 46.6f, "DEPENDE DO ESTÁDIO", false, false}, {46.9f, 50.1f, "DE 6.300 A 7.400 KM", false, false}, {51.5f, 53.7f, "6.371 KM, RAIO MÉDIO", false, false}, {55, 60, "ERATÓSTENES, CERCA DE 240 A.C.", true, true}};

void frame(int f, vector<C> &out) {
  float t = f / float(FPS), r = t; Img im(W, H); GB g; fundo(im); Vista q = vista(t); int e = etapa(t), e2 = -1; if (e < NS - 1 && t > fim(e) - TR - .1f) e2 = e + 1; else if (e > 0 && t < SG[e].ini + TR + .1f) e2 = e - 1; if (e2 >= 0 && SG[e2].lug == SG[e].lug) e2 = -1;
  Cam3 c = Cam3::orbita(q.alvo, q.giro, q.alt, q.esc, 11, W / 2, q.cy); auto loc = [&](P p, int s) { return p - P{px(SG[s].lug), 0, 0}; }; auto ts = [&](int s) { return tempo(SG[s].lug, t); };
  float luz = ease(9.1f, 10.1f, t) * (1 - ease(27.8f, 28.8f, t)); // sem a sombra do estúdio nas cenas em que a sombra é o assunto
  render(im, g, c, [&](P p) -> Hit { Hit h = linha(p) | estacao(SG[e].tipo, loc(p, e), ts(e), r); if (e2 >= 0) h = h | estacao(SG[e2].tipo, loc(p, e2), ts(e2), r); return h; },
    [&](P p, P n, int &m, float &v) { if (p.z > 1.5f && p.y < -.3f) { if ((m == M_AZUL && fmodf(p.x - r * 1.2f + 400, .8f) < .22f) || (m == M_LARANJA && fmodf(p.x + r * 1.2f + 400, .8f) < .22f)) v += .25f; return; } int s = e2 >= 0 && fabsf(p.x - px(SG[e2].lug)) < fabsf(p.x - px(SG[e].lug)) ? e2 : e; textura(SG[s].tipo, loc(p, s), n, ts(s), r, m, v); }, 40, 1 - luz); contorno(im, g, .16f);
  auto cor = [](int m) { return MATS[m].c[3]; }; const C SOLC = hex(0xfdf08c), SOL2 = hex(0xf0b92c);

  // ---------- raios de sol e linhas ----------
  for (int s : {e, e2}) { if (s < 0) continue; float tl = ts(s), X = px(SG[s].lug); auto T = [&](P p) { return c.tela(p + P{X, 0, 0}); }; auto pt = [&](P p, int z, C k, float fol = .05f) { ponto(im, g, c, p + P{X, 0, 0}, z, k, fol); };
    auto raio = [&](P a, P b, int n, float vel, int id) { for (int i = 0; i < n; i++) { float u = r * vel + i / float(n) + rnd(id, 3); u -= floorf(u); pt(mix(a, b, u), 2, i % 2 ? SOLC : SOL2, .1f); } };
    auto halo = [&](P p, float R) { V z = T(p); brilho(im, z, R * q.esc, .5f, LUZ); for (int i = 0; i < 12; i++) { float a = i * PI / 6 + r * .3f; P d{cosf(a), sinf(a), 0}; for (float k : {.42f, .5f}) pt(p + d * (k + .03f * sinf(r * 5 + i * 2)), 2, SOLC, .3f); } };
    switch (SG[s].tipo) {
    case GLOBO: halo({-1.75f, 3.05f, .2f}, .8f); for (int i = 0; i < 6; i++) { P o{-1.5f + .1f * i, 2.95f - .16f * i, .5f}; raio(o, o + P{1.1f, -.75f, .4f}, 5, .4f, i); } break;
    case POCO: halo({0, 3.2f, .1f}, .8f); for (int i = 0; i < 7; i++) { float x = -.3f + .1f * i; raio({x, 2.85f, .2f}, {x, .28f, .2f}, 12, .45f, i); } if (tl > 13) { V z = T({0, .3f, .3f}); brilho(im, z, 34, .55f * ease(13, 13.8f, tl) * (.85f + .15f * sinf(r * 5))); } break;
    case HASTE: { float y = YH + 3.1f; if (tl < 19) halo({HH * TAN - 3.1f * TAN, y, .2f}, .7f); for (int i = -3; i < 5; i++) { float x = HH * TAN + i * .3f; if (i == 0) continue; raio({x - 2.9f * TAN, YH + 2.9f, .2f}, {x, YH, .2f}, 11, .4f, i + 9); } if (tl > 19.4f) for (int i = 0; i < 70; i++) pt({HH * TAN * (1 - i / 70.f), YH + HH * i / 70.f, .26f}, 1 + (i % 3 == 0), SOLC, .3f); break; }
    case CURVA: for (int i = 0; i < 12; i++) { float x = -1.9f + i * .345f; float y = CC.y + sqrtf(RC * RC - (x - CC.x) * (x - CC.x)); raio({x, 3.15f, .1f}, {x, y, .1f}, 11, .4f, 0); } if (tl > 25.4f) { float k = ease(25.4f, 26.6f, tl); for (float a : {0.f, ANG}) for (int i = 0; i < 60 * k; i++) { P p = arco(a, RC - i * .05f); V z = T(p + P{0, 0, .62f}); if (i % 3 < 2 && z.y < H && z.y > 0) im.rect(z.x - 1, z.y - 1, 2, 2, a == 0 ? cor(M_AZUL) : cor(M_SANGUE)); } } break;
    } }
  for (int i = 1; i < NS; i++) pulso(im, t, SG[i].ini + .35f, c.tela({px(SG[i].lug) + SG[i].x, SG[i].y, 0}), SG[i].lug == SG[i - 1].lug ? 60 : 120);

  // ---------- etiquetas, respostas e placas ----------
  auto et = [&](float a, float b, const char *s, int lug, P p, int x, int y, int m) { etiqueta(im, t, a, b, s, c.tela(p + P{px(lug), 0, 0}), x, y, cor(m)); };
  et(1.6f, 4.3f, "HASTE NO EGITO", 0, P{0, YG, 0} + ponto_globo(31, 27, r) * 1.5f, 128, 384, M_SANGUE); et(6.2f, 9.2f, "240 A.C.", 1, {-.35f, .6f, .5f}, 34, 372, M_ROXO); et(10.2f, 16.3f, "SIENA (ASSUÃ)", 2, {-1.3f, 1.2f, .2f}, 24, 372, M_DENTINA); et(13.3f, 16.3f, "POÇO", 2, {.2f, .5f, .2f}, 180, 372, M_AZUL);
  et(18.0f, 19.1f, "HASTE", 3, {0, 1.5f, .25f}, 34, 372, M_SANGUE); et(19.8f, 22.7f, "SOMBRA", 3, {HH * TAN * .6f, YH + .02f, .25f}, 150, 384, M_ESCURO); et(20.9f, 22.7f, "7,2°", 3, {HH * TAN * .25f, YH + HH * .7f, .25f}, 190, 170, M_OURO);
  et(23.6f, 27.9f, "ALEXANDRIA", 4, arco(ANG, RC + .1f) + P{0, 0, .1f}, 136, 372, M_SANGUE); et(24.0f, 27.9f, "SIENA", 4, arco(0, RC + .1f) + P{0, 0, .1f}, 30, 372, M_AZUL); et(28.7f, 31.7f, "7,2°", 5, {.06f, YD + 1.05f, .11f}, 190, 142, M_LARANJA);
  et(33.4f, 39.1f, "5.000", 5, {.09f, YD + RD + .1f, .15f}, 196, 142, M_OURO); et(37.9f, 39.1f, "250.000 ESTÁDIOS", 5, {0, YD - RD - .12f, .15f}, 54, 384, M_OURO); et(40.7f, 41.9f, "6,28 RAIOS NA VOLTA", 5, {.9f, YD - RD * .8f, .15f}, 40, 384, M_VERDE); et(42.3f, 43.9f, "RAIO", 5, {0, YD + .9f, .2f}, 190, 142, M_SANGUE);
  et(47.0f, 53.8f, "6.300", 6, {-1.35f, 1.1f, .37f}, 24, 360, M_LARANJA); et(48.5f, 53.8f, "7.400", 6, {1.35f, 1.1f, .37f}, 194, 360, M_ROXO); et(51.8f, 53.8f, "6.371 HOJE", 6, {0, .9f, .37f}, 92, 384, M_AZUL);
  if (in(t, 45.2f, 50.3f)) for (int i = 0; i < 2; i++) { const char *l = i ? "ESTÁDIO DE 185 M" : "ESTÁDIO DE 157,5 M"; if (t < QK[i]) continue; escreve(im, MINI, 10, i ? W - 24 - largura(MINI, l) : 24, 446, l, CREME); }
  for (auto &a : RS) resposta(im, t, a.a, a.b, a.s, a.duas, a.faixa); for (auto &p : PG) placa(im, t, p.a, p.b, p.n, p.l1, p.l2);

  // ---------- painel ----------
  string rit = "240 A.C.", nome = "ÂNGULO", val = "?"; int cs = 4; float mv = .1f; C mc = cor(M_OURO);
  if (e == 2) { rit = "SIENA"; val = "0°"; mv = 0; mc = cor(M_AZUL); } else if (e == 3 || e == 4) { rit = "ALEXANDRIA"; float a = 7.2f * ease(17.2f, 19.6f, t); char b[16]; snprintf(b, 16, "%d,%d°", int(a + .01f), int(a * 10 + .1f) % 10); val = b; mv = a / 7.2f; mc = cor(M_SANGUE); } else if (e == 5) { rit = "A CURVA"; val = "7,2°"; mv = 1; mc = cor(M_SANGUE); }
  else if (e == 6) { rit = "1 VOLTA"; nome = "FATIAS"; cs = 2; val = std::to_string(fatias(t)); mv = fatias(t) / 50.f; mc = cor(M_AZUL); } else if (e == 7) { rit = "A VOLTA"; nome = "ESTÁDIOS"; cs = 7; val = mil(estadios(t)); mv = voltas(t) / 50.f; } else if (e == 8) { rit = "O RAIO"; nome = "ESTÁDIOS"; cs = 7; float k = ease(40.3f, 42.1f, t); val = mil(lroundf(mix(250000, 39789, k))); mv = 1 - .84f * k; mc = cor(M_SANGUE); }
  else if (e == 9 || e == 10) { rit = e == 10 ? "HOJE" : "EM KM"; nome = "RAIO KM"; cs = 5; int i = t >= QK[2] ? 2 : t >= QK[1] ? 1 : t >= QK[0] ? 0 : -1; val = i < 0 ? "?" : i == 2 ? "6.371" : i ? "7.361" : "6.267"; mv = i < 0 ? 0 : KM[i] / 7361; mc = i < 0 ? mc : cor(CK[i]); }
  painel(im, rit, false, nome, val, barras(im, mv, mc), cs); emite(im, out);
}

// ---------- áudio: 96 tempos em 58 s, modo frígio dominante, cordas dedilhadas e tambor ----------
void audio(const char *path) {
  Audio a; const float B = 58.f / 96; uint32_t seed = 9; auto wn = [&] { seed = seed * 1664525u + 1013904223u; return int32_t(seed) / 2147483648.f; };
  const int BX[4] = {40, 41, 40, 38}, AC[4][3] = {{52, 56, 59}, {53, 57, 60}, {52, 56, 59}, {50, 53, 57}}, ESC[8] = {64, 65, 68, 69, 71, 72, 74, 76}; const int MEL[32] = {0, -1, 2, 3, 4, -1, 3, 2, 1, -1, 3, 4, 5, -1, 4, 3, 4, -1, 5, 6, 7, -1, 5, 4, 3, 2, 1, -1, 2, -1, 0, -1};
  auto corda = [&](float t, int m, float g, float pan, float q) { float f = hz(m); a.add(t, .5f, g, pan, [&](float x) { return (tri(f * x) + .5f * sinf(4 * PI * f * x) * expf(-x * 9) + .25f * sq(f * x, .2f) * expf(-x * 25)) * expf(-x * q); }); };
  for (int b = 0; b < 96; b++) { float t = b * B; int h = b / 4 % 4; bool cheio = b % 32 >= 8;
    a.add(t, .3f, b % 2 ? .16f : .36f, 0, [&](float x) { return sinf(2 * PI * ((b % 2 ? 90 : 52) * x + 5 * (1 - expf(-x * 30)))) * expf(-x * 12); }); if (b % 4 == 3) a.add(t + B / 2, .2f, .16f, .1f, [&](float x) { return sinf(2 * PI * 110 * x) * expf(-x * 20); });
    for (int s = 0; s < 4; s++) a.add(t + s * B / 4, .04f, s % 2 ? .035f : .018f, .3f, [&](float x) { return wn() * expf(-x * 90); });
    corda(t, BX[h], .2f, 0, 5); for (int s = 0; s < 4; s++) if (s || b % 2) corda(t + s * B / 4, AC[h][(s + b) % 3] + 12, .04f, s % 2 ? .4f : -.4f, 9);
    if (cheio) for (int s = 0; s < 2; s++) { int m = MEL[(b * 2 + s) % 32]; if (m >= 0) corda(t + s * B / 2, ESC[m] + 12, .05f, .15f, 6); } }
  auto whoosh = [&](float t, float d, float g) { float lp = 0; a.add(t, d, g, 0, [&](float x) { float u = x / d; lp += (.03f + .4f * sinf(u * PI)) * (wn() - lp); return lp * sinf(u * PI) * 1.6f; }); };
  auto baque = [&](float t, float g) { a.add(t, .4f, g, 0, [&](float x) { return sinf(2 * PI * (50 * x + 5 * (1 - expf(-x * 25)))) * expf(-x * 10) + wn() * .4f * expf(-x * 60); }); };
  auto sino = [&](float t, float f, float g, float q = 6) { a.add(t, .7f, g, .15f, [&](float x) { return (sinf(2 * PI * f * x) + .4f * sinf(2 * PI * f * 2.76f * x) * expf(-x * 9)) * expf(-x * q); }); };
  for (int i = 1; i < NS; i++) { whoosh(SG[i].ini - TR, TR * 2, .4f); if (SG[i].lug != SG[i - 1].lug) baque(SG[i].ini + .22f, .4f); sino(SG[i].ini + .3f, hz(88), .07f, 5); } for (auto &q : RS) for (int i = 0; i < 2; i++) sino(q.a + i * .08f, 1500 + 400 * i, .04f, 30);
  for (int i = 0; i < 25; i++) { sino(29 + i * 2.2f / 25, 900 + i * 30, .045f, 25); sino(35.3f + i * 1.5f / 25, 1200 + i * 40, .045f, 25); } for (int i = 0; i < 6; i++) sino(40.2f + i * .27f, hz(76 + i * 2), .07f, 9); for (float q : QK) { baque(q + .15f, .7f); sino(q + .2f, hz(83), .07f); } sino(42.2f, hz(88), .1f, 4); sino(13.3f, hz(92), .08f, 3);
  a.save(path);
}
