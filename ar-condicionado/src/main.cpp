// "Qual ar-condicionado comprar?": motor (convencional, inverter, dual inverter) e formato, em 3D com acabamento de pixel art.
// Cores fixas: laranja = convencional e calor, azul = inverter e frio, roxo = dual inverter, verde = "bom para".
// t = tempo do roteiro; r = tempo real. Sem narração são iguais; com narração, TEMPOS=arquivo estica cada etapa.
#ifndef DURACAO
#define DURACAO 100
#endif
#define QPS 60
#include "comum/hd.hpp"
using std::string;
float ease(float a, float b, float t) { return ss(a, b, t); }
constexpr float VAO = 7, TR = .55f; constexpr int NE = 13;
const float INI[NE + 1] = {0, 5, 13, 23, 33, 44, 52, 59, 67, 74, 81, 88, 97, 100}; // a última etapa repete a primeira: loop
// PARTE=1 (motor) ou PARTE=2 (formato) pula etapas: o tempo do roteiro salta de INI[CORTE_A] para INI[CORTE_B] em TEMPOS
const int PARTE = getenv("PARTE") ? atoi(getenv("PARTE")) : 0, CORTE_A = PARTE == 1 ? 6 : PARTE == 2 ? 1 : 0, CORTE_B = PARTE == 1 ? 11 : PARTE == 2 ? 6 : 0;
int prox(int e) { return PARTE && e + 1 == CORTE_A ? CORTE_B : e + 1; } int ant(int e) { return PARTE && e == CORTE_B ? CORTE_A - 1 : e - 1; }
bool fora(float t) { return PARTE && t >= INI[CORTE_A] - .01f && t < INI[CORTE_B] - .01f; }
float px(int e) { return (PARTE && e >= CORTE_B ? e - (CORTE_B - CORTE_A) : e) * VAO; } // lugar da etapa na esteira
int etapa(float t) { int e = 0; while (e < NE - 1 && t >= INI[e + 1]) e++; return e; }
struct Par { float r, t; };
const vector<Par> TAB = [] { vector<Par> v; if (const char *a = getenv("TEMPOS")) if (FILE *f = fopen(a, "r")) { Par p; while (fscanf(f, "%f %f", &p.r, &p.t) == 2) v.push_back(p); fclose(f); } if (v.size() < 2) v = {{0, 0}, {100, 100}}; return v; }();
float roteiro(float r) { for (size_t i = 1; i < TAB.size(); i++) if (r <= TAB[i].r) return mix(TAB[i - 1].t, TAB[i].t, (r - TAB[i - 1].r) / (TAB[i].r - TAB[i - 1].r)); return TAB.back().t; }
float real(float t) { for (size_t i = 1; i < TAB.size(); i++) if (t <= TAB[i].t) return mix(TAB[i - 1].r, TAB[i].r, (t - TAB[i - 1].t) / (TAB[i].t - TAB[i - 1].t)); return TAB.back().r; }

// ---------- simulação simples do motor e da temperatura, para o gráfico e o giro ----------
struct Sim { vector<float> T, m, fase; }; constexpr float DS = 1 / 60.f;
Sim simula(int tipo, float dur) { Sim s; float T = 29, f = 0, m = 1; bool on = true; for (int i = 0; i < dur / DS + 2; i++) {
  float alvo; if (tipo == 0) { if (T < 23) on = false; if (T > 25) on = true; alvo = on; } else alvo = cl((T - 24) * .5f + .32f, .2f, 1);
  m += (alvo - m) * min(1.f, DS * 14); T += DS * (1.1f - 3.4f * m); f += DS * m * 2 * PI * 2.6f; s.T.push_back(T); s.m.push_back(m); s.fase.push_back(f); } return s; }
const Sim SIM[3] = {simula(0, 11), simula(1, 11), simula(1, 12)};
float le(const vector<float> &v, float u) { return v[max(0, min<int>(v.size() - 1, u / DS))]; }

// ---------- peças ----------
Hit evap(P p, float ab = 1) { float b = caixa(p, {0, 0, .25f}, {1, .34f, .32f}); if (b > .5f) return {b, M_BRANCO};
  float d = caixa(p, {0, 0, .24f}, {.95f, .28f, .24f}, .1f), v = caixa(p, {0, -.24f, .42f}, {.82f, .07f, .12f}, .02f);
  P q = rx(p - P{0, -.27f, .36f}, .75f * ab); return Hit{max(d, -v), M_BRANCO} | Hit{caixa(p, {0, -.16f, .36f}, {.8f, .05f, .04f}), M_ESCURO} | Hit{caixa(q, {0, 0, .08f}, {.8f, .018f, .09f}, .01f), M_ACO}; }
Hit cond(P p, float g, int cor = M_ACO) { // base em y = 0; ventilador à esquerda, compressor aparente à direita
  float b = caixa(p, {0, .62f, 0}, {.85f, .66f, .4f}); if (b > .5f) return {b, M_BRANCO};
  float d = caixa(p, {0, .64f, 0}, {.8f, .58f, .34f}, .06f); d = max(d, -cilindro(p, {-.24f, .66f, .05f}, {-.24f, .66f, .6f}, .43f)); d = max(d, -caixa(p, {.52f, .64f, .3f}, {.19f, .44f, .3f}, .03f));
  Hit h{d, M_BRANCO}; h = h | Hit{min(caixa(p, {-.5f, .04f, 0}, {.08f, .06f, .3f}), caixa(p, {.5f, .04f, 0}, {.08f, .06f, .3f})), M_ESCURO};
  P q = rz(p - P{-.24f, .66f, .2f}, g); float a = atan2f(q.y, q.x), r = len2(q.x, q.y), s = 2 * PI / 3; a -= s * roundf(a / s); float w = r * sinf(a); h = h | Hit{max(max(fabsf(w) - .13f, fabsf(q.z - w * .5f) - .025f), max(r - .39f, .06f - r)) * .7f, M_AZUL}; h = h | Hit{esfera(q, {0, 0, .02f}, .09f), M_ESCURO};
  h = h | Hit{cilindro(p, {.52f, .22f, .16f}, {.52f, .92f, .16f}, .15f, .06f), cor}; return h; }
