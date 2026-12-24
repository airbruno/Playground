#!/usr/bin/env python3
"""Balanço térmico de 24 h da sala (estar/jantar + cozinha) com o clima real do dia.

Cada caso do CFD fornece a vazão efetiva de ar externo na sala e a troca de calor com as
paredes. O dia é repetido até ficar periódico. Uso: balanco.py <dir_varredura> [Tw] [To] [saida_ranking melhor_caso]"""
import csv, glob, math, os, sys
D = sys.argv[1]; TW = float(sys.argv[2]) if len(sys.argv) > 2 else 27.; TO = float(sys.argv[3]) if len(sys.argv) > 3 else 21.5
RHOCP = 1.08*1006                  # ar a 925 hPa
AREA, VOL = 114., 60.              # superfície interna e volume (m², m³)
K, RC, L, N = 1.0, 1.5e6, .07, 5   # meia parede/laje de alvenaria ou concreto
UA = 35.                           # vidro + parede externa fechados, W/K
Q_INF = 20.                        # infiltração com tudo fechado, m³/h
FAN_W = 70.
aqui = os.path.dirname(os.path.abspath(__file__))
W = list(csv.DictReader(l for l in open(aqui+'/dados/atibaia_2026-12-23.csv') if l[0] != '#'))
def clima(h, c):
    i = int(h) % 24; f = h-int(h); return float(W[i][c])*(1-f)+float(W[(i+1) % 24][c])*f

pos = {}
for l in [x for f in sorted(glob.glob(aqui+'/casos*.txt')) for x in open(f)]:
    p = l.split()
    if p and p[0] != '#': pos[p[0]] = [float(x) for x in p[1:]]
def na_sala(nome):
    p = pos.get(nome); return bool(p) and p[0] > 5.4 and p[1] > 3.05
casos = {}
for f in glob.glob(D+'/*.txt'):
    s = open(f).read().split()
    if not s: continue
    v = {s[i]: float(s[i+1]) for i in range(1, len(s)-1, 2)}
    g = FAN_W if na_sala(s[0]) else 0.; dT = v['Tsala']-TO
    # o CFD usa rho*cp de 1,17 kg/m³ nas parcelas de calor; a vazão sai da mesma constante
    casos[s[0]] = dict(Q=(v['calorSala']+g)/(1.17*1006*dT)*3600, hA=v['calorSala']/(TW-v['Tsala']), T=v['Tsala'], U=v['U'], g=g, sai=v['calorSai'], par=v['calorPar'])
base = casos['sem_ventilador']; dT0 = base['T']-TO

def dia(caso, modo):
    """modo: 'sempre' = janelas abertas 24 h; 'esperto' = abre e liga só com a rua mais fria que as paredes."""
    dt = 60.; dx = L/N; Tm = [26.]*N; Ta = 26.; anterior = None
    for rep in range(40):
        s = 0.; hist = []; on_h = 0
        for i in range(1440):
            h = i/60; To = clima(h, 'temp_c'); ab = modo == 'sempre' or To < Tm[0]-.3
            dT = abs(Ta-To); q0 = base['Q']*math.sqrt(dT/dT0); com = caso is not base
            if ab:
                q = math.sqrt(q0*q0+caso['Q']**2-base['Q']**2) if caso['Q'] > base['Q'] else q0*caso['Q']/base['Q']
                hA = max(caso['hA'], base['hA'])if com else base['hA']; g = caso['g']; on_h += 1/60
            else: q, hA, g = Q_INF, base['hA'], 0.
            G = clima(h, 'global_wm2'); dif = clima(h, 'difusa_wm2')
            ganho = 100+(150 if h >= 19 or h < 7 else 0)+g+5.3*.8*.4*(dif/2+.1*G)
            m = q/3600*RHOCP+UA
            Ta = (m*To+hA*Tm[0]+ganho)/(m+hA)     # ar em regime (constante de tempo de minutos)
            f = [hA/AREA*(Ta-Tm[0])]+[K/dx*(Tm[j]-Tm[j+1]) for j in range(N-1)]+[0.]
            for j in range(N): Tm[j] += dt*(f[j]-f[j+1])/(RC*dx)
            s += Ta; hist.append((h, To, Ta, Tm[0], ab))
        media = s/1440
        if anterior is not None and abs(media-anterior) < 1e-4: break
        anterior = media
    noite = [x[2] for x in hist if x[0] >= 21 or x[0] < 7]
    return media, sum(noite)/len(noite), max(x[2] for x in hist), on_h, hist, sum(Tm)/N

ROTULO = dict(l.rstrip('\n').split('=', 1) for l in open(aqui+'/dados/rotulos.txt') if '=' in l)
def exporta(arq, melhor):
    a = dia(casos['sem_ventilador'], 'esperto'); b = dia(casos[melhor], 'esperto')
    with open(arq, 'w') as f:
        for i in range(0, 1440, 5): f.write(f"H {a[4][i][0]:.4f} {a[4][i][1]:.3f} {a[4][i][2]:.3f} {b[4][i][2]:.3f} {int(b[4][i][4])}\n")
        for n, c in casos.items():
            if n not in ROTULO: continue
            r = dia(c, 'esperto'); p = pos.get(n) or [0]*6
            f.write(f"R {int(n == melhor)} {' '.join(map(str, p))} {r[0]:.3f} {r[1]:.3f} {r[2]:.3f} {c['Q']:.0f} {ROTULO[n]}\n")

if __name__ == '__main__':
    print(f"{'caso':24s} {'Qef m3/h':>8s} {'T cfd':>6s} {'vel':>5s} | {'24h sempre':>10s} | {'24h esperto':>11s} {'noite':>6s} {'max':>6s} {'horas':>5s}")
    L_ = []
    for n, c in casos.items():
        a = dia(c, 'sempre'); b = dia(c, 'esperto'); L_.append((b[0], n, c, a, b))
    for _, n, c, a, b in sorted(L_, key=lambda x: x[0]):
        print(f"{n:24s} {c['Q']:8.0f} {c['T']:6.2f} {c['U']:5.2f} | {a[0]:10.2f} | {b[0]:11.2f} {b[1]:6.2f} {b[2]:6.2f} {b[3]:5.1f}  Tparede {b[5]:.2f}")
    if len(sys.argv) > 5: exporta(sys.argv[4], sys.argv[5])
