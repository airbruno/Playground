#!/usr/bin/env python3
"""Varia as hipóteses do balanço de 24 h e compara as melhores posições. Uso: sensibilidade.py <dir>"""
import copy, sys
import balanco as B
N = ['sem_ventilador', 'varanda_p_dentro', 'dorm_janela_p_fora', 'areaserv_p_dentro']
print(f"{'hipótese':44s}" + ''.join(f"{n:>21s}" for n in N) + '   (média 24 h / 21h-7h)')
def linha(nome):
    r = [B.dia(B.casos[n], 'esperto') for n in N]
    print(f"{nome:44s}" + ''.join(f"{x[0]:14.2f}/{x[1]:.2f} " for x in r))
linha('referência')
for var, vals in dict(RC=(.8e6, 2.2e6), UA=(15., 70.), Q_INF=(5., 60.), K=(.6, 1.5)).items():
    v0 = getattr(B, var)
    for v in vals: setattr(B, var, v); linha(f'{var} = {v:g} (ref. {v0:g})')
    setattr(B, var, v0)
c0 = copy.deepcopy(B.casos)
for f in (0., .5):
    for n in N[1:]:
        # reduz o ganho de convecção nas paredes causado pelo ventilador, mantendo a vazão do CFD
        B.casos[n]['hA'] = c0['sem_ventilador']['hA']+f*(c0[n]['hA']-c0['sem_ventilador']['hA'])
    linha(f'ganho de convecção do ventilador x {f:g}')
for n in N: B.casos[n].update(c0[n])
print('hA (W/K):', {n: round(B.casos[n]['hA']) for n in N})
