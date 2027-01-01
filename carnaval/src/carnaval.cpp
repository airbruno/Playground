// "Por que o Carnaval muda de data?": Short de 48 s no estilo de style-hd.md. Motor 3D em ../ar-condicionado/src/comum.
// Tempos = narração (voz/carnaval.mp3) + 0,3 s. O último trecho repete o primeiro lugar com tempo t - DUR: loop.
#ifndef DURACAO
#define DURACAO 48
#endif
#define QPS 60
#include "../../ar-condicionado/src/comum/hd.hpp"
using std::string;
float ease(float a, float b, float t) { return ss(a, b, t); }
constexpr float VAO = 8, TR = .5f;

// ---------- o cálculo ----------
struct Data { int d, m; }; bool bissexto(int y) { return (y % 4 == 0 && y % 100) || y % 400 == 0; }
int dia_ano(Data a, int y) { const int A[] = {0, 31, 59, 90, 120}; return A[a.m - 1] + a.d + (a.m > 2 && bissexto(y)); }
Data de_dia(int n, int y) { int f = 28 + bissexto(y); return n <= 31 ? Data{n, 1} : n <= 31 + f ? Data{n - 31, 2} : n <= 62 + f ? Data{n - 31 - f, 3} : Data{n - 62 - f, 4}; }
Data pascoa(int y) { int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451, n = h + l - 7 * m + 114; return {n % 31 + 1, n / 31}; }
Data carnaval(int y) { return de_dia(dia_ano(pascoa(y), y) - 47, y); }
string dm(Data a) { return std::to_string(a.d) + "/" + std::to_string(a.m); }

// ---------- trechos ----------
enum { FOLHA, CADEIA, GRADE, REGUA, LUAS };
struct Seg { float ini; int lug, tipo; float x, y, g0, g1, alt, esc, cy; };
const vector<Seg> SG = {{0, 0, FOLHA, 0, 1.5f, .35f, .1f, .16f, 58, 265}, {3.6f, 1, CADEIA, 0, 1.35f, -.25f, .25f, .2f, 55, 262}, {8.0f, 2, GRADE, -.55f, 1.25f, .22f, .05f, .12f, 84, 255}, {12.4f, 2, GRADE, -.45f, 1.25f, .05f, -.15f, .12f, 88, 255}, {19.0f, 2, GRADE, -.6f, 1.2f, -.15f, .1f, .12f, 88, 255}, {23.1f, 2, GRADE, 0, 2.15f, .1f, -.1f, .1f, 52, 262}, {29.6f, 2, GRADE, 0, 2.75f, -.1f, .15f, .1f, 76, 255}, {33.0f, 3, REGUA, 0, 1.2f, -.15f, .15f, .22f, 52, 262}, {37.3f, 4, LUAS, 0, 1.45f, -.25f, .2f, .16f, 56, 262}, {42.5f, 5, FOLHA, 0, 1.5f, .6f, .35f, .16f, 58, 265}};
const int NS = SG.size(); float px(int l) { return l * VAO; } float fim(int e) { return e + 1 < NS ? SG[e + 1].ini : DUR; }
int etapa(float t) { int e = 0; while (e < NS - 1 && t >= SG[e + 1].ini) e++; return e; }
float tempo(int lug, float t) { return lug == SG.back().lug ? t - DUR : t; }

// ---------- folhinha do gancho: 2028 (fim) -> 2024, 25, 26, 27 ----------
const float VIRA[] = {.45f, 1.0f, 1.55f, 2.1f}; int ano_folha(float t) { int k = -1; for (float v : VIRA) k += t >= v; return k < 0 ? 2028 : 2024 + k; }
float pulo(float t) { float p = 0; for (float v : VIRA) if (t >= v && t < v + .3f) p = sinf((t - v) / .3f * PI); return p; }

