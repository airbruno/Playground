"""Corta uma narração gravada em falas e dá o instante de cada palavra, casando a transcrição com o texto conhecido."""
import difflib, re, subprocess
import numpy as np
SR = 44100
def norma(p): return re.sub(r'[^\w]', '', p.lower())
def fatia(mp3, falas):
    """falas: lista de textos, na ordem. Devolve [(audio, [inicio de cada palavra, em s, dentro do trecho])]."""
    au = np.frombuffer(subprocess.check_output(['ffmpeg', '-v', 'error', '-i', mp3, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-']), np.float32)
    from faster_whisper import WhisperModel
    x = np.frombuffer(subprocess.check_output(['ffmpeg', '-v', 'error', '-i', mp3, '-ac', '1', '-ar', '16000', '-f', 'f32le', '-']), np.float32)
    m = WhisperModel('small', device='cpu', compute_type='int8', cpu_threads=4)
    J = SR//100; env = np.sqrt(np.convolve(au[:len(au)//J*J]**2, np.ones(J)/J, 'same')[::J]); mudo = env < .012  # quadros de 10 ms
    pausas = [q for q in range(20, len(mudo)-20) if mudo[q-15:q+15].all()]; cortes = [0]   # blocos de ~10 s, cortados em pausas: o Whisper pula trechos longos
    for q in pausas: cortes += [q] if q-cortes[-1] > 900 else []
    cortes.append(len(mudo)); ouv = []
    for c0, c1 in zip(cortes, cortes[1:]): ouv += [(w.start+c0/100, w.word) for sg in m.transcribe(np.pad(x[c0*160:c1*160], (0, 8000)), language='pt', word_timestamps=True)[0] for w in sg.words]
    txt = [(i, p) for i, f in enumerate(falas) for p in f.split()]; ini = [None]*len(txt)
    for b in difflib.SequenceMatcher(None, [norma(p) for _, p in txt], [norma(w) for _, w in ouv], autojunk=False).get_matching_blocks():
        for k in range(b.size): ini[b.a+k] = ouv[b.b+k][0]
    print(mp3, f'{sum(v is not None for v in ini)}/{len(ini)} palavras reconhecidas')
    k = [i for i, v in enumerate(ini) if v is not None]; ini = np.interp(np.arange(len(ini)), k, [ini[i] for i in k])
    bordas = [0]
    for i in range(1, len(falas)):  # fronteira = centro do maior silêncio perto da primeira palavra da fala
        t = ini[next(j for j, (f, _) in enumerate(txt) if f == i)]; a, b = int((t-.9)*100), int((t+.45)*100); melhor = (0, t); ini_s = None
        for q in range(max(a, bordas[-1]+30), min(b, len(mudo))+1):
            if q < min(b, len(mudo)) and mudo[q]: ini_s = q if ini_s is None else ini_s
            elif ini_s is not None: melhor = max(melhor, (q-ini_s, (q+ini_s)/200)); ini_s = None
        if melhor[0] < 12: print('  atenção: pausa curta antes de', falas[i])
        bordas.append(int(melhor[1]*100))
    bordas.append(len(env)); sai = []
    for i in range(len(falas)):
        som = np.flatnonzero(~mudo[bordas[i]:bordas[i+1]])+bordas[i]; a, b = max(0, som[0]-3)/100, min(len(env), som[-1]+10)/100
        z = au[int(a*SR):int(b*SR)].copy(); n = int(.008*SR); z[:n] *= np.linspace(0, 1, n); z[-n:] *= np.linspace(1, 0, n)
        ws = [max(0., v-a) for v, (f, _) in zip(ini, txt) if f == i]; ws[0] = 0.; sai.append((z, ws))
    return sai
def grava(nome, x):
    import wave
    with wave.open(nome, 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(x/np.abs(x).max()*.95, -1, 1)*32000).astype('<i2').tobytes())
