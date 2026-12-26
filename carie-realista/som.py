#!/usr/bin/env python3
"""Trilha e efeitos de "O que é a cárie?" (versão realista). Tudo procedural e determinístico.
Uso: python3 som.py build/som.wav   (30,0 s, 48 kHz, estéreo, 16 bits)"""
import os
for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_v, "1")
import sys
import wave
import zlib
import numpy as np
from scipy import signal
from scipy.ndimage import maximum_filter1d, uniform_filter1d

SR = 48000
DUR = 30.0
N = int(SR * DUR)
T = np.arange(N) / SR
TAU = 2 * np.pi
ALVO_LUFS = -16.0
TETO_DBTP = -2.0
PULSO = 1 / 1.2          # 72 bpm; o coração (2,4 Hz) é a subdivisão em colcheias


# ---------- utilidades ----------
def rng(nome):
    return np.random.default_rng(zlib.crc32(nome.encode()))

def db(x):
    return 10 ** (x / 20)

def midi(m):
    return 440 * 2 ** ((m - 69) / 12)

def vazio():
    return np.zeros((N, 2))

def curva(pontos, t=T):
    """Envelope por pontos (t, valor), com transição em cosseno."""
    x, y = np.array(pontos, float).T
    i = np.clip(np.searchsorted(x, t, "right") - 1, 0, len(x) - 2)
    u = np.clip((t - x[i]) / (x[i + 1] - x[i]), 0, 1)
    return y[i] + (y[i + 1] - y[i]) * (0.5 - 0.5 * np.cos(np.pi * u))

def poe(buf, som, t, ganho=1.0, pan=0.0):
    """Soma um som mono (pan -1..1) ou estéreo na posição t."""
    i = int(round(t * SR))
    if som.ndim == 1:
        a = (pan + 1) * np.pi / 4
        som = som[:, None] * np.array([np.cos(a), np.sin(a)]) * np.sqrt(2)
    ini, fim = max(i, 0), min(i + len(som), N)
    if fim > ini:
        buf[ini:fim] += ganho * som[ini - i:fim - i]

def banda(x, lo=None, hi=None, ordem=2):
    if lo and hi:
        s = signal.butter(ordem, [lo, hi], "bandpass", fs=SR, output="sos")
    elif lo:
        s = signal.butter(ordem, lo, "highpass", fs=SR, output="sos")
    else:
        s = signal.butter(ordem, hi, "lowpass", fs=SR, output="sos")
    return signal.sosfilt(s, x, axis=0)

def normal(x):
    return x / (np.sqrt(np.mean(x ** 2)) + 1e-12)

def rosa(r, n, expo=0.5):
    """Ruído estéreo com espectro 1/f^expo em amplitude (0,5 = rosa; 1 = marrom)."""
    f = np.fft.rfftfreq(n, 1 / SR)
    g = 1 / np.maximum(f, 20) ** expo
    g[f < 20] = 0
    X = np.fft.rfft(r.standard_normal((n, 2)), axis=0) * g[:, None]
    return normal(np.fft.irfft(X, n, axis=0))

def varre(x, fc, largura):
    """Passa-faixa variável no tempo: fc em Hz (vetor), largura em oitavas."""
    saida = np.zeros_like(x)
    for c in range(x.shape[1]):
        f, tt, X = signal.stft(x[:, c], SR, nperseg=1024, noverlap=768)
        c0 = np.interp(tt, np.arange(len(fc)) / SR, np.log2(fc))
        lf = np.log2(np.maximum(f, 10))
        X *= np.exp(-0.5 * ((lf[:, None] - c0[None]) / largura) ** 2)
        y = signal.istft(X, SR, nperseg=1024, noverlap=768)[1]
        saida[:, c] = y[:len(x)]
    return saida

def pontas(x, a=0.003, b=0.01):
    na, nb = int(a * SR), int(b * SR)
    x = x.copy()
    x[:na] = (x[:na].T * np.linspace(0, 1, na)).T
    x[-nb:] = (x[-nb:].T * np.linspace(1, 0, nb)).T
    return x

def flutua(r, taxa, n=N):
    """Oscilação aleatória lenta, média 0 e desvio 1."""
    k = max(int(n / SR * taxa) + 4, 5)
    y = signal.resample_poly(r.standard_normal(k), 32, 1)
    return np.interp(np.linspace(32, len(y) - 33, n), np.arange(len(y)), y)