// ---------- grade: semanas de 31/1 a 3/4 de 2027, domingo na primeira coluna; indice 0 = 31/1 ----------
constexpr float GX = .5f, GY = .37f, Y0 = 3.5f; const int I21 = 49, ILUA = 50, IPAS = 56, ICAR = 9;
const float T21 = 9.2f, TLUA = 17.5f, TPAS = 21.1f, TC0 = 24.1f, TC1 = 25.9f, TDOM = 27.5f, TUM = 28.5f;
int contados(float t) { return t < TC0 ? 0 : t >= TUM ? 47 : int(46 * cl((t - TC0) / (TC1 - TC0))); }
P lugar(int i) { return {(i % 7 - 3) * GX, Y0 - (i / 7) * GY, .08f}; }
int tinta(int i, float t) { int b = IPAS - i, n = contados(t); if (i == ICAR && n >= 47) return M_LARANJA; if (i == IPAS && t >= TPAS) return M_OURO; if (b > 0 && b <= min(n, 46)) return t >= TDOM && i % 7 == 0 ? M_AZUL : M_ROXO; if (i == ILUA && t >= TLUA) return M_NERVO; if (i == I21 && t >= T21) return M_VERDE; return i == 0 || i > 59 ? M_ACO : i <= 28 ? M_BRANCO : M_RESINA; }
float salto(int i, float t) { float q = i == I21 ? T21 : i == ILUA ? TLUA : i == IPAS ? TPAS : i == ICAR ? TUM : 99; float a = t > q ? .09f + .07f * expf(-(t - q) * 4) * cosf((t - q) * 14) : 0; int b = IPAS - i; if (b > 0 && b < 47) { float u = t - (TC0 + (TC1 - TC0) * b / 46); if (u > 0) a = max(a, .05f + .08f * expf(-u * 9)); } return a; }

// ---------- peças ----------
Hit mascara(P p) { // carnaval: máscara com penas; cerca de 1,6 de largura
  float b = caixa(p, {0, .25f, 0}, {1.05f, .85f, .3f}); if (b > .3f) return {b, M_ROXO}; P s{fabsf(p.x), p.y, p.z + .25f * p.x * p.x}; float e = elipse({s.x, s.y, 0}, {.36f, 0, 0}, {.42f, .27f, 1}); e = smin(e, hypotf(s.x, s.y + .02f) - .14f, .12f); float o = elipse({s.x, s.y, 0}, {.37f, .01f, 0}, {.19f, .1f, 1});
  float d = max(max(e, -o), fabsf(s.z) - .06f) * .7f, aro = max(max(fabsf(o) - .035f, -o), fabsf(s.z) - .09f) * .7f; Hit h{d, M_ROXO}; h = h | Hit{aro, M_OURO}; h = h | Hit{esfera(s, {0, .16f, .05f}, .09f), M_SANGUE};
  for (int i = 0; i < 4; i++) { float a = i * .36f; P q = rz(s - P{.02f + i * .14f, .2f, -.05f}, a); h = h | Hit{elipse(q, {0, .42f - i * .03f, 0}, {.11f, .36f - i * .03f, .05f}) * .8f, i % 3 == 0 ? M_VERDE : i % 3 == 1 ? M_LARANJA : M_AZUL}; } return h; }
Hit ovo(P p, float r) { return {elipse(p, {0, 0, 0}, {r * .78f, r * (p.y > 0 ? 1.1f : .9f), r * .78f}), M_ESMALTE}; }
Hit folha(P p, float t) { float k = pulo(t); P q = rx(p - P{0, 1.3f, 0}, .1f); Hit h{caixa(q, {0, 0, 0}, {1.0f, 1.0f, .12f}, .05f), M_BRANCO}; h = h | Hit{caixa(q, {0, .78f, .04f}, {1.02f, .26f, .14f}, .05f), M_SANGUE}; for (float x : {-.6f, .6f}) h = h | Hit{cilindro(q, {x, .9f, .08f}, {x, 1.15f, .08f}, .05f), M_ACO};
  if (k > 0) { P f = rx(q - P{0, .5f, .16f}, -2.6f * k); h = h | Hit{caixa(f, {0, -.72f, .02f}, {.9f, .7f, .015f}), M_BRANCO}; } P m = (p - P{0, 2.72f + .08f * k, .05f}) * (1 / .85f); Hit a = mascara(m); a.d *= .85f; return h | a | Hit{caixa(p, {0, .12f, -.1f}, {1.1f, .12f, .4f}, .05f), M_OURO}; }
Hit pedestal(P p, int cor) { return Hit{cilindro(p, {0, 0, 0}, {0, .35f, 0}, .5f, .04f), cor}; }
Hit cadeia(P p, float t, float r) { Hit h = pedestal(p - P{-1.4f, 0, 0}, M_LARANJA) | pedestal(p - P{0, 0, 0}, M_OURO) | pedestal(p - P{1.4f, 0, 0}, M_AZUL); auto sobe = [&](float a) { return 4.5f * (1 - queda((t - a) / .6f)) * (t < a + .6f); };
  P m = (ry(p - P{-1.4f, 1.0f, .05f}, .3f * sinf(r)) ) * (1 / .62f); Hit a = mascara(m); a.d *= .62f; h = h | a; h = h | ovo(p - P{0, .87f + sobe(4.4f), 0}, .5f); return h | Hit{esfera(p, {1.4f, 1.5f + .05f * sinf(r * 2) + sobe(5.9f), 0}, .45f), M_NERVO}; }
