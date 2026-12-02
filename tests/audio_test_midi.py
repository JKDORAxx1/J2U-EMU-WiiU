#!/usr/bin/env python3
# Pruebas del sintetizador MIDI y de las secuencias de tonos: genera archivos, los renderiza y analiza la salida.
import struct, subprocess, numpy as np, os, sys, wave
os.makedirs('audio/out', exist_ok=True)
fails = 0
def check(cond, msg):
    global fails
    print(('OK  ' if cond else 'MAL ') + msg)
    if not cond: fails += 1
def vlq(n):
    b = [n & 0x7F]; n >>= 7
    while n: b.append((n & 0x7F) | 0x80); n >>= 7
    return bytes(reversed(b))
def track(events):                       # events: (tick, bytes)
    events = sorted(events, key=lambda e: e[0]); out = b''; last = 0
    for t, d in events: out += vlq(t - last) + d; last = t
    out += vlq(0) + b'\xff\x2f\x00'
    return b'MTrk' + struct.pack('>I', len(out)) + out
def smf(tracks, tpq=480, fmt=1):
    return b'MThd' + struct.pack('>IHHH', 6, fmt, len(tracks), tpq) + b''.join(tracks)
def render(path, loops=1, maxsec=30, rate=48000, tone=False):
    out = path.replace('.mid', '').replace('.bin', '') + '_out.wav'
    r = subprocess.run(['./audiotest', path, out, str(loops), str(maxsec), str(rate)] + (['tone'] if tone else []), capture_output=True, text=True)
    if r.returncode != 0: return None, r.stderr
    w = wave.open(out, 'rb'); a = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').reshape(-1, 2).astype(float) / 32768
    return a, rate
def dom_freq(x, rate):
    x = x * np.hanning(len(x)); sp = np.abs(np.fft.rfft(x, 1 << 16)); k = sp.argmax(); return k * rate / (1 << 16)
def hz(n): return 440 * 2 ** ((n - 69) / 12)

# ---- 1) piano + cuerdas + batería, con cambio de tempo ----
TPQ = 480   # 120 bpm -> 1 negra = 0.5 s
t0 = track([(0, b'\xff\x51\x03\x07\xa1\x20')])                       # 500000 us
notes = []
for i, n in enumerate([60, 64, 67, 72]):                              # C4 E4 G4 C5, una por negra
    notes += [(i * TPQ, bytes([0xC0, 0]) if i == 0 else b'', ), ]
ev = [(0, bytes([0xC0, 0]))]
for i, n in enumerate([60, 64, 67, 72]):
    ev += [(i * TPQ, bytes([0x90, n, 100])), (i * TPQ + TPQ - 20, bytes([0x80, n, 0]))]
ev += [(0, bytes([0xC1, 48])), (4 * TPQ, bytes([0x91, 57, 90])), (6 * TPQ, bytes([0x81, 57, 0]))]    # cuerdas A3 de 2.0 s a 3.0 s
dr = []
for i in range(4): dr += [(i * TPQ, bytes([0x99, 36, 110])), (i * TPQ + TPQ // 2, bytes([0x99, 42, 80]))]
dr += [(TPQ, bytes([0x99, 38, 110])), (3 * TPQ, bytes([0x99, 38, 110]))]
f = smf([t0, track(ev), track(dr)]); open('audio/out/t1.mid', 'wb').write(f)
a, rate = render('audio/out/t1.mid')
check(a is not None, 'MIDI 1 se renderiza')
m = a.mean(axis=1)
dur = len(a) / rate
check(abs(dur - (3.0 + 0.3)) < 0.1, f'duración = canción 3.0 s + cola 0.3 s (obtenida {dur:.2f})')
check(np.isfinite(a).all() and np.abs(a).max() <= 1.0, f'sin NaN ni recorte (pico {np.abs(a).max():.2f})')
# frecuencias dominantes en la mitad final de cada negra (la batería se queda en graves/ruido; la nota domina entre 150 y 2000 Hz)
for i, n in enumerate([60, 64, 67, 72]):
    seg = m[int((i * 0.5 + 0.12) * rate):int((i * 0.5 + 0.45) * rate)]
    sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), 1 << 16)); fr = np.arange(len(sp)) * rate / (1 << 16)
    band = (fr > 200) & (fr < 1500); f0 = fr[band][sp[band].argmax()]
    check(abs(f0 - hz(n)) / hz(n) < 0.02 or abs(f0 - 2 * hz(n)) / hz(n) < 0.02 or abs(f0 - 3 * hz(n)) / hz(n) < 0.02 or abs(f0 - hz(n) / 1) < 6,
          f'nota {n}: pico {f0:.1f} Hz (fundamental {hz(n):.1f})')
