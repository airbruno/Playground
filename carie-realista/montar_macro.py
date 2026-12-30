#!/usr/bin/env python3
"""Versão macro: junta os blocos, queima as legendas, sintetiza os efeitos e mistura com a voz.
uso: montar_macro.py <pasta_dos_blocos> [saida.mp4]"""
import glob, os, re, subprocess, sys, wave
import numpy as np
from PIL import Image, ImageDraw, ImageFont
D = sys.argv[1]; SAIDA = sys.argv[2] if len(sys.argv) > 2 else 'out/carie_macro.mp4'; W, H, FPS = 1080, 1920, 30
S = [float(x) for x in re.search(r'\]\((.*)\)', open('shaders/macro_tempos.glsl').read()).group(1).split(',')]; N = round(S[-1]*FPS)
LEG = [(float(a), float(b), int(c), t.strip()) for a, b, c, t in (l.split(' ', 3) for l in open('build/macro_leg.txt'))]
# ---------- som ----------
SR = 48000; n = int(N/FPS*SR); fx = np.zeros(n); r = np.random.default_rng(3)
def poe(t, s, g=1.):
    k = int(t*SR); s = s[max(0, -k):]; k = max(k, 0); m = min(len(s), n-k)
    if m > 0: fx[k:k+m] += g*s[:m]
