#!/usr/bin/env python3
"""O que fazer de dia: variações do balanço de 24 h. Uso: dia_quente.py <dir_varredura>
sol = fração do ganho solar (5.3*.8*.4 já supõe vidro com cortina parcial); ac = temperatura do termostato das 10h às 19h."""
import math
import balanco as B
def dia(caso, sempre=False, sol=1., infil=20., extra=0., evap=0., ac=None):
    b, N = B.base, B.N; dx = B.L/N; Tm = [26.]*N; Ta = 26.; ant = None
    for rep in range(60):
        H = []; E = 0.
        for i in range(1440):
            h = i/60; To = B.clima(h, 'temp_c'); ab = sempre or To < Tm[0]-.3; dT = abs(Ta-To)
            q0 = b['Q']*math.sqrt(dT/B.dT0); frio = 0.; fonte = To
            if ab: q = math.sqrt(q0*q0+max(caso['Q']**2-b['Q']**2, 0)); hA = max(caso['hA'], b['hA'])
            else:
                q, hA = infil, b['hA']
                if evap and 9 <= h < 19:      # climatizador com ar externo, janela entreaberta
                    ur = B.clima(h, 'umid_pct')
                    Tu = To*math.atan(.151977*(ur+8.313659)**.5)+math.atan(To+ur)-math.atan(ur-1.676331)+.00391838*ur**1.5*math.atan(.023101*ur)-4.686035
                    q = evap; fonte = To-.7*(To-Tu)
            G = B.clima(h, 'global_wm2'); d = B.clima(h, 'difusa_wm2')
            g = 100+(150 if h >= 19 or h < 7 else 0)+extra+sol*5.3*.8*.4*(d/2+.1*G)
            mq = q/3600*B.RHOCP; Ta = (mq*fonte+B.UA*To+hA*Tm[0]+g)/(mq+B.UA+hA)
            if ac and 10 <= h < 19 and Ta > ac: frio = (Ta-ac)*(mq+B.UA+hA); Ta = ac
            E += frio/60; f = [hA/B.AREA*(Ta-Tm[0])]+[B.K/dx*(Tm[j]-Tm[j+1]) for j in range(N-1)]+[0.]
            for j in range(N): Tm[j] += 60*(f[j]-f[j+1])/(B.RC*dx)
            H.append((h, Ta, frio))
        m = sum(x[1] for x in H)/1440
        if ant is not None and abs(m-ant) < 1e-4: break
        ant = m
    D = [x for x in H if 9 <= x[0] < 19]
    return sum(x[1] for x in D)/len(D), max(x[1] for x in D), m, max(x[2] for x in H), E/1000
s, d = B.casos['sem_ventilador'], B.casos['dorm_janela_p_fora']
def L(n, *a, **k): r = dia(*a, **k); print(f"{n:58s} dia {r[0]:.2f} max {r[1]:.2f} 24h {r[2]:.2f}  frio max {r[3]:.0f} W, {r[4]:.1f} kWh")
for k in (1., 3.):
    print(f'-- sol x{k:g}')
    L('janelas abertas o dia todo, sem ventilador', s, True, sol=k)
    L('fecha de dia, sem ventilador', s, sol=k)
    L('fecha de dia + ventilador à noite', d, sol=k)
    L('  idem + ventilador ligado na sala de dia (70 W)', d, sol=k, extra=70)
    L('  idem + sombra externa (-75% do sol)', d, sol=k*.25)
    L('  idem + sombra + frestas vedadas', d, sol=k*.25, infil=8)
    L('  idem + sombra + climatizador 500 m3/h', d, sol=k*.25, evap=500)
    L('  idem + sombra + ar-cond. a 25 C das 10h às 19h', d, sol=k*.25, ac=25.)
    L('  sem ventilador à noite, sem sombra, ar-cond. a 25 C', s, sol=k, ac=25.)