struct Rot { float ex, ez, vz; }; constexpr float RI = .74f, RR = .5f, EX = .235f;
Rot rot(float a) { Rot r{EX * sinf(a), EX * cosf(a), 0}; r.vz = r.ez - sqrtf(RR * RR - r.ex * r.ex); return r; }
Hit cilin(P p, float a, int cor) { // corpo do compressor rotativo aberto em cima; eixo y, altura 0..0,5
  float b = cilindro(p, {0, .25f, 0}, {0, .26f, 0}, 1.05f); b = caixa(p, {0, .25f, 0}, {1.05f, .35f, 1.2f}); if (b > .4f) return {b, cor}; Rot r = rot(a); P q = p - P{r.ex, 0, r.ez};
  float rq = len2(p.x, p.z), anel = max(max(rq - .96f, RI - rq), fabsf(p.y - .25f) - .25f); anel = min(anel, max(caixa(p, {0, .25f, -.98f}, {.2f, .25f, .16f}, .03f), RI - rq)); anel = max(anel, -caixa(p, {0, .4f, -.9f}, {.05f, .3f, .3f}));
  Hit h{anel, M_ACO}; h = h | Hit{cilindro(p, {0, -.02f, 0}, {0, .05f, 0}, .9f), M_ESCURO}; h = h | Hit{max(cilindro(q, {0, .04f, 0}, {0, .46f, 0}, RR, .02f), -cilindro(q, {0, .3f, 0}, {0, .8f, 0}, .36f)), cor} | Hit{cilindro(q, {0, .1f, 0}, {0, .37f, 0}, .355f, .02f), M_ACO};
  float z0 = -1.06f; h = h | Hit{caixa(p, {0, .24f, (z0 + r.vz) / 2}, {.04f, .2f, (r.vz - z0) / 2}, .01f), M_SANGUE}; return h; }
Hit motor(P p, float a, int cor) { float b = cilindro(p, {0, 0, 0}, {0, .85f, 0}, .85f); if (b > .4f) return {b, M_LARANJA};
  float r = len2(p.x, p.z), an = atan2f(p.z, p.x), s = PI / 5, l = an - s * roundf(an / s); Hit h{cilindro(p, {0, .02f, 0}, {0, .16f, 0}, .85f, .04f), M_ESCURO}; h = h | Hit{caixa({r * sinf(l), p.y, r * cosf(l)}, {0, .45f, .66f}, {.13f, .3f, .13f}, .07f) * .85f, M_OURO}; h = h | Hit{cilindro(p, {0, .1f, 0}, {0, .78f, 0}, .42f, .03f), cor}; return h; }
float cama(P p) { return min(caixa(p, {0, .22f, 0}, {.55f, .14f, .7f}, .07f), caixa(p, {0, .4f, -.72f}, {.6f, .38f, .06f}, .04f)); }
Hit quarto(P p, float k) { return Hit{cama(p), M_AZUL} | Hit{caixa(p, {0, .4f, -.45f}, {.34f, .08f, .16f}, .06f), M_BRANCO} | Hit{smin(elipse(p, {0, .4f, .15f}, {.22f, .13f + .02f * sinf(k), .42f}), esfera(p, {0, .5f, -.42f}, .12f), .05f), M_PELE} | Hit{elipse(p, {0, .39f, .22f}, {.3f, .17f + .02f * sinf(k), .44f}), M_ROXO}; }
Hit sofa(P p) { return Hit{min(min(caixa(p, {0, .26f, 0}, {.9f, .2f, .36f}, .08f), caixa(p, {0, .52f, -.3f}, {.9f, .36f, .12f}, .09f)), min(caixa(p, {-.92f, .36f, 0}, {.12f, .34f, .38f}, .08f), caixa(p, {.92f, .36f, 0}, {.12f, .34f, .38f}, .08f))), M_LARANJA}; }
float cano(P p, const vector<P> &v, float r) { float d = 1e9; for (size_t i = 1; i < v.size(); i++) d = min(d, tubo(p, v[i - 1], v[i], r, r)); return d; }
const vector<P> CQ = {{-.2f, 1.78f, -.6f}, {.35f, 1.78f, -.6f}, {.35f, 1.0f, -.55f}, {1.75f, 1.0f, -.55f}, {1.95f, .7f, -.2f}}, CF = {{-.2f, 1.6f, -.6f}, {.25f, 1.6f, -.6f}, {.25f, .8f, -.55f}, {1.75f, .8f, -.55f}, {1.95f, .5f, -.2f}};
const vector<P> MANG = {{-.5f, 1.15f, -.3f}, {-.35f, 1.35f, -.62f}, {.3f, 1.55f, -.7f}, {.85f, 1.65f, -.9f}};

