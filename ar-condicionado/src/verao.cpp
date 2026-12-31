// Três Shorts de verão, 36 s cada, no estilo de style-hd.md. Compile com -DVIDEO=1, 2 ou 3.
// 1 = ventilador virado para fora; 2 = "no 17 gela mais rápido?"; 3 = quanto custa dormir com o ar ligado.
// Os tempos são os da narração (voz/*.mp3) + 0,3 s. O último trecho repete o primeiro lugar, com tempo t - DUR: loop.
#ifndef DURACAO
#define DURACAO 36
#endif
#ifndef VIDEO
#define VIDEO 3
#endif
#define QPS 60
#include "pecas.hpp"
using std::string;
float ease(float a, float b, float t) { return ss(a, b, t); }
constexpr float VAO = 8, TR = .5f;
string num(float v, int casas) { char b[32]; snprintf(b, 32, "%.*f", casas, v); for (char *c = b; *c; c++) if (*c == '.') *c = ','; return b; }

// ---------- trechos: início, lugar na esteira, tipo de cena e câmera ----------
enum { QUARTO_C, QUARTO_I, TORRES, CONTROLE, FECHA, APTO, TERMO, DUPLO, BARRAS };
struct Seg { float ini; int lug, tipo; float x, y, g0, g1, alt, esc, cy; };
#if VIDEO == 3
const vector<Seg> SG = {{0, 0, QUARTO_C, 0, 1.3f, .35f, .1f, .24f, 55, 262}, {3.9f, 0, QUARTO_C, .1f, 1.2f, .1f, -.15f, .3f, 60, 262}, {13.55f, 1, QUARTO_I, 0, 1.25f, -.2f, .2f, .28f, 57, 262}, {17.45f, 2, TORRES, 0, 1.3f, -.35f, .25f, .22f, 58, 258}, {22.85f, 3, CONTROLE, 0, 1.35f, .4f, -.1f, .14f, 66, 262}, {27.3f, 4, FECHA, 0, 1.3f, -.3f, .2f, .22f, 54, 262}, {31.95f, 5, QUARTO_C, 0, 1.3f, .6f, .35f, .24f, 55, 262}};
#elif VIDEO == 1
const vector<Seg> SG = {{0, 0, APTO, -.95f, .7f, .55f, .35f, .5f, 78, 255}, {4.5f, 0, APTO, -.8f, .7f, .35f, .1f, .55f, 74, 255}, {10.5f, 0, APTO, -1.1f, .7f, .1f, .5f, .5f, 80, 255}, {13.8f, 0, APTO, 0, .6f, .3f, -.2f, .66f, 41, 262}, {18.25f, 1, TERMO, 0, 1.35f, -.3f, .25f, .18f, 58, 262}, {23.8f, 2, APTO, 0, .6f, -.35f, -.1f, .58f, 41, 262}, {26.9f, 2, APTO, 0, .6f, -.1f, .3f, .62f, 41, 262}, {30.6f, 2, APTO, 0, .75f, .3f, .1f, .5f, 41, 266}, {33.65f, 3, APTO, -.95f, .7f, .75f, .55f, .5f, 78, 255}};
#else
const vector<Seg> SG = {{0, 0, CONTROLE, 0, 1.35f, -.45f, -.1f, .14f, 68, 262}, {3.4f, 1, DUPLO, 0, 1.75f, .3f, .05f, .16f, 47, 238}, {17.65f, 2, BARRAS, 0, 1.35f, -.3f, .3f, .2f, 58, 262}, {26.25f, 3, FECHA, 0, 1.3f, .3f, -.2f, .22f, 54, 262}, {31.9f, 4, CONTROLE, 0, 1.35f, -.7f, -.45f, .14f, 68, 262}};
#endif
const int NS = SG.size(); float px(int l) { return l * VAO; }
float fim(int e) { return e + 1 < NS ? SG[e + 1].ini : DUR; }
int etapa(float t) { int e = 0; while (e < NS - 1 && t >= SG[e + 1].ini) e++; return e; }
float tempo(int lug, float t) { return lug == SG.back().lug ? t - DUR : t; }

// ---------- estados ao longo do tempo ----------
#if VIDEO == 3
const vector<float> CAI_C = {11.45f, 11.85f, 12.25f}, CAI_I = {15.75f, 16.15f};
float dia(float) { return 0; }
float mostrador(float t) { return mix(18, 24, cl((t - 23.9f) / 1.9f)); }
float aberto(float t) { return 1 - ease(27.5f, 28.5f, t); }
float vento(float t) { return 1 - ease(30.1f, 30.7f, t); }
#elif VIDEO == 1
const vector<float> CAI_C, CAI_I;
float dia(float t) { return ease(30.4f, 31.2f, t); }
float mostrador(float) { return 0; } float aberto(float t) { return 1 - ease(32.2f, 32.9f, t); } float vento(float t) { return 1 - ease(30.5f, 31.3f, t); }
float vira(float t) { return ease(10.9f, 12.1f, t); }   // 0 = sopra para dentro (+x), 1 = para a janela (-x)
#else
const vector<float> CAI_C, CAI_I;
float dia(float) { return 0; }
float mostrador(float t) { return mix(23, 17, cl((t + .9f) / 1.5f)); }
float aberto(float t) { return 1 - ease(28.9f, 29.9f, t); } float vento(float) { return 1; }
float queda17(float t) { float a = cl((t - 9.0f) / 6.0f); return t < 15 ? 30 - 7 * a : 23 - 3.4f * (1 - expf(-(t - 15) / 4)); }
float ciclo(float t) { return t < 15.1f ? 1 : fmodf(t - 15.1f, 2.6f) > 2.0f ? 1.f : 0.f; }              // o do 23 passa a ligar só de vez em quando
float queda23(float t) { if (t < 15) return queda17(t); float u = fmodf(t - 15, 2.6f); return u < 2.1f ? 23 + .55f * u / 2.1f : 23.55f - .55f * (u - 2.1f) / .5f; }
#endif

// ---------- mostrador de 7 segmentos ----------
bool digito(float x, float y, int d) { const int MK[10] = {0x3f, 6, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 7, 0x7f, 0x6f}; const float e = .15f; if (x < 0 || x > .6f || y < 0 || y > 1) return false; int m = MK[d];
  return (m & 1 && y > 1 - e) || (m & 8 && y < e) || (m & 64 && fabsf(y - .5f) < e / 2) || (m & 2 && x > .6f - e && y > .5f) || (m & 4 && x > .6f - e && y < .5f) || (m & 32 && x < e && y > .5f) || (m & 16 && x < e && y < .5f); }
