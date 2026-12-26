#!/usr/bin/env python3
"""Narração com Piper (código aberto, offline). uso: narrar.py <voz.onnx> <saida.wav> <tempos.txt>"""
import subprocess, sys, wave
import numpy as np
from piper_tts import PiperVoice, SynthesisConfig
# só para a fala; as legendas ficam como estão
FALA = {'1518': 'mil quinhentos e dezoito', '1532': 'mil quinhentos e trinta e dois', '1999': 'mil novecentos e noventa e nove', '31 de': 'trinta e um de', '“': '', '”': ''}
voz = PiperVoice.load(sys.argv[1]); SR = voz.config.sample_rate; cfg = SynthesisConfig(length_scale=1.18)
cenas = {}
for l in subprocess.check_output(['./build/video', '--textos'], text=True).splitlines():
    c, k, a, b, s = l.split(' ', 4); cenas.setdefault(int(c), []).append((float(a), float(b), s))
trilha, tempos, base = [], [], 0.
for c, fs in cenas.items():
    t = .7; ini = []
    for i, (a, b, s) in enumerate(fs):
        for x, y in FALA.items(): s = s.replace(x, y)
        au = np.concatenate([p.audio_float_array for p in voz.synthesize(s, cfg)])
        som = np.flatnonzero(np.abs(au) > .01); au = au[max(0, som[0]-int(.03*SR)):som[-1]+int(.12*SR)]
        ini.append(t); trilha.append((base+t, au)); d = len(au)/SR; fim = i+1 == len(fs)
        t += max(d+(1.4 if fim else .6), .7*(b-a))
    dur = round(t*30)/30; tempos.append((dur, ini)); base += dur
mix = np.zeros(int(base*SR)+SR, np.float32)
for t, au in trilha: i = int(t*SR); mix[i:i+len(au)] += au
mix = mix[:int(base*SR)]
with wave.open(sys.argv[2], 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(mix, -1, 1)*32000).astype('<i2').tobytes())
with open(sys.argv[3], 'w') as f:
    for d, ini in tempos: f.write(' '.join(f'{x:.4f}' for x in [d]+ini)+'\n')
print(f'{base:.1f} s de vídeo, {sum(len(a) for _, a in trilha)/SR:.1f} s de fala')