// ---------- etapas, em coordenadas locais; y = 0 é o tampo ----------
Hit estacao(int e, P p, float t, float r) {
  float lim = caixa(p, {0, 1.4f, 0}, {2.7f, 2.4f, 1.8f}); if (lim > 1) return {lim, M_ESCURO};
  Hit h{caixa(p, {0, -.16f, 0}, {2.1f, .16f, 1.25f}, .08f), M_ESCURO};
  switch (e) {
  case 0: case 12: { h = h | Hit{caixa(p, {0, 1.35f, -1.05f}, {2.0f, 1.35f, .1f}, .03f), M_VERDE}; P q = (p - P{0, 2.1f, -.95f}) * (1 / 1.25f); Hit u = evap(q); u.d *= 1.25f; h = h | u | sofa(p - P{0, 0, .25f}); break; }
  case 1: { h = h | Hit{caixa(p, {-1.0f, 1.25f, -1.05f}, {1.1f, 1.25f, .1f}, .03f), M_VERDE} | Hit{caixa(p, {.12f, 1.25f, -.2f}, {.09f, 1.25f, .95f}, .02f), M_OSSO}; h = h | evap(p - P{-1.05f, 1.75f, -.95f}) | cond(p - P{1.2f, 0, .35f}, r * 9, M_OURO);
    h = h | Hit{cano(p, CQ, .055f), M_SANGUE} | Hit{cano(p, CF, .055f), M_AZUL}; break; }
  case 2: case 3: { int cor = e == 2 ? M_LARANJA : M_AZUL; float u = t - INI[e], m = le(SIM[e - 2].m, u), a = le(SIM[e - 2].fase, u); P q = p - P{.022f * m * sinf(a), 0, .022f * m * cosf(a)};
    h = h | motor(q, a, cor) | Hit{cilindro(q, {0, .7f, 0}, {0, 1.6f, 0}, .13f), M_ACO} | cilin(q - P{0, 1.15f, 0}, a, cor); break; }
  case 4: { float u = t - INI[e], a = le(SIM[2].fase, u); const float S = ease(33.6f, 35.2f, t); // os dois rotores se separam no mesmo eixo
    h = h | Hit{cilindro(p, {0, 0, 0}, {0, .25f, 0}, .5f, .05f), M_ESCURO} | Hit{cilindro(p, {0, 0, 0}, {0, 2.0f + .75f * S, 0}, .12f), M_ACO} | cilin(p - P{0, .45f, 0}, a, M_ROXO) | cilin(p - P{0, 1.05f + .85f * S, 0}, a + PI, M_ROXO); break; }
  case 5: { float a = 2.6f * ease(44.6f, 46, t), b = 2.6f * 41.7f / 65.5f * ease(45.2f, 46.6f, t); h = h | Hit{caixa(p, {-1.4f, a / 2, 0}, {.42f, a / 2 + .01f, .42f}, .04f), M_LARANJA} | Hit{caixa(p, {-.35f, b / 2, 0}, {.42f, b / 2 + .01f, .42f}, .04f), M_AZUL};
    float s = queda(cl((t - 48.1f) / .9f)); if (t > 48.1f) h = h | Hit{caixa(p, {1.12f, 1.3f - 3.2f * (1 - s), .1f}, {.78f, 1.25f, .06f}, .05f), M_BRANCO}; break; }
  case 6: { float w = caixa(p, {0, 1.35f, 0}, {2.0f, 1.35f, .13f}, .03f); h = h | Hit{max(w, -caixa(p, {0, 1.55f, 0}, {.8f, .5f, .5f})), M_OSSO}; h = h | Hit{max(caixa(p, {0, 1.55f, .05f}, {.78f, .48f, .68f}, .06f), -caixa(p, {0, 1.88f, .75f}, {.62f, .07f, .1f})), M_BRANCO} | Hit{caixa(p, {0, 1.0f, .12f}, {.95f, .05f, .3f}, .02f), M_LARANJA}; break; }
  case 7: { float w = caixa(p, {0, 1.35f, -1.05f}, {2.0f, 1.35f, .1f}, .03f); w = max(w, -caixa(p, {1.0f, 1.65f, -1.05f}, {.62f, .62f, .4f})); w = max(w, -caixa(p, {-1.45f, .85f, -1.05f}, {.4f, .87f, .4f})); h = h | Hit{w, M_VERDE};
    h = h | Hit{max(caixa(p, {1.0f, 1.65f, -1.02f}, {.7f, .7f, .14f}, .02f), -caixa(p, {1.0f, 1.65f, -1.02f}, {.6f, .6f, .5f})), M_BRANCO} | Hit{caixa(p, {.8f, 1.65f, -1.05f}, {.4f, .6f, .04f}), M_ACO}; // vão tampado por placa com furo para a mangueira
    P d = ry(p - P{-1.85f, 0, -1.0f}, .5f); h = h | Hit{caixa(d, {.38f, .82f, .05f}, {.36f, .8f, .04f}, .02f), M_DENTINA};
    h = h | Hit{caixa(p, {-.45f, .78f, .15f}, {.42f, .66f, .34f}, .12f), M_BRANCO} | Hit{caixa(p, {-.45f, 1.2f, .48f}, {.3f, .1f, .04f}, .02f), M_ESCURO}; for (float x : {-.75f, -.15f}) h = h | Hit{esfera(p, {x, .08f, .32f}, .08f), M_ESCURO};
    float best = 1e9, acc = 0; for (size_t i = 1; i < MANG.size(); i++) { float tt, L = len(MANG[i] - MANG[i - 1]); float k = tubo(p, MANG[i - 1], MANG[i], .17f, .17f, &tt); if (k < best) best = k + .02f * sinf((acc + tt * L) * 48); acc += L; } h = h | Hit{best * .8f, M_ACO}; break; }
  case 8: { h = h | Hit{caixa(p, {-.75f, 1.35f, -1.05f}, {1.35f, 1.35f, .1f}, .03f), M_VERDE} | Hit{caixa(p, {.62f, 1.35f, -.35f}, {.09f, 1.35f, .8f}, .02f), M_OSSO}; h = h | evap(p - P{-.75f, 2.05f, -.95f}) | quarto(p - P{-.75f, 0, .1f}, r * 2.4f); P q = (p - P{1.42f, .0f, .1f}) * (1 / .82f); Hit c = cond(q, r * 7); c.d *= .82f; h = h | c | Hit{cano(p, {{.1f, 1.95f, -.8f}, {.95f, 1.95f, -.8f}, {.95f, .6f, -.5f}, {1.4f, .6f, -.2f}}, .05f), M_LARANJA}; break; }
  case 9: { for (int i = 0; i < 4; i++) h = h | Hit{caixa(p, {-.75f, i * .9f, -.2f}, {1.3f, .05f, .8f}, .02f), M_OSSO}; h = h | Hit{caixa(p, {-.75f, 1.35f, -1.0f}, {1.3f, 1.38f, .06f}), M_VERDE} | Hit{caixa(p, {.55f, 1.35f, -.2f}, {.05f, 1.38f, .8f}), M_OSSO};
    for (int i = 0; i < 3; i++) { P q = (p - P{-.85f, .66f + i * .9f, -.92f}) * (1 / .62f); Hit u = evap(q); u.d *= .62f; h = h | u; } h = h | cond(p - P{1.4f, 0, .35f}, r * 8);
    float c = cano(p, {{1.25f, .7f, -.1f}, {1.0f, .7f, -.55f}, {1.0f, 2.45f, -.55f}}, .045f); for (int i = 0; i < 3; i++) c = min(c, tubo(p, {1.0f, .65f + i * .9f, -.55f}, {-.3f, .65f + i * .9f, -.75f}, .045f, .045f)); h = h | Hit{c, M_LARANJA}; break; }
  case 10: { h = h | Hit{caixa(p, {0, 2.75f, 0}, {2.0f, .1f, 1.2f}, .03f), M_OSSO}; float q = caixa(p, {0, 2.62f, 0}, {.85f, .09f, .85f}, .05f); P a{fabsf(p.x), p.y, fabsf(p.z)}; if (a.z > a.x) std::swap(a.x, a.z); q = max(q, -caixa(a, {.68f, 2.5f, 0}, {.07f, .1f, .5f}, .02f)); h = h | Hit{q, M_BRANCO} | Hit{caixa(p, {0, 2.6f, 0}, {.78f, .05f, .78f}), M_ESCURO} | Hit{caixa(p, {0, 2.53f, 0}, {.48f, .03f, .48f}, .02f), M_ACO};
    for (float x : {-1.5f, 1.5f}) h = h | Hit{caixa(p, {x, 1.3f, -1.05f}, {.07f, 1.4f, .07f}), M_OSSO}; for (int i = 0; i < 3; i++) { P m = p - P{-1.25f + i * 1.25f, 0, .1f + .25f * (i % 2)}; h = h | Hit{cilindro(m, {0, .58f, 0}, {0, .66f, 0}, .36f, .02f), M_LARANJA} | Hit{cilindro(m, {0, 0, 0}, {0, .6f, 0}, .05f), M_ACO} | Hit{smin(tubo(m, {.0f, .3f, -.55f}, {0, .72f, -.55f}, .17f, .1f), esfera(m, {0, .95f, -.55f}, .14f), .05f), i == 1 ? M_ROXO : M_AZUL}; } break; }
  case 11: { for (int i = 0; i < 3; i++) { float a = r * (3 + i); h = h | Hit{cilindro(p, {-1.3f + i * 1.3f, 0, 0}, {-1.3f + i * 1.3f, .3f, 0}, .5f, .04f), i == 0 ? M_LARANJA : i == 1 ? M_AZUL : M_ROXO}; (void)a; } break; }
  }
  return h;
}
void textura(int e, P p, P n, int &m, float &v) {
  if (m == M_ESCURO && p.y < 0) { if (n.z > .5f && fabsf(p.y + .16f) < .05f && fmodf(p.x + p.y + 20, .3f) >= .15f) m = M_OURO; return; }
  if (m == M_VERDE && n.z > .5f) { float x = fmodf(p.x + 9, .5f); if (x < .03f) v -= .12f; if (p.y < .12f && e != 9) m = M_BRANCO; }
  if (m == M_OSSO && e != 9 && e != 10) { float y = fmodf(p.y, .22f), o = floorf(p.y / .22f), c = fabsf(n.x) > .5f ? p.z : p.x; if (y < .03f || fmodf(c + 9 + (int(o) % 2) * .22f, .44f) < .03f) v -= .2f; else m = M_DENTINA; }
  if (e == 0 || e == 12 || e == 8 || e == 1 || e == 9) { }
  if (e == 5 && n.z > .6f) { if ((m == M_LARANJA || m == M_AZUL) && fmodf(p.y, .26f) < .03f) v -= .25f;
    if (m == M_BRANCO) { float x = p.x - 1.12f, y = p.y - 1.3f; if (y > .92f) m = M_ESCURO; else if (fabsf(y) < .85f && x > -.68f) { int i = (.85f - y) / .29f; float w = .3f + .17f * i, k = fmodf(.85f - y, .29f); const int CR[6] = {M_VERDE, M_VERDE, M_NERVO, M_OURO, M_LARANJA, M_SANGUE}; if (k < .22f && x + .68f < w - fabsf(k - .11f) && i < 6) { m = CR[i]; v = i ? .6f : .45f; } else if (i == 0 && x > .15f && x < .6f && k < .22f) m = M_ESCURO; } } }
  if (e == 6 && m == M_BRANCO) { if (n.z > .6f && p.y < 1.78f && p.y > 1.18f && fabsf(p.x) < .4f + .25f * (p.x < 0) && fmodf(p.y, .1f) < .045f) m = M_ESCURO; if (fabsf(n.x) > .6f && p.z < -.2f && p.y < 1.85f && p.y > 1.25f && fmodf(p.z + 5, .12f) < .05f) m = M_ESCURO; if (n.z > .6f && p.x > .48f && p.y > 1.3f && p.y < 1.45f && p.x < .64f) m = M_AZUL; }
  if (e == 7 && m == M_ACO && p.x > .3f && p.z < -.95f && fmodf(p.y, .3f) < .03f) v -= .2f;
}
Hit linha(P p) { Hit h{tubo(p, {-60, -.5f, 1.72f}, {160, -.5f, 1.72f}, .09f, .09f), M_AZUL}; h = h | Hit{tubo(p, {-60, -.74f, 1.72f}, {160, -.74f, 1.72f}, .09f, .09f), M_LARANJA}; return h | Hit{caixa({p.x - roundf(p.x / 2) * 2, p.y, p.z}, {0, -.62f, 1.68f}, {.07f, .26f, .12f}, .02f), M_ACO}; }

