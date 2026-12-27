// Motor comum dos videos em pixel art: formas, paletas, fonte, HUD, audio e saida.
// Cada video define frame() e audio() e inclui este arquivo. Estilo: ../../style.md
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
using std::max; using std::min; using std::vector;

#ifndef DURACAO // segundos; defina antes do include para mudar
#define DURACAO 30
#endif
#ifndef QPS // quadros por segundo
#define QPS 30
#endif
constexpr int W = 270, H = 480, FPS = QPS, DUR = DURACAO;
constexpr float PI = 3.14159265f;
struct V { float x, y; };
struct C { uint8_t r, g, b; };
constexpr C hex(uint32_t h) { return {uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h)}; }

// ---------- matematica ----------
float cl(float v, float a = 0, float b = 1) { return max(a, min(b, v)); }
float mix(float a, float b, float t) { return a + (b - a) * t; }
float ss(float a, float b, float x) { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); }
bool in(float t, float a, float b) { return t >= a && t < b; }
uint32_t hsh(int x, int y, int s = 0) {
  uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(s) * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
float rnd(int x, int y = 0, int s = 0) { return (hsh(x, y, s) & 0xffffff) / 16777216.f; }
float noise(float x, float y, int s = 0) {
  int ix = floorf(x), iy = floorf(y); float fx = x - ix, fy = y - iy;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  return mix(mix(rnd(ix, iy, s), rnd(ix + 1, iy, s), fx), mix(rnd(ix, iy + 1, s), rnd(ix + 1, iy + 1, s), fx), fy);
}
struct Vor { float f1, edge; int id; V d; };
Vor voronoi(float x, float y, int s) {
  int ix = floorf(x), iy = floorf(y); float a = 9, b = 9; int id = 0; V d{0, 0};
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    float dx = ix + i + .15f + .7f * rnd(ix + i, iy + j, s) - x, dy = iy + j + .15f + .7f * rnd(ix + i, iy + j, s + 1) - y;
    float q = sqrtf(dx * dx + dy * dy);
    if (q < a) { b = a; a = q; id = hsh(ix + i, iy + j, s + 2) & 1023; d = {dx, dy}; } else if (q < b) b = q;
  }
  return {a, b - a, id, d};
}
float segd(float x, float y, V a, V b, float *tt = nullptr) {
  float bx = b.x - a.x, by = b.y - a.y, t = cl(((x - a.x) * bx + (y - a.y) * by) / (bx * bx + by * by + 1e-6f));
  if (tt) *tt = t; return hypotf(x - a.x - bx * t, y - a.y - by * t);
}
struct K { float t, v; };
float key(const vector<K> &k, float t) {
  if (t <= k[0].t) return k[0].v;
  for (size_t i = 1; i < k.size(); i++) if (t < k[i].t) return mix(k[i - 1].v, k[i].v, ss(k[i - 1].t, k[i].t, t));
  return k.back().v;
}

// ---------- formas com campo de distancia ----------
struct Shape {
  static constexpr int X0 = -130, Y0 = -140, NX = 261, NY = 521;
  vector<float> g;
  Shape(vector<V> p) : g(NX * NY) {
    vector<V> q; int n = p.size();
    for (int i = 0; i < n; i++) for (int k = 0; k < 6; k++) {
      V a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n], d = p[(i + 2) % n]; float t = k / 6.f;
      auto f = [&](float a, float b, float c, float d) { return .5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t); };
      q.push_back({f(a.x, b.x, c.x, d.x), f(a.y, b.y, c.y, d.y)});
    }
    for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
      float x = X0 + i, y = Y0 + j, m = 1e9; bool ins = false;
      for (size_t k = 0; k < q.size(); k++) {
        V a = q[k], b = q[(k + 1) % q.size()]; m = min(m, segd(x, y, a, b));
        if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x) ins = !ins;
      }
      g[j * NX + i] = ins ? -m : m;
    }
  }
  float operator()(float x, float y) const {
    float u = cl(x - X0, 0, NX - 1.01f), v = cl(y - Y0, 0, NY - 1.01f); int i = u, j = v; u -= i; v -= j;
    const float *p = &g[j * NX + i]; return mix(mix(p[0], p[1], u), mix(p[NX], p[NX + 1], u), v);
  }
};
const Shape TOOTH({{-60, 4}, {-36, 0}, {-14, 10}, {0, 17}, {14, 10}, {36, 0}, {62, 4}, {82, 22}, {90, 55}, {84, 90}, {74, 118}, {70, 150}, {66, 200}, {56, 260}, {46, 300}, {38, 304}, {34, 290}, {32, 240}, {26, 190}, {10, 160}, {0, 155}, {-10, 160}, {-26, 190}, {-32, 240}, {-34, 290}, {-38, 304}, {-46, 300}, {-56, 260}, {-66, 200}, {-70, 150}, {-74, 118}, {-84, 90}, {-90, 55}, {-82, 22}});
const Shape PULP({{-36, 70}, {-24, 84}, {0, 89}, {24, 84}, {36, 70}, {44, 86}, {45, 115}, {52, 160}, {50, 210}, {44, 284}, {40, 284}, {42, 210}, {38, 165}, {27, 134}, {0, 127}, {-27, 134}, {-38, 165}, {-42, 210}, {-40, 284}, {-44, 284}, {-50, 210}, {-52, 160}, {-45, 115}, {-44, 86}});

