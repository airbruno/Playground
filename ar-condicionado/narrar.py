#!/usr/bin/env python3
"""Narração offline com Piper. uso: narrar.py <voz.onnx> -> build/narracao.wav, build/tempos.txt, build/duracao.txt
Cada fala começa no instante do roteiro à esquerda; o trecho estica se a fala não couber."""
import math, sys, wave
import numpy as np
from piper_tts import PiperVoice, SynthesisConfig
FALAS = [
 (.3, 'Qual ar-condicionado comprar? São duas escolhas: o motor e o formato.'),
 (5.6, 'Todo ar-condicionado faz a mesma coisa: tira o calor de dentro e joga para fora.'),
 (9.4, 'Quem faz a força, e gasta a energia, é o compressor.'),
 (13.6, 'No convencional, ele só liga no máximo ou desliga. Por isso, a temperatura sobe e desce.'),
 (18.6, 'Costuma ser mais barato na compra. É bom para quem usa pouco.'),
 (23.6, 'O inverter acelera para gelar e depois só mantém, girando devagar.'),
 (28.4, 'É bom para quem usa muitas horas por dia.'),
 (33.6, 'O dual inverter é um inverter com dois rotores. Um equilibra o outro, e ele vibra menos.'),
 (39.0, 'É bom para quem quer silêncio.'),
 (44.6, 'Em aparelhos de doze mil bê tê us, a média cai de sessenta e seis para quarenta e dois quilowatts hora por mês.'),
 (48.2, 'Mas não olhe só o nome. Veja na etiqueta quanto cada um gasta.'),
 (52.6, 'Agora, o formato. O de janela tem tudo em uma caixa só.'),
 (56.0, 'É bom para quem já tem a abertura pronta na parede.'),
 (59.6, 'O portátil sopra o calor pela mangueira, mas o ar quente volta pelas frestas.'),
 (63.4, 'Ele rende menos, mas resolve para quem mora de aluguel e não pode fazer obra.'),
 (67.6, 'No splite, o compressor fica lá fora, e o barulho também.'),
 (70.9, 'É bom para quarto e sala.'),
 (74.6, 'O multi splite liga vários aparelhos a um único motor, do lado de fora.'),
 (77.9, 'É bom para quem tem pouco espaço na área externa.'),
 (81.6, 'O cassete fica no forro e espalha o ar para quatro lados.'),
 (84.9, 'É bom para salões e lojas.'),
 (88.9, 'Resumindo: o motor depende de quantas horas você usa. O formato depende do lugar.'),
 (97.6, 'E o seu, qual é?')]
voz = PiperVoice.load(sys.argv[1]); SR = voz.config.sample_rate; cfg = SynthesisConfig(length_scale=1.08)
tab, trilha, r = [(0., 0.), (FALAS[0][0], FALAS[0][0])], [], FALAS[0][0]
for i, (t, s) in enumerate(FALAS):
    au = np.concatenate([p.audio_float_array for p in voz.synthesize(s, cfg)]); som = np.flatnonzero(np.abs(au) > .01); au = au[max(0, som[0]-int(.03*SR)):som[-1]+int(.12*SR)]
    prox = FALAS[i+1][0] if i+1 < len(FALAS) else 100.; d = len(au)/SR
    trilha.append((r, au)); r += max(d+.5, .86*(prox-t))
    if prox == 100.: r = math.ceil(r)
    tab.append((r, prox)); print(f'{trilha[-1][0]:6.2f} fala {d:4.1f} s, trecho x{(tab[-1][0]-tab[-2][0])/(prox-t):.2f}  {s}')
mix = np.zeros(int(r*SR), np.float32)
for a, au in trilha: k = int(a*SR); mix[k:k+len(au)] += au
with wave.open('build/narracao.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(mix/np.abs(mix).max()*.9, -1, 1)*32000).astype('<i2').tobytes())
open('build/tempos.txt', 'w').write(''.join(f'{a:.4f} {b:.4f}\n' for a, b in tab)); open('build/duracao.txt', 'w').write(str(int(r))); print('duração', int(r))