# ---------- espaço ----------
def resposta(nome, rt, brilho, pre, n_reflexos):
    """Resposta ao impulso estéreo: reflexos iniciais + cauda com agudos mais curtos."""
    r = rng(nome)
    n = int(rt * 1.25 * SR)
    t = np.arange(n) / SR
    ir = np.zeros((n, 2))
    cortes = [60, 250, 700, 1800, 4500, 11000]
    for k, (lo, hi) in enumerate(zip(cortes, cortes[1:])):
        rt_b = rt * [1.0, 1.0, 0.85, 0.62, 0.38][k]
        ir += banda(r.standard_normal((n, 2)), lo, hi) * (10 ** (-3 * t / rt_b) * brilho ** k)[:, None]
    ir *= np.minimum(t / 0.02, 1)[:, None]
    ir /= np.sqrt((ir ** 2).sum(0))
    for _ in range(n_reflexos):
        i = int(r.uniform(0.004, 0.05) * SR)
        if i < n:
            ir[i, r.integers(2)] += r.choice([-1, 1]) * 0.14 * np.exp(-i / (0.03 * SR))
    return np.vstack([np.zeros((int(pre * SR), 2)), ir])

def reverbera(x, ir):
    return np.stack([signal.fftconvolve(x[:, c], ir[:, c])[:N] for c in (0, 1)], 1)


# ---------- música ----------
# (início, fim, notas do colchão, baixo): ré menor, com chegada em ré maior aos 27,4
ACORDES = [
    (0.0, 4.6, [50, 57, 64, 65], 38),      # Dm9
    (4.6, 9.1, [46, 53, 62, 65, 69], 34),  # Bb7M
    (9.1, 13.1, [55, 58, 62, 69], 43),     # Gm9
    (13.1, 17.1, [53, 57, 62, 64], 41),    # Dm9/F
    (17.1, 20.6, [51, 55, 58, 65], 39),    # Eb9 (tensão)
    (20.6, 22.8, [53, 58, 62, 69], 34),    # Bb7M
    (22.8, 25.4, [55, 58, 62, 65], 43),    # Gm7
    (25.4, 27.4, [57, 62, 64, 67], 45),    # A7sus4
    (27.4, 31.0, [50, 57, 62, 66, 69, 76], 38),  # Dadd9 maior
]

def colchao():
    r = rng("colchao")
    buf = vazio()
    brilho = curva([(0, .35), (4.6, .3), (9, .45), (17, .55), (20.6, .7), (23, .4), (27.2, .5), (28.2, 1), (30, .5)])
    for a, b, notas, _ in ACORDES:
        at = 1.6 if a == 0 else 0.9
        i0, i1 = int(max(a - 0.25, 0) * SR), int(min(b + 1.1, DUR) * SR)
        t = T[i0:i1]
        env = curva([(max(a - 0.25, 0), 0), (a + at, 1), (b - 0.1, .9), (b + 1.1, 0)], t)
        for m in notas:
            f0 = midi(m)
            for v in range(4):
                f = f0 * 2 ** (r.normal(0, 3.5) / 1200)
                fase = TAU * f * t + 0.25 * np.sin(TAU * r.uniform(.12, .35) * t + r.uniform(0, TAU))
                s = np.zeros_like(t)
                for h in range(1, 9):
                    if f * h > 6000:
                        break
                    peso = h ** -1.25 * np.exp(-(f * h / 900) * (1.15 - brilho[i0:i1]))
                    s += peso * np.sin(h * fase + r.uniform(0, TAU))
                resp = 1 + 0.25 * np.sin(TAU * r.uniform(.08, .22) * t + r.uniform(0, TAU))
                poe(buf, s * env * resp, i0 / SR, 0.034 * (5 / (len(notas) + 1)) ** .7 * min(1, f0 / 170) ** .5, r.uniform(-.85, .85))
    # sopro de arco por cima do colchão, para tirar a cara de sintetizador
    ar = varre(rng("arco").standard_normal((N, 2)), 900 * 2 ** (0.4 * flutua(rng("ar2"), .3)), .7)
    return buf + 0.006 * normal(ar) * curva([(0, 0), (3, 1), (17, 1), (27.4, 1), (28, 1.6), (30, 0)])[:, None]