// ---------- paletas (escuro -> claro) ----------
using Ramp = C[5];
const C BG = hex(0x141416), INK = hex(0x2a1014), WHITE = hex(0xf6f2ec), MINT = hex(0xbfe8d2);
const Ramp ENAMEL = {hex(0xb79a78), hex(0xd6bd9b), hex(0xe9d8bd), hex(0xf5eadb), hex(0xffffff)};
const Ramp DENTIN = {hex(0x8f5c2c), hex(0xb57b3c), hex(0xd29a50), hex(0xe3b46a), hex(0xf0cd8c)};
const Ramp DECAY = {hex(0x1d100e), hex(0x38201a), hex(0x573020), hex(0x7a4524), hex(0x9c632f)};
const Ramp PULPC = {hex(0x641a26), hex(0x8c2a36), hex(0xad3f47), hex(0xcc5a5c), hex(0xe98580)};
const Ramp TISSUE = {hex(0x4c1a2c), hex(0x6e2740), hex(0x8c3850), hex(0xab5064), hex(0xd07a86)};
const Ramp EPI = {hex(0x6a2c4e), hex(0x9a4a68), hex(0xbd647a), hex(0xd98490), hex(0xf0a8a6)};
const Ramp BONE = {hex(0x5a1f2c), hex(0x77402c), hex(0xa8835e), hex(0xd8c19a), hex(0xf0e2c4)};
const Ramp FILL = {hex(0xa9b4b4), hex(0xc6d0cd), hex(0xdfe5df), hex(0xf0f3ec), hex(0xffffff)};
const Ramp METAL = {hex(0x23282c), hex(0x4c5458), hex(0x7d868a), hex(0xb4bcbe), hex(0xf2f6f6)};
const Ramp GUM = {hex(0xa93a45), hex(0xd2524f), hex(0xec6a60), hex(0xfb8e81), hex(0xffc4b4)};
const Ramp MOUTH = {hex(0x2a0a11), hex(0x420e18), hex(0x5e111d), hex(0x7b1a28), hex(0x992333)};
const Ramp GOLD = {hex(0x8a4316), hex(0xc06c22), hex(0xe8982f), hex(0xffc557), hex(0xfff0a8)};
const Ramp GERM = {hex(0x0e3b3a), hex(0x1f7a6c), hex(0x3fb393), hex(0x8fe37e), hex(0xd8ffa0)};
const Ramp BLOOD = {hex(0x4b0f18), hex(0x86202c), hex(0xc22f3b), hex(0xe65a58), hex(0xffa090)};
int band(float v) { return int(cl(v) * 4.99f); }