def faixa(x, a, b): F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1/SR); return np.fft.irfft(F/(1+(a/np.maximum(f, 1))**4)/(1+(f/b)**4), len(x))
def eixo(d): return np.arange(int(d*SR))/SR
def sopro(d, a, b): x = eixo(d); return faixa(r.standard_normal(len(x)), a, b)*np.sin(np.pi*x/d)**2
def pancada(f=70, d=.28): x = eixo(d); return np.sin(2*np.pi*(f*x+f*.06*(1-np.exp(-x*30))))*np.exp(-x*16)+.25*faixa(r.standard_normal(len(x)), 800, 5000)*np.exp(-x*90)
def bolha(f=500): x = eixo(.09); return np.sin(2*np.pi*(f*x+f*4*x*x))*np.exp(-x*45)*np.minimum(1, x*400)
def cubo(): x = eixo(.16); return (faixa(r.standard_normal(len(x)), 1800, 8000)*np.exp(-x*55)+.5*np.sin(2*np.pi*310*x)*np.exp(-x*60))
for t in S[1:-1]: poe(t-.10, sopro(.24, 500, 5000), .35)              # corte
poe(S[0]+.0, sopro(.7, 300, 3000), .3); poe(S[0]+.72, cubo(), 1.); poe(S[0]+.72, pancada(95), .5)
poe(S[1]+.58, cubo(), .8); [poe(S[1]+.05+i*.045, bolha(380+60*(i*7 % 9)), .20) for i in range(12)]
[poe(S[1]+1.35+i*.055+r.uniform(0, .03), bolha(600+r.uniform(0, 700)), .16) for i in range(18)]; x = eixo(1.1); poe(S[1]+1.35, faixa(r.standard_normal(len(x)), 3000, 9000)*np.sin(np.pi*x/1.1), .16)
x = eixo(1.5); poe(S[2]+.2, faixa(r.standard_normal(len(x)), 3500, 11000)*np.sin(np.pi*x/1.5)**.5, .16)
for t in (.5, 1.05, 1.6, 2.1, 2.5): poe(S[3]+t, pancada(60, .3), .3); poe(S[3]+t, cubo(), .18)
[poe(S[4]+(k+.25+1/(2*np.pi))/2.1, pancada(52, .35), .95) for k in range(1, 4)]
poe(S[5]+.02, pancada(48, .6), 1.2); poe(S[5]+.1, sopro(.45, 200, 2500), .5)
x = eixo(S[7]-S[6]); f = 780+60*np.sin(x*7)-130*np.clip((x-.4)*4, 0, 1); fase = 2*np.pi*np.cumsum(f)/SR; poe(S[6], (np.sin(fase)+.4*np.sin(2*fase)+.2*np.sin(3*fase)+.5*faixa(r.standard_normal(len(x)), 2000, 7000))*np.minimum(1, x*6)*np.clip((x[-1]-x)*12, 0, 1), .07)
poe(S[7]+.1, sopro(.7, 200, 1400), .35); x = eixo(.10); [poe(S[7]+1.02+k*.13, np.sin(2*np.pi*1950*x)*np.sin(np.pi*x/.1), .12) for k in range(2)]
x = eixo(1.8); poe(S[8]+.2, faixa(r.standard_normal(len(x)), 1800, 8000)*np.abs(np.sin(x*8.5+1.7))**1.5*np.clip((1.8-x)*6, 0, 1)*np.minimum(1, x*8), .30)
poe(S[9]+.25, sopro(.8, 300, 3000), .35); poe(S[-1]-.18, pancada(80, .2), .5)
fx /= np.abs(fx).max()
with wave.open('build/macro_voz.wav') as w: vr = w.getframerate(); v = np.frombuffer(w.readframes(w.getnframes()), '<i2')/32768
v = np.interp(np.arange(n)/SR, np.arange(len(v))/vr, v, right=0); env = np.convolve(np.abs(v), np.ones(2400)/2400, 'same'); fx *= 1-.45*np.clip(env*12, 0, 1)
mix = v*.9+fx*.42; pan = .12*fx*np.sin(np.arange(n)/SR*2); est = np.stack([mix+pan, mix-pan], 1); est /= np.abs(est).max()*1.05
with wave.open('build/macro_mix.wav', 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((est*32000).astype('<i2').tobytes())
# ---------- legendas ----------
FONTE = 'fontes/ArchivoBlack-Regular.ttf'
def legenda(t, cor, esc):
    s = round(78*esc); f = ImageFont.truetype(FONTE, s); im = Image.new('RGBA', (W, 200), (0, 0, 0, 0)); d = ImageDraw.Draw(im); b = round(9*esc)
    d.text((W/2+3, 105+6), t, font=f, anchor='ms', fill=(0, 0, 0, 150), stroke_width=b, stroke_fill=(0, 0, 0, 150)); d.text((W/2, 105), t, font=f, anchor='ms', fill=(242, 194, 48) if cor else (255, 255, 255), stroke_width=b, stroke_fill=(14, 12, 12)); assert d.textlength(t, font=f) < W*.86, t
    a = np.asarray(im).astype(np.float32); return a[..., :3], a[..., 3:]/255
cache = {}; Y = int(H*.70)-105
blocos = sorted(glob.glob(D+'/macro_*[0-9].mkv')); open(D+'/lista.txt', 'w').write(''.join(f"file '{os.path.abspath(b)}'\n" for b in blocos))
ent = subprocess.Popen(['ffmpeg', '-v', 'error', '-f', 'concat', '-safe', '0', '-i', D+'/lista.txt', '-vf', f'scale={W}:{H}:flags=lanczos,unsharp=5:5:0.45', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=subprocess.PIPE)
sai = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(FPS), '-i', '-', '-i', 'build/macro_mix.wav', '-vf', 'scale=out_color_matrix=bt709:out_range=tv', '-af', 'loudnorm=I=-14:TP=-1.2:LRA=5', '-ar', '48000', '-c:v', 'libx264', '-preset', 'medium', '-crf', '17', '-pix_fmt', 'yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', SAIDA], stdin=subprocess.PIPE)
for q in range(N):
    b = ent.stdout.read(W*H*3)
    if len(b) < W*H*3: print('faltam quadros a partir de', q); break
    im = np.frombuffer(b, np.uint8).reshape(H, W, 3).copy(); t = (q+.5)/FPS
    for a, e, c, tx in LEG:
        if a <= t < e:
            k = (tx, c, (.92, .98, 1.)[min(2, int((t-a)*FPS))])
            if k not in cache: cache[k] = legenda(*k)
            rgb, al = cache[k]; z = im[Y:Y+200].astype(np.float32); im[Y:Y+200] = (z+(rgb-z)*al+.5).astype(np.uint8)
    sai.stdin.write(im.tobytes())
sai.stdin.close(); sai.wait(); print('ok', SAIDA, N, 'quadros')