bool graus(float x, float y, int v, float h) { x = x / h + .85f; y = y / h + .5f; if (digito(x, y, v / 10 % 10) || digito(x - .75f, y, v % 10)) return true; float r = hypotf(x - 1.58f, y - .86f); return r < .15f && r > .05f; }
void visor(float x, float y, int val, float h, int &m, float &v) { if (graus(x, y, val, h)) { m = M_ESCURO; v = .08f; } else { m = M_VERDE; v = .85f; } }

// ---------- peças ----------
Hit ventilador(P p, float ang, float g) { // de chão; ang = giro em torno de y, sopro em +z local
  float b = caixa(p, {0, .55f, 0}, {.42f, .62f, .42f}); if (b > .4f) return {b, M_AZUL}; Hit h{cilindro(p, {0, 0, 0}, {0, .06f, 0}, .24f, .02f), M_ESCURO}; h = h | Hit{cilindro(p, {0, .05f, 0}, {0, .72f, 0}, .035f), M_ACO};
  P q = ry(p - P{0, .8f, 0}, ang); float r = len2(q.x, q.y); h = h | Hit{cilindro(q, {0, 0, -.2f}, {0, 0, -.02f}, .1f, .03f), M_ESCURO}; for (float z : {-.05f, .1f}) h = h | Hit{len2(r - .34f, q.z - z) - .022f, M_BRANCO}; h = h | Hit{len2(r - .18f, q.z - .1f) - .01f, M_BRANCO};
  float a8 = atan2f(q.y, q.x), s8 = PI / 6; a8 -= s8 * roundf(a8 / s8); h = h | Hit{max(len2(r * sinf(a8), q.z - .1f) - .009f, r - .34f), M_BRANCO};
  P k = rz(q, g); float a = atan2f(k.y, k.x), s = 2 * PI / 3; a -= s * roundf(a / s); float w = r * sinf(a); return h | Hit{max(max(fabsf(w) - .11f, fabsf(k.z - .02f - w * .4f) - .02f), max(r - .3f, .04f - r)) * .7f, M_AZUL} | Hit{esfera(k, {0, 0, .06f}, .07f), M_ESCURO}; }
float moeda(P p, float r = .36f) { return cilindro(p, {0, 0, 0}, {0, .15f, 0}, r, .03f); }
Hit dorme(P p, float t, float r, int cor, const vector<float> &cai) { // quarto de noite, com as moedas à direita
  Hit h{max(caixa(p, {0, 1.35f, -1.05f}, {2.0f, 1.35f, .1f}, .03f), -caixa(p, {1.35f, 1.75f, -1.05f}, {.42f, .5f, .5f})), M_VERDE}; h = h | Hit{max(caixa(p, {1.35f, 1.75f, -1.0f}, {.5f, .58f, .1f}, .02f), -caixa(p, {1.35f, 1.75f, -1.0f}, {.4f, .48f, .5f})), M_BRANCO} | Hit{caixa(p, {1.35f, 1.75f, -1.02f}, {.03f, .5f, .04f}), M_BRANCO};
  h = h | evap(p - P{-.55f, 2.1f, -.95f}) | Hit{caixa(p, {-.55f, 2.33f, -.46f}, {.9f, .035f, .03f}), cor} | quarto(p - P{-.65f, 0, .1f}, r * 2.4f);
  h = h | Hit{cilindro(p, {1.25f, 0, .35f}, {1.25f, .12f, .35f}, .5f, .03f), cor}; int i = 0; for (float c : cai) { float u = t - c; if (u > -.45f) { float y = .13f + i * .16f, q = min(0.f, u) / .45f; y += 2.6f * q * q + (u > 0 ? .1f * fabsf(sinf(u * 14)) * expf(-u * 9) : 0); h = h | Hit{moeda(p - P{1.25f, y, .35f}), M_OURO}; } i++; }
  P l{1.0f + .7f * cl((t - 3) / 7), 2.0f - .25f * cl((t - 3) / 7), -1.9f}; if (cai.size()) h = h | Hit{esfera(p, l, .22f), M_NERVO}; return h; }
Hit torre(P p, float alt, int cor) { Hit h{cilindro(p, {0, 0, 0}, {0, .12f, 0}, .62f, .03f), cor}; if (alt > .02f) h = h | Hit{cilindro(p, {0, .12f, 0}, {0, .12f + alt, 0}, .46f, .02f), M_OURO}; return h; }
Hit controle(P p, float t) { P q = rx(p - P{0, 1.35f, 0}, .12f); float ap = .05f * (fmodf(fabsf(t) * 3, 1) < .3f); Hit h{caixa(q, {0, 0, 0}, {.72f, 1.25f, .16f}, .12f), M_BRANCO}; h = h | Hit{caixa(q, {0, .6f, .15f}, {.58f, .42f, .04f}, .03f), M_ESCURO} | Hit{caixa(q, {0, .6f, .18f}, {.52f, .36f, .03f}, .01f), M_VERDE};
  bool sobe = VIDEO == 3; bool ativo = VIDEO == 3 ? in(t, 23.9f, 25.9f) : in(t, -.9f, .7f); h = h | Hit{caixa(q, {0, -.12f, .17f - (ativo && sobe ? ap : 0)}, {.3f, .13f, .06f}, .05f), M_SANGUE} | Hit{caixa(q, {0, -.46f, .17f - (ativo && !sobe ? ap : 0)}, {.3f, .13f, .06f}, .05f), M_AZUL};
  for (int i = 0; i < 6; i++) h = h | Hit{caixa(q, {(i % 3 - 1) * .4f, -.78f - .22f * (i / 3), .17f}, {.13f, .065f, .05f}, .03f), i == 1 ? M_OURO : M_ACO}; return h | Hit{cilindro(p, {0, 0, 0}, {0, .12f, 0}, .6f, .03f), M_ACO}; }