struct Vista { P alvo; float giro, alt, esc; };
Vista vista(float t) {
  struct E { float y, g0, g1, alt, esc; }; const E v[NE] = {{1.25f, .5f, .15f, .2f, 60}, {1.2f, -.12f, .3f, .24f, 55}, {.75f, .4f, -.2f, .62f, 70}, {.75f, -.35f, .3f, .62f, 70}, {1.2f, .35f, -.35f, .55f, 60}, {1.2f, -.3f, .2f, .2f, 56}, {1.25f, .3f, 1.3f, .26f, 58}, {1.2f, -.32f, .3f, .24f, 57}, {1.25f, -.15f, .35f, .24f, 56}, {1.3f, .3f, -.05f, .16f, 54}, {1.4f, .3f, -.3f, -.13f, 56}, {1.2f, -.15f, .15f, .2f, 52}, {1.25f, .1f, .5f, .2f, 60}};
  auto um = [&](int e, float t) { float u = (t - INI[e]) / (INI[e + 1] - INI[e]); const E &a = v[e]; return Vista{{px(e), a.y, 0}, mix(a.g0, a.g1, u), a.alt, a.esc * (1 + .05f * sinf(cl(u) * PI))}; };
  int e = etapa(t); Vista a = um(e, t); auto mis = [&](Vista p, Vista q, float k) { return Vista{mix(p.alvo, q.alvo, k), mix(p.giro, q.giro, k), mix(p.alt, q.alt, k), mix(p.esc, q.esc, k) * (1 - .22f * sinf(k * PI))}; };
  if (e < NE - 1 && t > INI[e + 1] - TR) return mis(a, um(prox(e), t - INI[e + 1] + INI[prox(e)]), ease(INI[e + 1] - TR, INI[e + 1] + TR, t)); if (e > 0 && t < INI[e] + TR) return mis(um(ant(e), t - INI[e] + INI[ant(e) + 1]), a, ease(INI[e] - TR, INI[e] + TR, t)); return a;
}

// ---------- textos ----------
struct R { float a, b; const char *s; };
const R RS[] = {{6, 9.2f, "LEVA O CALOR PARA FORA"}, {9.4f, 12.7f, "O COMPRESSOR É QUEM GASTA"}, {14.2f, 18.4f, "LIGA NO MÁXIMO OU DESLIGA"}, {18.6f, 22.7f, "BOM PARA: USAR POUCO"}, {24.2f, 28.2f, "ACELERA E DEPOIS SÓ MANTÉM"}, {28.4f, 32.7f, "BOM PARA: MUITAS HORAS POR DIA"},
  {34.4f, 38.8f, "UM INVERTER COM 2 ROTORES"}, {39, 43.7f, "BOM PARA: QUEM QUER SILÊNCIO"}, {45.2f, 48.0f, "EM MÉDIA, INVERTER: -36%"}, {48.2f, 51.7f, "O NOME NÃO BASTA: COMPARE KWH"}, {53, 55.8f, "TUDO EM UMA CAIXA SÓ"}, {56, 58.7f, "BOM PARA: VÃO JÁ PRONTO"},
  {60, 63.2f, "O AR QUENTE VOLTA PELAS FRESTAS"}, {63.4f, 66.7f, "BOM PARA: ALUGUEL, SEM OBRA"}, {68, 70.7f, "O BARULHO FICA LÁ FORA"}, {70.9f, 73.7f, "BOM PARA: QUARTO E SALA"}, {75, 77.7f, "1 UNIDADE FORA, VÁRIAS DENTRO"}, {77.9f, 80.7f, "BOM PARA: POUCO ESPAÇO FORA"}, {82, 84.7f, "NO TETO, SOPRA PARA 4 LADOS"}, {84.9f, 87.7f, "BOM PARA: SALÃO COM FORRO"}, {88.9f, 96.6f, "MOTOR E FORMATO SE COMBINAM"}};