def piano(m, vel, dur=3.5):
    """Piano com feltro: parciais inarmônicos, duas cordas, martelo macio."""
    r = rng(f"piano{m}{vel:.3f}")
    t = np.arange(int(dur * SR)) / SR
    f0, s = midi(m), np.zeros((len(t), 2))
    B = 0.00035 * 2 ** ((m - 60) / 14)
    for h in range(1, 15):
        f = f0 * h * np.sqrt(1 + B * h * h)
        if f > 5000:
            break
        a = h ** -0.9 * np.exp(-f / (650 + 1100 * vel)) * (0.35 + abs(np.sin(np.pi * h / 7.3)))
        tau = 1.9 * (220 / f0) ** .4 / (1 + .35 * (h - 1))
        for c, cents in enumerate((-.7, .8)):
            x = np.sin(TAU * f * 2 ** (cents / 1200) * t + r.uniform(0, TAU))
            s[:, c] += a * x * (.65 * np.exp(-t / (tau * .35)) + .35 * np.exp(-t / tau))
            s[:, 1 - c] += .45 * a * x * np.exp(-t / tau) * .5
    s *= (1 - np.exp(-t / 0.006))[:, None]
    mart = banda(r.standard_normal((len(t), 2)), 120, 700) * np.exp(-t / .018)[:, None]
    return pontas((s + .35 * mart) * vel, .002, .3)

NOTAS = [  # (t, nota, força): cai na grade de 72 bpm e deixa espaço para os efeitos
    (.0, 62, .55), (.833, 69, .45), (1.667, 65, .5), (2.5, 64, .5),
    (4.6, 58, .6), (5.0, 65, .45), (5.833, 69, .45), (6.667, 74, .42), (7.5, 72, .42), (8.333, 69, .4),
    (9.167, 55, .55), (9.167, 67, .5), (10.833, 70, .45), (11.667, 69, .42), (12.5, 62, .42),
    (13.333, 53, .55), (13.333, 65, .5), (15.0, 64, .45), (15.833, 62, .42), (16.667, 57, .42),
    (17.5, 51, .55), (19.167, 58, .42), (20.0, 55, .4),
    (20.833, 58, .5), (20.833, 74, .45), (21.25, 77, .4), (21.667, 81, .4), (22.083, 77, .35),
    (22.8, 55, .5), (25.0, 62, .45), (25.833, 64, .45), (26.667, 67, .45),
    (27.4, 50, .75), (27.4, 57, .55), (27.45, 66, .7), (27.7, 69, .5), (28.0, 74, .55),
    (28.35, 76, .5), (28.75, 78, .5), (29.05, 81, .35)]

def pianos():
    buf = vazio()
    for t, m, v in NOTAS:
        poe(buf, piano(m, v), t, .30)
    return buf

def pulso():
    """Pulso grave: seno com harmônicos fracos, para também aparecer em alto-falante pequeno."""
    buf = vazio()
    t = np.arange(int(.75 * SR)) / SR
    forca = curva([(0, .5), (3, .8), (4.6, .7), (9.1, 1), (16.5, 1.1), (17.1, .25), (22.6, .25), (23, .8), (27.2, .9), (27.5, .4), (30, .3)])
    for k in range(int(DUR / PULSO)):
        tk = k * PULSO
        baixo = next(b for a, z, _, b in ACORDES if a - .06 <= tk < z - .06)
        f = midi(baixo if baixo > 36 else baixo + 12)
        if f > 95:
            f /= 2
        s = np.sin(TAU * f * t) + .45 * np.sin(TAU * 2 * f * t) * np.exp(-t / .15) + .15 * np.sin(TAU * 3 * f * t) * np.exp(-t / .08)
        s *= (1 - np.exp(-t / .012)) * np.exp(-t / .24)
        poe(buf, pontas(s, .001, .1), tk, .17 * forca[int(tk * SR)])
    return buf


# ---------- efeitos ----------
def sonda():
    """A ponta desce até 0,98 s (boca.frag) e fica apoiada até ~1,96: um toque, o resto é raspada."""
    buf = vazio()
    t = np.arange(int(.35 * SR)) / SR
    for tk, g, g_toque, afin in ((.3, .8, 0, 1), (.98, 1, 1.1, 1.035), (1.6, 1.1, .4, .985)):
        r = rng(f"sonda{tk}")
        s = np.zeros_like(t)
        # aço fino (agudo, mais longo) + corpo do dente (grave, seco)
        for f, a, d in ((1180, .5, .007), (2350, .55, .016), (3720, .5, .034), (5480, .30, .042), (7900, .14, .028), (10400, .06, .016)):
            s += a * np.sin(TAU * f * afin * r.uniform(.99, 1.01) * t) * np.exp(-t / d)
        s += .5 * banda(r.standard_normal(len(t)), 1500, 8000) * np.exp(-t / .0018)
        s = pontas(s, .0003, .05)
        poe(buf, s, tk, .24 * g_toque, .12)
        poe(buf, s, tk + .058, .05 * g_toque, .12)     # repique
        # raspada curta da ponta logo depois do toque
        n = int(.16 * SR)
        rasp = banda(r.standard_normal(n), 2500, 6500) * np.hanning(n) * (1 + .7 * np.sin(TAU * 95 * np.arange(n) / SR))
        poe(buf, rasp, tk + .12, .022 * g, .2)
    return buf

