#!/usr/bin/env python3
"""Encaixa a narração nos vídeos de cárie já renderizados. uso: carie.py macro|realista -> build/carie_*.wav (e legendas, no macro)"""
import os, re, subprocess, sys
import numpy as np
os.chdir(os.path.dirname(os.path.abspath(__file__))); from fatiar import SR, fatia, grava; os.makedirs('build', exist_ok=True)
def acelera(z, k): return z if k < 1.01 else np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-af', f'atempo={k:.4f}', '-f', 'f32le', '-'], input=z.astype(np.float32).tobytes(), capture_output=True, check=True).stdout, np.float32)
def monta(nome, itens, fim):  # itens: (inicio, limite, audio, inicio das palavras); acelera até 12% o trecho que não couber; o resto empurra a fala seguinte
    mix = np.zeros(int(fim*SR)+1, np.float32); sai = []; livre = 0.
    for t, lim, z, ws in itens:
        t = max(t, livre); k = min(1.12, max(1., len(z)/SR/(lim-t))); y = acelera(z, k); a = int(t*SR); n = min(len(y), len(mix)-a); mix[a:a+n] += y[:n]; livre = t+len(y)/SR+.06; sai.append((t, k, livre-.06)); print(f'{t:6.2f}-{livre-.06:6.2f} limite {lim:6.2f} ritmo {k:.2f}')
    grava(f'build/carie_{nome}.wav', mix); return sai
if sys.argv[1] == 'macro':
    src = open('../carie-realista/narrar_macro.py').read(); PL = eval(re.search(r'PLANOS = (\[.*?\])\nvoz', src, re.S).group(1))
    S = [float(x) for x in re.search(r'\]\((.*)\)', open('../carie-realista/shaders/macro_tempos.glsl').read()).group(1).split(',')]
    pd = [p for txt, _ in PL for p in txt.split('/')]; assert len(pd) == len(S)-1
    cortes = fatia('voz/carie_macro.mp3', [p.replace('|', ' ').replace('*', '') for p in pd])
    pos = monta('macro', [(S[i]+.06, S[i+1]-(.35 if i == len(pd)-1 else .02), z, w) for i, (z, w) in enumerate(cortes)], S[-1])
    with open('build/carie_macro.leg', 'w') as f:
        for x, (p, (_, ws), (t, k, e)) in enumerate(zip(pd, cortes, pos)):
            e = min(e+.08, pos[x+1][0]) if x+1 < len(pos) else e+.08
            j = 0; bl = p.split('|'); ini = []
            for b in bl: ini.append(t+ws[j]/k); j += len(b.split())
            for q, b in enumerate(bl): f.write(f'{ini[q]:.3f} {ini[q+1] if q+1 < len(bl) else e:.3f} {int("*" in b)} {b.replace("*", "").upper()}\n')
else:
    T = [(.3, 'O que é a cárie?'), (2.75, 'Antes do buraco, o dente é sadio.'), (5., 'Bactérias da placa transformam açúcar em ácido.'), (9.3, 'O ácido dissolve o esmalte, que perde minerais.'), (13.3, 'Na dentina, mais macia, a cárie avança mais rápido.'),
     (17.3, 'Perto do nervo, o dente pode doer.'), (20.5, 'Se inflamar, pode precisar de canal.'), (22.95, 'O dentista remove a cárie.'), (25.25, 'E fecha o buraco com resina.'), (27.1, 'Para evitar: flúor e menos açúcar.')]
    c = fatia('voz/carie_realista.mp3', [f for _, f in T]); monta('realista', [(t, (T[i+1][0] if i+1 < len(T) else 29.75)-.05, *c[i]) for i, (t, _) in enumerate(T)], 30.)