Hit fecha(P p, float t) { float a = aberto(t); float w = caixa(p, {0, 1.35f, -1.05f}, {2.0f, 1.35f, .1f}, .03f); w = max(w, -caixa(p, {.85f, 1.0f, -1.05f}, {.8f, .5f, .5f})); w = max(w, -caixa(p, {-1.35f, .85f, -1.05f}, {.4f, .87f, .5f})); Hit h{w, M_VERDE};
  h = h | Hit{max(caixa(p, {.85f, 1.0f, -1.0f}, {.9f, .6f, .1f}, .02f), -caixa(p, {.85f, 1.0f, -1.0f}, {.78f, .48f, .5f})), M_BRANCO}; h = h | Hit{caixa(p, {.47f, 1.0f, -1.08f}, {.4f, .48f, .02f}), M_RESINA} | Hit{caixa(p, {1.24f - .77f * a, 1.0f, -1.03f}, {.4f, .48f, .02f}), M_RESINA};
  P d = ry(p - P{-1.75f, 0, -1.0f}, 1.25f * a); h = h | Hit{caixa(d, {.4f, .86f, 0}, {.39f, .85f, .045f}, .02f), M_DENTINA} | Hit{esfera(d, {.7f, .82f, .08f}, .05f), M_OURO}; h = h | evap(p - P{0, 2.15f, -.95f});
  if (VIDEO == 2) { float s = ease(30.2f, 30.9f, t); h = h | Hit{caixa(p, {0, 2.12f - .75f * s, -.72f + .4f * s}, {.7f, .3f, .03f}, .02f), M_ACO}; } return h; }
Hit apto(P p, float t, float r) { // dormitório à esquerda, sala à direita; frente e teto abertos
  Hit h{caixa(p, {0, .02f, 0}, {2.35f, .03f, 1.15f}), M_DENTINA}; const float a = aberto(t); float w = caixa(p, {0, .75f, -1.15f}, {2.4f, .75f, .06f}, .01f); P s{fabsf(p.x), p.y, p.z}; float l = caixa(s, {2.38f, .75f, 0}, {.06f, .75f, 1.2f}, .01f); l = max(l, -caixa(s, {2.38f, .85f, 0}, {.3f, .38f, .5f})); w = min(w, l);
  w = min(w, max(caixa(p, {.1f, .75f, 0}, {.05f, .75f, 1.15f}, .01f), -caixa(p, {.1f, .6f, .25f}, {.3f, .65f, .36f}))); h = h | Hit{w, M_VERDE};
  h = h | Hit{max(caixa(s, {2.38f, .85f, 0}, {.09f, .44f, .56f}, .01f), -caixa(s, {2.38f, .85f, 0}, {.3f, .36f, .48f})), M_BRANCO} | Hit{caixa(s, {2.36f, .85f, -.25f}, {.015f, .37f, .24f}), M_RESINA} | Hit{caixa(s, {2.4f, .85f, .25f - .5f * a}, {.015f, .37f, .24f}), M_RESINA};
  P d = ry(p - P{.12f, 0, -.11f}, -.2f - 1.35f * (1 - a) + .0f); h = h | Hit{caixa(d, {.36f, .6f, 0}, {.34f, .6f, .03f}, .01f), M_LARANJA};
  P c = (p - P{-.62f, .05f, -.5f}) * (1 / .72f); Hit q{cama(c), M_AZUL}; q = q | Hit{caixa(c, {0, .4f, -.45f}, {.34f, .08f, .16f}, .06f), M_BRANCO}; q.d *= .72f; P f = (p - P{1.35f, .05f, -.72f}) * (1 / .7f); Hit g = sofa(f); g.d *= .7f; h = h | q | g;
#if VIDEO == 1
  h = h | ventilador(p - P{-1.45f, .05f, .2f}, -PI / 2 + PI * vira(t), r * 16 * vento(t)); float k = dia(t); h = h | Hit{esfera(p, {1.5f, 2.35f - 1.4f * k, -1.9f}, k < .5f ? .26f : .0f), M_NERVO}; if (k > .3f) h = h | Hit{esfera(p, {.3f, 1.4f + 1.0f * k, -1.9f}, .34f), M_OURO};
#endif
  return h; }
Hit termo(P p, float n, int cor) { Hit h{caixa(p, {0, 1.45f, -.12f}, {.48f, 1.3f, .06f}, .05f), M_BRANCO}; h = h | Hit{smin(esfera(p, {0, .5f, .05f}, .27f), tubo(p, {0, .5f, .05f}, {0, .6f + n, .05f}, .11f, .11f), .06f), cor}; h = h | Hit{tubo(p, {0, .6f + n, .03f}, {0, 2.5f, .03f}, .11f, .11f), M_ESCURO}; for (int i = 0; i < 8; i++) h = h | Hit{caixa(p, {.27f, .95f + i * .21f, -.04f}, {i % 2 ? .05f : .09f, .014f, .03f}), M_ESCURO}; return h; }
Hit duplo(P p, float t, float r) {
  Hit h{1e9f, 0}; for (int i = 0; i < 2; i++) { P q = p - P{0, i ? 0 : 1.85f, 0}; int cor = i ? M_AZUL : M_LARANJA; h = h | Hit{caixa(q, {0, .03f, 0}, {2.05f, .06f, 1.0f}, .02f), M_OSSO} | Hit{caixa(q, {-.6f, .9f, -.95f}, {1.45f, .85f, .06f}, .01f), M_VERDE} | Hit{caixa(q, {.88f, .9f, -.2f}, {.05f, .85f, .8f}, .01f), M_OSSO};
    P u = (q - P{-1.3f, 1.4f, -.85f}) * (1 / .62f); Hit a = evap(u); a.d *= .62f; h = h | a | Hit{caixa(q, {-1.3f, 1.55f, -.54f}, {.55f, .03f, .02f}), cor}; h = h | Hit{caixa(q, {.12f, 1.22f, -.86f}, {.5f, .34f, .05f}, .03f), M_ESCURO} | Hit{caixa(q, {.12f, 1.22f, -.82f}, {.44f, .28f, .03f}), M_VERDE};
    P b = (q - P{-.55f, .08f, .05f}) * (1 / .62f); Hit c = quarto(ry(b, 0), r * 2.4f); c.d *= .62f; h = h | c;
#if VIDEO == 2
    float m = i ? ciclo(t) : 1; if (t < 8.9f) m = 0; P z = (q - P{1.5f, .09f, .1f}) * (1 / .62f); Hit k = cond(z, m > .5f ? r * 13 : 1.f, cor); k.d *= .62f; h = h | k;
#endif
  } return h; }
