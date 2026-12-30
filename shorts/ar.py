#!/usr/bin/env python3
"""Ajusta o roteiro do ar-condicionado à narração. uso: ar.py 1|2 -> build/ar<parte>.{wav,tempos,dur}"""
import math, os, sys
import numpy as np
os.chdir(os.path.dirname(os.path.abspath(__file__))); from fatiar import SR, fatia, grava
P = int(sys.argv[1]); os.makedirs('build', exist_ok=True)
FALAS = {1: [(.3, 'Convencional, inverter ou dual inverter: qual ar-condicionado vale a pena para você?'),
 (5.6, 'Todos fazem a mesma coisa: tiram o calor de dentro e jogam para fora.'), (9.4, 'Quem faz a força, e gasta a energia, é o compressor.'),
 (13.6, 'No convencional, ele só liga no máximo ou desliga. Por isso, a temperatura sobe e desce.'), (18.6, 'Costuma ser mais barato na compra. É bom para quem usa pouco.'),
 (23.6, 'O inverter acelera para gelar e depois só mantém, girando devagar.'), (28.4, 'É bom para quem usa muitas horas por dia.'),
 (33.6, 'O dual inverter é um inverter com dois rotores. Um equilibra o outro, e ele vibra menos.'), (39., 'É bom para quem quer silêncio.'),
 (44.6, 'Em aparelhos de doze mil BTUs, a média cai de 66 para 42 quilowatts-hora por mês.'), (48.2, 'Mas não olhe só o nome. Veja na etiqueta quanto cada um gasta.'),
 (88.9, 'Resumindo.'), (90., 'Usa pouco? Convencional.'), (92., 'Muitas horas por dia? Inverter.'), (94., 'Quer silêncio? Dual inverter.'), (97.5, 'Falta escolher o formato. Veja na parte dois.')],
 2: [(.3, 'Janela, portátil ou split? O melhor formato de ar-condicionado depende do lugar.'),
 (52.6, 'O de janela tem tudo em uma caixa só.'), (56., 'É bom para quem já tem a abertura pronta na parede.'), (59.6, 'O portátil sopra o calor pela mangueira, mas o ar quente volta pelas frestas.'),
 (63.4, 'Ele rende menos, mas resolve para quem mora de aluguel e não pode fazer obra.'), (67.6, 'No split, o compressor fica lá fora, e o barulho também.'), (70.9, 'É bom para quarto e sala.'),
 (74.6, 'O multi-split liga vários aparelhos a um único motor, do lado de fora.'), (77.9, 'É bom para quem tem pouco espaço na área externa.'), (81.6, 'O cassete fica no forro e espalha o ar para quatro lados.'), (84.9, 'É bom para salões e lojas.'),
 (88.9, 'Resumindo.'), (89.8, 'Quarto ou sala? Split.'), (91.1, 'Vão pronto na parede? Janela.'), (92.4, 'Sem obra? Portátil.'), (93.7, 'Vários quartos? Multi-split.'), (95., 'Salão com forro? Cassete.'), (97.5, 'E o motor? Convencional ou inverter, está na parte um.')]}[P]
A, B = {1: (52., 88.), 2: (5., 52.)}[P]                       # o trecho [A, B] do roteiro não aparece nesta parte
r = .3; tab, trilha = [(0., 0.), (r, r)], []
for i, ((t, _), (au, _)) in enumerate(zip(FALAS, fatia(f'voz/ar_{"motor" if P == 1 else "formato"}.mp3', [f for _, f in FALAS]))):
    px = FALAS[i+1][0] if i+1 < len(FALAS) else 100.; pula = t < A <= px; vao = px-t-(B-A)*pula; d = len(au)/SR; trilha.append((r, au)); r0 = r
    r += max(d+(.3 if px != 100 else .6), .62*vao)
    if px == 100.: r = math.ceil(r)
    if pula: rj = r0+(r-r0)*(A-t)/vao; tab += [(rj, A-.0005), (rj, B)]
    tab.append((r, px)); print(f'{r0:6.2f} fala {d:4.2f} s, trecho x{(r-r0)/vao:.2f}  {FALAS[i][1]}')
mix = np.zeros(int(r*SR)+1, np.float32)
for a, au in trilha: k = int(a*SR); n = min(len(au), len(mix)-k); mix[k:k+n] += au[:n]
grava(f'build/ar{P}.wav', mix); open(f'build/ar{P}.tempos', 'w').write(''.join(f'{a:.4f} {b:.4f}\n' for a, b in tab)); open(f'build/ar{P}.dur', 'w').write(str(int(r))); print('duração', r)