struct Img {
  int w, h; vector<C> c; vector<uint8_t> m;
  Img(int w, int h) : w(w), h(h), c(w * h, BG), m(w * h, 0) {}
  void set(int x, int y, C v) { if (x >= 0 && y >= 0 && x < w && y < h) c[y * w + x] = v; }
  void line(float x0, float y0, float x1, float y1, C v, float a = 0, float b = 1) {
    int n = max(1.f, max(fabsf(x1 - x0), fabsf(y1 - y0)));
    for (int i = n * a; i <= n * b; i++) set(lroundf(mix(x0, x1, float(i) / n)), lroundf(mix(y0, y1, float(i) / n)), v);
  }
  void rect(int x, int y, int a, int b, C v) { for (int j = 0; j < b; j++) for (int i = 0; i < a; i++) set(x + i, y + j, v); }
  // contorno onde o material muda
  void outline() {
    vector<C> o = c;
    for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
      int k = y * w + x, a = m[k]; if (!a) continue;
      if (m[k - 1] < a || m[k + 1] < a || m[k - w] < a || m[k + w] < a) o[k] = {uint8_t(c[k].r * .36f), uint8_t(c[k].g * .28f), uint8_t(c[k].b * .3f)};
    }
    c = o;
  }
};

// ---------- fonte 5x7; digitos 1-9 = A' E' U' C, A~ I' E^ A^ O~; minusculas u,d,t = algarismos 1,2,3 ----------
const char *glyph(char c) {
  switch (c) {
    case 'A': return "01110100011000111111100011000110001"; case 'B': return "11110100011000111110100011000111110";
    case 'C': return "01111100001000010000100001000001111"; case 'D': return "11110100011000110001100011000111110";
    case 'E': return "11111100001000011110100001000011111"; case 'G': return "01111100001000010011100011000101110"; case 'Z': return "11111000010001000100010001000011111";
    case 'Q': return "01110100011000110001101011001001101"; case 'F': return "11111100001000011110100001000010000"; case 'H': return "10001100011000111111100011000110001";
    case 'u': return "00100011000010000100001000010001110"; case 'd': return "01110100010000100110010001000011111"; case 't': return "11110000010000101110000010000111110";
    case 'I': return "11111001000010000100001000010011111";
    case 'L': return "10000100001000010000100001000011111"; case 'M': return "10001110111010110101100011000110001";
    case 'N': return "10001110011010110101100111000110001"; case 'O': return "01110100011000110001100011000101110";
    case 'P': return "11110100011000111110100001000010000"; case 'R': return "11110100011000111110101001001010001";
    case 'S': return "01111100001000001110000010000111110"; case 'T': return "11111001000010000100001000010000100";
    case 'U': return "10001100011000110001100011000101110"; case 'V': return "10001100011000110001100010101000100";
    case '>': return "10000110001110011110111001100010000"; case '<': return "00001000110011101111001110001100001";
  }
  return "00000000000000000000000000000000000";
}
void text(Img &im, int x, int y, const std::string &s, int n) {
  n = min<int>(n, s.size()); if (n <= 0) return;
  for (int j = y - 5; j < y + 10; j++) for (int i = x - 3; i < x + n * 6 + 2; i++) im.set(i, j, BG);
  for (int k = 0; k < n; k++) {
    char c = s[k], b = c; int acc = 0;
    if (c >= '1' && c <= '9') { b = "AEUCAIEAO"[c - '1']; acc = c - '0'; }
    const char *g = glyph(b); int ox = x + k * 6;
    for (int i = 0; i < 35; i++) if (g[i] == '1') im.set(ox + i % 5, y + i / 5, WHITE);
    if ((acc >= 1 && acc <= 3) || acc == 6) { im.set(ox + 3, y - 3, WHITE); im.set(ox + 2, y - 2, WHITE); }
    if (acc == 4) { im.set(ox + 2, y + 7, WHITE); im.set(ox + 1, y + 8, WHITE); im.set(ox + 2, y + 8, WHITE); }
    if (acc == 7 || acc == 8) { im.set(ox + 1, y - 2, WHITE); im.set(ox + 2, y - 3, WHITE); im.set(ox + 3, y - 2, WHITE); }
    if (acc == 5 || acc == 9) { im.set(ox, y - 2, WHITE); im.set(ox + 1, y - 3, WHITE); im.set(ox + 2, y - 2, WHITE); im.set(ox + 3, y - 3, WHITE); }
  }
}

// ---------- camera, HUD e efeitos ----------
struct Cam { float x, y, z; V s(V w) const { return {W / 2 + (w.x - x) * z, 250 + (w.y - y) * z}; } };