# cuerdas A3 (220 Hz): debe haber energía a 220 Hz entre 2.2 y 3.0 s
seg = m[int(2.3 * rate):int(2.9 * rate)]; sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), 1 << 16)); fr = np.arange(len(sp)) * rate / (1 << 16)
band = (fr > 100) & (fr < 450); f0 = fr[band][sp[band].argmax()]
check(abs(f0 - 220) < 5, f'cuerdas A3: {f0:.1f} Hz')
# batería: el bombo en t=0 debe tener energía < 150 Hz
seg = m[0:int(0.12 * rate)]; sp = np.abs(np.fft.rfft(seg, 1 << 14)); fr = np.arange(len(sp)) * rate / (1 << 14)
check(sp[(fr < 150)].sum() > 0.3 * sp.sum(), 'bombo con energía en graves')
# la caja (t=0.5) debe aportar ruido de banda ancha -> energía > 2 kHz
seg = m[int(0.5 * rate):int(0.58 * rate)]; sp = np.abs(np.fft.rfft(seg, 1 << 14)); fr = np.arange(len(sp)) * rate / (1 << 14)
check(sp[fr > 2000].sum() > 0.1 * sp.sum(), 'caja con ruido de banda ancha')
# no hay silencio entre notas
rms = [np.sqrt((m[int(k * 0.25 * rate):int((k * 0.25 + 0.25) * rate)] ** 2).mean()) for k in range(12)]
check(min(rms) > 0.003, f'sin huecos de silencio (RMS mínimo {min(rms):.4f})')

# ---- 2) bucles ----
a2, _ = render('audio/out/t1.mid', loops=3)
check(abs(len(a2) / rate - (3 * 3.0 + 0.3)) < 0.15, f'3 repeticiones = {len(a2)/rate:.2f} s (esperado 9.3)')
a3, _ = render('audio/out/t1.mid', loops=-1, maxsec=7)
check(abs(len(a3) / rate - 7.0) < 0.1, 'bucle infinito sigue sonando hasta el límite')

# ---- 3) cambio de tempo: a los 2 s (tick 4*TPQ) baja a 60 bpm -> las negras duran 1 s ----
t0 = track([(0, b'\xff\x51\x03\x07\xa1\x20'), (4 * TPQ, b'\xff\x51\x03\x0f\x42\x40')])
ev = [(0, bytes([0xC0, 0]))]
for i in range(6): ev += [(i * TPQ, bytes([0x90, 60, 100])), (i * TPQ + TPQ - 10, bytes([0x80, 60, 0]))]
open('audio/out/t2.mid', 'wb').write(smf([t0, track(ev)]))
a4, _ = render('audio/out/t2.mid')
# 4 negras a 0.5 s (2 s) + 2 negras a 1 s (2 s) = 4 s (+0.3 cola)
check(abs(len(a4) / rate - 4.3) < 0.1, f'cambio de tempo: {len(a4)/rate:.2f} s (esperado 4.3)')

# ---- 4) los 128 programas y todos los sonidos de percusión: sin NaN, sin recorte, con sonido ----
ev = []; t = 0
for p in range(128):
    ev += [(t, bytes([0xC0, p])), (t, bytes([0x90, 60, 110])), (t + 200, bytes([0x80, 60, 0]))]; t += 240
