// Peças 3D compartilhadas pelos vídeos de ar-condicionado.
#pragma once
#include "comum/hd.hpp"
Hit evap(P p, float ab = 1) { float b = caixa(p, {0, 0, .25f}, {1, .34f, .32f}); if (b > .5f) return {b, M_BRANCO};
  float d = caixa(p, {0, 0, .24f}, {.95f, .28f, .24f}, .1f), v = caixa(p, {0, -.24f, .42f}, {.82f, .07f, .12f}, .02f);
  P q = rx(p - P{0, -.27f, .36f}, .75f * ab); return Hit{max(d, -v), M_BRANCO} | Hit{caixa(p, {0, -.16f, .36f}, {.8f, .05f, .04f}), M_ESCURO} | Hit{caixa(q, {0, 0, .08f}, {.8f, .018f, .09f}, .01f), M_ACO}; }
Hit cond(P p, float g, int cor = M_ACO) { // base em y = 0; ventilador à esquerda, compressor aparente à direita
  float b = caixa(p, {0, .62f, 0}, {.85f, .66f, .4f}); if (b > .5f) return {b, M_BRANCO};
  float d = caixa(p, {0, .64f, 0}, {.8f, .58f, .34f}, .06f); d = max(d, -cilindro(p, {-.24f, .66f, .05f}, {-.24f, .66f, .6f}, .43f)); d = max(d, -caixa(p, {.52f, .64f, .3f}, {.19f, .44f, .3f}, .03f));
  Hit h{d, M_BRANCO}; h = h | Hit{min(caixa(p, {-.5f, .04f, 0}, {.08f, .06f, .3f}), caixa(p, {.5f, .04f, 0}, {.08f, .06f, .3f})), M_ESCURO};
  P q = rz(p - P{-.24f, .66f, .2f}, g); float a = atan2f(q.y, q.x), r = len2(q.x, q.y), s = 2 * PI / 3; a -= s * roundf(a / s); float w = r * sinf(a); h = h | Hit{max(max(fabsf(w) - .13f, fabsf(q.z - w * .5f) - .025f), max(r - .39f, .06f - r)) * .7f, M_AZUL}; h = h | Hit{esfera(q, {0, 0, .02f}, .09f), M_ESCURO};
  h = h | Hit{cilindro(p, {.52f, .22f, .16f}, {.52f, .92f, .16f}, .15f, .06f), cor}; return h; }
float cama(P p) { return min(caixa(p, {0, .22f, 0}, {.55f, .14f, .7f}, .07f), caixa(p, {0, .4f, -.72f}, {.6f, .38f, .06f}, .04f)); }
Hit quarto(P p, float k) { return Hit{cama(p), M_AZUL} | Hit{caixa(p, {0, .4f, -.45f}, {.34f, .08f, .16f}, .06f), M_BRANCO} | Hit{smin(elipse(p, {0, .4f, .15f}, {.22f, .13f + .02f * sinf(k), .42f}), esfera(p, {0, .5f, -.42f}, .12f), .05f), M_PELE} | Hit{elipse(p, {0, .39f, .22f}, {.3f, .17f + .02f * sinf(k), .44f}), M_ROXO}; }
Hit sofa(P p) { return Hit{min(min(caixa(p, {0, .26f, 0}, {.9f, .2f, .36f}, .08f), caixa(p, {0, .52f, -.3f}, {.9f, .36f, .12f}, .09f)), min(caixa(p, {-.92f, .36f, 0}, {.12f, .34f, .38f}, .08f), caixa(p, {.92f, .36f, 0}, {.12f, .34f, .38f}, .08f))), M_LARANJA}; }
float cano(P p, const vector<P> &v, float r) { float d = 1e9; for (size_t i = 1; i < v.size(); i++) d = min(d, tubo(p, v[i - 1], v[i], r, r)); return d; }