void germ(Img &im, V p, float ang, float len, float r, float t, int id, float glow) {
  float ca = cosf(ang), sa = sinf(ang);
  for (int f = 0; f < 3; f++) for (float u = 0; u < len * 1.1f; u += .5f) { // flagelos
    float lx = -len / 2 - r - u, ly = (f - 1) * r * .7f + sinf(u * .55f + t * 14 + f * 2 + id) * (.4f + u * .13f);
    im.set(lroundf(p.x + lx * ca - ly * sa), lroundf(p.y + lx * sa + ly * ca), GERM[2]);
  }
  int R = len / 2 + r + 2;
  for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
    float lx = i * ca + j * sa, ly = -i * sa + j * ca, d = hypotf(max(fabsf(lx) - len / 2, 0.f), ly) - r;
    if (d > 1) continue; C c;
    if (d > 0) c = GERM[0]; else if (d > -1.3f) c = GERM[glow > .5f ? 4 : 3];
    else { c = GERM[ly * ca + lx * sa < -r * .2f ? 2 : 1]; if (r > 4 && fabsf(ly - sinf(lx * .9f + id) * r * .3f) < .8f && fabsf(lx) < len / 2) c = GERM[4]; if (glow > .5f && fabsf(ly) < r * .45f) c = GOLD[3]; }
    im.set(lroundf(p.x) + i, lroundf(p.y) + j, c);
  }
}
void blob(Img &im, V p, float r, const Ramp &q) {
  int R = r + 2; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { float d = hypotf(i, j) - r; if (d > .8f) continue;
    im.set(lroundf(p.x) + i, lroundf(p.y) + j, d > -.4f ? q[0] : hypotf(i + r * .35f, j + r * .35f) < r * .4f ? q[4] : j > r * .3f ? q[1] : q[2]); }
}

void label(Img &im, float t, float a, float b, const char *s, V anchor, int tx, int ty) {
  if (!in(t, a, b)) return; float g = cl((t - a) / .22f); int n = strlen(s), w = n * 6;
  V top{float(tx + w / 2), float(ty + 10)};
  V e{mix(anchor.x, top.x, g), mix(anchor.y, top.y, g)};
  im.line(anchor.x + 1, anchor.y, e.x + 1, e.y, BG); im.line(anchor.x, anchor.y, e.x, e.y, WHITE);
  int ax = lroundf(anchor.x), ay = lroundf(anchor.y); im.rect(ax - 2, ay - 2, 5, 5, BG); im.rect(ax - 1, ay - 1, 3, 3, WHITE);
  text(im, tx, ty, s, int((t - a - .2f) / .04f));
}
void tag(Img &im, float t, float a, float b, const char *s) {
  if (in(t, a, b) && !(t - a < .3f && int((t - a) * 20) % 2)) text(im, 30, 62, s, 99);
}

void burst(Img &im, V p, float a, float r0, float r1, int n) {
  if (a <= 0 || a >= 1) return;
  for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) {
    float dx = x - p.x, dy = y - p.y, r = hypotf(dx, dy), an = (atan2f(dy, dx) / (2 * PI) + .5f) * n; int k = an;
    float lo = mix(r0, r1, a) * (.8f + .4f * rnd(k, 5)), hi = mix(r0, r1, sqrtf(a)) * (1.1f + .5f * rnd(k, 6));
    if (im.m[y * im.w + x] == 0 && r > lo && r < hi && fabsf(an - k - .5f) < .24f) im.set(x, y, ENAMEL[3]);
  }
}