float energia(int i, float t) { float b = .85f * ease(17.7f, 18.4f, t); return i ? b : b + 1.55f * cl((t - 18.5f) / 6.8f); }
Hit estacao(int tipo, P p, float t, float r) {
  float lim = caixa(p, {0, 1.6f, 0}, {2.8f, 2.6f, 2.2f}); if (lim > 1) return {lim, M_ESCURO}; Hit h{caixa(p, {0, -.16f, 0}, {tipo == APTO ? 2.6f : 2.1f, .16f, 1.25f}, .08f), M_ESCURO};
  switch (tipo) {
  case QUARTO_C: return h | dorme(p, t, r, M_LARANJA, CAI_C);
  case QUARTO_I: return h | dorme(p, t, r, M_AZUL, CAI_I);
  case TORRES: return h | torre(p - P{-.85f, 0, 0}, 2.35f * ease(18.2f, 20.3f, t), M_LARANJA) | torre(p - P{.85f, 0, 0}, 2.35f * 57.7f / 90.7f * ease(20.4f, 21.6f, t), M_AZUL);
  case CONTROLE: return h | controle(p, t);
  case FECHA: return h | fecha(p, t);
  case APTO: return h | apto(p, t, r);
  case TERMO: return h | termo(p - P{-.85f, 0, 0}, 1.5f * ease(18.3f, 19.6f, t), M_SANGUE) | termo(p - P{.85f, 0, 0}, mix(1.5f, .95f, ease(20.4f, 22.2f, t)) * ease(18.3f, 19.6f, t), M_AZUL);
  case DUPLO: return h | duplo(p, t, r);
  case BARRAS: for (int i = 0; i < 2; i++) { float a = energia(i, t), x = i ? .8f : -.8f; h = h | Hit{caixa(p, {x, a / 2, 0}, {.55f, a / 2 + .01f, .5f}, .04f), i ? M_AZUL : M_LARANJA}; } return h;
  } return h; }
void textura(int tipo, P p, P n, float t, int &m, float &v) {
  if (m == M_ESCURO && p.y < 0) { if (n.z > .5f && fabsf(p.y + .16f) < .05f && fmodf(p.x + p.y + 20, .3f) >= .15f) m = M_OURO; return; }
  if (tipo == CONTROLE && m == M_VERDE) { P q = rx(p - P{0, 1.35f, 0}, .12f); if (n.z > .5f) visor(q.x, q.y - .6f, lroundf(mostrador(t)), .5f, m, v); return; }
  if (tipo == CONTROLE && (m == M_SANGUE || m == M_AZUL) && n.z > .5f) { P q = rx(p - P{0, 1.35f, 0}, .12f); float y = q.y + (m == M_SANGUE ? .12f : .46f); if ((fabsf(y) < .022f && fabsf(q.x) < .08f) || (m == M_SANGUE && fabsf(q.x) < .022f && fabsf(y) < .08f)) { m = M_BRANCO; v = .9f; } return; }
#if VIDEO == 2
  if (tipo == DUPLO && m == M_VERDE && p.z > -.82f && n.z > .5f) { int i = p.y < 1.85f; visor(p.x - .12f, p.y - (i ? 1.22f : 3.07f), lroundf(i ? queda23(t) : queda17(t)), .38f, m, v); return; }
#endif
  if (tipo == FECHA && m == M_ACO && VIDEO == 2 && t > 30.1f && n.z > .5f && (fmodf(p.x + 9, .14f) < .04f || fmodf(p.y + 9, .14f) < .04f)) v -= .35f;
  if (m == M_VERDE && n.z > .5f && tipo != APTO) { if (fmodf(p.x + 9, .5f) < .03f) v -= .12f; if (p.y < .12f && tipo != DUPLO) m = M_BRANCO; }
  if (m == M_DENTINA && tipo == APTO && n.y > .5f && fmodf(p.z + 9, .23f) < .03f) v -= .18f;
  if (m == M_OURO && n.y < .5f && p.y > .1f && (tipo == TORRES ? fmodf(p.y - .12f, .1f) < .025f : tipo <= QUARTO_I && fmodf(atan2f(p.x - 1.25f, p.z - .35f) + 9, .2f) < .07f)) v -= .3f;
  if (m == M_OURO && n.y > .8f && tipo <= TORRES) { float cx = tipo == TORRES ? (p.x < 0 ? -.85f : .85f) : 1.25f, cz = tipo == TORRES ? 0 : .35f, q = hypotf(p.x - cx, p.z - cz); if (q > .26f && q < .3f) v -= .3f; }
  if (tipo == BARRAS && n.z > .6f && (m == M_LARANJA || m == M_AZUL) && fmodf(p.y, .24f) < .03f) v -= .25f;
}
Hit linha(P p) { Hit h{tubo(p, {-60, -.5f, 1.72f}, {160, -.5f, 1.72f}, .09f, .09f), M_AZUL}; h = h | Hit{tubo(p, {-60, -.74f, 1.72f}, {160, -.74f, 1.72f}, .09f, .09f), M_LARANJA}; return h | Hit{caixa({p.x - roundf(p.x / 2) * 2, p.y, p.z}, {0, -.62f, 1.68f}, {.07f, .26f, .12f}, .02f), M_ACO}; }

struct Vista { P alvo; float giro, alt, esc, cy; };
Vista vista(float t) {
  auto um = [&](int e) { const Seg &s = SG[e]; float u = cl((t - s.ini) / (fim(e) - s.ini)); return Vista{{px(s.lug) + s.x, s.y, 0}, mix(s.g0, s.g1, u), s.alt, s.esc * (1 + .05f * sinf(u * PI)), s.cy}; };
  auto mis = [&](Vista p, Vista q, float k, bool longe) { return Vista{mix(p.alvo, q.alvo, k), mix(p.giro, q.giro, k), mix(p.alt, q.alt, k), mix(p.esc, q.esc, k) * (1 - (longe ? .22f : 0.f) * sinf(k * PI)), mix(p.cy, q.cy, k)}; };
  int e = etapa(t); if (e < NS - 1 && t > fim(e) - TR) return mis(um(e), um(e + 1), ease(fim(e) - TR, fim(e) + TR, t), SG[e].lug != SG[e + 1].lug); if (e > 0 && t < SG[e].ini + TR) return mis(um(e - 1), um(e), ease(SG[e].ini - TR, SG[e].ini + TR, t), SG[e].lug != SG[e - 1].lug); return um(e); }