def sala():
    """Clínica: ar-condicionado, zumbido elétrico quase inaudível."""
    x = banda(rosa(rng("sala"), N, .75), 45, 3500)
    x = normal(x) * (1 + .12 * flutua(rng("sala2"), .5))[:, None]
    zumb = .10 * np.sin(TAU * 120 * T) + .05 * np.sin(TAU * 240 * T + 1)
    env = curva([(0, .8), (.4, 1), (2.7, 1), (4.5, .15), (4.8, 0), (22.6, 0), (23.0, .9), (27.2, .9), (28, .7), (30, .4)])
    return .016 * (x + zumb[:, None]) * env[:, None]

def reverso(ir):
    """Acorde e brilho com reverberação, tocados ao contrário de 2,7 a 4,4."""
    n = int(1.7 * SR)
    seco = np.zeros((N, 2))
    for m, g in ((50, .8), (62, .8), (69, .7), (74, .6), (81, .4)):
        poe(seco, piano(m, .8), 0, g * .5)
    r = rng("reverso")
    t = T[:n]
    prato = banda(r.standard_normal((n, 2)), 2200, 9000) * np.exp(-t / .30)[:, None]
    seco[:n] += .10 * prato
    som = (.6 * seco + .9 * reverbera(seco, ir))[:n][::-1].copy()
    som *= (np.linspace(.05, 1, n) ** .9)[:, None]
    # tique do tempo voltando: pequenos pulsos que aceleram
    tk, passo = 0.1, .24
    while tk < 1.6:
        k = np.arange(int(.05 * SR)) / SR
        c = .8 * normal(banda(r.standard_normal(len(k)), 900, 2500)) * np.exp(-k / .008)
        poe(som_buf := np.zeros((N, 2)), c[::-1].copy(), tk, .05 * (.4 + tk / 1.7), .5 * np.sin(9 * tk))
        som += som_buf[:n]
        tk += passo
        passo = max(passo * .87, .06)
    buf = vazio()
    poe(buf, pontas(som, .05, .025), 2.7, .55)
    return buf

def bolha(f, d, sobe):
    t = np.arange(int(d * 6 * SR)) / SR
    return pontas(np.sin(TAU * f * (t + sobe * t * t / (2 * d))) * np.exp(-t / d) * (1 - np.exp(-t / .002)), .001, .01)

def submerso():
    r = rng("submerso")
    env = curva([(4.45, 0), (4.75, 1), (8.7, 1), (9.25, 0)])
    x = varre(rosa(r, N, .8), 210 * 2 ** (.7 * flutua(r, .8)), .85)
    buf = .085 * normal(x) * (env * (1 + .2 * flutua(r, 1.3)))[:, None]
    for tk in np.sort(r.uniform(4.65, 8.9, 34)):
        f = np.exp(r.uniform(np.log(260), np.log(1300)))
        poe(buf, bolha(f, r.uniform(.018, .045), r.uniform(.1, .5)), tk, .06 * r.uniform(.3, 1) * (500 / f) ** .3, r.uniform(-.8, .8))
    return banda(buf, None, 2600)

def acucar():
    r = rng("acucar")
    buf = vazio()
    pousos = [6.02, 6.12, 6.20, 6.28, 6.32, 6.40, 6.42, 6.50]      # iguais a `cr` em gerar_bacterias.py
    tempos = np.concatenate([pousos, np.array(pousos) + .286, r.uniform(6.5, 7.5, 22)])   # pouso, quique, dissolução
    for i, tk in enumerate(tempos):
        t = np.arange(int(.16 * SR)) / SR
        f, s = r.uniform(2700, 5200), 0
        for q, a in ((1, 1), (1.83, .5), (2.61, .22)):
            s = s + a * np.sin(TAU * f * q * t + r.uniform(0, 6)) * np.exp(-t / (r.uniform(.010, .026) / q ** .5))
        s = pontas(s + .5 * r.standard_normal(len(t)) * np.exp(-t / .001), .0004, .03)
        poe(buf, s, tk, .075 if i < 8 else .075 * db(-10) if i < 16 else .04 * r.uniform(.3, 1), r.uniform(-.7, .7))
    return banda(buf, None, 9000)

