#!/usr/bin/env python3
"""Narração e tempos da versão macro. uso: narrar_macro.py <voz.onnx>
Gera build/macro_voz.wav, build/macro_leg.txt (início fim destaque texto) e shaders/macro_tempos.glsl.
'|' separa blocos de legenda; '/' separa blocos e corta para outro plano; '*' = amarelo."""
import subprocess, sys, wave
import numpy as np
from piper_tts import PiperVoice, SynthesisConfig
PLANOS = [
 ('*Cárie|não começa|com um *buraco.', .25),
 ('*Bactérias|grudadas|no dente|transformam|açúcar|em *ácido.', .25),
 ('O esmalte|perde minerais|e surge uma|*mancha branca.', .3),
 ('Nessa fase,|*flúor|e controle|da placa|podem parar|a lesão,|*sem broca.', .3),
 ('Se continuar,|a superfície|*quebra|e a cárie|avança|pela *dentina.', .3),
 ('O *dentista|limpa, seca|e examina|o dente.', .2),
 ('A *radiografia|mostra|a profundidade.', .35),
 ('*Teste de frio:|a dor|passa logo?|O nervo pode|ser *preservado.', .3),
 ('*Dor espontânea?|Pode precisar|de *canal.', .4),
 ('Na cavidade,|ele *limpa bem|as paredes.', .2),
 ('No fundo,|*preserva dentina|para não expor|o *nervo.', .35),
 ('*Isola|o dente,/aplica *ácido,/*adesivo/e *resina,|e endurece|com *luz.', .3),
 ('Ajusta|a *mordida|e dá *polimento.', .3),
 ('A restauração|fecha o buraco,|mas *não cura|a doença.', .3),
 ('Escove|com *flúor|ao acordar|e após todas|as *refeições,/menos *açúcar/e *retorno.', .7)]
voz = PiperVoice.load(sys.argv[1]); SR = voz.config.sample_rate; cfg = SynthesisConfig(length_scale=.98)
t, S, trilha, leg = 0., [], [], []
for txt, pausa in PLANOS:
    S.append(t); fala = txt.replace('|', ' ').replace('/', ' ').replace('*', ''); au = np.concatenate([p.audio_float_array for p in voz.synthesize(fala, cfg)])
    som = np.flatnonzero(np.abs(au) > .012); au = au[max(0, som[0]-int(.02*SR)):som[-1]+int(.08*SR)]; t0 = t+.10; trilha.append((t0, au)); t = round((t0+len(au)/SR+pausa)*30)/30
S.append(t)
mix = np.zeros(int(t*SR)+1, np.float32)
for a, au in trilha: k = int(a*SR); n = min(len(au), len(mix)-k); mix[k:k+n] += au[:n]
with wave.open('build/macro_voz.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(mix/np.abs(mix).max()*.95, -1, 1)*32000).astype('<i2').tobytes())
# instante de cada palavra pela transcrição, casada em ordem com o texto conhecido
from faster_whisper import WhisperModel
m = WhisperModel('small', device='cpu', compute_type='int8', cpu_threads=4)
CORTES = []
for i, (txt, _) in enumerate(PLANOS):
    corta = [False]+[c == '/' for c in txt if c in '|/']; txt = txt.replace('/', '|')
    t0, au = trilha[i]; d = len(au)/SR; x = np.interp(np.arange(0, d, 1/16000), np.arange(len(au))/SR, au).astype(np.float32); x = np.concatenate([np.zeros(4800, np.float32), x, np.zeros(8000, np.float32)])
    ws = [w for s in m.transcribe(x, language='pt', word_timestamps=True, initial_prompt=txt.replace('|', ' ').replace('*', ''))[0] for w in s.words]; bl = txt.split('|'); n = [len(b.split()) for b in bl]; ini = []
    letras = np.cumsum([0]+[len(b) for b in bl]); est = [t0+d*l/letras[-1] for l in letras[:-1]]
    for k in range(len(bl)): j = sum(n[:k]); ini.append(t0+max(0, ws[j].start-.3) if len(ws) == sum(n) and j < len(ws) else est[k])
    ini[0] = t0-.03; CORTES += [round((ini[k]-.05)*30)/30 for k in range(len(bl)) if corta[k]]; print(f'{S[i]:6.2f} {d:.2f}s', 'ok ' if len(ws) == sum(n) else 'est', ' '.join(w.word.strip() for w in ws))
    for k, b in enumerate(bl): leg.append((ini[k], ini[k+1] if k+1 < len(bl) else t0+d+.08, int('*' in b), b.replace('*', '').upper()))
S = sorted(S+CORTES)
for k in range(1, len(S)-1): S[k] = round(max(S[k], S[k-1]+.7)*24)/24                # nenhum plano com menos de 0,7 s; cortes em quadros inteiros
S[-1] = t = round(S[-1]*24)/24
open('build/macro_leg.txt', 'w').write(''.join(f'{a:.3f} {b:.3f} {c} {s}\n' for a, b, c, s in leg))
open('shaders/macro_tempos.glsl', 'w').write('// gerado por narrar_macro.py: início de cada plano (s)\n'+f'const float S[{len(S)}]=float[]({",".join(f"{x:.4f}" for x in S)});\n')
print('duração', round(t, 3), 'quadros', round(t*24))