const char *PG[11] = {"COMO ELE GELA?", "CONVENCIONAL?", "E O INVERTER?", "DUAL INVERTER?", "QUAL GASTA MENOS?", "DE JANELA?", "PORTÁTIL?", "SPLIT?", "MULTI-SPLIT?", "CASSETE?", "QUAL É O SEU?"};
struct L { const char *a, *b; int m; }; const L TB[8] = {{"USA POUCO", "CONVENCIONAL", M_LARANJA}, {"MUITAS HORAS", "INVERTER", M_AZUL}, {"QUER SILÊNCIO", "DUAL INVERTER", M_ROXO}, {"QUARTO OU SALA", "SPLIT", M_RESINA}, {"VÃO PRONTO", "JANELA", M_DENTINA}, {"SEM OBRA", "PORTÁTIL", M_OURO}, {"VÁRIOS QUARTOS", "MULTI-SPLIT", M_VERDE}, {"SALÃO COM FORRO", "CASSETE", M_SANGUE}};
const int L0 = PARTE == 2 ? 3 : 0, L1 = PARTE == 1 ? 3 : 8; float quando(int i) { return PARTE == 1 ? 90 + (i - L0) * 2.f : PARTE ? 89.8f + (i - L0) * 1.3f : 89.2f + i * .7f; }
void grafico(Img &im, int k, float u, float vis) { // temperatura (linha) e motor (barras) ao longo do tempo
  const int x = 35, w = 200, h = 62, y = 322 + lroundf((1 - vis) * 170); const Sim &s = SIM[k]; C cor = MATS[k == 0 ? M_LARANJA : M_AZUL].c[3];
  moldura(im, x, y, w, h, hex(0x0f2a2c), false); auto Y = [&](float T) { return y + 15 + (29.5f - T) / 7 * 27; }; for (int i = 0; i < w - 50; i += 4) im.rect(x + 44 + i, lroundf(Y(24)), 2, 1, hex(0x3f8a86));
  escreve(im, MINI, 10, x + 7, Y(24) + 3, "24°C", hex(0x98d8c0)); escreve(im, MINI, 10, x + 44, y + 12, "TEMPERATURA", hex(0x98d8c0)); escreve(im, MINI, 10, x + 7, y + h - 6, "MOTOR", cor);
  int py = -1; for (int i = 0; i < w - 50; i++) { float q = i / float(w - 50) * 9.6f; if (q > u) break; im.rect(x + 44 + i, y + h - 5 - lroundf(12 * le(s.m, q)), 1, lroundf(12 * le(s.m, q)), i & 1 ? cor : mixc(cor, TINTA, .35f)); if (i < 4) { py = -1; } int yy = lroundf(Y(le(s.T, q))); im.rect(x + 44 + i, py < 0 ? yy : min(yy, py), 1, py < 0 ? 2 : abs(yy - py) + 2, CREME); py = yy; }
}
string num(float v, int casas) { char b[32]; snprintf(b, 32, "%.*f", casas, v); for (char *c = b; *c; c++) if (*c == '.') *c = ','; return b; }