def efervesce():
    """Milhares de estouros minúsculos (Poisson), não chiado contínuo."""
    r = rng("fizz")
    env = curva([(6.75, 0), (7.4, .75), (8.7, 1), (9.2, .35), (9.9, .3), (12.4, .25), (12.9, 0)])
    buf = np.zeros((N, 2))
    for c in (0, 1):
        for lo, hi, taxa in ((2800, 5200, 800), (4500, 9500, 2200)):
            imp = (r.random(N) < taxa * env / SR) * np.minimum(r.exponential(1, N), 2.2) * r.choice([-1, 1], N)
            buf[:, c] += banda(imp, lo, hi) * (1.6 if lo < 3000 else 1)
    return .066 * buf

def esfarela():
    r = rng("esfarela")
    buf = vazio()
    dens = curva([(9.75, 0), (10.1, 1), (12.4, 1), (12.9, .25), (13.3, .25), (13.7, 1), (16.2, 1), (16.7, 0)])
    fundo = curva([(9.8, 0), (12.8, .25), (13.6, .75), (16.6, 1)])   # fica mais grave na dentina
    tk = 9.8
    while tk < 16.65:
        i = min(int(tk * SR), N - 1)
        tk += r.exponential(1 / (8 + 58 * dens[i]))
        if r.random() > dens[i] + .1:
            continue
        g = fundo[i]
        forca = min(r.pareto(2.2) * .35 + .12, 1.6)
        fc = np.exp(r.normal(np.log(2100 - 1200 * g), .45))
        d = r.uniform(.002, .009) * (1 + 1.6 * g) * (1 + forca)
        n = int(d * 7 * SR) + 200
        k = np.arange(n) / SR
        s = r.standard_normal(n) * np.exp(-k / d)
        s = normal(banda(s, max(fc * .6, 80), min(fc * 1.7, 12000))) * min(d / .004, 2.5) ** .5
        s += .8 * np.sin(TAU * fc * .8 * k) * np.exp(-k / (d * .7))
        poe(buf, pontas(2.5 * np.tanh(s / 2.5), .0008, .003), tk, .042 * forca, r.uniform(-.75, .75))
    # estalos maiores com um pouco de peso
    for tk, g in ((9.85, .7), (10.7, .7), (11.6, .8), (12.45, 1), (13.45, 1), (14.2, .8), (14.95, 1), (15.7, .9), (16.45, 1.1)):
        for j in range(4):
            n = int(.12 * SR)
            k = np.arange(n) / SR
            s = normal(banda(r.standard_normal(n), 350, 3200)) * np.exp(-k / r.uniform(.006, .016))
            poe(buf, pontas(s, .0004, .02), tk + j * r.uniform(.012, .035), .09 * g * .75 ** j, r.uniform(-.4, .4))
        k = np.arange(int(.3 * SR)) / SR
        s = np.sin(TAU * (62 * k + 2.2 * (1 - np.exp(-k / .03)))) * np.exp(-k / .07)
        poe(buf, pontas(s, .002, .05), tk, .12 * g)
    return buf

def coracao():
    """Batida abafada, 2,4 Hz, no pico visual de `gBat` (dente.frag): k/2,4 + 0,085 s, mais o ataque."""
    r = rng("coracao")
    buf = vazio()
    k = np.arange(int(.36 * SR)) / SR
    def baque(f0, f1, d):
        fase = TAU * (f1 * k + (f0 - f1) * .03 * (1 - np.exp(-k / .03)))
        # harmônicos e ruído médio: é o que um alto-falante de celular consegue tocar
        s = np.sin(fase) + .60 * np.sin(2 * fase) + .35 * np.sin(3 * fase) + .28 * np.sin(4 * fase) + .21 * np.sin(5 * fase)
        s += .8 * normal(banda(r.standard_normal(len(k)), 250, 700)) * np.exp(-k / .03)
        s += .5 * normal(banda(r.standard_normal(len(k)), 70, 260)) * np.exp(-k / .03)
        return pontas(s * (1 - np.exp(-k / .006)) * np.exp(-k / d), .001, .08)
    for i in range(41, 55):
        tk = i / 2.4 + .085
        g = np.interp(tk, [17.0, 18.2, 20.9, 22.4], [.8, 1, 1, 1.35])
        poe(buf, baque(95, 52, .075), tk, .36 * g)
        poe(buf, baque(120, 68, .045), tk + .145, .17 * g)
    return banda(buf, None, 900)