// ---------- textos: placa (pergunta), resposta e etiqueta ----------
struct Pl { float a, b; int n; const char *l1, *l2; }; struct R { float a, b; const char *s; bool duas, faixa; };
#if VIDEO == 3
const Pl PG[] = {{-1, 3.7f, 0, "QUANTO CUSTA", "DORMIR COM *AR*?"}, {4.1f, 13.2f, 1, "CONVENCIONAL?", ""}, {13.7f, 17.1f, 2, "E O INVERTER?", ""}, {17.6f, 22.5f, 3, "E EM UM MÊS?", ""}, {23, 27, 4, "COMO PAGAR", "MENOS?"}, {27.4f, 31.7f, 5, "O QUE MAIS?", ""}, {32.1f, 40, 0, "E NA SUA CASA,", "*QUANTO* VEIO?"}};
const R RS[] = {{-1, 3.6f, "12.000 BTU, 8 HORAS POR NOITE", true, true}, {5, 9, "1 NOITE = 8 HORAS", false, false}, {11.3f, 13.1f, "CERCA DE R$ 3 POR NOITE", false, false}, {15.8f, 17, "CERCA DE R$ 2 POR NOITE", false, false}, {20.6f, 22.4f, "R$ 33 A MENOS POR MÊS", false, false}, {24.3f, 26.9f, "SUBA PARA 23 OU 24°C", true, false}, {27.8f, 29.2f, "FECHE PORTAS E JANELAS", false, false}, {29.4f, 31.6f, "PROGRAME PARA DESLIGAR", false, false}, {32.8f, 40, "COMENTE O VALOR", true, true}};
#elif VIDEO == 1
const Pl PG[] = {{-1, 4.2f, 0, "VENTILADOR DO", "LADO *ERRADO*?"}, {4.7f, 10.2f, 1, "ELE ESFRIA?", ""}, {10.7f, 13.5f, 2, "E SE VIRAR?", ""}, {14, 17.9f, 3, "PARA ONDE VAI?", ""}, {18.4f, 23.5f, 4, "FUNCIONA?", ""}, {24, 30.3f, 5, "QUANDO USAR?", ""}, {30.7f, 33.4f, 6, "E DE DIA?", ""}, {33.8f, 40, 0, "TESTE HOJE", "À *NOITE*"}};
const R RS[] = {{.7f, 4.1f, "À NOITE, VIRE PARA A JANELA", true, true}, {5.8f, 7.3f, "SÓ MISTURA O AR QUENTE", false, false}, {7.4f, 10.1f, "REFRESCA VOCÊ, NÃO A CASA", false, false}, {11.9f, 13.4f, "SOPRANDO PARA FORA", false, false}, {14.2f, 15.4f, "O CALOR SAI", false, false}, {15.6f, 17.8f, "E O AR FRESCO ENTRA", false, false}, {20.6f, 23.4f, "SALA 1,2°C MAIS FRESCA", false, false}, {24.3f, 26.8f, "SÓ COM A RUA MAIS FRESCA", false, false}, {27, 30.2f, "JANELA E PORTAS ABERTAS", false, false}, {32, 33.3f, "FECHE TUDO", false, false}, {34.3f, 40, "E ME CONTE NOS COMENTÁRIOS", true, true}};
#else
const Pl PG[] = {{-1, 3.1f, 0, "NO *17* GELA", "MAIS RÁPIDO?"}, {3.6f, 8.7f, 1, "QUEM GANHA?", ""}, {9.1f, 14.2f, 2, "E NO COMEÇO?", ""}, {14.6f, 17.4f, 3, "CHEGOU A 23?", ""}, {17.8f, 26, 4, "E O GASTO?", ""}, {26.4f, 31.7f, 5, "QUER RAPIDEZ?", ""}, {32.1f, 40, 0, "MARQUE QUEM", "PÕE NO *17*"}};
const R RS[] = {{.6f, 3, "SPOILER: NÃO", true, true}, {4.8f, 8.6f, "MESMO QUARTO, MESMO CALOR", false, false}, {10.3f, 12.2f, "OS DOIS JÁ ESTÃO NO MÁXIMO", false, false}, {12.4f, 14.1f, "ESFRIAM JUNTOS", false, false}, {16.2f, 17.3f, "UM DESCANSA", false, false}, {18.6f, 21.4f, "O DO 17 CONTINUA GASTANDO", false, false}, {21.8f, 25.9f, "NO INVERTER TAMBÉM", false, false}, {27.5f, 31.6f, "VENTO, PORTAS E FILTRO", false, false}, {32.8f, 40, "GASTA MAIS, NÃO GELA ANTES", true, true}};
#endif