Hit grade(P p, float t) { Hit h{caixa(p, {0, 2.12f, -.08f}, {1.86f, 1.88f, .08f}, .05f), M_ESCURO}; h = h | Hit{caixa(p, {0, .12f, 0}, {2.0f, .12f, .4f}, .04f), M_OURO}; int c = cl(roundf(p.x / GX) + 3, 0, 6), l = cl(roundf((Y0 - p.y) / GY), 0, 8), i = l * 7 + c; float z = salto(i, t); P q = lugar(i); h = h | Hit{caixa(p, {q.x, q.y, .03f + z / 2}, {.225f, .16f, .04f + z / 2}, .025f) * .75f, tinta(i, t)};
  if (t > 16.2f && t < 30) { float u = ease(16.4f, TLUA, t); P o = lugar(ILUA); h = h | Hit{esfera(p, mix(P{2.0f, 3.4f, 1.0f}, P{o.x + .33f, o.y + .12f, .34f}, u), mix(.34f, .12f, u)), M_NERVO}; } if (t > 20.3f && t < 30) { float u = ease(20.4f, TPAS, t); P o = lugar(IPAS); h = h | ovo(p - mix(P{-2.0f, 3.2f, 1.0f}, P{o.x + .36f, o.y + .06f, .36f}, u), .15f); }
  if (t > 29.9f) { float s = .55f * queda((t - 29.9f) / .6f); if (s > .02f) { P m = (p - P{1.0f, 2.2f, .75f}) * (1 / s); Hit a = mascara(m); a.d *= s; h = h | a; } } return h; }
float rx_(float dia) { return -1.75f + 3.5f * (dia - 31) / 59; } // dia do ano (comum) -> x na régua de 1/2 a 31/3
float anda(float t) { return t < 34.9f ? 40 : t < 36 ? mix(34, 68, ease(35.1f, 36.2f, t)) : mix(34, 68, ease(35.1f, 36.2f, t)); }
Hit regua(P p, float t) { Hit h{caixa(p, {0, .75f, 0}, {1.95f, .2f, .22f}, .04f), M_BRANCO}; h = h | Hit{min(caixa(p, {-1.6f, .28f, 0}, {.1f, .3f, .2f}), caixa(p, {1.6f, .28f, 0}, {.1f, .3f, .2f})), M_ACO}; float w = ease(33.3f, 34.2f, t); h = h | Hit{caixa(p, {(rx_(34) + rx_(68)) / 2, .78f, .02f}, {(rx_(68) - rx_(34)) / 2 * max(w, .01f), .21f, .24f}, .03f), M_LARANJA};
  for (float d : {34.f, 68.f}) { float q = d < 50 ? 34.9f : 36.0f; if (t > q) h = h | Hit{tubo(p, {rx_(d), .9f, .1f}, {rx_(d), .9f + .8f * queda((t - q) / .4f), .1f}, .05f, .05f), M_ACO}; } P m = (p - P{rx_(anda(t)), 2.1f + .05f * sinf(t * 6), .1f}) * (1 / .55f); Hit a = mascara(m); a.d *= .55f; return h | a | Hit{tubo(p, {rx_(anda(t)), 1.9f, .1f}, {rx_(anda(t)), 1.02f, .1f}, .03f, .03f), M_OURO}; }
Hit luas(P p, float t, float r) { Hit h{caixa(p, {-1.0f, 1.45f, -.1f}, {.68f, 1.3f, .07f}, .04f), M_ESCURO}; h = h | Hit{caixa(p, {-1.0f, .12f, 0}, {.6f, .12f, .35f}, .04f), M_OURO}; int i = cl(roundf((p.x + 1.0f) / .4f), -1, 1), j = cl(roundf((p.y - 1.45f) / .5f), -2, 2); h = h | Hit{caixa(p, {-1.0f + i * .4f, 1.45f + j * .5f, 0}, {.17f, .21f, .05f}, .03f) * .8f, M_RESINA} ; h = h | Hit{esfera(p, {-1.0f, 1.45f, .15f}, .17f), M_NERVO};
  float d = .16f * sinf((t - 40.2f) * 2.2f) * ease(40, 40.6f, t) * (1 - ease(42, 42.6f, t)); return h | Hit{esfera(p, {1.05f + d, 1.6f + .5f * d, 0}, .62f), M_NERVO}; }