def tecido():
    """Leito orgânico da cena de dor: tecido e fluxo, com leve inchaço a cada batida."""
    r = rng("tecido")
    x = normal(banda(rosa(r, N), 150, 3500))
    fase = (T - .085) * 2.4 % 1
    bat = np.minimum(fase / .08, 1) * np.exp(-fase / .35)
    env = curva([(16.5, 0), (17.3, 1), (22.2, 1), (22.9, 0)])
    return .0115 * x * (env * np.clip(1 + .25 * flutua(r, .7), .4, 1.8) * (.85 + .5 * bat))[:, None]

def brilho():
    r = rng("brilho")
    buf = vazio()
    env = curva([(20.5, 0), (21.3, 1), (22.0, 1), (22.75, 0)])
    for m in (82, 86, 89, 93, 94, 98, 101):
        for lado in (-.8, .8):
            f = midi(m) * 2 ** (r.normal(0, 4) / 1200)
            trem = np.clip(.5 + .5 * flutua(r, 5), 0, 2)
            poe(buf, np.sin(TAU * f * T + r.uniform(0, 6)) * env * trem, 0, .012 * (1500 / f) ** .5, lado)
    ar = varre(r.standard_normal((N, 2)), curva([(20.5, 2500), (22.6, 7000), (23, 7000)]), .5)
    buf += .016 * normal(ar) * env[:, None]
    for tk in np.sort(r.uniform(20.65, 22.4, 16)):
        t = np.arange(int(.9 * SR)) / SR
        f = midi(r.choice([86, 89, 93, 94, 98]))
        poe(buf, pontas(np.sin(TAU * f * t) * np.exp(-t / .22), .004, .1), tk, .02 * r.uniform(.4, 1), r.uniform(-.8, .8))
    return buf

def broca():
    """Caneta de alta rotação: gira, cai sob carga, solta. Fundamental abaixo de 3 kHz para não ferir."""
    r = rng("broca")
    f = curva([(22.95, 700), (23.32, 2850), (23.40, 2850), (23.53, 2380), (23.75, 2500), (23.95, 2260),
               (24.12, 2460), (24.18, 2750), (24.30, 2300), (24.45, 2230), (24.62, 2400), (24.78, 2800), (24.88, 2800), (25.2, 800)])
    carga = curva([(23.38, 0), (23.50, 1), (23.75, .6), (23.95, 1), (24.12, .6), (24.17, .1), (24.28, 1), (24.45, 1), (24.62, .7), (24.76, 0)])   # lado direito, depois o esquerdo
    amp = curva([(22.95, 0), (23.25, .9), (24.8, 1), (24.95, .7), (25.2, 0)])
    f = f * (1 + .0035 * flutua(r, 60) + .004 * carga * flutua(r, 25))
    fase = TAU * np.cumsum(f) / SR
    tom = .55 * np.sin(fase) + .20 * np.sin(2 * fase + .4) + .05 * np.sin(3 * fase) + .30 * np.sin(fase / 2) + .14 * np.sin(fase / 4 + 1)
    tom *= 1 + .18 * flutua(r, 90) * (.4 + carga)
    turb = varre(r.standard_normal((N, 2)), f, .10)
    desb = varre(r.standard_normal((N, 2)), np.full(N, 850.), .55)      # contato com o dente
    grao = np.clip(1 + .7 * flutua(r, 140), 0, 3)
    s = .050 * tom[:, None] * np.array([1.0, .9]) + .022 * normal(turb)
    s += .075 * normal(desb) * (carga * grao)[:, None]
    # água: chiado largo com gotas
    agua = banda(rosa(r, N, .25), 900, 8500)
    env = curva([(23.33, 0), (23.48, .9), (24.7, 1), (24.97, 0)])
    agua = .042 * normal(agua) * (env * np.clip(1 + .28 * flutua(r, 35), .2, 2))[:, None]
    buf = s * amp[:, None]
    for tk in r.uniform(23.42, 24.95, 50):
        poe(agua, bolha(r.uniform(700, 2600), r.uniform(.004, .012), .4), tk, .022 * r.uniform(.3, 1), r.uniform(-.9, .9))
    return banda(buf, None, 6500) + agua