void frame(int f, vector<C> &out) {
  float t = f / float(FPS), r = t; Img im(W, H); GB g; fundo(im); float k = dia(t) * (1 - ease(33.2f, 34, t)); if (k > 0) for (auto &c : im.c) c = mixc(c, hex(0x5f86c4), .55f * k);
  Vista q = vista(t); int e = etapa(t), e2 = -1; if (e < NS - 1 && t > fim(e) - TR - .1f) e2 = e + 1; else if (e > 0 && t < SG[e].ini + TR + .1f) e2 = e - 1; if (e2 >= 0 && SG[e2].lug == SG[e].lug) e2 = -1;
  Cam3 c = Cam3::orbita(q.alvo, q.giro, q.alt, q.esc, 11, W / 2, q.cy); auto loc = [&](P p, int s) { return p - P{px(SG[s].lug), 0, 0}; }; auto ts = [&](int s) { return tempo(SG[s].lug, t); };
  render(im, g, c, [&](P p) -> Hit { Hit h = linha(p) | estacao(SG[e].tipo, loc(p, e), ts(e), r); if (e2 >= 0) h = h | estacao(SG[e2].tipo, loc(p, e2), ts(e2), r); return h; },
    [&](P p, P n, int &m, float &v) { if (p.z > 1.5f && p.y < -.3f) { if ((m == M_AZUL && fmodf(p.x - r * 1.2f + 400, .8f) < .22f) || (m == M_LARANJA && fmodf(p.x + r * 1.2f + 400, .8f) < .22f)) v += .25f; return; } int s = e2 >= 0 && fabsf(p.x - px(SG[e2].lug)) < fabsf(p.x - px(SG[e].lug)) ? e2 : e; textura(SG[s].tipo, loc(p, s), n, ts(s), m, v); }, 40); contorno(im, g, .16f);

  // ---------- fluxos de ar ----------
  const C FRIO = hex(0x86c8ff), FRIO2 = hex(0xe2f4ff), QUEN = hex(0xf0963a), QUEN2 = hex(0xe2553f); int s0 = e; auto pt = [&](P p, int s, C cor, float fol = .05f) { ponto(im, g, c, p + P{px(SG[s0].lug), 0, 0}, s, cor, fol); };
  auto jato = [&](P o, P larg, P d, P cv, int n, float vel, C a, C b, int id, float vis = 1) { for (int i = 0; i < n; i++) { if (rnd(i, id + 7) > vis) continue; float u = r * vel + i / float(n); int c0 = floorf(u); u -= c0; P s{rnd(i, id, c0 & 63) * 2 - 1, rnd(i, id + 50, c0 & 63) * 2 - 1, rnd(i, id + 90, c0 & 63) * 2 - 1}; P p = o + P{larg.x * s.x, larg.y * s.y, larg.z * s.z} + d * u + cv * (u * u); p.x += .04f * sinf(u * 9 + i); pt(p, u > .8f ? 1 : 2 + (i % 3 == 0), mixc(a, b, u), .08f); } };
  auto rota = [&](const vector<P> &v, int n, float vel, float esp, C a, C b, int id, float vis = 1) { float L = 0; for (size_t i = 1; i < v.size(); i++) L += len(v[i] - v[i - 1]); for (int i = 0; i < n; i++) { if (rnd(i, id + 7) > vis) continue; float u0 = r * vel + i / float(n); u0 -= floorf(u0); float u = u0 * L; for (size_t j = 1; j < v.size(); j++) { float l = len(v[j] - v[j - 1]); if (u <= l) { P p = mix(v[j - 1], v[j], u / l); p = p + P{0, (rnd(i, id) - .5f) * esp, (rnd(i, id + 1) - .5f) * esp}; pt(p, 2 + (i % 3 == 0), mixc(a, b, u0), .08f); break; } u -= l; } } };
  for (int s : {e, e2}) { if (s < 0) continue; s0 = s; float tl = ts(s);
    switch (SG[s].tipo) {
    case QUARTO_C: case QUARTO_I: jato({-.55f, 1.8f, -.5f}, {.75f, 0, 0}, {0, -.2f, .9f}, {0, -.8f, .4f}, 34, .45f, FRIO2, FRIO, 1); for (int i = 0; i < 3; i++) { float u = r * .4f + i / 3.f; u -= floorf(u); V z = c.tela(P{px(SG[s].lug) - .5f + .25f * u, .85f + .7f * u, -.3f}); escreve(im, MEDIA, 14, z.x, z.y, "Z", mixc(CREME, FUNDO, u)); } break;
    case FECHA: jato({0, 1.85f, -.5f}, {.75f, 0, 0}, {0, -.25f, VIDEO == 2 ? 1.2f : .9f}, {0, -.8f, .4f}, VIDEO == 2 ? 70 : 34, VIDEO == 2 ? .9f : .45f, FRIO2, FRIO, 2, vento(tl)); jato({.95f, 1.0f, -1.2f}, {.3f, .3f, 0}, {.1f, .1f, 1.5f}, {0, .2f, .2f}, 26, .5f, QUEN2, QUEN, 3, aberto(tl)); jato({-1.35f, .8f, -1.2f}, {.25f, .5f, 0}, {.1f, 0, 1.4f}, {.1f, .1f, .2f}, 22, .5f, QUEN2, QUEN, 4, aberto(tl)); break;
#if VIDEO == 1
    case APTO: { float vi = vira(tl), ve = vento(tl), fr = tl < 21 ? ease(12.5f, 17.5f, tl) : ease(26.5f, 30, tl), d = dia(tl); // ar parado dos cômodos: laranja até a troca de ar
      for (int i = 0; i < 150; i++) { float x = -2.2f + 4.4f * rnd(i, 1), gx = x + .12f * sinf(r * .9f + i), y = .15f + 1.1f * rnd(i, 2) + .06f * sinf(r * 1.3f + i * 2), z = -1 + 2 * rnd(i, 3) + .12f * cosf(r + i * 3); bool frio = tl > 12 && (1 - (x + 2.2f) / 4.4f) * .8f + .2f * rnd(i, 4) < fr; if (d > .5f) frio = true; if (i % 2 && frio) continue; pt({gx, y, z}, i % 3 ? 2 : 3, frio ? FRIO : i % 3 ? QUEN : QUEN2, .05f); }
      jato({-1.2f, .85f, .2f}, {0, .2f, .15f}, {1.1f, .05f, 0}, {0, .15f, -.5f}, 80, .7f, QUEN, QUEN2, 5, (1 - vi) * ve); jato({-1.65f, .85f, .2f}, {0, .15f, .15f}, {-1.3f, .05f, 0}, {-.2f, .25f, 0}, 80, .8f, QUEN, QUEN2, 6, vi * ve);
      rota({{3.1f, 1.0f, .1f}, {2.35f, .85f, .2f}, {1.2f, .6f, .4f}, {.1f, .6f, .25f}, {-.7f, .75f, .3f}, {-1.3f, .85f, .2f}}, 130, .28f, .4f, FRIO2, FRIO, 7, vi * ve * ease(12.2f, 14.5f, tl));
      if (d > .3f) { jato({3.2f, .9f, 0}, {0, .4f, .5f}, {-.7f, 0, 0}, {0, .5f, 0}, 20, .6f, QUEN2, QUEN, 8, d); jato({-3.2f, .9f, 0}, {0, .4f, .5f}, {.7f, 0, 0}, {0, .5f, 0}, 20, .6f, QUEN2, QUEN, 9, d); } break; }
#endif
#if VIDEO == 2
    case DUPLO: for (int i = 0; i < 2; i++) { float y = i ? 0 : 1.85f, m = tl < 8.9f ? 0 : i ? ciclo(tl) : 1; jato({-1.3f, y + 1.2f, -.55f}, {.45f, 0, 0}, {.15f, -.15f, .6f}, {.1f, -.5f, .2f}, 24, .6f, FRIO2, FRIO, 10 + i, m); jato({1.35f, y + .5f, .45f}, {.18f, .18f, 0}, {0, .1f, .5f}, {.15f, .6f, 0}, 20, .7f, QUEN2, QUEN, 12 + i, m); } break;
#endif
    } }
  for (int i = 1; i < NS; i++) pulso(im, t, SG[i].ini + .35f, c.tela({px(SG[i].lug) + SG[i].x, SG[i].y, 0}), SG[i].lug == SG[i - 1].lug ? 70 : 120);

  // ---------- etiquetas ----------
  auto cor = [](int m) { return MATS[m].c[3]; }; auto T = [&](int lug, P p) { return c.tela(p + P{px(lug), 0, 0}); }; auto et = [&](float a, float b, const char *s, int lug, P p, int x, int y, int m) { etiqueta(im, t, a, b, s, T(lug, p), x, y, cor(m)); };
#if VIDEO == 3
  et(6.2f, 11, "8 H LIGADO", 0, {-1.0f, 2.3f, -.45f}, 24, 142, M_LARANJA); et(9.8f, 13.2f, "1 KWH = R$ 1", 0, {1.25f, .2f, .8f}, 140, 382, M_OURO); et(14.4f, 17, "INVERTER", 1, {-1.0f, 2.3f, -.45f}, 24, 142, M_AZUL);
  et(19.9f, 22.5f, "R$ 91", 2, {-.85f, 1.2f, .46f}, 34, 372, M_LARANJA); et(21.2f, 22.5f, "R$ 58", 2, {.85f, .8f, .46f}, 172, 372, M_AZUL); et(28.6f, 30, "FECHADO", 4, {.85f, .9f, -.95f}, 160, 372, M_RESINA); et(30.4f, 31.7f, "DESLIGADO", 4, {-.5f, 2.35f, -.5f}, 24, 142, M_ACO);
#elif VIDEO == 1
  et(1.5f, 4.1f, "AR QUENTE", 0, {-.95f, .9f, .2f}, 140, 366, M_LARANJA); et(12.2f, 13.5f, "JANELA", 0, {-2.35f, .55f, .3f}, 24, 366, M_BRANCO); et(14.3f, 17.8f, "SAI", 0, {-2.7f, .9f, .2f}, 22, 352, M_LARANJA); et(15.7f, 17.8f, "ENTRA", 0, {2.75f, .95f, .1f}, 184, 352, M_AZUL);
  et(19, 23.5f, "SEM: 23,8°C", 1, {-.85f, .5f, .3f}, 20, 372, M_SANGUE); et(21.6f, 23.5f, "COM: 22,6°C", 1, {.85f, .5f, .3f}, 142, 372, M_AZUL); et(24.4f, 26.7f, "CASA QUENTE", 2, {.8f, .5f, .5f}, 24, 356, M_LARANJA); et(24.9f, 26.7f, "RUA FRESCA", 2, {2.75f, .9f, .1f}, 134, 380, M_AZUL);
  et(27.4f, 30.2f, "JANELA", 2, {2.38f, .8f, .3f}, 178, 356, M_BRANCO); et(28.9f, 30.2f, "PORTA", 2, {.1f, .5f, .3f}, 60, 372, M_LARANJA);
#else
  if (in(t, 4.6f, 17.1f)) for (int i = 0; i < 2; i++) { V p = T(1, {-1.95f, (i ? 0 : 1.85f) + .62f, -.8f}); const char *s = i ? "ALVO 23" : "ALVO 17"; int w = largura(FORTE, s) + 8, x = p.x, y = p.y; im.rect(x - 1, y - 1, w + 2, 15, TINTA); im.rect(x, y, w, 13, cor(i ? M_AZUL : M_LARANJA)); escreve(im, FORTE, 10, x + 4, y + 9, s, TINTA); }
  et(18.2f, 26, "NO 17", 2, {-.8f, .5f, .5f}, 34, 372, M_LARANJA); et(18.5f, 26, "NO 23", 2, {.8f, .4f, .5f}, 172, 372, M_AZUL); et(27.7f, 29, "VENTO MÁXIMO", 3, {-.5f, 2.35f, -.5f}, 24, 142, M_AZUL); et(29.1f, 30.3f, "TUDO FECHADO", 3, {.85f, .9f, -.95f}, 130, 372, M_RESINA); et(30.5f, 31.7f, "FILTRO LIMPO", 3, {-.2f, 1.35f, -.07f}, 24, 372, M_ACO);
  if (in(t, 8.2f, 17.7f)) { const int x = 35, w = 200, h = 52, y = 340 + lroundf((1 - ease(8.3f, 8.9f, t) * (1 - ease(17, 17.5f, t))) * 160); moldura(im, x, y, w, h, hex(0x0f2a2c), false); auto Y = [&](float T) { return y + 8 + (30.5f - T) / 12 * (h - 16); }; for (int i = 0; i < w - 50; i += 4) im.rect(x + 40 + i, lroundf(Y(23)), 2, 1, hex(0x3f8a86)); escreve(im, MINI, 10, x + 8, Y(23) + 3, "23°C", hex(0x98d8c0));
    for (int i = 0; i < w - 48; i++) { float u = 9 + i / float(w - 48) * 8.6f; if (u > t) break; int a = lroundf(Y(queda17(u))), b = lroundf(Y(queda23(u))); im.rect(x + 40 + i, b, 1, 2, cor(M_AZUL)); im.rect(x + 40 + i, u < 15 ? a - 2 : a, 1, 2, cor(M_LARANJA)); } }
#endif
  for (auto &a : RS) resposta(im, t, a.a, a.b, a.s, a.duas, a.faixa); for (auto &p : PG) placa(im, t, p.a, p.b, p.n, p.l1, p.l2);

  // ---------- painel ----------
  string rit, nome, val; int cs = 4; float mv = .5f; C mc = cor(M_AZUL); bool vivo = false;
#if VIDEO == 3
  float h = t < 3.9f ? 0 : 8 * cl((t - 4.2f) / 5), rs = 0; if (e <= 2) { for (float a : e == 2 ? CAI_I : CAI_C) rs += t >= a; if (e == 2) h = 8 * cl((t - 13.8f) / 1.6f); } rit = e == 0 || e == NS - 1 ? "NOITE" : e <= 2 ? num(h, 0) + " HORAS" : e == 3 ? "30 NOITES" : e == 4 ? "TERMOSTATO" : "MADRUGADA"; nome = "R$"; mv = rs / 3; mc = cor(e == 2 ? M_AZUL : M_LARANJA);
  if (e == 3) { rs = t < 20.4f ? 91 * ease(18.2f, 20.3f, t) : 58 * ease(20.4f, 21.6f, t); mv = rs / 91; mc = cor(t < 20.4f ? M_LARANJA : M_AZUL); } if (e == 4) { nome = "ALVO"; rs = 0; mv = 1 - (mostrador(t) - 18) / 9; } if (e == 5) { nome = "AR"; mv = vento(t); } val = e == 4 ? num(mostrador(t), 0) + "°C" : e == 5 ? (vento(t) > .5f ? "LIG" : "DES") : num(rs, 0);
#elif VIDEO == 1
  rit = e == 4 ? "SIMULAÇÃO" : dia(t) > .5f && e == NS - 2 ? "DIA" : "NOITE"; nome = "SALA"; float T1 = 23.8f; if (e == 4) T1 = mix(23.8f, 22.6f, ease(20.4f, 22.2f, t)); if (e == 3) T1 = 23.8f; val = num(T1, 1) + "°"; cs = 5; mv = cl((T1 - 21.8f) / 2.2f); mc = cor(T1 > 23.2f ? M_LARANJA : M_AZUL); if (e == 5 || e == 6 || e == 7) { nome = "VENT."; val = vento(t) > .5f ? "LIG" : "DES"; mv = vento(t); mc = cor(M_AZUL); }
#else
  rit = e == 1 ? t < 8.9f ? "PREPARAR" : t < 15 ? "NO MÁXIMO" : "CHEGOU" : e == 2 ? "GASTO" : e == 3 ? "DICAS" : "CONTROLE"; vivo = e == 1 && in(t, 8.9f, 15); nome = "ALVO"; val = num(mostrador(tempo(SG[e].lug, t)), 0) + "°C"; mv = .9f; if (e == 1) { nome = "QUARTO"; val = num(queda17(t), 0) + "°C"; mv = (queda17(t) - 17) / 13; mc = cor(M_LARANJA); } if (e == 2) { nome = "EXTRA"; val = energia(0, t) > energia(1, t) + .05f ? "SIM" : "NÃO"; mv = energia(0, t) / 2.4f; mc = cor(M_LARANJA); } if (e == 3) { nome = "DICA"; int n = t < 27.4f ? 0 : t < 28.9f ? 1 : t < 30.3f ? 2 : 3; val = num(n, 0) + "/3"; cs = 3; mv = n / 3.f; mc = cor(M_OURO); }
#endif
  painel(im, rit, vivo, nome, val, barras(im, mv, mc), cs); emite(im, out);
}