Hit estacao(int tipo, P p, float t, float r) { float lim = caixa(p, {0, 2.0f, 0}, {2.9f, 2.7f, 2.0f}); if (lim > 1) return {lim, M_ESCURO}; Hit h{caixa(p, {0, -.16f, 0}, {2.15f, .16f, 1.15f}, .08f), M_ESCURO}; switch (tipo) { case FOLHA: return h | folha(p, t); case CADEIA: return h | cadeia(p, t, r); case GRADE: return h | grade(p, t); case REGUA: return h | regua(p, t); default: return h | luas(p, t, r); } }
void textura(int tipo, P p, P n, float t, int &m, float &v) {
  if (m == M_ESCURO && p.y < 0) { if (n.z > .5f && fabsf(p.y + .16f) < .05f && fmodf(p.x + p.y + 20, .3f) >= .15f) m = M_OURO; return; }
  if (m == M_NERVO && tipo != GRADE) { for (int i = 0; i < 9; i++) { P c = norm({rnd(i, 1) * 2 - 1, rnd(i, 2) * 2 - 1, rnd(i, 3) + .2f}); if (dot(n, c) > .9f + .08f * rnd(i, 4)) { v -= .2f; break; } } }
  if (m == M_ESMALTE) { float y = n.y * 3.2f; int b = floorf(y + 8); if (b % 2) m = b % 4 == 1 ? M_LARANJA : M_AZUL; else if (fabsf(sinf(atan2f(n.x, n.z) * 5)) > .8f && fabsf(y + 8 - b - .5f) < .25f) m = M_ROXO; }
  if (tipo == REGUA && n.z > .6f && (m == M_BRANCO || m == M_LARANJA) && p.y < 1) { float d = (p.x + 1.75f) / 3.5f * 59, f = d - floorf(d); int k = floorf(d); if (k >= 0 && k <= 59 && f < .35f && p.y > (k == 28 ? .5f : k % 7 == 0 ? .78f : .86f)) v -= .4f; }
}
Hit linha(P p) { Hit h{tubo(p, {-60, -.5f, 1.72f}, {160, -.5f, 1.72f}, .09f, .09f), M_AZUL}; h = h | Hit{tubo(p, {-60, -.74f, 1.72f}, {160, -.74f, 1.72f}, .09f, .09f), M_LARANJA}; return h | Hit{caixa({p.x - roundf(p.x / 2) * 2, p.y, p.z}, {0, -.62f, 1.68f}, {.07f, .26f, .12f}, .02f), M_ACO}; }

struct Vista { P alvo; float giro, alt, esc, cy; };
Vista vista(float t) {
  auto um = [&](int e) { const Seg &s = SG[e]; float u = cl((t - s.ini) / (fim(e) - s.ini)); return Vista{{px(s.lug) + s.x, s.y, 0}, mix(s.g0, s.g1, u), s.alt, s.esc * (1 + .05f * sinf(u * PI)), s.cy}; };
  auto mis = [&](Vista p, Vista q, float k, bool longe) { return Vista{mix(p.alvo, q.alvo, k), mix(p.giro, q.giro, k), mix(p.alt, q.alt, k), mix(p.esc, q.esc, k) * (1 - (longe ? .22f : 0.f) * sinf(k * PI)), mix(p.cy, q.cy, k)}; };
  int e = etapa(t); if (e < NS - 1 && t > fim(e) - TR) return mis(um(e), um(e + 1), ease(fim(e) - TR, fim(e) + TR, t), SG[e].lug != SG[e + 1].lug); if (e > 0 && t < SG[e].ini + TR) return mis(um(e - 1), um(e), ease(SG[e].ini - TR, SG[e].ini + TR, t), SG[e].lug != SG[e - 1].lug); return um(e); }