def resina():
    r = rng("resina")
    buf = vazio()
    env = curva([(25.38, 0), (25.52, 1), (26.02, .9), (26.17, .25), (26.4, 0)])
    fc = curva([(25.3, 330), (25.7, 620), (25.95, 480), (26.4, 900)]) * 2 ** (.18 * flutua(r, 9))
    x = varre(rosa(r, N, .4), fc, .30) + .5 * varre(rosa(r, N, .4), fc * 2.7, .22)
    viscoso = np.clip(1 + .55 * flutua(r, 22), .1, 2.5)
    buf += .085 * normal(x) * (env * viscoso)[:, None] * .45
    for tk in np.sort(r.uniform(25.44, 26.18, 13)):
        poe(buf, bolha(r.uniform(280, 750), r.uniform(.012, .03), r.uniform(-.3, .5)), tk, .05 * r.uniform(.4, 1), r.uniform(-.3, .3))
    k = np.arange(int(.06 * SR)) / SR                                   # clique da pistola
    for tk, g in ((25.4, 1), (26.15, .7)):
        s = (np.sin(TAU * 1900 * k) + .6 * np.sin(TAU * 3100 * k) + .4 * r.standard_normal(len(k))) * np.exp(-k / .004)
        poe(buf, pontas(s, .0005, .02), tk, .07 * g, .1)
    return buf

def luz():
    buf = vazio()
    def bip(f, d):
        k = np.arange(int(d * SR)) / SR
        return (np.sin(TAU * f * k) + .12 * np.sin(TAU * 2 * f * k)) * np.minimum(1, np.minimum(k / .008, (d - k) / .03))
    poe(buf, bip(1760, .11), 26.63, .060, .1)
    poe(buf, bip(2217, .07), 27.21, .045, .1)
    env = curva([(26.62, 0), (26.69, 1), (27.16, 1), (27.22, 0)])
    hum = .5 * np.sin(TAU * 220 * T) + .3 * np.sin(TAU * 440.7 * T) + .12 * np.sin(TAU * 881 * T)
    vent = normal(banda(rng("luz").standard_normal((N, 2)), 500, 2400))
    return buf + env[:, None] * (.045 * hum[:, None] + .012 * vent)

def passagens():
    """Sopro com pico no corte; o de 4,6 é um mergulho, o de 27,4 abre."""
    buf = vazio()
    for tk, g, f0, f1, f2, sub in ((4.6, 1.15, 500, 2200, 180, 1), (9.1, .85, 300, 1500, 350, .5),
                                   (22.8, .8, 500, 2600, 900, .3), (27.4, .9, 400, 2400, 5200, .5)):
        n = int(1.35 * SR)
        k = np.arange(n) / SR
        r = rng(f"passagem{tk}")
        fc = curva([(0, f0), (.55, f1), (1.35, f2)], k)
        env = curva([(0, 0), (.3, .22), (.55, 1), (.75, .5), (1.35, 0)], k)
        x = normal(varre(rosa(r, n, .3), fc, .75)) * env[:, None]
        giro = curva([(0, -.6), (1.35, .6)], k)
        x *= np.stack([np.sqrt(1 - giro), np.sqrt(1 + giro)], 1)
        poe(buf, x, tk - .55, .085 * g)
        k = np.arange(int(.9 * SR)) / SR
        s = np.sin(TAU * (38 * k + 3.2 * (1 - np.exp(-k / .09)))) * (1 - np.exp(-k / .02)) * np.exp(-k / .22)
        poe(buf, pontas(s, .001, .2), tk - .02, .22 * sub * g)
    return buf


# ---------- mixagem ----------
def pre_k(x):
    """Ponderação K (ITU-R BS.1770) em 48 kHz."""
    x = signal.lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], x, axis=0)
    return signal.lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], x, axis=0)

def lufs(x):
    y = pre_k(x) ** 2
    ac = np.vstack([np.zeros((1, 2)), np.cumsum(y, 0)])
    b, h = int(.4 * SR), int(.1 * SR)
    p = np.array([(ac[i + b] - ac[i]).sum() / b for i in range(0, len(x) - b + 1, h)]) + 1e-15
    L = lambda v: -.691 + 10 * np.log10(v)
    p = p[L(p) > -70]
    return L(p[L(p) > L(p.mean()) - 10].mean())