// ---------- áudio: música e efeitos (a voz entra em gerar.sh) ----------
void audio(const char *path) {
  Audio a; const float B = 36.f / (VIDEO == 1 ? 80 : 84); uint32_t seed = 11 + VIDEO; auto wn = [&] { seed = seed * 1664525u + 1013904223u; return int32_t(seed) / 2147483648.f; }; // número inteiro de tempos: loop
  const int CH[3][4][4] = {{{52, 55, 59, 62}, {48, 52, 55, 59}, {55, 59, 62, 66}, {50, 54, 57, 60}}, {{45, 48, 52, 55}, {53, 57, 60, 64}, {48, 52, 55, 59}, {43, 47, 50, 53}}, {{50, 54, 57, 61}, {47, 50, 54, 57}, {43, 47, 50, 54}, {45, 49, 52, 55}}};
  for (int b = 0; b < int(DUR / B + .5f); b++) { float t = b * B; const int *c = CH[VIDEO - 1][b / 4 % 4]; bool cheio = b % 32 >= 16;
    a.add(t, .2f, .32f, 0, [&](float x) { return sinf(2 * PI * (47 * x + 6 * (1 - expf(-x * 30)))) * expf(-x * 15); }); if (b % 2) a.add(t, .13f, .09f, .05f, [&](float x) { return (wn() * .8f + sinf(1300 * x) * .35f) * expf(-x * 28); });
    for (int h = 0; h < 2; h++) { float f = hz(c[0] - 12 + (h && b % 2 ? 12 : 0)); a.add(t + h * B / 2, B * .42f, .22f, 0, [&](float x) { return (tri(f * x) + .2f * sq(f * x, .3f)) * expf(-x * 4); }); a.add(t + (h + .5f) * B / 2, .03f, .045f, h ? .3f : -.3f, [&](float x) { return wn() * expf(-x * 120); }); }
    for (int s = 0; s < 4; s++) { if ((b * 4 + s) % 8 == 5 || (!cheio && s == 3)) continue; float f = hz(c[(s * 3 + b) % 4] + 12 + 12 * (s == 2 && cheio)); a.add(t + s * B / 4, .17f, .048f, s % 2 ? .4f : -.4f, [&](float x) { return sq(f * x, .25f) * expf(-x * 15); }); }
    if (b % 4 == 0) for (int k = 0; k < 4; k++) { float f = hz(c[k] + 12); a.add(t, B * 4, .022f, k * .25f - .37f, [&](float x) { return (tri(f * x) + tri(f * 1.005f * x)) * min(1.f, x * 6); }); } }
  auto whoosh = [&](float t, float d, float g) { float lp = 0; a.add(t, d, g, 0, [&](float x) { float u = x / d; lp += (.03f + .4f * sinf(u * PI)) * (wn() - lp); return lp * sinf(u * PI) * 1.6f; }); };
  auto baque = [&](float t, float g) { a.add(t, .4f, g, 0, [&](float x) { return sinf(2 * PI * (50 * x + 5 * (1 - expf(-x * 25)))) * expf(-x * 10) + wn() * .4f * expf(-x * 60); }); };
  auto sino = [&](float t, float f, float g, float q = 6) { a.add(t, .7f, g, .15f, [&](float x) { return (sinf(2 * PI * f * x) + .4f * sinf(2 * PI * f * 2.76f * x) * expf(-x * 9)) * expf(-x * q); }); };
  for (int i = 1; i < NS; i++) { whoosh(SG[i].ini - TR, TR * 2, .42f); if (SG[i].lug != SG[i - 1].lug) baque(SG[i].ini + .22f, .4f); sino(SG[i].ini + .3f, hz(86), .08f, 5); } for (auto &q : RS) if (q.a > 0) for (int i = 0; i < 2; i++) sino(q.a + i * .08f, 1500 + 400 * i, .04f, 30);
  for (auto *v : {&CAI_C, &CAI_I}) for (float c : *v) { sino(c, 2350, .16f, 9); sino(c + .05f, 3130, .1f, 11); }
#if VIDEO == 3
  for (int i = 0; i < 16; i++) sino(18.3f + i * .125f, 1800 + i * 60, .05f, 18); for (int i = 0; i < 9; i++) sino(20.5f + i * .12f, 1800 + i * 60, .05f, 18); for (int i = 0; i < 6; i++) sino(24.05f + i * .317f, 1250, .09f, 25); baque(28.4f, .8f); sino(30.3f, 900, .1f, 8);
#elif VIDEO == 1
  whoosh(10.9f, 1.3f, .7f); baque(32.8f, .8f); { float lp = 0; a.add(11.8f, 6, .16f, -.2f, [&](float x) { lp += .15f * (wn() - lp); return lp * min(1.f, x * 2) * min(1.f, (6 - x) * 2); }); }
#else
  for (int i = 0; i < 3; i++) sino(.1f + i * .22f, 1250, .09f, 25); baque(8.9f, .8f); baque(15.1f, .9f); for (int i = 0; i < 20; i++) sino(18.6f + i * .33f, 700 + i * 22, .035f, 20); baque(29.8f, .8f); { float p = 0; a.add(8.9f, 8.4f, .05f, 0, [&](float x) { p += 92.f / SR; return (tri(p) + .35f * sq(p * 2, .3f)) * min(1.f, x * 3) * min(1.f, (8.4f - x) * 3); }); }
#endif
  a.save(path);
}