void frame(int f, vector<C> &out) {
  float r = f / float(FPS), t = roteiro(r); Img im(W, H); GB g; fundo(im); Vista q = vista(t); bool comp = true; int e = etapa(t), e2 = -1; if (e < NE - 1 && t > INI[e + 1] - TR - .1f) e2 = prox(e); else if (e > 0 && t < INI[e] + TR + .1f) e2 = ant(e); (void)comp; const float t2 = e2 < 0 ? t : e2 > e ? t - INI[e + 1] + INI[e2] : t - INI[e] + INI[e2 + 1]; auto tk = [&](int k) { return k == e2 ? t2 : t; };
  auto cyE = [](int k) { return k == 2 || k == 3 ? 232.f : 270.f; }; float cy = cyE(e); if (e2 > e) cy = mix(cy, cyE(e2), ease(INI[e2] - TR, INI[e2] + TR, t2)); else if (e2 >= 0) cy = mix(cyE(e2), cy, ease(INI[e] - TR, INI[e] + TR, t));
  Cam3 c = Cam3::orbita(q.alvo, q.giro, q.alt, q.esc, 11, W / 2, cy); auto loc = [&](P p, int k) { return p - P{px(k), 0, 0}; };
  auto map = [&](P p) -> Hit { Hit h = linha(p) | estacao(e, loc(p, e), t, r); if (e2 >= 0) h = h | estacao(e2, loc(p, e2), t2, r); return h; };
  auto tex = [&](P p, P n, int &m, float &v) { if (p.z > 1.5f && p.y < -.3f) { if (m == M_AZUL && fmodf(p.x - r * 1.2f + 400, .8f) < .22f) v += .25f; if (m == M_LARANJA && fmodf(p.x + r * 1.2f + 400, .8f) < .22f) v += .25f; return; } int k = e2 >= 0 && fabsf(p.x - px(e2)) < fabsf(p.x - px(e)) ? e2 : e; textura(k, loc(p, k), n, m, v); };
  render(im, g, c, map, tex, 40); contorno(im, g, .16f);

  // ---------- fluxos de ar e gás ----------
  const C FRIO = hex(0x86c8ff), FRIO2 = hex(0xe2f4ff), QUEN = hex(0xf0963a), QUEN2 = hex(0xe2553f);
  auto T = [&](int k, P p) { return c.tela(p + P{px(k), 0, 0}); }; auto pt = [&](int k, P p, int s, C cor, float fol = .05f) { ponto(im, g, c, p + P{px(k), 0, 0}, s, cor, fol); };
  // jato: pontos saem de o +- larg, seguem d e curvam por q; cor muda de a para b
  auto jato = [&](int k, P o, P larg, P d, P cv, int n, float vel, C a, C b, int id, float vis = 1) { if (k != e && k != e2) return; for (int i = 0; i < n; i++) { if (rnd(i, id + 7) > vis) continue; float u = r * vel + i / float(n); int c0 = floorf(u); u -= c0; float s = rnd(i, id, c0 & 63) * 2 - 1; P p = o + larg * s + d * u + cv * (u * u); p.x += .04f * sinf(u * 9 + i); pt(k, p, u > .8f ? 1 : 2 + (i % 3 == 0), mixc(a, b, u), .08f); } };
  auto anda = [&](int k, const vector<P> &v, int n, float vel, C cor, int s = 3) { if (k != e && k != e2) return; float L = 0; for (size_t i = 1; i < v.size(); i++) L += len(v[i] - v[i - 1]); for (int i = 0; i < n; i++) { float u = r * vel + i / float(n); u = (u - floorf(u)) * L; for (size_t j = 1; j < v.size(); j++) { float l = len(v[j] - v[j - 1]); if (u <= l) { pt(k, mix(v[j - 1], v[j], u / l), s, cor, .2f); break; } u -= l; } } };
  for (int k : {0, 12}) jato(k, {0, 1.72f, -.4f}, {.95f, 0, 0}, {0, -.5f, .9f}, {0, -.6f, .7f}, 46, .5f, FRIO2, FRIO, 1);
  jato(1, {-1.05f, 1.45f, -.5f}, {.75f, 0, 0}, {0, -.5f, .7f}, {0, -.6f, .5f}, 30, .5f, FRIO2, FRIO, 2); jato(1, {.96f, .66f, .75f}, {.3f, .3f, 0}, {0, .2f, .7f}, {.1f, .9f, .1f}, 26, .6f, QUEN2, QUEN, 3); anda(1, CQ, 12, .3f, hex(0xffc060)); { vector<P> v(CF.rbegin(), CF.rend()); anda(1, v, 12, .3f, FRIO2); }
  for (int k : {1, 9}) if (e == k || e2 == k) jato(k, {-1.05f, .3f, .7f}, {.8f, .15f, .2f}, {0, k == 1 ? 1.4f : 0, -1.2f}, {0, 0, 0}, k == 1 ? 14 : 0, .35f, QUEN, QUEN2, 30);
  auto gas = [&](int k, float y, float a, float at) { if (k != e && k != e2) return; Rot o = rot(a); for (int i = 0; i < 70; i++) { float an = rnd(i, 3) * 2 * PI, rr = .05f + sqrtf(rnd(i, 4)) * (RI - .08f); P p{rr * sinf(an), y + .12f + .25f * rnd(i, 5), rr * cosf(an)}; if (hypotf(p.x - o.ex, p.z - o.ez) < RR + .04f || (fabsf(p.x) < .07f && p.z < 0)) continue; float fr = fmodf(an - PI + 4 * PI, 2 * PI), ro = fmodf(a - PI + 40 * PI, 2 * PI); bool quente = fr > ro; pt(k, p, 2, quente ? mixc(QUEN, QUEN2, ro / (2 * PI)) : FRIO, .12f); } (void)at; };
  for (int k : {2, 3}) gas(k, 1.15f, le(SIM[k - 2].fase, tk(k) - INI[k]), 0); { float a = le(SIM[2].fase, tk(4) - INI[4]), S = ease(33.6f, 35.2f, tk(4)); gas(4, .45f, a, 0); gas(4, 1.05f + .85f * S, a + PI, 0); }
  jato(6, {0, 1.88f, .75f}, {.55f, 0, 0}, {0, .1f, 1.0f}, {0, -.9f, .3f}, 34, .5f, FRIO2, FRIO, 5); jato(6, {0, 1.5f, -.65f}, {.6f, .3f, 0}, {0, .3f, -.9f}, {0, .8f, 0}, 34, .5f, QUEN2, QUEN, 6);
  jato(7, {-.45f, 1.2f, .5f}, {.25f, .05f, 0}, {.1f, .2f, .8f}, {.1f, -.9f, .2f}, 26, .55f, FRIO2, FRIO, 7); anda(7, MANG, 7, .5f, QUEN); jato(7, {1.0f, 1.65f, -1.2f}, {.25f, .25f, 0}, {.3f, .5f, -.8f}, {0, .7f, 0}, 18, .5f, QUEN2, QUEN, 8); jato(7, {-1.4f, .8f, -1.25f}, {.3f, .7f, 0}, {.3f, .1f, 1.7f}, {.3f, .2f, .3f}, 30, .45f, QUEN2, QUEN, 9);
  jato(8, {-.75f, 1.75f, -.5f}, {.75f, 0, 0}, {0, -.2f, .9f}, {0, -.8f, .4f}, 32, .4f, FRIO2, FRIO, 10); jato(8, {1.22f, .55f, .45f}, {.25f, .25f, 0}, {0, .1f, .7f}, {.1f, 1.0f, 0}, 22, .6f, QUEN2, QUEN, 11);
  for (int i = 0; i < 3; i++) { float y = .66f + i * .9f; jato(9, {-.85f, y - .2f, -.65f}, {.45f, 0, 0}, {0, -.1f, .8f}, {0, -.25f, .2f}, 14, .5f, FRIO2, FRIO, 12 + i); anda(9, {{1.0f, .7f, -.5f}, {1.0f, y, -.5f}, {-.3f, y, -.7f}}, 6, .4f, FRIO2); } jato(9, {1.16f, .66f, .75f}, {.3f, .3f, 0}, {0, .1f, .6f}, {.1f, 1.0f, 0}, 24, .6f, QUEN2, QUEN, 16);
  for (int i = 0; i < 4; i++) { P d = ry({0, 0, 1}, i * PI / 2), l = ry({.45f, 0, 0}, i * PI / 2); jato(10, d * .7f + P{0, 2.5f, 0}, l, d * .9f + P{0, -.35f, 0}, d * .3f + P{0, -.9f, 0}, 18, .5f, FRIO2, FRIO, 20 + i); }
  if (e == 8) for (int i = 0; i < 3; i++) { float u = r * .4f + i / 3.f; u -= floorf(u); V s = T(8, {-.6f + .25f * u, .85f + .7f * u, -.3f}); escreve(im, MEDIA, 14, s.x, s.y, "Z", mixc(CREME, FUNDO, u)); }
  const P FOCO[NE] = {{0, 2, 0}, {0, 1.3f, 0}, {0, 1.4f, 0}, {0, 1.4f, 0}, {0, 1.4f, 0}, {-.9f, 1.2f, 0}, {0, 1.55f, .6f}, {-.45f, 1, .4f}, {-.75f, 2, 0}, {0, 1.4f, 0}, {0, 2.4f, 0}, {0, 1.2f, 0}, {0, 2, 0}}; for (int i = 1; i < NE; i++) pulso(im, t, INI[i] + .35f, T(i, FOCO[i]));

  // ---------- etiquetas, respostas e placas ----------
  auto cor = [](int m) { return MATS[m].c[3]; };
  for (int k : {2, 3}) if (e == k) grafico(im, k - 2, t - INI[k], ease(INI[k] + .5f, INI[k] + 1, t) * (1 - ease(INI[k + 1] - .6f, INI[k + 1] - .1f, t)));
  etiqueta(im, t, 6.2f, 9.2f, "DENTRO", T(1, {-1.6f, 1.75f, -.45f}), 24, 360, cor(M_AZUL)); etiqueta(im, t, 6.6f, 9.2f, "FORA", T(1, {.75f, .45f, .7f}), 196, 360, cor(M_LARANJA)); etiqueta(im, t, 9.5f, 12.6f, "COMPRESSOR", T(1, {1.72f, .55f, .65f}), 132, 360, cor(M_OURO));
  etiqueta(im, t, 14.4f, 17.5f, "ROTOR", T(2, {.1f, 1.6f, .3f}), 24, 160, cor(M_LARANJA)); etiqueta(im, t, 24.4f, 27.5f, "ROTOR", T(3, {.1f, 1.6f, .3f}), 24, 160, cor(M_AZUL));
  etiqueta(im, t, 35.4f, 38.8f, "ROTOR 1", T(4, {0, 2.36f, .35f}), 24, 350, cor(M_ROXO)); etiqueta(im, t, 35.8f, 38.8f, "ROTOR 2", T(4, {.3f, .9f, .4f}), 170, 350, cor(M_ROXO)); etiqueta(im, t, 39.2f, 43.6f, "MENOS VIBRAÇÃO", T(4, {0, 1.55f, .12f}), 66, 358, cor(M_ACO));
  etiqueta(im, t, 46.2f, 51.6f, "66 KWH", T(5, {-1.4f, 1.9f, .43f}), 24, 360, cor(M_LARANJA)); etiqueta(im, t, 46.8f, 51.6f, "42 KWH", T(5, {-.35f, .8f, .43f}), 100, 360, cor(M_AZUL)); etiqueta(im, t, 49.2f, 51.6f, "ETIQUETA", T(5, {1.2f, .3f, .17f}), 172, 382, cor(M_VERDE));
  etiqueta(im, t, 53.2f, 55.8f, "FRIO", T(6, {.3f, 1.4f, .75f}), 24, 358, cor(M_AZUL)); etiqueta(im, t, 60.3f, 63.2f, "AR QUENTE", T(7, {-1.4f, 1.0f, -.9f}), 24, 360, cor(M_LARANJA)); etiqueta(im, t, 63.6f, 66.6f, "MANGUEIRA", T(7, {.35f, 1.6f, -.55f}), 140, 360, cor(M_ACO));
  etiqueta(im, t, 68.2f, 70.7f, "CONDENSADORA", T(8, {1.5f, .3f, .4f}), 118, 360, cor(M_LARANJA)); etiqueta(im, t, 75.2f, 77.7f, "1 FORA", T(9, {1.3f, .3f, .7f}), 176, 360, cor(M_LARANJA)); etiqueta(im, t, 75.6f, 77.7f, "3 DENTRO", T(9, {-1.0f, 2.42f, -.62f}), 24, 360, cor(M_AZUL)); etiqueta(im, t, 82.2f, 84.7f, "FORRO", T(10, {-1.6f, 2.72f, 1.1f}), 24, 360, cor(M_OSSO));
  if (in(t, 88.6f, 96.8f)) { float s = ease(96.4f, 96.8f, t); int y0 = (PARTE == 1 ? 190 : 150) + lroundf((1 - queda((t - 88.6f) / .5f)) * 330 + s * 330); moldura(im, 20, y0, 230, 14 + 25 * (L1 - L0), hex(0x1b2140), false);
    for (int i = L0; i < L1; i++) { float a = quando(i); if (t < a) continue; int y = y0 + 6 + (i - L0) * 25 + (t < a + .08f ? 3 : t < a + .16f ? -1 : 0), w = largura(MEDIA, TB[i].b) + 14, x = 242 - w; C cc = mixc(LUZ, cor(TB[i].m), (t - a) / .3f); escreve(im, FORTE, 10, 29, y + 14, TB[i].a, CREME); if (i < L1 - 1) im.rect(27, y0 + 28 + (i - L0) * 25, 216, 1, hex(0x343c66)); im.rect(x, y + 1, w, 18, TINTA); im.rect(x + 1, y + 2, w - 2, 16, cc); im.rect(x + 1, y + 2, w - 2, 1, MATS[TB[i].m].c[4]); im.rect(x + 1, y + 17, w - 2, 1, MATS[TB[i].m].c[2]); escreve(im, MEDIA, 14, x + 7, y + 14, TB[i].b, TINTA); } }
  for (auto &a : RS) resposta(im, t, a.a, a.b, a.a > 88 && PARTE ? PARTE == 1 ? "DEPENDE DAS HORAS DE USO" : "DEPENDE DO LUGAR" : a.s); for (auto p : {Par{-1, 4.6f}, Par{98.1f, 101}}) resposta(im, t, p.r, p.t, PARTE == 1 ? p.r < 0 ? "PARTE 1: O MOTOR" : "VEJA NA PARTE 2" : PARTE ? p.r < 0 ? "PARTE 2: O FORMATO" : "ESTÁ NA PARTE 1" : "DUAS ESCOLHAS: MOTOR E FORMATO", true, true);
  if (PARTE) placa(im, t, -1, 4.7f, 0, PARTE == 1 ? "QUAL *MOTOR*" : "QUAL *FORMATO*", "ESCOLHER?"); else placa(im, t, -1, 4.7f, 0, "QUAL *AR*", "COMPRAR?"); for (int i = 0; i < 11; i++) placa(im, t, INI[i + 1] + .1f, INI[i + 2] - .15f, i < 10 && PARTE == 2 ? i - 4 : i < 9 ? i + 1 : 0, PG[i]); if (PARTE) placa(im, t, 97.4f, 101, 0, PARTE == 1 ? "FALTA O" : "E O", PARTE == 1 ? "*FORMATO*" : "*MOTOR*?"); else placa(im, t, 97.4f, 101, 0, "QUAL *AR*", "COMPRAR?");

  // ---------- painel ----------
  string rit = e >= 6 && e < 11 ? "FORMATO" : e >= 2 && e < 5 ? "MOTOR" : e == 1 ? "POR DENTRO" : e == 5 ? "12.000 BTU" : e == 11 ? "RESUMO" : "AR LIGADO", nome = "SALA", val = "24°C"; int cs = 4; float mv = .5f; C mc = cor(M_AZUL); bool vivo = false;
  if (e >= 2 && e <= 4) { float m = le(SIM[e - 2].m, t - INI[e]); nome = "GIRO"; val = num(m < .03f ? 0 : m * 100, 0) + "%"; mv = m; mc = cor(e == 2 ? M_LARANJA : e == 3 ? M_AZUL : M_ROXO); }
  if (e == 5) { nome = "KWH/MÊS"; float a = ease(46.6f, 47.6f, t); val = num(mix(65.5f * ease(44.6f, 46, t), 41.7f, a), 0); cs = 3; mv = mix(ease(44.6f, 46, t), 41.7f / 65.5f, a); mc = a < .5f ? cor(M_LARANJA) : cor(M_AZUL); }
  if (e >= 6 && e < 11) { nome = "TIPO"; val = num(e - 5, 0) + "/5"; cs = 3; mv = (e - 5) / 5.f; mc = cor(M_OURO); }
  if (e == 11) { nome = "TIPOS"; int n = 0; for (int i = L0; i < L1; i++) n += t >= quando(i); val = num(n, 0); cs = 1; mv = n / float(L1 - L0); mc = cor(M_OURO); }
  painel(im, rit, vivo, nome, val, barras(im, mv, mc), cs); emite(im, out);
}