// ---------- instrumentos: ponta em p, eixo inclinado em ang (0 = vertical), sc pixels por unidade ----------
enum { BISTURI, BROCA, ALAVANCA };
void tool(Img &im, V p, float ang, float sc, int type, float t) {
  float sa = sinf(ang), ca = cosf(ang);
  for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) {
    float dx = x - p.x, dy = y - p.y, a = (dx * sa - dy * ca) / sc, b = (dx * ca + dy * sa) / sc, r, s, off = 0; if (a < 0) continue;
    if (type == BISTURI) {
      if (a < 34) { r = .4f + 3.4f * sqrtf(cl(a / 15)); off = -r + 3; } else r = a < 40 ? 2.6f : 4;
      s = .8f - fabsf((b - off) / r + .3f) * .5f; if (a < 34) s = (b - off) < -r * .35f ? 1 : .62f; else if (a > 48 && a < 80 && int(a) % 4 < 2) s = .2f;
    } else if (type == BROCA) {
      r = a < 13 ? 1.6f + 1.5f * sinf(cl(a / 13) * PI * .8f + .25f) : a < 34 ? 1.5f : 8 - 3 * cl((40 - a) / 6); s = .85f - fabsf(b / r + .35f) * .75f;
      if (a < 13) { float f = (b - a) / 3.4f + t * 23; if (f - floorf(f) < .35f) s -= .45f; } if (a > 43 && a < 45) s = 0;
    } else {
      r = a < 16 ? 1.3f + a * .14f : a < 62 ? 2.2f : 9 * sqrtf(cl((a - 60) / 8)); s = .85f - fabsf(b / r + .35f) * .7f; if (a < 16) s = b < 0 ? .95f : .6f; if (a > 70 && int(b + 90) % 5 < 1) s = .15f;
    }
    if (fabsf(b - off) > r) continue; im.set(x, y, fabsf(b - off) > r - 1.1f / sc || a < 1 / sc ? METAL[0] : METAL[band(s)]);
  }
}

// ---------- audio ----------
constexpr int SR = 44100;
struct Audio {
  vector<float> l = vector<float>(SR * DUR), r = l;
  template <class F> void add(float t0, float d, float g, float pan, F f) { // cauda dobra para o inicio: loop sem emenda
    int n = d * SR, s = t0 * SR; for (int i = 0; i < n; i++) { float t = float(i) / SR, v = f(t) * g * min(1.f, (d - t) * 200) * min(1.f, t * 1500); int k = (s + i) % (SR * DUR); l[k] += v * (1 - pan); r[k] += v * (1 + pan); }
  }
  void save(const char *path) {
  vector<int16_t> o; for (int i = 0; i < SR * DUR; i++) { o.push_back(tanhf(l[i] * 1.1f) * 30000); o.push_back(tanhf(r[i] * 1.1f) * 30000); }
  FILE *f = fopen(path, "wb"); uint32_t n = o.size() * 2, v; uint16_t s; auto u4 = [&](uint32_t x) { v = x; fwrite(&v, 4, 1, f); }; auto u2 = [&](uint16_t x) { s = x; fwrite(&s, 2, 1, f); };
  fwrite("RIFF", 1, 4, f); u4(36 + n); fwrite("WAVEfmt ", 1, 8, f); u4(16); u2(1); u2(2); u4(SR); u4(SR * 4); u2(4); u2(16); fwrite("data", 1, 4, f); u4(n); fwrite(o.data(), 1, n, f); fclose(f);
  }
};
float sq(float p, float w = .5f) { return p - floorf(p) < w ? 1 : -1; }
float tri(float p) { p -= floorf(p); return 4 * fabsf(p - .5f) - 1; }
float hz(int m) { return 440 * powf(2, (m - 69) / 12.f); }

// ---------- definidos por cada video ----------
void frame(int f, vector<C> &out);
void audio(const char *path);

#ifndef SEM_MAIN
int main(int argc, char **argv) {
  if (argc < 2) { fprintf(stderr, "uso: %s audio.wav [inicio fim passo] > frames.rgb\n", argv[0]); return 1; }
  audio(argv[1]); int f0 = argc > 4 ? atoi(argv[2]) : 0, f1 = argc > 4 ? atoi(argv[3]) : FPS * DUR, st = argc > 4 ? max(1, atoi(argv[4])) : 1;
  int n = max(1u, std::thread::hardware_concurrency());
  for (int f = f0; f < f1; f += n * st) {
    vector<vector<C>> o(n); vector<std::thread> th;
    for (int i = 0; i < n && f + i * st < f1; i++) th.emplace_back([&, i] { frame(f + i * st, o[i]); });
    for (auto &t : th) t.join();
    for (auto &b : o) if (!b.empty() && fwrite(b.data(), 3, b.size(), stdout) != b.size()) return 1;
  }
}
#endif
