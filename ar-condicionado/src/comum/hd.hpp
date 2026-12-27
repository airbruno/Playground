// Motor 3D com acabamento de pixel art: ray marching de campos de distancia (SDF), faixas de cor,
// xadrez entre faixas, contorno, raio X, placas e painel. Estilo: ../../style-hd.md
#pragma once
#include "pixel.hpp"
#include "letras.hpp"

// ---------- vetores ----------
struct P { float x, y, z; };
inline P operator+(P a, P b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline P operator-(P a, P b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline P operator*(P a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(P a, P b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(P a) { return sqrtf(dot(a, a)); }
inline float len2(float a, float b) { return sqrtf(a * a + b * b); }
inline P norm(P a) { return a * (1 / max(1e-9f, len(a))); }
inline P cross(P a, P b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline P mix(P a, P b, float t) { return a + (b - a) * t; }
inline P rx(P p, float a) { float c = cosf(a), s = sinf(a); return {p.x, p.y * c - p.z * s, p.y * s + p.z * c}; }
inline P ry(P p, float a) { float c = cosf(a), s = sinf(a); return {p.x * c + p.z * s, p.y, p.z * c - p.x * s}; }
inline P rz(P p, float a) { float c = cosf(a), s = sinf(a); return {p.x * c - p.y * s, p.x * s + p.y * c, p.z}; }
inline float noise3(P p, int s = 0) { float k = floorf(p.z), f = p.z - k; return mix(noise(p.x, p.y, s + int(k) * 17), noise(p.x, p.y, s + int(k) * 17 + 17), f * f * (3 - 2 * f)); }
struct K3 { float t; P v; };
inline P key(const vector<K3> &k, float t) {
  if (t <= k[0].t) return k[0].v;
  for (size_t i = 1; i < k.size(); i++) if (t < k[i].t) return mix(k[i - 1].v, k[i].v, ss(k[i - 1].t, k[i].t, t));
  return k.back().v;
}

// ---------- SDF ----------
inline float smin(float a, float b, float k) { float h = max(k - fabsf(a - b), 0.f) / k; return min(a, b) - h * h * k * .25f; }
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
inline float esfera(P p, P c, float r) { return len(p - c) - r; }
inline float elipse(P p, P c, P r) { p = p - c; P a{p.x / r.x, p.y / r.y, p.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z}; float k = len(a); return k * (k - 1) / max(1e-6f, len(b)); }
inline float caixa(P p, P c, P h, float r = 0) { p = p - c; P q{fabsf(p.x) - h.x + r, fabsf(p.y) - h.y + r, fabsf(p.z) - h.z + r}; return len({max(q.x, 0.f), max(q.y, 0.f), max(q.z, 0.f)}) + min(max(q.x, max(q.y, q.z)), 0.f) - r; }
// tubo/cone de a para b com raios ra e rb; tt recebe a posicao 0..1 ao longo do eixo
inline float tubo(P p, P a, P b, float ra, float rb, float *tt = nullptr) { P pa = p - a, ba = b - a; float t = cl(dot(pa, ba) / dot(ba, ba)); if (tt) *tt = t; return len(pa - ba * t) - mix(ra, rb, t); }
inline float cilindro(P p, P a, P b, float r, float arr = 0) { P ba = b - a, pa = p - a; float L = len(ba), h = dot(pa, ba) / L; float d = len(pa - ba * (h / L)) - r + arr, e = fabsf(h - L / 2) - L / 2 + arr; return min(max(d, e), 0.f) + len2(max(d, 0.f), max(e, 0.f)) - arr; }
inline float anel(P p, P c, float R, float r) { p = p - c; return len2(len2(p.x, p.z) - R, p.y) - r; } // eixo y

struct Hit { float d; int m; };
inline Hit operator|(Hit a, Hit b) { return a.d < b.d ? a : b; }

// ---------- materiais: 6 tons, escuro -> claro ----------
struct Mat { C c[6]; float brilho; }; // brilho 0 = fosco, 1 = metal ou esmalte
enum { M_ESMALTE = 1, M_DENTINA, M_POLPA, M_GENGIVA, M_OSSO, M_ACO, M_OURO, M_CARIE, M_RESINA, M_SANGUE, M_PELE, M_AZUL, M_VERDE, M_NERVO, M_ESCURO, M_BRANCO, M_LARANJA, M_ROXO, M_LIVRE };
inline vector<Mat> MATS = {
  {},
  {{hex(0x6f6b9c), hex(0xa7a4c8), hex(0xd3cfe0), hex(0xece6e6), hex(0xfaf6ee), hex(0xffffff)}, 1}, // esmalte
  {{hex(0x7a4426), hex(0xb0702c), hex(0xd9983a), hex(0xf0b94e), hex(0xf9d272), hex(0xffe9a8)}, .2f}, // dentina
  {{hex(0x5e1430), hex(0x942038), hex(0xc93a44), hex(0xe85a50), hex(0xf6826c), hex(0xffb49a)}, .3f}, // polpa
  {{hex(0x742447), hex(0xa83a52), hex(0xd6565c), hex(0xee7a70), hex(0xfa9d8a), hex(0xffc9b4)}, .5f}, // gengiva
  {{hex(0x5d3f56), hex(0x94705f), hex(0xc4a078), hex(0xe2c799), hex(0xf2e0ba), hex(0xfdf4dc)}, .1f}, // osso
  {{hex(0x2c2c48), hex(0x5b5e82), hex(0x7f85a8), hex(0xa9afcc), hex(0xd3d6e4), hex(0xffffff)}, 1}, // aco
  {{hex(0x7b4214), hex(0xb87414), hex(0xe0a01e), hex(0xf4be32), hex(0xfada66), hex(0xfff2b4)}, .7f}, // ouro
  {{hex(0x1a0f16), hex(0x30191a), hex(0x4d281e), hex(0x6e3b22), hex(0x8f5529), hex(0xb37a3c)}, .1f}, // carie
  {{hex(0x4d6f9e), hex(0x7da6cc), hex(0xaed0e4), hex(0xd3e9f0), hex(0xeef9fa), hex(0xffffff)}, 1}, // resina
  {{hex(0x4b0f24), hex(0x861b30), hex(0xbe2b36), hex(0xe2443f), hex(0xf4725c), hex(0xffb090)}, .7f}, // sangue
  {{hex(0x80405a), hex(0xb0655f), hex(0xd78f73), hex(0xeeb08c), hex(0xf9cba8), hex(0xffe5cb)}, .2f}, // pele
  {{hex(0x26346e), hex(0x3f5aa8), hex(0x5f82d6), hex(0x86a8ec), hex(0xb0caf8), hex(0xe2eeff)}, .7f}, // azul
  {{hex(0x123c48), hex(0x1f6462), hex(0x3f8a86), hex(0x62b3a4), hex(0x98d8c0), hex(0xd4f5e2)}, .5f}, // verde-petroleo
  {{hex(0x7a5a18), hex(0xb08a20), hex(0xe0bb34), hex(0xf6dc58), hex(0xfdf08c), hex(0xfffbd0)}, .5f}, // nervo
  {{hex(0x120e1c), hex(0x201c32), hex(0x322e4c), hex(0x484466), hex(0x68658a), hex(0x9c9ab8)}, .6f}, // plastico escuro
  {{hex(0x7e7a9c), hex(0xb4b0c4), hex(0xd8d4dc), hex(0xeeeae8), hex(0xfaf8f4), hex(0xffffff)}, .4f}, // branco
  {{hex(0x6e2a1c), hex(0xa84a1e), hex(0xd87428), hex(0xf0963a), hex(0xfbbc62), hex(0xffe2a4)}, .5f}, // laranja
  {{hex(0x2e1c52), hex(0x4e3486), hex(0x7452b8), hex(0x9a7ada), hex(0xc0a8f0), hex(0xe8dcff)}, .5f}, // roxo
};
inline const C FUNDO = hex(0x12172b), TINTA = hex(0x160f1e), CREME = hex(0xf1ead6), VERM = hex(0xd8432f), DOURADO = hex(0xf0b92c), LUZ = hex(0xfff6cc);
inline C mixc(C a, C b, float t) { t = cl(t); return {uint8_t(mix(a.r, b.r, t)), uint8_t(mix(a.g, b.g, t)), uint8_t(mix(a.b, b.b, t))}; }

// ---------- camera ----------
struct Cam3 {
  P o, f, r, u; float z, cx, cy;
  // olho, alvo, zoom em pixels por unidade a distancia 1; (cx, cy) = onde o alvo cai na tela
  Cam3(P olho, P alvo, float zoom, float cx = W / 2, float cy = 265) : o(olho), z(zoom), cx(cx), cy(cy) { f = norm(alvo - olho); r = norm(cross(f, {0, 1, 0})); u = cross(r, f); }
  // orbita: angulos em radianos em torno do alvo; esc = pixels por unidade no alvo
  static Cam3 orbita(P alvo, float giro, float altura, float esc, float dist = 9, float cx = W / 2, float cy = 265) { P d{sinf(giro) * cosf(altura), sinf(altura), cosf(giro) * cosf(altura)}; return Cam3(alvo + d * dist, alvo, esc * dist, cx, cy); }
  P raio(float x, float y) const { return norm(f + r * ((x - cx) / z) + u * ((cy - y) / z)); }
  V tela(P p) const { P d = p - o; float k = z / max(.01f, dot(d, f)); return {cx + dot(d, r) * k, cy - dot(d, u) * k}; }
  float prof(P p) const { return len(p - o); }
};

// ---------- render ----------
struct GB { vector<float> t; vector<uint8_t> m; vector<P> n; GB() : t(W * H, 1e9f), m(W * H, 0), n(W * H) {} };
inline const P SOL = norm({-.55f, .75f, .6f});
struct Marcha { template <class M> static bool raio(M &map, P o, P d, float &t, float tmax, Hit &h, int passos = 110) {
  for (int i = 0; i < passos; i++) { h = map(o + d * t); if (h.d < .0012f * t * .25f + .0006f) return true; t += h.d * .9f; if (t > tmax) return false; } return h.d < .02f; } };
// map(P) -> Hit. tex(P, P normal, int &material, float &tom): troca o material ou o tom (0..1) no ponto; o corte por camadas e feito ai.
template <class M, class T> void render(Img &im, GB &g, const Cam3 &c, M map, T tex, float tmax = 30, float sombra = 1) {
  constexpr int B = 8; const float cone = B * .75f / c.z;
  for (int by = 0; by < H; by += B) for (int bx = 0; bx < W; bx += B) {
    P d0 = c.raio(bx + B / 2.f, by + B / 2.f); float t0 = .05f; bool vazio = true;
    for (int i = 0; i < 90; i++) { float d = map(c.o + d0 * t0).d; if (d < t0 * cone * 1.25f + .004f) { vazio = false; break; } t0 += (d - t0 * cone) * .85f; if (t0 > tmax) break; }
    if (vazio && t0 > tmax) continue;
    for (int y = by; y < by + B && y < H; y++) for (int x = bx; x < bx + B && x < W; x++) {
      P d = c.raio(x + .5f, y + .5f); float t = max(.05f, t0 * .985f); Hit h; int k = y * W + x;
      if (!Marcha::raio(map, c.o, d, t, min(tmax, g.t[k]), h)) continue;
      P p = c.o + d * t; const float e = max(.002f, .6f * t / c.z); P n{0, 0, 0};
      for (P s : {P{1, -1, -1}, P{-1, -1, 1}, P{-1, 1, -1}, P{1, 1, 1}}) n = n + s * map(p + s * e).d;
      n = norm(n); float lum = dot(n, SOL), sh = 1;
      if (sombra > 0 && lum > 0) { float q = .04f; for (int i = 0; i < 14; i++) { float v = map(p + n * .01f + SOL * q).d; sh = min(sh, 7 * v / q); if (v < .002f || q > 2.5f) break; q += cl(v, .04f, .4f); } sh = mix(1, cl(sh), sombra * .75f); }
      float ao = cl(.35f + map(p + n * .16f).d / .16f * .65f);
      float v = .16f + .6f * max(0.f, lum) * sh + .2f * (n.y * .5f + .5f) * ao + .06f * ao;
      int m = h.m; tex(p, n, m, v); const Mat &q = MATS[m];
      if (q.brilho > .8f) v += .1f * sinf(dot(n, c.u) * 9 + dot(n, c.r) * 5); // faixas de reflexo
      float sp = dot(n, norm(SOL - d)); int i = floorf(cl(v, 0, .97f) * 5 + ((x + y) & 1 ? .16f : -.16f)); i = max(0, min(4, i));
      if (q.brilho > 0 && sh > .5f && sp > 1 - .035f * q.brilho) i = 5;
      im.c[k] = q.c[i]; im.m[k] = m; g.t[k] = t; g.m[k] = m; g.n[k] = n;
    }
  }
}
template <class M> void render(Img &im, GB &g, const Cam3 &c, M map) { render(im, g, c, map, [](P, P, int &, float &) {}); }
// contorno de 1 pixel em silhuetas e trocas de material; chame depois de todos os render()
inline void contorno(Img &im, const GB &g, float salto = .12f) {
  vector<C> o = im.c;
  for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) {
    int k = y * W + x; if (!g.m[k]) continue; bool e = false;
    for (int j : {-1, 1, -W, W}) e |= g.t[k + j] > g.t[k] + salto || (g.m[k + j] != g.m[k] && g.m[k + j] < g.m[k] && g.t[k + j] > g.t[k] - salto);
    if (e) o[k] = mixc(MATS[g.m[k]].c[0], TINTA, .6f);
  }
  im.c = o;
}
// raio X: so a silhueta em linha fina e um veu pontilhado; vis 0..1. Desenhe por cima da peca interna.
template <class M> void raiox(Img &im, const Cam3 &c, M map, float vis = 1, C cor = hex(0xe8e0b8), float veu = .12f, float tmax = 30) {
  if (vis <= 0) return; vector<uint8_t> a(W * H); const int B = 8; const float cone = B * .75f / c.z;
  for (int by = 0; by < H; by += B) for (int bx = 0; bx < W; bx += B) {
    P d0 = c.raio(bx + B / 2.f, by + B / 2.f); float t0 = .05f; bool v = true;
    for (int i = 0; i < 80; i++) { float d = map(c.o + d0 * t0).d; if (d < t0 * cone * 1.25f + .004f) { v = false; break; } t0 += (d - t0 * cone) * .85f; if (t0 > tmax) break; }
    if (v && t0 > tmax) continue;
    for (int y = by; y < min(H, by + B); y++) for (int x = bx; x < min(W, bx + B); x++) { float t = max(.05f, t0 * .985f); Hit h; if (Marcha::raio(map, c.o, c.raio(x + .5f, y + .5f), t, tmax, h, 70)) a[y * W + x] = h.m; }
  }
  for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) { int k = y * W + x; if (!a[k]) continue;
    if (a[k - 1] != a[k] || a[k + 1] != a[k] || a[k - W] != a[k] || a[k + W] != a[k]) im.c[k] = mixc(im.c[k], cor, vis); else if ((x + y) & 1) im.c[k] = mixc(im.c[k], cor, veu * vis); }
}

// ---------- efeitos ----------
inline void fundo(Img &im) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float d = hypotf((x - 135) / 1.1f, y - 270) / 300; im.c[y * W + x] = mixc(hex(0x18203a), hex(0x0e1122), floorf(d * 5 + ((x + y) & 1 ? .2f : -.2f)) / 4); } }
inline void brilho(Img &im, V p, float r, float g, C cor = LUZ) { // luz somada em aneis
  if (g <= 0 || r <= 0) return; for (int y = max(0.f, p.y - r); y < min<float>(H, p.y + r); y++) for (int x = max(0.f, p.x - r); x < min<float>(W, p.x + r); x++) { float d = hypotf(x - p.x, y - p.y) / r; if (d >= 1) continue; float a = floorf((1 - d) * 5 + ((x + y) & 1 ? .3f : -.3f)) / 5; im.set(x, y, mixc(im.c[y * W + x], cor, a * g)); } }
inline void aro(Img &im, V p, float r, C cor, float a = 1, int esp = 1) { for (int i = 0, n = r * 7 + 8; i < n; i++) for (int e = 0; e < esp; e++) { float q = 2 * PI * i / n; int x = lroundf(p.x + cosf(q) * (r + e)), y = lroundf(p.y + sinf(q) * (r + e)); if (x >= 0 && y >= 0 && x < W && y < H) im.set(x, y, mixc(im.c[y * W + x], cor, a)); } }
// chegada de uma etapa: clarao, anel que abre e pontinhos. t = tempo, a = inicio
inline void pulso(Img &im, float t, float a, V p, float R = 120, C cor = LUZ) {
  float u = (t - a) / .7f; if (u < 0 || u >= 1) return; float s = 1 - (1 - u) * (1 - u);
  brilho(im, p, R * .6f * (1 - u * .5f), .9f * (1 - u) * (1 - u), cor); aro(im, p, R * s, cor, 1 - u, 2);
  for (int i = 0; i < 22; i++) { float q = i * 2 * PI / 22 + rnd(i) * .2f, r = R * .85f * s * (.8f + .3f * rnd(i, 3)); if (rnd(i, 9) > u) im.rect(lroundf(p.x + cosf(q) * r), lroundf(p.y + sinf(q) * r), 1 + i % 2, 1 + i % 2, cor); }
}
// ponto quadrado no espaco 3D, com teste de profundidade (folga > 0 deixa ver um pouco atras da superficie)
inline void ponto(Img &im, const GB &g, const Cam3 &c, P p, int tam, C cor, float folga = .05f) {
  V s = c.tela(p); float d = c.prof(p); int x0 = lroundf(s.x) - tam / 2, y0 = lroundf(s.y) - tam / 2;
  for (int y = y0; y < y0 + tam; y++) for (int x = x0; x < x0 + tam; x++) if (x >= 0 && y >= 0 && x < W && y < H && g.t[y * W + x] > d - folga) im.c[y * W + x] = cor;
}

// ---------- letras ----------
template <size_t N> const Letra *acha(const Letra (&f)[N], int c) { for (auto &l : f) if (l.cod == c) return &l; return nullptr; }
template <class F> void cada(const std::string &s, F f) { for (size_t i = 0; i < s.size(); i++) { int c = uint8_t(s[i]); if (c >= 0xC0 && i + 1 < s.size()) c = (c & 31) << 6 | (uint8_t(s[++i]) & 63); f(c); } }
template <size_t N> int largura(const Letra (&f)[N], const std::string &s) { int x = 0; cada(s, [&](int c) { auto l = acha(f, c); x += l ? l->larg + 1 : N ? 4 : 0; }); return x - 1; }
// escreve com a linha de base em y; em '*' alterna para a cor de destaque
template <size_t N> void escreve(Img &im, const Letra (&f)[N], int base, int x, int y, const std::string &s, C cor, C dest = VERM) {
  bool d = false; cada(s, [&](int c) { if (c == '*') { d = !d; return; } auto l = acha(f, c); if (!l) { x += 4; return; }
    for (int j = 0; j < 20; j++) for (int i = 0; i < l->larg; i++) if (l->lin[j] >> i & 1) im.set(x + i, y + j - base, d ? dest : cor); x += l->larg + 1; });
}
inline std::string limpa(std::string s) { s.erase(std::remove(s.begin(), s.end(), '*'), s.end()); return s; }

// ---------- placas ----------
inline void moldura(Img &im, int x, int y, int w, int h, C fundo, bool faixas) {
  im.rect(x + 2, y + 3, w, h, hex(0x0a0b16)); im.rect(x, y, w, h, hex(0x5a3512)); im.rect(x, y, w, h - 1, hex(0xc88f20)); im.rect(x + 1, y, w - 2, 1, hex(0xfbe08a)); im.rect(x + 2, y + 2, w - 4, h - 4, TINTA); im.rect(x + 3, y + 3, w - 6, h - 6, fundo);
  if (faixas) for (int j = y + 3; j < y + h - 3; j++) for (int i = 0; i < 9; i++) for (int s : {x + 3, x + w - 12}) im.set(s + i, j, i == (s == x + 3 ? 8 : 0) ? TINTA : ((i + j) % 6 + 6) % 6 < 3 ? DOURADO : TINTA);
}
inline float queda(float u) { u = cl(u); return 1 - cosf(u * 7) * expf(-u * 5) * (1 - u); } // entra com balanco
// pergunta em [a, b): num 0 = sem medalhao; linha2 opcional; *PALAVRA* sai em vermelho
constexpr int Y_PLACA = 82;
inline void placa(Img &im, float t, float a, float b, int num, const std::string &l1, const std::string &l2 = "") {
  if (!in(t, a, b)) return; int w = max(largura(GRANDE, limpa(l1)), l2.empty() ? 0 : largura(GRANDE, limpa(l2))) + 36, h = l2.empty() ? 27 : 43;
  float k = queda((t - a) / .45f), s = cl((b - t) / .15f); int x = (W - w) / 2, y = Y_PLACA - lroundf((1 - k) * 60 + (1 - s) * 90);
  moldura(im, x, y, w, h, CREME, true); C cor = mixc(VERM, TINTA, (t - a - .15f) / .3f);
  escreve(im, GRANDE, 17, (W - largura(GRANDE, limpa(l1))) / 2, y + 20, l1, cor); if (!l2.empty()) escreve(im, GRANDE, 17, (W - largura(GRANDE, limpa(l2))) / 2, y + 36, l2, cor);
  if (num) { int cx = x + 1, cy = y + 1; for (int j = -10; j <= 10; j++) for (int i = -10; i <= 10; i++) { float d = hypotf(i, j); if (d < 10.3f) im.set(cx + i, cy + j, d > 9.2f ? TINTA : d > 7.4f ? (i + j < 0 ? hex(0xfbe08a) : hex(0xb87a18)) : d > 6.5f ? TINTA : i + j < -3 ? hex(0xf0705a) : VERM); }
    std::string n(1, '0' + num); escreve(im, MEDIA, 14, cx - largura(MEDIA, n) / 2, cy + 4, n, CREME); }
}
// resposta pendurada; duas = a placa de cima tem 2 linhas; faixa = fundo vermelho (fato do titulo)
inline void resposta(Img &im, float t, float a, float b, const std::string &s, bool duas = false, bool faixa = false) {
  if (!in(t, a, b)) return; int w = largura(FORTE, s) + 14, x = (W - w) / 2, y0 = Y_PLACA + (duas ? 43 : 27), y = y0 + 4 - lroundf((1 - queda((t - a) / .4f)) * 14 + (1 - cl((b - t) / .12f)) * 40);
  for (int i : {x + 8, x + w - 10}) im.rect(i, y0 - 1, 2, max(0, y - y0 + 2), hex(0xc88f20));
  moldura(im, x, y, w, 15, faixa ? VERM : CREME, false); escreve(im, FORTE, 10, x + 7, y + 10, s, faixa ? CREME : hex(0xb8301f));
}
// etiqueta de peca: caixa em (tx, ty), linha ate o ponto da tela; cor = cor da peca
inline void etiqueta(Img &im, float t, float a, float b, const std::string &s, V p, int tx, int ty, C cor) {
  if (!in(t, a, b)) return; float g = cl((t - a) / .25f); int w = largura(MEDIA, s) + 12, h = 16; bool acima = p.y < ty; V q{cl(p.x, tx + 4, tx + w - 4), float(acima ? ty : ty + h)};
  if (p.y > ty && p.y < ty + h) q = {float(p.x < tx ? tx : tx + w), float(ty + h / 2)};
  V e{mix(p.x, q.x, g), mix(p.y, q.y, g)}; im.line(p.x + 1, p.y + 1, e.x + 1, e.y + 1, TINTA); im.line(p.x, p.y, e.x, e.y, CREME);
  int ax = lroundf(p.x), ay = lroundf(p.y); im.rect(ax - 3, ay - 3, 7, 7, TINTA); im.rect(ax - 2, ay - 2, 5, 5, CREME); im.rect(ax - 1, ay - 1, 3, 3, TINTA);
  if (g < 1) return; im.rect(tx - 1, ty - 1, w + 2, h + 2, TINTA); im.rect(tx, ty, w, h, CREME); im.rect(tx, ty + h - 1, w, 1, hex(0xb8aa8c)); im.rect(tx, ty, 4, h, cor); im.rect(tx + 4, ty, 1, h, TINTA);
  escreve(im, MEDIA, 14, tx + 8, ty + 12, s, t - a < .45f ? VERM : TINTA);
}
// painel fixo; chame por ultimo, depois das placas. ritmo (ate ~11 letras): plaqueta da esquerda (vivo = letra vermelha); nome + valor: visor da direita
// medidor(x, y, w, h) desenha o centro
constexpr int Y_PAINEL = 50;
template <class F> void painel(Img &im, const std::string &ritmo, bool vivo, const std::string &nome, const std::string &valor, F medidor, int casas = 4) {
  const int y = Y_PAINEL, h = 17; int wl = 78, xl = 20;
  auto pill = [&](int x, int w) { im.rect(x + 1, y + 2, w, h, hex(0x0a0b16)); im.rect(x, y + 1, w, h - 2, hex(0xa86f14)); im.rect(x + 1, y, w - 2, h, hex(0xa86f14)); im.rect(x + 1, y, w - 2, h - 2, DOURADO); im.rect(x, y + 1, w, h - 4, DOURADO); im.rect(x + 2, y, w - 4, 1, hex(0xfff0a8)); };
  pill(xl, wl); escreve(im, FORTE, 10, xl + (wl - largura(FORTE, ritmo)) / 2, y + 11, ritmo, vivo ? hex(0xb8301f) : TINTA);
  int wv = casas * 6 + 5, wn = largura(MINI, nome) + 8, wr = wv + wn + 3, xr = W - 20 - wr; pill(xr, wr); escreve(im, MINI, 10, xr + 4, y + 11, nome, TINTA);
  int xv = xr + wn; im.rect(xv, y + 2, wv, h - 5, TINTA); im.rect(xv + 1, y + 3, wv - 2, h - 7, hex(0x7fd0b0));
  int n = 0; cada(valor, [&](int) { n++; }); int x = xv + 3 + (casas - n) * 6; for (int i = 0; i < casas - n; i++) escreve(im, MINI, 10, xv + 3 + i * 6, y + 11, "0", hex(0x62b496));
  cada(valor, [&](int c) { std::string s; if (c < 128) s = char(c); else { s += char(0xC0 | c >> 6); s += char(0x80 | (c & 63)); } int g = largura(MINI, s); escreve(im, MINI, 10, x + (5 - g) / 2, y + 11, s, hex(0x10302c)); x += 6; });
  medidor(xl + wl + 5, y, xr - xl - wl - 10, h);
}
// medidor pronto: barras que crescem e acendem (0..1)
inline auto barras(Img &im, float v, C cor) { return [&im, v, cor](int x, int y, int w, int h) { int n = max(3, w / 5); for (int i = 0; i < n; i++) { int a = 3 + (h - 6) * (i + 1) / n; bool on = v * n > i; im.rect(x + i * 5, y + h - 2 - a, 4, a, TINTA); im.rect(x + i * 5, y + h - 2 - a, 3, a, on ? cor : hex(0x34365a)); if (on) im.rect(x + i * 5, y + h - 2 - a, 1, a, mixc(cor, CREME, .6f)); } im.rect(x, y + h - 2, n * 5, 1, DOURADO); }; }

inline void emite(const Img &im, vector<C> &out) { out = im.c; }