def limita(x, teto):
    """Limitador com antecipação, medido em 4x (pico real)."""
    pico = np.abs(signal.resample_poly(x, 4, 1, axis=0)).max(1).reshape(-1, 4).max(1)
    j = int(.004 * SR) | 1
    pico = maximum_filter1d(pico, 2 * j + 1)
    alvo = np.minimum(1, teto / np.maximum(pico, 1e-9))
    g = -maximum_filter1d(-alvo, int(.03 * SR) | 1)
    g = uniform_filter1d(uniform_filter1d(g, int(.02 * SR) | 1), j)
    return x * np.minimum(g, 1)[:, None], g.min()

def pistas():
    sala_g = resposta("salao", 2.6, .80, .018, 10)
    clin = resposta("clinica", .45, .95, .003, 14)
    # nome: (som, envio ao salão, envio à clínica, é música?)
    d = {
        "colchao": (colchao(), .30, 0, True), "piano": (pianos(), .42, 0, True), "pulso": (pulso(), .06, 0, True),
        "sonda": (sonda(), .10, .40, False), "sala": (sala(), 0, 0, False), "reverso": (reverso(sala_g), .25, 0, False),
        "submerso": (submerso(), .22, 0, False), "acucar": (acucar(), .40, 0, False), "efervesce": (efervesce(), .12, 0, False),
        "esfarela": (esfarela(), .22, 0, False), "coracao": (coracao(), .14, 0, False), "tecido": (tecido(), .10, 0, False), "brilho": (brilho(), .60, 0, False),
        "broca": (broca(), .03, .30, False), "resina": (resina(), .03, .30, False), "luz": (luz(), .04, .30, False),
        "passagens": (passagens(), .30, 0, False)}
    abaixa = curva([(0, 1), (4.5, 1), (9.7, 1), (10.2, .85), (16.4, .85), (17.0, .72), (20.4, .72), (21, .85), (22.8, .85), (23.2, .55),
                    (24.8, .55), (25.4, .85), (27.0, .85), (27.4, 1.05), (30, 1.05)])[:, None]
    nivel = {"sonda": 3, "sala": 5, "reverso": -4, "acucar": 6, "efervesce": 10, "brilho": 4, "broca": 2,
             "resina": 6, "luz": 3, "passagens": 2, "submerso": 1, "esfarela": 1, "pulso": 2}   # dB
    arco = curva([(0, 1), (3.6, 1), (4.4, .63), (8.6, .75), (9.5, 1), (16.8, 1), (17.3, 1.4), (20.3, 1.35), (21, 1), (23, 1), (30, 1)])[:, None]
    out = {}
    for k, (x, a, b, mus) in d.items():
        if mus:
            x = x * abaixa
        x = x * db(nivel.get(k, 0))
        if k in ("colchao", "piano", "reverso", "submerso", "passagens"):
            x = x * arco
        y = x.copy()
        if a:
            y += a * reverbera(x, sala_g)
        if b:
            y += b * reverbera(x, clin)
        out[k] = y
    return out

def masteriza(mix):
    x = signal.sosfiltfilt(signal.butter(2, 24, "highpass", fs=SR, output="sos"), mix, axis=0)
    fade = curva([(0, 0), (.02, 1), (28.9, 1), (29.97, 0), (30.0, 0)])[:, None]
    x = x * fade
    g = 1.0
    for _ in range(5):
        y, red = limita(x * g, db(TETO_DBTP))
        g *= db(ALVO_LUFS - lufs(y))
    y, red = limita(x * g, db(TETO_DBTP))
    return y, g, red

def main():
    destino = sys.argv[1] if len(sys.argv) > 1 else "build/som.wav"
    y, g, red = masteriza(sum(pistas().values()))
    r = rng("dither")
    d = (r.random(y.shape) - r.random(y.shape)) * (np.abs(y) > 0)
    pcm = np.clip(np.round(y * 32767 + d), -32768, 32767).astype("<i2")
    pcm[0] = pcm[-1] = 0
    assert pcm.shape == (N, 2)
    with wave.open(destino, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    print(f"{destino}: {N / SR:.3f} s, {lufs(y):.2f} LUFS, ganho {20 * np.log10(g):.1f} dB, limitador ate {20 * np.log10(red):.1f} dB")

if __name__ == "__main__":
    main()