// ---------- textos ----------
struct Pl { float a, b; int n; const char *l1, *l2; }; struct R { float a, b; const char *s; bool duas, faixa; };
const Pl PG[] = {{-1, 3.3f, 0, "POR QUE O *CARNAVAL*", "MUDA DE DATA?"}, {3.8f, 7.7f, 0, "QUEM MANDA NELE?", ""}, {8.1f, 12.1f, 1, "POR ONDE COMEÇA?", ""}, {12.6f, 18.7f, 2, "E A LUA CHEIA?", ""}, {19.1f, 22.8f, 3, "E A PÁSCOA?", ""}, {23.2f, 29.3f, 4, "QUANTOS DIAS?", ""}, {29.7f, 32.7f, 0, "QUANDO É?", ""}, {33.1f, 37, 0, "SEMPRE ENTRE", "QUAIS DATAS?"}, {37.4f, 42.2f, 0, "QUAL LUA?", ""}, {42.7f, 50, 0, "E O CARNAVAL", "DE *2028*?"}};
const R RS[] = {{.4f, 3.2f, "A CONTA EM 4 PASSOS", true, true}, {4.7f, 5.5f, "A PÁSCOA", false, false}, {5.6f, 7.6f, "E A PÁSCOA SEGUE A LUA", false, false}, {9.3f, 12, "21 DE MARÇO, EQUINÓCIO", false, false}, {13.8f, 16.2f, "A PRIMEIRA DESDE O DIA 21", false, false}, {17.6f, 18.6f, "22 DE MARÇO DE 2027", false, false}, {19.4f, 21.3f, "DOMINGO DEPOIS DA LUA", false, false}, {21.6f, 22.7f, "28 DE MARÇO", false, false}, {24.2f, 25.9f, "VOLTE 47 DIAS", false, false}, {26.1f, 29.2f, "40 + 6 + 1 = 47", false, false}, {30.5f, 32.6f, "TERÇA, 9 DE FEVEREIRO", false, false}, {34.9f, 36.9f, "DE 3 DE FEV. A 9 DE MARÇO", true, false}, {38.1f, 40, "A DA TABELA DA IGREJA", false, false}, {40.1f, 42.1f, "PODE DIFERIR DA LUA REAL", false, false}, {44.2f, 50, "29 DE FEVEREIRO", true, true}};