// ---------- áudio: 144 BPM; música no tempo real, efeitos no tempo do roteiro ----------
void audio(const char *path) {
  Audio a; const float B = 60.f / 144; uint32_t seed = 11; auto wn = [&] { seed = seed * 1664525u + 1013904223u; return int32_t(seed) / 2147483648.f; };
  const int CH[2][4][4] = {{{50, 54, 57, 61}, {47, 50, 54, 57}, {43, 47, 50, 54}, {45, 49, 52, 55}}, {{47, 50, 54, 57}, {43, 47, 50, 54}, {52, 55, 59, 62}, {45, 49, 52, 55}}}; // D Bm G A | Bm G Em A
  for (int b = 0; b < int(DUR / B + .5f); b++) {
    float t = b * B; int e = etapa(roteiro(min<float>(t + .05f, DUR))); const int *c = CH[e == 2 || e == 7][b / 4 % 4]; bool cheio = e == 0 || e >= 11 || e == 3 || e == 8, bat = e != 1;
    if (bat) a.add(t, .2f, .32f, 0, [&](float x) { return sinf(2 * PI * (47 * x + 6 * (1 - expf(-x * 30)))) * expf(-x * 15); });
    if (bat && b % 2) a.add(t, .13f, .09f, .05f, [&](float x) { return (wn() * .8f + sinf(1300 * x) * .35f) * expf(-x * 28); });
    for (int h = 0; h < 2; h++) { float f = hz(c[0] - 12 + (h && b % 2 ? 12 : 0)); a.add(t + h * B / 2, B * .42f, .22f, 0, [&](float x) { return (tri(f * x) + .2f * sq(f * x, .3f)) * expf(-x * 4); }); if (bat && e >= 2) a.add(t + (h + .5f) * B / 2, .03f, .045f, h ? .3f : -.3f, [&](float x) { return wn() * expf(-x * 120); }); }
    for (int s = 0; s < 4; s++) { if ((b * 4 + s) % 8 == 5 || (!cheio && s == 3)) continue; float f = hz(c[(s * 3 + b) % 4] + 12 + 12 * (s == 2 && cheio)); a.add(t + s * B / 4, .17f, .048f, s % 2 ? .4f : -.4f, [&](float x) { return sq(f * x, .25f) * expf(-x * 15); }); }
    if (b % 4 == 0) for (int k = 0; k < 4; k++) { float f = hz(c[k] + 12); a.add(t, B * 4, .022f, k * .25f - .37f, [&](float x) { return (tri(f * x) + tri(f * 1.005f * x)) * min(1.f, x * 6); }); }
    if (cheio) { const int M[16] = {78, 81, 86, 85, 81, 0, 78, 76, 74, 79, 83, 81, 76, 0, 73, 76}; int m = M[b % 16]; if (m) { float f = hz(m); a.add(t, B * .9f, .055f, .15f, [&](float x) { return (tri(f * x + .01f * sinf(x * 34)) + .2f * sq(f * x, .25f)) * expf(-x * 5); }); } }
  }
  auto whoosh = [&](float t, float d, float g) { float lp = 0; a.add(t, d, g, 0, [&](float x) { float u = x / d; lp += (.03f + .4f * sinf(u * PI)) * (wn() - lp); return lp * sinf(u * PI) * 1.6f; }); };
  auto baque = [&](float t, float g) { a.add(t, .4f, g, 0, [&](float x) { return sinf(2 * PI * (50 * x + 5 * (1 - expf(-x * 25)))) * expf(-x * 10) + wn() * .4f * expf(-x * 60); }); };
  auto sino = [&](float t, float f, float g, float q = 6, float pan = .15f) { a.add(t, .7f, g, pan, [&](float x) { return (sinf(2 * PI * f * x) + .4f * sinf(2 * PI * f * 2.76f * x) * expf(-x * 9)) * expf(-x * q); }); };
  for (int i = 1; i < NE; i++) { if (fora(INI[i])) continue; float x = real(INI[i]); whoosh(x - TR, TR * 2, .42f); baque(x + .22f, .4f); sino(x + .3f, hz(86), .08f, 5); }
  for (auto &q : RS) { if (fora(q.a)) continue; bool bom = !strncmp(q.s, "BOM", 3); for (int i = 0; i < 2 + bom; i++) sino(real(q.a) + i * .08f, bom ? hz(81 + i * 4 + (i == 2)) : 1500 + 400 * i, bom ? .08f : .04f, bom ? 9 : 30); }
  for (int k = 0; k < 3; k++) { if (fora(INI[k + 2])) continue; const Sim &s = SIM[k]; float r0 = real(INI[k + 2]) + .3f, r1 = real(INI[k + 3]) - .3f, p = 0, g = k == 2 ? .035f : .07f; a.add(r0, r1 - r0, g, 0, [&](float x) { float m = le(s.m, roteiro(r0 + x) - INI[k + 2]); p += (48 + 62 * m) / SR; return (tri(p) + .35f * sq(p * 2, .3f)) * m * min(1.f, x * 4) * min(1.f, (r1 - r0 - x) * 4); });
    if (k == 0) for (size_t i = 60; i + 1 < s.m.size(); i++) { if ((s.m[i] < .5f) != (s.m[i + 1] < .5f) && i * DS < 9.6f) baque(real(INI[2] + i * DS), s.m[i] < .5f ? .8f : .45f); } } // tranco de liga e desliga
  if (!fora(44.7f)) { for (int i = 0; i < 12; i++) sino(real(44.7f + i * .12f), hz(62 + i * 2), .05f, 16); baque(real(48.4f), .6f); } for (int i = L0; i < L1; i++) sino(real(quando(i)), hz(CH[0][i % 4][i % 3] + 24), .09f, 7);
  for (int k : {1, 6, 7, 8, 9, 10}) { if (fora(INI[k])) continue; float r0 = real(INI[k]), d = real(INI[k + 1]) - r0, lp = 0, hp = 0; a.add(r0, d, k == 8 ? .05f : .1f, 0, [&](float x) { lp += .12f * (wn() - lp); hp += .01f * (lp - hp); return (lp - hp) * sinf(cl(x / d) * PI); }); } // sopro de ar
  a.save(path);
}
