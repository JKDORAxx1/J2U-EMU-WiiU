#!/usr/bin/env python3
# Compara el decodificador WAV del motor de audio con ffmpeg (referencia) para varios códecs.
import subprocess, numpy as np, os, sys, wave
os.makedirs('audio/out', exist_ok=True)
def run(cmd): subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def readwav(p):
    w = wave.open(p, 'rb'); n = w.getnframes(); ch = w.getnchannels()
    a = np.frombuffer(w.readframes(n), dtype='<i2').reshape(-1, ch); return a, w.getframerate()
cases = [  # nombre, codec, canales, rate, extra
    ('pcm16m', 'pcm_s16le', 1, 22050, []), ('pcm16s', 'pcm_s16le', 2, 44100, []),
    ('pcm8m', 'pcm_u8', 1, 11025, []), ('pcm8s', 'pcm_u8', 2, 8000, []),
    ('pcm24', 'pcm_s24le', 1, 22050, []), ('pcm32', 'pcm_s32le', 2, 22050, []), ('f32', 'pcm_f32le', 1, 22050, []),
    ('alaw', 'pcm_alaw', 1, 8000, []), ('ulaw', 'pcm_mulaw', 1, 8000, []),
    ('ima_m', 'adpcm_ima_wav', 1, 22050, []), ('ima_s', 'adpcm_ima_wav', 2, 44100, []), ('ima_m4k', 'adpcm_ima_wav', 1, 11025, ['-block_size', '512']),
    ('ms_m', 'adpcm_ms', 1, 22050, []), ('ms_s', 'adpcm_ms', 2, 44100, []),
]
bad = 0
for name, codec, ch, rate, extra in cases:
    src = f'audio/out/{name}.wav'
    lav = f'sine=frequency=440:duration=0.6:sample_rate={rate}'
    af = 'pan=stereo|c0=c0|c1=0.5*c0' if ch == 2 else 'anull'
    run(['ffmpeg', '-y', '-f', 'lavfi', '-i', lav, '-af', af, '-ac', str(ch), '-c:a', codec] + extra + [src])
    ref = f'audio/out/{name}_ref.wav'
    run(['ffmpeg', '-y', '-i', src, '-c:a', 'pcm_s16le', ref])
    outp = f'audio/out/{name}_mine.wav'
    r = subprocess.run(['./audiotest', src, outp, '1', '10', str(rate)], capture_output=True, text=True)
    if r.returncode != 0: print(f'FALLO {name}: {r.stderr.strip()}'); bad += 1; continue
    a, ra = readwav(ref); b, rb = readwav(outp)
    assert ra == rate and rb == rate, (ra, rb)
    if ch == 1: b = b[:, :1]                       # mono: mi salida duplica L/R
    else: b = b[:, :2]
    n = min(len(a), len(b)); a = a[:n].astype(float); b = b[:n].astype(float)
    # la salida pasa por el limitador suave (solo por encima de 0.8): se compara solo por debajo
    err = np.abs(a - b)
    m = np.abs(a) < 0.75 * 32768
    mx = err[m].max() if m.any() else 0
    lenok = abs(len(a) - len(b)) <= 2
    status = 'OK ' if (mx <= 2 and lenok) else 'MAL'
    if status == 'MAL': bad += 1
    print(f'{status} {name:8s} frames ref={len(a)} mio={len(b)} errmax={mx:.0f} pico={np.abs(a).max():.0f}')
sys.exit(1 if bad else 0)