open('audio/out/t3.mid', 'wb').write(smf([track(ev)], tpq=480))
a5, _ = render('audio/out/t3.mid', maxsec=100)
check(np.isfinite(a5).all(), 'los 128 instrumentos: sin NaN')
check(np.abs(a5).max() <= 1.0 and np.abs(a5).max() > 0.05, f'los 128 instrumentos: nivel razonable (pico {np.abs(a5).max():.2f})')
step = int(240 / 480 * 0.5 * rate)       # 120 BPM: 240 ticks = 0.25 s
silent = [p for p in range(128) if np.abs(a5[int(p * 0.25 * rate):int((p * 0.25 + 0.2) * rate)]).max() < 0.01]
check(not silent, f'ningún instrumento queda mudo (mudos: {silent})')
rmsv = [np.sqrt((a5[int(p * 0.25 * rate):int((p * 0.25 + 0.2) * rate)] ** 2).mean()) for p in range(128)]
check(max(rmsv) / min(rmsv) < 12, f'volumen homogéneo entre instrumentos (relación {max(rmsv)/min(rmsv):.1f})')
ev = []; t = 0
for n in range(35, 82):
    ev += [(t, bytes([0x99, n, 110]))]; t += 240
open('audio/out/t4.mid', 'wb').write(smf([track(ev)]))
a6, _ = render('audio/out/t4.mid', maxsec=100)
check(np.isfinite(a6).all() and np.abs(a6).max() <= 1.0, 'toda la percusión: sin NaN ni recorte')
silent = [n for n in range(35, 82) if np.abs(a6[int((n - 35) * 0.25 * rate):int((n - 35) * 0.25 * rate + 0.1 * rate)]).max() < 0.01]
check(not silent, f'ninguna percusión queda muda (mudas: {silent})')

# ---- 5) polifonía alta (robo de voces), sin explotar ----
ev = [(0, bytes([0xC0, 0]))]
for i in range(60): ev += [(i * 10, bytes([0x90, 36 + i, 100]))]
ev += [(2000, bytes([0xB0, 123, 0]))]
open('audio/out/t5.mid', 'wb').write(smf([track(ev)]))
a7, _ = render('audio/out/t5.mid')
check(a7 is not None and np.isfinite(a7).all() and np.abs(a7).max() <= 1.0, '60 notas simultáneas: estable')

# ---- 6) ToneControl: C4 negra, silencio, E4 negra, bloque repetido ----
# VERSION=-2,1 ; TEMPO=-3,30 (120 bpm) ; RESOLUTION=-4,64 ; negra = 16 unidades
seq = bytes([0xFE, 1, 0xFD, 30, 0xFC, 64, 60, 16, 0xFF, 16, 64, 16, 0xFB, 0, 67, 8, 72, 8, 0xFA, 0, 0xF9, 0, 0xF9, 0])
open('audio/out/t6.bin', 'wb').write(seq)
a8, _ = render('audio/out/t6.bin', tone=True)
check(a8 is not None, 'secuencia de tonos se interpreta')
if a8 is not None:
    m8 = a8.mean(axis=1)
    # 0.5 (C4) + 0.5 (silencio) + 0.5 (E4) + 2 x (0.25 + 0.25) = 2.5 s (+ cola corta)
    check(abs(len(a8) / rate - 2.57) < 0.05, f'duración de la secuencia {len(a8)/rate:.2f} s (esperado 2.57)')
    for (t, n) in [(0.05, 60), (1.05, 64), (1.55, 67), (1.8, 72), (2.05, 67)]:
        seg = m8[int(t * rate):int((t + 0.15) * rate)]; sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), 1 << 16)); fr = np.arange(len(sp)) * rate / (1 << 16)
        band = (fr > 150) & (fr < 1200); f0 = fr[band][sp[band].argmax()]
        check(abs(f0 - hz(n)) / hz(n) < 0.03, f'tono t={t}: {f0:.1f} Hz (esperado {hz(n):.1f})')
    seg = m8[int(0.6 * rate):int(0.95 * rate)]
    check(np.abs(seg).max() < 0.01, 'el silencio es silencio')
sys.exit(1 if fails else 0)