void frame(int f, vector<C> &out) {
  float t = f / float(FPS), r = t; Img im(W, H); GB g; fundo(im); Vista q = vista(t); int e = etapa(t), e2 = -1; if (e < NS - 1 && t > fim(e) - TR - .1f) e2 = e + 1; else if (e > 0 && t < SG[e].ini + TR + .1f) e2 = e - 1; if (e2 >= 0 && SG[e2].lug == SG[e].lug) e2 = -1;
  Cam3 c = Cam3::orbita(q.alvo, q.giro, q.alt, q.esc, 11, W / 2, q.cy); auto loc = [&](P p, int s) { return p - P{px(SG[s].lug), 0, 0}; }; auto ts = [&](int s) { return tempo(SG[s].lug, t); };
  render(im, g, c, [&](P p) -> Hit { Hit h = linha(p) | estacao(SG[e].tipo, loc(p, e), ts(e), r); if (e2 >= 0) h = h | estacao(SG[e2].tipo, loc(p, e2), ts(e2), r); return h; },
    [&](P p, P n, int &m, float &v) { if (p.z > 1.5f && p.y < -.3f) { if ((m == M_AZUL && fmodf(p.x - r * 1.2f + 400, .8f) < .22f) || (m == M_LARANJA && fmodf(p.x + r * 1.2f + 400, .8f) < .22f)) v += .25f; return; } int s = e2 >= 0 && fabsf(p.x - px(SG[e2].lug)) < fabsf(p.x - px(SG[e].lug)) ? e2 : e; textura(SG[s].tipo, loc(p, s), n, ts(s), m, v); }, 40); contorno(im, g, .16f);
  auto cor = [](int m) { return MATS[m].c[3]; }; const int FESTA[] = {M_LARANJA, M_AZUL, M_ROXO, M_NERVO, M_SANGUE, M_VERDE};

  // ---------- textos presos às peças, confete e fluxos ----------
  for (int s : {e, e2}) { if (s < 0) continue; float tl = ts(s), X = px(SG[s].lug); auto T = [&](P p) { return c.tela(p + P{X, 0, 0}); };
    auto confete = [&](float a) { for (int i = 0; i < 150; i++) { if (rnd(i, 40) > a) continue; float u = r * (.16f + .12f * rnd(i, 41)) * 1.f + rnd(i, 42); u -= floorf(u); ponto(im, g, c, {X + (rnd(i, 43) * 2 - 1) * 2.6f + .15f * sinf(r * 3 + i), 4.4f - 4.6f * u, (rnd(i, 44) * 2 - 1) * 1.3f}, 2 + (i % 3 == 0), MATS[FESTA[i % 6]].c[3 + (int(r * 6 + i) % 2)], .05f); } };
    if (SG[s].tipo == FOLHA) { confete(1); int y = ano_folha(tl); Data d = carnaval(y); string n = std::to_string(d.d); auto P1 = [&](float x, float yy) { P k = rx({x, yy, .2f}, -.1f); return T(k + P{0, 1.3f, 0}); }; V m = P1(0, .78f); string ms = d.m == 2 ? "FEV" : "MAR"; if (e2 < 0 || fabsf(m.x - W / 2) < 200) { escreve(im, GRANDE, 17, m.x - largura(GRANDE, ms) / 2, m.y + 6, ms, CREME);
        // número grande: a letra da placa ampliada 3x
        Img z(W, H); for (auto &k : z.c) k = {1, 2, 3}; int w = largura(GRANDE, n); escreve(z, GRANDE, 17, 2, 20, n, TINTA); V o = P1(0, -.18f); if (pulo(tl) <= 0) for (int j = 0; j < 24 * 4; j++) for (int i = 0; i < (w + 4) * 4; i++) { C k = z.c[(j / 4) * W + i / 4]; if (k.r == 1 && k.g == 2) continue; im.set(lroundf(o.x) - w * 2 - 8 + i, lroundf(o.y) - 55 + j, k); }
        V a = P1(0, -.84f); string ys = std::to_string(y); if (pulo(tl) <= 0) escreve(im, MEDIA, 14, a.x - largura(MEDIA, ys) / 2, a.y + 4, ys, hex(0xb8301f)); } }
    if (SG[s].tipo == CADEIA) for (int k = 0; k < 2; k++) for (int i = 0; i < 14; i++) { if (tl < (k ? 4.9f : 6.4f)) continue; float u = r * .7f + i / 14.f; u -= floorf(u); P a = k ? P{0, 1.35f, .2f} : P{1.4f, 1.9f, .2f}, b = k ? P{-1.4f, 1.3f, .2f} : P{0, 1.4f, .2f}; P p = mix(a, b, u) + P{0, .6f * sinf(u * PI), 0}; ponto(im, g, c, p + P{X, 0, 0}, 3, mixc(k ? cor(M_OURO) : cor(M_NERVO), k ? cor(M_LARANJA) : cor(M_OURO), u), .1f); }
    if (SG[s].tipo == GRADE) { const char *DS[7] = {"D", "S", "T", "Q", "Q", "S", "S"}; for (int i = 0; i < 7; i++) { V p = T({(i - 3) * GX, Y0 + .3f, .03f}); escreve(im, FORTE, 10, p.x - largura(FORTE, DS[i]) / 2, p.y + 3, DS[i], i ? CREME : cor(M_AZUL)); }
      for (int i = 0; i < 63; i++) { int d = i == 0 ? 31 : i <= 28 ? i : i <= 59 ? i - 28 : i - 59; string n = std::to_string(d); if (q.esc > 70 && (i == 1 || i == 29 || (i == I21 && tl >= T21) || (i == ILUA && tl >= TLUA) || (i == IPAS && tl >= TPAS) || (i == ICAR && tl >= TUM))) n += i <= 28 ? "/2" : "/3"; P w = lugar(i) + P{0, 0, salto(i, tl)}; V p = T(w); int k = lroundf(p.y) * W + lroundf(p.x); if (p.x < -20 || p.x > W + 20 || p.y < 0 || p.y >= H || (p.x >= 0 && p.x < W && g.t[k] < c.prof(w + P{X, 0, 0}) - .2f)) continue; C tc = tinta(i, tl) == M_ROXO || tinta(i, tl) == M_ACO ? hex(0x241a40) : TINTA; if (q.esc > 70) escreve(im, MEDIA, 14, p.x - largura(MEDIA, n) / 2, p.y + 5, n, tc); else escreve(im, FORTE, 10, p.x - largura(FORTE, n) / 2, p.y + 4, n, tc); }
      if (q.esc < 62) for (auto [i, n] : {std::pair<int, const char *>{1, "FEV"}, {29, "MAR"}}) { V p = T({-2.0f, lugar(i).y - (i == 29 ? 0 : 0), .08f}); escreve(im, FORTE, 10, p.x - largura(FORTE, n) + 2, p.y + 4, n, CREME); } if (tl > 30) confete(ease(30, 30.8f, tl)); }
    if (SG[s].tipo == REGUA) { for (auto [d, n] : {std::pair<float, const char *>{45, "FEVEREIRO"}, {75, "MARÇO"}}) { V p = T({rx_(d), .74f, .26f}); escreve(im, MINI, 10, p.x - largura(MINI, n) / 2, p.y + 5, n, TINTA); }
      int pilha[80] = {}; for (int y = 2000; y < 2100; y++) { Data d = carnaval(y); int k = d.m == 2 && d.d == 29 ? 59 : dia_ano(d, 2027), h = pilha[k]++; if (tl > 33.5f + (y - 2000) * .014f) ponto(im, g, c, P{X + rx_(k), 1.03f + h * .1f, .1f}, 4, (h + k) % 2 ? cor(M_LARANJA) : cor(M_NERVO), .4f); }
      if (in(tl, 33.8f, 37)) { const char *l = "1 PONTO = 1 CARNAVAL, DE 2000 A 2099"; escreve(im, MINI, 10, (W - largura(MINI, l)) / 2, 430, l, CREME); } }
  }
  for (int i = 1; i < NS; i++) pulso(im, t, SG[i].ini + .35f, c.tela({px(SG[i].lug) + SG[i].x, SG[i].y, 0}), SG[i].lug == SG[i - 1].lug ? 60 : 120);

  if (SG[e].tipo == GRADE && q.esc > 54) { float a = cl((q.esc - 54) / 14); for (int y = 0; y < 150; y++) for (int x = 0; x < W; x++) im.c[y * W + x] = mixc(im.c[y * W + x], FUNDO, a * .93f * (y < 132 ? 1 : cl(floorf((150 - y) / 18.f * 5 + ((x + y) & 1 ? .3f : -.3f)) / 5))); }
  // ---------- etiquetas, respostas e placas ----------
  auto et = [&](float a, float b, const char *s, int lug, P p, int x, int y, int m) { etiqueta(im, t, a, b, s, c.tela(p + P{px(lug), 0, 0}), x, y, cor(m)); }; auto na = [&](int i) { return lugar(i) + P{-.15f, -.1f, .15f}; };
  et(4.2f, 7.6f, "CARNAVAL", 1, {-1.4f, .2f, .5f}, 20, 360, M_LARANJA); et(4.9f, 7.6f, "PÁSCOA", 1, {0, .2f, .5f}, 104, 384, M_OURO); et(6.4f, 7.6f, "LUA", 1, {1.4f, .2f, .5f}, 200, 360, M_AZUL);
  et(9.5f, 12.1f, "COMEÇO", 2, na(I21), 30, 384, M_VERDE); et(17.8f, 18.8f, "LUA CHEIA", 2, na(ILUA), 120, 384, M_NERVO); et(21.5f, 22.9f, "PÁSCOA", 2, na(IPAS), 30, 384, M_OURO);
  et(26.2f, 29.3f, "40 QUARESMA", 2, lugar(37) + P{0, -.1f, .1f}, 20, 372, M_ROXO); et(27.6f, 29.3f, "6 DOMINGOS", 2, lugar(42) + P{0, -.1f, .1f}, 26, 396, M_AZUL); et(28.6f, 29.3f, "+1", 2, lugar(ICAR) + P{0, .1f, .15f}, 112, 137, M_LARANJA);
  et(30.3f, 32.8f, "CARNAVAL", 2, na(ICAR), 36, 384, M_LARANJA); et(35.0f, 37, "3 FEV", 3, {rx_(34), .6f, .26f}, 30, 352, M_LARANJA); et(36.1f, 37, "9 MAR", 3, {rx_(68), .6f, .26f}, 160, 352, M_LARANJA);
  et(38.4f, 42.2f, "TABELA", 4, {-1.0f, .6f, .05f}, 36, 368, M_RESINA); et(40.9f, 42.2f, "CÉU", 4, {1.05f, 1.1f, .4f}, 190, 368, M_NERVO);
  for (auto &a : RS) resposta(im, t, a.a, a.b, a.s, a.duas, a.faixa); for (auto &p : PG) placa(im, t, p.a, p.b, p.n, p.l1, p.l2);

  // ---------- painel ----------
  string rit = "2027", nome = "DATA", val; int cs = 4; float mv = .5f; C mc = cor(M_LARANJA);
  if (SG[e].tipo == FOLHA) { int y = ano_folha(ts(e)); rit = std::to_string(y); val = dm(carnaval(y)); mv = (dia_ano(carnaval(y), y) - 34) / 34.f; } else if (e == 1) { nome = "ELOS"; cs = 1; int n = 1 + (t > 4.9f) + (t > 6.4f); val = std::to_string(n); mv = n / 3.f; rit = "A REGRA"; }
  else if (e <= 4) { int p = t >= TPAS ? 3 : t >= TLUA ? 2 : t >= T21 ? 1 : 0; val = p == 3 ? dm(pascoa(2027)) : p == 2 ? "22/3" : p ? "21/3" : "--"; mv = p / 4.f; mc = cor(p == 3 ? M_OURO : p == 2 ? M_NERVO : M_VERDE); } else if (e == 5) { int n = contados(t); nome = "DIAS"; cs = 3; val = "-" + std::to_string(n); mv = n / 47.f; mc = cor(M_ROXO); } else if (e == 6) { val = dm(carnaval(2027)); mv = 1; }
  else if (e == 7) { rit = "TODO ANO"; int d = lroundf(anda(t)); val = dm(de_dia(d, 2027)); mv = (d - 34) / 34.f; } else { rit = "DETALHE"; nome = "LUAS"; cs = 1; val = "2"; mc = cor(M_NERVO); mv = .8f; }
  painel(im, rit, false, nome, val, barras(im, mv, mc), cs); emite(im, out);
}

// ---------- áudio: batucada a 100 BPM, 80 tempos ----------
void audio(const char *path) {
  Audio a; const float B = .6f; uint32_t seed = 5; auto wn = [&] { seed = seed * 1664525u + 1013904223u; return int32_t(seed) / 2147483648.f; };
  const int CH[4][4] = {{50, 54, 57, 61}, {47, 50, 54, 57}, {52, 55, 59, 62}, {45, 49, 52, 55}}; const char *TAM = "x.x.xx.x.x.xx.x.", *CAV = "..x.x..x.x..x.x."; // D B- E- A
  for (int b = 0; b < int(DUR / B + .5f); b++) { float t = b * B; const int *c = CH[b / 4 % 4]; bool cheio = t < 3.4f || t > 23 ;
    a.add(t, .5f, b % 2 ? .5f : .28f, 0, [&](float x) { return sinf(2 * PI * ((b % 2 ? 58 : 74) * x + 3 * (1 - expf(-x * 22)))) * expf(-x * 7); }); // surdo: forte no 2
    for (int s = 0; s < 4; s++) { int k = (b % 4) * 4 + s; float u = t + s * B / 4; a.add(u, .07f, s == 0 || s == 3 ? .05f : .028f, .25f, [&](float x) { return wn() * expf(-x * 55); }); if (TAM[k] == 'x' && cheio) a.add(u, .06f, .1f, -.3f, [&](float x) { return sinf(2 * PI * 690 * x) * expf(-x * 75) + .3f * wn() * expf(-x * 130); });
      if (CAV[k] == 'x') for (int n = 1; n < 4; n++) { float f = hz(c[n] + 12); a.add(u + n * .006f, .16f, .034f, .15f * n - .3f, [&](float x) { return (tri(f * x) + .25f * sq(f * x, .3f)) * expf(-x * 17); }); } }
    for (int h = 0; h < 2; h++) { float f = hz(c[h ? 2 : 0] - 12); a.add(t + (h ? .75f * B : 0), B * .6f, .17f, 0, [&](float x) { return tri(f * x) * expf(-x * 5); }); } }
  auto whoosh = [&](float t, float d, float g) { float lp = 0; a.add(t, d, g, 0, [&](float x) { float u = x / d; lp += (.03f + .4f * sinf(u * PI)) * (wn() - lp); return lp * sinf(u * PI) * 1.6f; }); };
  auto baque = [&](float t, float g) { a.add(t, .4f, g, 0, [&](float x) { return sinf(2 * PI * (50 * x + 5 * (1 - expf(-x * 25)))) * expf(-x * 10) + wn() * .4f * expf(-x * 60); }); };
  auto sino = [&](float t, float f, float g, float q = 6) { a.add(t, .7f, g, .15f, [&](float x) { return (sinf(2 * PI * f * x) + .4f * sinf(2 * PI * f * 2.76f * x) * expf(-x * 9)) * expf(-x * q); }); };
  for (int i = 1; i < NS; i++) { whoosh(SG[i].ini - TR, TR * 2, .4f); if (SG[i].lug != SG[i - 1].lug) baque(SG[i].ini + .22f, .4f); } for (auto &q : RS) for (int i = 0; i < 2; i++) sino(q.a + i * .08f, 1500 + 400 * i, .04f, 30);
  for (float v : VIRA) { whoosh(v, .25f, .5f); baque(v + .28f, .25f); } for (float v : {T21, TLUA, TPAS, TUM}) { sino(v, hz(81), .1f); sino(v + .08f, hz(86), .09f); } for (int i = 1; i <= 46; i += 2) sino(TC0 + (TC1 - TC0) * i / 46, 1700 - i * 16, .05f, 28); for (int i = 0; i < 4; i++) sino(30 + i * .09f, hz(74 + (i == 1 ? 4 : i == 2 ? 7 : i == 3 ? 12 : 0)), .09f, 5);
  { float ph = 0; a.add(29.95f, .5f, .07f, .1f, [&](float x) { ph += (2300 + 300 * sinf(x * 160)) / SR; return sinf(2 * PI * ph) * min(1.f, x * 30) * min(1.f, (.5f - x) * 12); }); } // apito
  a.save(path);
}
