// Motor de audio: ver audio.h
#include "audio.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>

static AudioLockFn gLockFn = nullptr, gUnlockFn = nullptr;
void audioSetLockHooks(AudioLockFn lock, AudioLockFn unlock) { gLockFn = lock; gUnlockFn = unlock; }
namespace {
struct Guard {
    Guard() { if (gLockFn) gLockFn(); }
    ~Guard() { if (gUnlockFn) gUnlockFn(); }
};
const double PI = 3.14159265358979323846;
}

// =============================================================================================
//  WAV
// =============================================================================================
static inline uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static inline uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static inline int16_t clamp16(int v) { return (int16_t)(v < -32768 ? -32768 : v > 32767 ? 32767 : v); }

static const int kImaStep[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130,
    143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282,
    1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,
    9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int kImaIdx[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

static int imaNibble(int nib, int &pred, int &idx) {
    int step = kImaStep[idx];
    int diff = ((2 * (nib & 7) + 1) * step) >> 3;     // misma variante de redondeo que ffmpeg/libsndfile
    pred += (nib & 8) ? -diff : diff;
    pred = pred < -32768 ? -32768 : pred > 32767 ? 32767 : pred;
    idx += kImaIdx[nib & 15];
    idx = idx < 0 ? 0 : idx > 88 ? 88 : idx;
    return pred;
}

static int16_t alawToPcm(uint8_t a) {
    a ^= 0x55;
    int t = (a & 0x0F) << 4, seg = (a & 0x70) >> 4;
    switch (seg) {
        case 0: t += 8; break;
        case 1: t += 0x108; break;
        default: t += 0x108; t <<= seg - 1;
    }
    return (int16_t)((a & 0x80) ? t : -t);
}
static int16_t ulawToPcm(uint8_t u) {
    u = ~u;
    int t = (((u & 0x0F) << 3) + 0x84) << ((u & 0x70) >> 4);
    return (int16_t)((u & 0x80) ? (0x84 - t) : (t - 0x84));
}

bool decodeWav(const uint8_t *d, size_t n, WavData &out) {
    if (n < 12 || memcmp(d, "RIFF", 4) != 0 || memcmp(d + 8, "WAVE", 4) != 0) return false;
    int tag = 0, ch = 0, bits = 0, rate = 0, blockAlign = 0;
    std::vector<int> coefs;
    bool haveFmt = false;
    size_t dataOff = 0, dataLen = 0;
    bool haveData = false;
    size_t pos = 12;
    while (pos + 8 <= n) {
        uint32_t sz = rd32(d + pos + 4);
        size_t body = pos + 8;
        size_t avail = n - body;
        if (memcmp(d + pos, "fmt ", 4) == 0 && sz >= 16 && avail >= 16) {
            tag = rd16(d + body); ch = rd16(d + body + 2); rate = (int)rd32(d + body + 4);
            blockAlign = rd16(d + body + 12); bits = rd16(d + body + 14);
            size_t fl = std::min<size_t>(sz, avail);
            if (tag == 0xFFFE && fl >= 26) tag = rd16(d + body + 24);            // WAVE_FORMAT_EXTENSIBLE
            if (tag == 0x02 && fl >= 22) {
                int nc = rd16(d + body + 20);
                for (int i = 0; i < nc && body + 22 + (size_t)i * 4 + 4 <= body + fl; ++i) {
                    coefs.push_back((int16_t)rd16(d + body + 22 + i * 4));
                    coefs.push_back((int16_t)rd16(d + body + 24 + i * 4));
                }
            }
            haveFmt = true;
        } else if (memcmp(d + pos, "data", 4) == 0) {
            dataOff = body; dataLen = std::min<size_t>(sz, avail); haveData = true;
            if (haveFmt) break;
        }
        size_t adv = (size_t)sz + (sz & 1);
        if (adv > avail) break;
        pos = body + adv;
    }
    if (!haveFmt || !haveData || ch < 1 || ch > 8 || rate < 1000 || rate > 192000) return false;
    const uint8_t *p = d + dataOff;
    std::vector<int16_t> pcm;

    if (tag == 1 || tag == 3) {
        int bytes = bits / 8;
        if (bytes < 1 || bytes > 4) return false;
        size_t frames = dataLen / ((size_t)bytes * ch);
        pcm.resize(frames * ch);
        for (size_t i = 0; i < frames * ch; ++i) {
            const uint8_t *s = p + i * bytes;
            int v;
            if (tag == 3 && bytes == 4) { uint32_t u = rd32(s); float f; memcpy(&f, &u, 4); v = (int)(f * 32767.f); v = v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
            else if (bytes == 1) v = ((int)s[0] - 128) << 8;
            else if (bytes == 2) v = (int16_t)rd16(s);
            else if (bytes == 3) v = (int16_t)rd16(s + 1);
            else v = (int16_t)rd16(s + 2);
            pcm[i] = (int16_t)v;
        }
    } else if ((tag == 6 || tag == 7) && bits == 8) {
        pcm.resize(dataLen / ch * ch);
        for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = tag == 6 ? alawToPcm(p[i]) : ulawToPcm(p[i]);
    } else if (tag == 0x11) {
        if (blockAlign < 4 * ch) return false;
        for (size_t off = 0; off + 4 * (size_t)ch <= dataLen; off += blockAlign) {
            size_t blen = std::min<size_t>(blockAlign, dataLen - off);
            const uint8_t *b = p + off;
            int pred[8], idx[8];
            size_t groups = (blen - 4 * ch) / (4 * (size_t)ch);
            size_t base = pcm.size() / ch;
            pcm.resize((base + 1 + groups * 8) * ch);
            for (int c = 0; c < ch; ++c) {
                pred[c] = (int16_t)rd16(b + 4 * c); idx[c] = std::min<int>(b[4 * c + 2], 88);
                pcm[base * ch + c] = (int16_t)pred[c];
            }
            for (size_t g = 0; g < groups; ++g)
                for (int c = 0; c < ch; ++c) {
                    const uint8_t *gb = b + 4 * ch + g * 4 * ch + 4 * c;
                    for (int j = 0; j < 8; ++j) {
                        int nib = (j & 1) ? (gb[j >> 1] >> 4) : (gb[j >> 1] & 15);
                        pcm[(base + 1 + g * 8 + j) * ch + c] = (int16_t)imaNibble(nib, pred[c], idx[c]);
                    }
                }
        }
    } else if (tag == 0x02) {
        static const int defC1[7] = {256, 512, 0, 192, 240, 460, 392}, defC2[7] = {0, -256, 0, 64, 0, -208, -232};
        static const int adapt[16] = {230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230};
        if (coefs.size() < 14) { coefs.clear(); for (int i = 0; i < 7; ++i) { coefs.push_back(defC1[i]); coefs.push_back(defC2[i]); } }
        int ncoef = (int)coefs.size() / 2;
        if (ch > 2 || blockAlign < 7 * ch) return false;
        for (size_t off = 0; off + 7 * (size_t)ch <= dataLen; off += blockAlign) {
            size_t blen = std::min<size_t>(blockAlign, dataLen - off);
            const uint8_t *b = p + off;
            int c1[2], c2[2], delta[2], s1[2], s2[2];
            for (int c = 0; c < ch; ++c) {
                int pi = std::min<int>(b[c], ncoef - 1);
                c1[c] = coefs[pi * 2]; c2[c] = coefs[pi * 2 + 1];
                delta[c] = (int16_t)rd16(b + ch + 2 * c);
                s1[c] = (int16_t)rd16(b + 3 * ch + 2 * c);
                s2[c] = (int16_t)rd16(b + 5 * ch + 2 * c);
            }
            for (int c = 0; c < ch; ++c) pcm.push_back((int16_t)s2[c]);
            for (int c = 0; c < ch; ++c) pcm.push_back((int16_t)s1[c]);
            auto decode = [&](int c, int nib) {
                int sn = nib & 8 ? nib - 16 : nib;
                int pr = (s1[c] * c1[c] + s2[c] * c2[c]) >> 8;
                pr = clamp16(pr + sn * delta[c]);
                s2[c] = s1[c]; s1[c] = pr;
                delta[c] = std::max(16, (adapt[nib & 15] * delta[c]) >> 8);
                return (int16_t)pr;
            };
            for (size_t i = 7 * (size_t)ch; i < blen; ++i) {
                if (ch == 1) { pcm.push_back(decode(0, b[i] >> 4)); pcm.push_back(decode(0, b[i] & 15)); }
                else { pcm.push_back(decode(0, b[i] >> 4)); pcm.push_back(decode(1, b[i] & 15)); }
            }
        }
    } else {
        return false;
    }

    if (pcm.empty()) return false;
    if (ch > 2) {   // se conservan los dos primeros canales
        std::vector<int16_t> two(pcm.size() / ch * 2);
        for (size_t i = 0; i < two.size() / 2; ++i) { two[i * 2] = pcm[i * ch]; two[i * 2 + 1] = pcm[i * ch + 1]; }
        pcm.swap(two); ch = 2;
    }
    out.rate = rate; out.channels = ch; out.pcm.swap(pcm);
    return true;
}

// =============================================================================================
//  Jugador base
// =============================================================================================
class AudioPlayer {
public:
    virtual ~AudioPlayer() {}
    virtual void mix(float *out, int frames, int rate) = 0;      // suma en out (L,R intercalado); gestiona fin / bucles
    virtual int64_t durationUs() const = 0;
    virtual int64_t timeUs(int rate) const = 0;
    virtual void seekUs(int64_t us, int rate) = 0;
    virtual void onStop() {}
    bool playing = false, autoClose = false, ended = false;
    int loopsLeft = 1;
    float volume = 1.f;
    uint64_t lastUse = 0;
};

class WavPlayer : public AudioPlayer {
    WavData w;
    double pos = 0;   // en fotogramas de origen
public:
    explicit WavPlayer(WavData &&d) : w(std::move(d)) {}
    int64_t durationUs() const override { return (int64_t)(w.pcm.size() / w.channels) * 1000000LL / w.rate; }
    int64_t timeUs(int) const override { return (int64_t)(pos * 1e6 / w.rate); }
    void seekUs(int64_t us, int) override {
        double f = (double)us * w.rate / 1e6, total = (double)(w.pcm.size() / w.channels);
        pos = f < 0 ? 0 : f > total ? total : f;
    }
    void mix(float *out, int frames, int rate) override {
        const size_t nf = w.pcm.size() / w.channels;
        const double step = (double)w.rate / rate;
        const int ch = w.channels;
        for (int i = 0; i < frames; ++i) {
            if (pos >= (double)nf) {
                if (loopsLeft == -1 || loopsLeft > 1) {
                    if (loopsLeft > 1) --loopsLeft;
                    pos -= (double)nf; if (pos < 0 || pos >= (double)nf) pos = 0;
                } else { playing = false; ended = true; pos = 0; return; }
            }
            size_t i0 = (size_t)pos;
            bool loopNext = loopsLeft == -1 || loopsLeft > 1;
            size_t i1 = i0 + 1 < nf ? i0 + 1 : (loopNext ? 0 : i0);
            float fr = (float)(pos - (double)i0);
            float l = w.pcm[i0 * ch] + (w.pcm[i1 * ch] - w.pcm[i0 * ch]) * fr;
            float r = l;
            if (ch == 2) r = w.pcm[i0 * ch + 1] + (w.pcm[i1 * ch + 1] - w.pcm[i0 * ch + 1]) * fr;
            out[i * 2] += l * (volume / 32768.f);
            out[i * 2 + 1] += r * (volume / 32768.f);
            pos += step;
        }
    }
};

// =============================================================================================
//  MIDI: lectura de archivos SMF
// =============================================================================================
struct MidiEvent { double t; uint8_t st, a, b; };
struct MidiSong { std::vector<MidiEvent> ev; double length = 0, tail = 0.3; int forceProgram = -1; };

namespace {
struct RawEv { uint32_t tick; uint8_t st, a, b; };
struct Tempo { uint32_t tick; uint32_t us; };
}

static bool readVlq(const uint8_t *d, size_t n, size_t &p, uint32_t &v) {
    v = 0;
    for (int i = 0; i < 4; ++i) {
        if (p >= n) return false;
        uint8_t b = d[p++];
        v = (v << 7) | (b & 0x7F);
        if (!(b & 0x80)) return true;
    }
    return true;
}

static bool parseMidi(const uint8_t *d, size_t n, MidiSong &song) {
    if (n >= 12 && memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "RMID", 4) == 0) {   // RIFF MIDI
        size_t p = 12;
        while (p + 8 <= n) {
            uint32_t sz = rd32(d + p + 4);
            if (memcmp(d + p, "data", 4) == 0) { d += p + 8; n = std::min<size_t>(sz, n - p - 8); break; }
            p += 8 + sz + (sz & 1);
        }
    }
    if (n < 14 || memcmp(d, "MThd", 4) != 0) return false;
    uint32_t hl = ((uint32_t)d[4] << 24) | ((uint32_t)d[5] << 16) | ((uint32_t)d[6] << 8) | d[7];
    if (hl < 6 || 8 + (size_t)hl > n) return false;
    int ntr = (d[10] << 8) | d[11];
    int division = (d[12] << 8) | d[13];
    std::vector<RawEv> raw;
    std::vector<Tempo> tempos;
    uint32_t endTick = 0;
    size_t p = 8 + hl;
    for (int t = 0; t < ntr && p + 8 <= n; ++t) {
        uint32_t len = ((uint32_t)d[p + 4] << 24) | (d[p + 5] << 16) | (d[p + 6] << 8) | d[p + 7];
        bool isTrk = memcmp(d + p, "MTrk", 4) == 0;
        size_t q = p + 8, e = std::min<size_t>(p + 8 + (size_t)len, n);
        p = p + 8 + (size_t)len;
        if (!isTrk) { --t; continue; }
        uint32_t tick = 0; uint8_t run = 0;
        while (q < e) {
            uint32_t dt;
            if (!readVlq(d, e, q, dt)) break;
            tick += dt;
            if (q >= e) break;
            uint8_t st = d[q];
            if (st == 0xFF) {
                if (q + 2 > e) break;
                uint8_t type = d[q + 1]; q += 2;
                uint32_t ml;
                if (!readVlq(d, e, q, ml) || q + ml > e) break;
                if (type == 0x51 && ml == 3) tempos.push_back({tick, ((uint32_t)d[q] << 16) | (d[q + 1] << 8) | d[q + 2]});
                if (type == 0x2F) { endTick = std::max(endTick, tick); q += ml; break; }
                q += ml;
            } else if (st == 0xF0 || st == 0xF7) {
                ++q; uint32_t ml;
                if (!readVlq(d, e, q, ml) || q + ml > e) break;
                q += ml;
            } else {
                if (st & 0x80) { run = st; ++q; } else if (!run) break; else st = run;
                int need = ((st & 0xF0) == 0xC0 || (st & 0xF0) == 0xD0) ? 1 : 2;
                if (q + need > e) break;
                uint8_t a = d[q], b = need == 2 ? d[q + 1] : 0;
                q += need;
                uint8_t k = st & 0xF0;
                if (k == 0x80 || k == 0x90 || k == 0xB0 || k == 0xC0 || k == 0xE0) raw.push_back({tick, st, (uint8_t)(a & 0x7F), (uint8_t)(b & 0x7F)});
            }
            endTick = std::max(endTick, tick);
        }
    }
    std::stable_sort(raw.begin(), raw.end(), [](const RawEv &x, const RawEv &y) { return x.tick < y.tick; });
    std::stable_sort(tempos.begin(), tempos.end(), [](const Tempo &x, const Tempo &y) { return x.tick < y.tick; });

    // ticks -> segundos
    auto toSec = [&](uint32_t tick) -> double {
        if (division & 0x8000) {
            int fps = 256 - (division >> 8), tpf = division & 0xFF;
            if (fps <= 0 || tpf <= 0) return 0;
            return (double)tick / ((double)fps * tpf);
        }
        int tpq = division ? division : 96;
        double sec = 0, us = 500000; uint32_t last = 0;
        for (auto &tp : tempos) {
            if (tp.tick >= tick) break;
            sec += (double)(tp.tick - last) * us / 1e6 / tpq;
            last = tp.tick; us = tp.us;
        }
        return sec + (double)(tick - last) * us / 1e6 / tpq;
    };
    // versión incremental para los eventos (ya ordenados)
    song.ev.clear(); song.ev.reserve(raw.size());
    {
        int tpq = (division & 0x8000) ? 0 : (division ? division : 96);
        size_t ti = 0; double sec = 0, us = 500000; uint32_t last = 0;
        for (auto &r : raw) {
            double t;
            if (tpq == 0) t = toSec(r.tick);
            else {
                while (ti < tempos.size() && tempos[ti].tick <= r.tick) {
                    sec += (double)(tempos[ti].tick - last) * us / 1e6 / tpq;
                    last = tempos[ti].tick; us = tempos[ti].us; ++ti;
                }
                t = sec + (double)(r.tick - last) * us / 1e6 / tpq;
            }
            song.ev.push_back({t, r.st, r.a, r.b});
        }
    }
    uint32_t lastTick = raw.empty() ? 0 : raw.back().tick;
    song.length = toSec(std::max(endTick, lastTick));
    if (song.length < 0.05) song.length = 0.05;
    return !raw.empty();
}

// =============================================================================================
//  Secuencias de ToneControl -> eventos MIDI
// =============================================================================================
static bool buildToneSong(const uint8_t *s, size_t n, MidiSong &song) {
    enum { T_NOTE, T_TEMPO, T_RES, T_VOL, T_PLAY, T_BSTART, T_BEND, T_REPEAT };
    struct Tok { int type, a, b, c; };
    std::vector<Tok> toks;
    size_t i = 0;
    auto sb = [&](size_t k) { return (int)(int8_t)s[k]; };
    while (i < n) {
        int v = sb(i);
        if (v == -2) { i += 2; }
        else if (v == -3 && i + 1 < n) { toks.push_back({T_TEMPO, sb(i + 1), 0, 0}); i += 2; }
        else if (v == -4 && i + 1 < n) { toks.push_back({T_RES, sb(i + 1), 0, 0}); i += 2; }
        else if (v == -5 && i + 1 < n) { toks.push_back({T_BSTART, sb(i + 1), 0, 0}); i += 2; }
        else if (v == -6 && i + 1 < n) { toks.push_back({T_BEND, sb(i + 1), 0, 0}); i += 2; }
        else if (v == -7 && i + 1 < n) { toks.push_back({T_PLAY, sb(i + 1), 0, 0}); i += 2; }
        else if (v == -8 && i + 1 < n) { toks.push_back({T_VOL, sb(i + 1), 0, 0}); i += 2; }
        else if (v == -9 && i + 3 < n) { toks.push_back({T_REPEAT, sb(i + 1), sb(i + 2), sb(i + 3)}); i += 4; }
        else if (v < -1 || i + 1 >= n) { ++i; }                // byte desconocido
        else { toks.push_back({T_NOTE, v, sb(i + 1), 0}); i += 2; }
    }
    std::map<int, std::pair<size_t, size_t>> blocks;           // id -> [inicio, fin) en toks
    for (size_t k = 0; k < toks.size(); ++k)
        if (toks[k].type == T_BSTART)
            for (size_t m = k + 1; m < toks.size(); ++m)
                if (toks[m].type == T_BEND && toks[m].a == toks[k].a) { blocks[toks[k].a] = {k + 1, m}; break; }

    double t = 0; int tempo = 30, res = 64, vol = 100;
    song.ev.clear();
    song.ev.push_back({0, 0xC0, 80, 0});                       // lead cuadrado
    auto note = [&](int nt, int dur) {
        double sec = (double)dur / (res > 0 ? res : 64) * 240.0 / ((tempo > 0 ? tempo : 30) * 4.0);
        if (nt >= 0 && nt <= 127 && vol > 0) {
            song.ev.push_back({t, 0x90, (uint8_t)nt, (uint8_t)std::max(1, std::min(127, vol * 127 / 100))});
            song.ev.push_back({t + sec * 0.95, 0x80, (uint8_t)nt, 0});
        }
        t += sec;
    };
    std::function<void(size_t, size_t, int)> run;
    run = [&](size_t from, size_t to, int depth) {
        for (size_t k = from; k < to; ++k) {
            const Tok &tk = toks[k];
            switch (tk.type) {
                case T_NOTE: note(tk.a, tk.b); break;
                case T_TEMPO: tempo = tk.a; break;
                case T_RES: res = tk.a; break;
                case T_VOL: vol = tk.a < 0 ? 0 : tk.a > 100 ? 100 : tk.a; break;
                case T_REPEAT: for (int r = 0; r < tk.a && r < 127; ++r) note(tk.b, tk.c); break;
                case T_PLAY: { auto it = blocks.find(tk.a); if (it != blocks.end() && depth < 8) run(it->second.first, it->second.second, depth + 1); break; }
                case T_BSTART: { auto it = blocks.find(tk.a); if (it != blocks.end() && depth == 0) k = it->second.second; break; }   // se salta la definición
                default: break;
            }
        }
    };
    run(0, toks.size(), 0);
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const MidiEvent &x, const MidiEvent &y) { return x.t < y.t; });
    song.length = std::max(t, 0.02) + 0.01;
    song.forceProgram = 80; song.tail = 0.06;
    return song.ev.size() > 1 || t > 0;
}

// =============================================================================================
//  Sintetizador
// =============================================================================================
namespace {

enum Wave { W_SINE, W_SAW, W_SQUARE, W_TRI, W_ORGAN, W_PULSE, W_COUNT };
const int TABSZ = 1024, NBR = 7;       // brackets con 1,2,4,...,64 armónicos
float gTab[W_COUNT][NBR][TABSZ + 1];
bool gTabInit = false;

void initTables() {
    if (gTabInit) return;
    static float sinT[TABSZ];
    for (int i = 0; i < TABSZ; ++i) sinT[i] = (float)sin(2 * PI * i / TABSZ);
    const double organW[9] = {0, 1.0, 0.7, 0.5, 0.35, 0, 0.2, 0, 0.12};
    for (int w = 0; w < W_COUNT; ++w)
        for (int b = 0; b < NBR; ++b) {
            int hmax = 1 << b;
            std::vector<double> acc(TABSZ, 0.0);
            for (int h = 1; h <= (w == W_SINE ? 1 : hmax); ++h) {
                double amp = 0;
                switch (w) {
                    case W_SINE: amp = 1; break;
                    case W_SAW: amp = 1.0 / h; break;
                    case W_SQUARE: amp = (h & 1) ? 1.0 / h : 0; break;
                    case W_TRI: amp = (h & 1) ? ((((h - 1) / 2) & 1) ? -1.0 : 1.0) / ((double)h * h) : 0; break;
                    case W_ORGAN: amp = h <= 8 ? organW[h] : 0; break;
                    case W_PULSE: amp = sin(h * PI * 0.25) / h; break;
                }
                if (amp == 0) continue;
                for (int i = 0; i < TABSZ; ++i) {
                    if (w == W_PULSE) acc[i] += amp * sinT[((h * i) - h * (TABSZ / 8) + TABSZ / 4) & (TABSZ - 1)];
                    else acc[i] += amp * sinT[(h * i) & (TABSZ - 1)];
                }
            }
            double ss = 0;
            for (int i = 0; i < TABSZ; ++i) ss += acc[i] * acc[i];
            double rms = sqrt(ss / TABSZ), g = rms > 1e-9 ? 0.35 / rms : 0;   // todas con la misma potencia
            for (int i = 0; i < TABSZ; ++i) gTab[w][b][i] = (float)(acc[i] * g);
            gTab[w][b][TABSZ] = gTab[w][b][0];
        }
    gTabInit = true;
}

struct Patch {
    uint8_t wave;
    float att;       // s
    float dec;       // constante de tiempo (s) hacia "sus"; 0 = sin caída
    float sus;       // nivel de sostenido (0..1)
    float rel;       // s hasta -40 dB
    float bright;    // corte del filtro = frecuencia * bright (0 = sin filtro)
    float brightEnv; // más brillo cuando la envolvente es alta
    float detune;    // centésimas de semitono del 2º oscilador (0 = uno solo)
    float level;
};

Patch patchFor(int prog) {
    int fam = (prog >> 3) & 15, k = prog & 7;
    switch (fam) {
        case 0: {   // pianos
            if (prog == 6 || prog == 7) return {W_PULSE, 0.002f, 0.5f, 0, 0.15f, 6, 6, 0, 1.0f};
            if (prog == 4 || prog == 5) return {W_TRI, 0.003f, 1.2f, 0.05f, 0.2f, 5, 6, 6, 1.1f};
            return {W_SAW, 0.003f, 1.4f, 0, 0.25f, 3, 9, prog == 3 ? 14.f : 4.f, 1.0f};
        }
        case 1: return {k == 7 ? (uint8_t)W_PULSE : (uint8_t)W_SINE, 0.002f, k >= 4 && k <= 5 ? 0.3f : 0.9f, 0, 0.2f, 0, 0, 0, 1.3f};
        case 2: {   // órganos
            if (k == 4 || k == 6) return {W_SQUARE, 0.02f, 0, 1, 0.06f, 6, 0, 0, 0.9f};
            if (k == 5 || k == 7) return {W_SAW, 0.03f, 0, 1, 0.08f, 5, 0, 6, 0.8f};
            return {W_ORGAN, k == 3 ? 0.03f : 0.008f, 0, 1, 0.06f, 0, 0, 0, 1.0f};
        }
        case 3: {   // guitarras
            if (k == 5 || k == 6) return {W_SQUARE, 0.004f, 2.0f, 0.65f, 0.1f, 5, 2, 8, 0.8f};
            if (k == 7) return {W_SINE, 0.002f, 0.8f, 0, 0.2f, 0, 0, 0, 1.3f};
            return {W_SAW, 0.002f, k == 4 ? 0.25f : 0.9f, 0, 0.12f, 3.5f, 5, 0, 1.0f};
        }
        case 4: {   // bajos
            if (k >= 6) return {k == 6 ? (uint8_t)W_SAW : (uint8_t)W_SQUARE, 0.004f, 0.8f, 0.6f, 0.08f, 3.5f, 3, 0, 0.95f};
            if (k == 4 || k == 5) return {W_SAW, 0.002f, 0.3f, 0.1f, 0.1f, 8, 6, 0, 1.0f};
            if (k == 0 || k == 3) return {W_TRI, 0.004f, 1.0f, 0.3f, 0.12f, 4, 3, 0, 1.3f};
            return {W_SAW, 0.003f, 0.9f, 0.35f, 0.1f, 3, 4, 0, 1.0f};
        }
        case 5: {   // cuerdas
            if (k == 5) return {W_SAW, 0.002f, 0.25f, 0, 0.1f, 5, 4, 0, 1.0f};
            if (k == 6) return {W_ORGAN, 0.002f, 1.0f, 0, 0.2f, 0, 0, 0, 1.0f};
            if (k == 7) return {W_SINE, 0.003f, 0.6f, 0, 0.2f, 0, 0, 0, 1.4f};
            return {W_SAW, 0.12f, 0, 1, 0.3f, 5, 0, 8, 0.85f};
        }
        case 6: {   // conjuntos
            if (k == 7) return {W_SAW, 0.005f, 0.3f, 0, 0.15f, 5, 4, 8, 0.9f};
            if (k >= 4 && k <= 6) return {W_TRI, 0.15f, 0, 1, 0.3f, 0, 0, 6, 1.2f};
            return {W_SAW, 0.2f, 0, 1, 0.35f, 5, 0, 10, 0.85f};
        }
        case 7: return {W_SAW, 0.05f, 0, 0.9f, 0.1f, 4, 3, 5, 0.9f};                   // metales
        case 8: return {k == 6 || k == 7 ? (uint8_t)W_SQUARE : (uint8_t)W_PULSE, 0.04f, 0, 1, 0.08f, 5, 1, 0, 1.0f};   // cañas
        case 9: return {k == 0 || k == 1 ? (uint8_t)W_TRI : (uint8_t)W_SINE, 0.05f, 0, 1, 0.1f, 0, 0, 0, 1.3f};   // flautas
        case 10: return {k == 0 ? (uint8_t)W_SQUARE : k == 2 ? (uint8_t)W_ORGAN : (uint8_t)W_SAW, 0.006f, 0, 1, 0.08f, 6, 0, 5, 0.85f};   // leads
        case 11: return {k == 1 || k == 2 ? (uint8_t)W_TRI : (uint8_t)W_SAW, 0.35f, 0, 1, 0.5f, 5, 0, 8, 0.8f};      // pads
        case 12: return {W_SAW, 0.1f, 0, 0.8f, 0.4f, 4, 0, 10, 0.8f};
        case 13: return {k >= 5 ? (uint8_t)W_SAW : (uint8_t)W_PULSE, k == 5 ? 0.02f : 0.003f, k == 5 || k == 6 ? 0.f : 0.5f, k == 5 || k == 6 ? 1.f : 0.f, 0.15f, 5, 4, 0, 0.95f};
        case 14: return {W_SINE, 0.002f, 0.3f, 0, 0.1f, 0, 0, 0, 1.4f};
        default: return {W_SINE, 0.01f, 1.0f, 0, 0.3f, 0, 0, 0, 1.0f};
    }
}

struct Drum { float f0, f1, sweep, tdec, tamp, ndec, namp; bool hp; };

Drum drumFor(int n) {
    switch (n) {
        case 35: case 36: return {140, 48, 0.05f, 0.16f, 1.6f, 0.012f, 0.35f, false};      // bombo
        case 38: case 40: return {200, 175, 0.05f, 0.09f, 0.8f, 0.16f, 0.9f, true};          // caja
        case 37: return {820, 780, 0.05f, 0.03f, 1.0f, 0.02f, 0.2f, true};
        case 39: return {0, 0, 0, 0.0f, 0, 0.13f, 1.0f, true};                             // palmas
        case 41: return {160, 85, 0.06f, 0.3f, 1.3f, 0.03f, 0.1f, false};
        case 43: return {190, 105, 0.06f, 0.28f, 1.3f, 0.03f, 0.1f, false};
        case 45: return {230, 125, 0.06f, 0.26f, 1.3f, 0.03f, 0.1f, false};
        case 47: return {270, 150, 0.06f, 0.24f, 1.3f, 0.03f, 0.1f, false};
        case 48: case 50: return {320, 180, 0.06f, 0.22f, 1.3f, 0.03f, 0.1f, false};
        case 42: case 44: return {0, 0, 0, 0, 0, 0.045f, 0.8f, true};                       // charles cerrado
        case 46: return {0, 0, 0, 0, 0, 0.28f, 0.8f, true};                                 // charles abierto
        case 49: case 57: return {0, 0, 0, 0, 0, 1.0f, 0.9f, true};                         // platillos
        case 51: case 59: case 53: case 52: case 55: return {0, 0, 0, 0, 0, 0.55f, 0.7f, true};
        case 54: return {0, 0, 0, 0, 0, 0.1f, 0.7f, true};
        case 56: return {800, 800, 0.05f, 0.18f, 0.8f, 0.01f, 0.1f, false};                 // cencerro
        case 60: case 61: return {340, 250, 0.04f, 0.12f, 1.1f, 0.01f, 0.05f, false};
        case 62: case 63: case 64: return {300, 220, 0.05f, 0.18f, 1.1f, 0.01f, 0.05f, false};
        case 65: case 66: return {420, 330, 0.05f, 0.15f, 1.0f, 0.01f, 0.05f, false};
        case 67: case 68: return {930, 930, 0.05f, 0.2f, 0.7f, 0.0f, 0, false};
        case 69: case 70: return {0, 0, 0, 0, 0, 0.05f, 0.5f, true};
        case 75: return {2500, 2500, 0.05f, 0.04f, 0.9f, 0, 0, false};
        case 76: case 77: return {1100, 1100, 0.05f, 0.06f, 0.9f, 0, 0, false};
        case 80: case 81: return {3000, 3000, 0.05f, 0.5f, 0.6f, 0, 0, false};
        default: return {600, 400, 0.05f, 0.06f, 0.7f, 0.03f, 0.3f, true};
    }
}

struct Voice {
    bool active = false, held = false, sustained = false, drum = false, fastRel = false;
    uint8_t ch = 0, note = 0;
    int stage = 0;           // 0 ataque, 1 caída/sostenido, 2 liberación
    uint32_t age = 0;
    float env = 0, gain = 0;
    float phase1 = 0, phase2 = 0, baseInc = 0, detuneMul = 1;
    const float *tab = nullptr;
    float lp = 0, lpK = 1, bright = 0, brightEnv = 0, freq = 0;
    float attInc = 0, decCoef = 1, sus = 1, relCoef = 0.999f;
    bool dual = false;
    // percusión
    float tphase = 0, tfreq = 0, tf1 = 0, sweepCoef = 0, tAmp = 0, tCoef = 0, nAmp = 0, nCoef = 0, nlp = 0;
    bool hp = false;
};

struct Chan {
    uint8_t program = 0;
    float vol = 100.f / 127, expr = 1, pan = 0.5f, bend = 0, bendRange = 2;
    bool sustain = false;
    int rpn = 0x3FFF;
    float gL = 0.5f, gR = 0.5f, bendMul = 1;
    void update() {
        float g = vol * expr; g *= g;
        float a = pan * (float)(PI / 2);
        gL = g * cosf(a) * 1.414f; gR = g * sinf(a) * 1.414f;
        bendMul = powf(2.f, bend * bendRange / 12.f);
    }
};

class Synth {
public:
    static const int NV = 24;
    Voice v[NV];
    Chan ch[16];
    uint32_t ageCounter = 0;
    uint32_t noise = 0x12345678;
    int rate = 48000;

    void reset() {
        for (auto &x : v) x = Voice();
        for (auto &c : ch) { c = Chan(); c.update(); }
    }
    void resetControllers() { for (auto &c : ch) { c.vol = 100.f / 127; c.expr = 1; c.pan = 0.5f; c.bend = 0; c.bendRange = 2; c.sustain = false; c.update(); } }
    void releaseVoice(Voice &x, bool fast = false) {
        if (!x.active || x.stage == 2) return;
        x.stage = 2; x.held = false; x.sustained = false; x.fastRel = fast;
    }
    void allNotesOff() { for (auto &x : v) if (x.active && !x.drum) releaseVoice(x); }
    void allSoundOff() { for (auto &x : v) x.active = false; }

    Voice *alloc() {
        Voice *best = nullptr;
        for (auto &x : v) if (!x.active) return &x;
        // robar: primero la más débil en liberación, si no la más antigua
        for (auto &x : v) if (x.stage == 2 && (!best || x.env < best->env)) best = &x;
        if (!best) for (auto &x : v) if (!best || x.age < best->age) best = &x;
        best->active = false;
        return best;
    }

    void noteOn(int c, int note, int vel) {
        if (vel == 0) { noteOff(c, note); return; }
        initTables();
        if (c == 9) {
            if (note == 42 || note == 44) for (auto &x : v) if (x.active && x.drum && x.note == 46) releaseVoice(x, true), x.active = false;
            Drum d = drumFor(note);
            Voice *x = alloc();
            *x = Voice();
            x->active = true; x->drum = true; x->ch = (uint8_t)c; x->note = (uint8_t)note; x->age = ++ageCounter;
            x->gain = (vel / 127.f) * 0.9f;
            x->tphase = 0; x->tfreq = d.f0; x->tf1 = d.f1;
            x->sweepCoef = expf(-1.f / (d.sweep * rate));
            x->tAmp = d.tdec > 0 ? d.tamp : 0; x->tCoef = d.tdec > 0 ? expf(-1.f / (d.tdec * rate)) : 0;
            x->nAmp = d.ndec > 0 ? d.namp : 0; x->nCoef = d.ndec > 0 ? expf(-1.f / (d.ndec * rate)) : 0;
            x->hp = d.hp;
            return;
        }
        for (auto &x : v) if (x.active && !x.drum && x.ch == c && x.note == note && x.stage != 2) releaseVoice(x, true);
        Patch p = patchFor(ch[c].program);
        Voice *x = alloc();
        *x = Voice();
        x->active = true; x->ch = (uint8_t)c; x->note = (uint8_t)note; x->held = true; x->age = ++ageCounter;
        x->freq = 440.f * powf(2.f, (note - 69) / 12.f);
        int limit = (int)(0.42f * rate / x->freq), b = 0;
        while (b < NBR - 1 && (2 << b) <= limit) ++b;
        x->tab = gTab[p.wave][b];
        x->baseInc = x->freq / rate * TABSZ;
        x->dual = p.detune > 0;
        x->detuneMul = powf(2.f, p.detune / 1200.f);
        x->phase1 = (float)((x->age * 37) % TABSZ);
        x->phase2 = (float)((x->age * 91 + 300) % TABSZ);
        x->attInc = 1.f / std::max(1.f, p.att * rate);
        x->env = p.att > 0.003f ? 0.f : 1.f;
        x->stage = p.att > 0.003f ? 0 : 1;
        x->sus = p.sus;
        x->decCoef = p.dec > 0 ? expf(-1.f / (p.dec * rate)) : 1.f;
        x->relCoef = powf(0.01f, 1.f / std::max(1.f, p.rel * rate));
        x->bright = p.bright; x->brightEnv = p.brightEnv;
        x->gain = p.level * (vel / 127.f);
        x->lp = 0; x->lpK = 1;
    }

    void noteOff(int c, int note) {
        if (c == 9) return;
        for (auto &x : v)
            if (x.active && !x.drum && x.ch == c && x.note == note && x.held) {
                if (ch[c].sustain) x.sustained = true, x.held = false;
                else releaseVoice(x);
            }
    }

    void control(int c, int cc, int val) {
        Chan &k = ch[c];
        switch (cc) {
            case 7: k.vol = val / 127.f; k.update(); break;
            case 10: k.pan = val / 127.f; k.update(); break;
            case 11: k.expr = val / 127.f; k.update(); break;
            case 64: {
                bool on = val >= 64;
                if (k.sustain && !on) for (auto &x : v) if (x.active && x.ch == c && x.sustained) releaseVoice(x);
                k.sustain = on; break;
            }
            case 101: k.rpn = (k.rpn & 0x7F) | (val << 7); break;
            case 100: k.rpn = (k.rpn & 0x3F80) | val; break;
            case 6: if (k.rpn == 0) { k.bendRange = (float)std::max(1, std::min(24, val)); k.update(); } break;
            case 120: for (auto &x : v) if (x.active && x.ch == c) x.active = false; break;
            case 123: for (auto &x : v) if (x.active && !x.drum && x.ch == c) { if (k.sustain) x.sustained = true, x.held = false; else releaseVoice(x); } break;
            case 121: k.vol = 100.f / 127; k.expr = 1; k.pan = 0.5f; k.bend = 0; k.sustain = false; k.update(); break;
        }
    }

    void event(const MidiEvent &e) {
        int c = e.st & 15;
        switch (e.st & 0xF0) {
            case 0x80: noteOff(c, e.a); break;
            case 0x90: noteOn(c, e.a, e.b); break;
            case 0xB0: control(c, e.a, e.b); break;
            case 0xC0: ch[c].program = e.a; break;
            case 0xE0: ch[c].bend = (((e.b << 7) | e.a) - 8192) / 8192.f; ch[c].update(); break;
        }
    }

    // Suma n fotogramas de todas las voces en out
    void render(float *out, int n) {
        for (auto &x : v) {
            if (!x.active) continue;
            if (x.drum) renderDrum(x, out, n); else renderVoice(x, out, n);
        }
    }

private:
    void renderDrum(Voice &x, float *out, int n) {
        const Chan &c = ch[x.ch];
        float gl = x.gain * c.gL * 0.55f, gr = x.gain * c.gR * 0.55f;
        const float *sinT = gTab[W_SINE][0];
        for (int i = 0; i < n; ++i) {
            float s = 0;
            if (x.tAmp > 0.0008f) {
                int idx = (int)x.tphase;
                float fr = x.tphase - idx;
                s += (sinT[idx] + (sinT[idx + 1] - sinT[idx]) * fr) * x.tAmp * 2.8f;
                x.tphase += x.tfreq / rate * TABSZ;
                if (x.tphase >= TABSZ) x.tphase -= TABSZ;
                x.tfreq = x.tf1 + (x.tfreq - x.tf1) * x.sweepCoef;
                x.tAmp *= x.tCoef;
            }
            if (x.nAmp > 0.0008f) {
                noise = noise * 1664525u + 1013904223u;
                float nz = ((int32_t)noise >> 8) / 8388608.f;
                if (x.hp) { x.nlp += 0.35f * (nz - x.nlp); nz -= x.nlp; }
                s += nz * x.nAmp * 0.8f;
                x.nAmp *= x.nCoef;
            }
            out[i * 2] += s * gl; out[i * 2 + 1] += s * gr;
        }
        if (x.tAmp <= 0.0008f && x.nAmp <= 0.0008f) x.active = false;
    }

    void renderVoice(Voice &x, float *out, int n) {
        const Chan &c = ch[x.ch];
        float inc1 = x.baseInc * c.bendMul, inc2 = inc1 * x.detuneMul;
        float gl = x.gain * c.gL, gr = x.gain * c.gR;
        const float *tab = x.tab;
        const float cutMax = 0.45f * rate;
        int i = 0;
        while (i < n) {
            int m = std::min(n - i, 32);
            if (x.bright > 0) {
                float fc = std::min(cutMax, x.freq * c.bendMul * (x.bright + x.brightEnv * x.env));
                float w = 2.f * (float)PI * fc / rate;
                x.lpK = w / (1.f + w);
            }
            for (int j = 0; j < m; ++j, ++i) {
                // envolvente
                if (x.stage == 0) { x.env += x.attInc; if (x.env >= 1.f) { x.env = 1.f; x.stage = 1; } }
                else if (x.stage == 1) {
                    if (x.decCoef < 1.f) {
                        x.env = x.sus + (x.env - x.sus) * x.decCoef;
                        if (x.sus <= 0.f && x.env < 0.0004f) { x.active = false; return; }
                    }
                } else {
                    x.env *= x.fastRel ? 0.99f : x.relCoef;
                    if (x.env < 0.0004f) { x.active = false; return; }
                }
                int i1 = (int)x.phase1;
                float s = tab[i1] + (tab[i1 + 1] - tab[i1]) * (x.phase1 - i1);
                x.phase1 += inc1; if (x.phase1 >= TABSZ) x.phase1 -= TABSZ;
                if (x.dual) {
                    int i2 = (int)x.phase2;
                    float s2 = tab[i2] + (tab[i2 + 1] - tab[i2]) * (x.phase2 - i2);
                    x.phase2 += inc2; if (x.phase2 >= TABSZ) x.phase2 -= TABSZ;
                    s = (s + s2) * 0.6f;
                }
                if (x.bright > 0) { x.lp += x.lpK * (s - x.lp); s = x.lp; }
                s *= x.env;
                out[i * 2] += s * gl; out[i * 2 + 1] += s * gr;
            }
        }
    }
};

}   // namespace

// =============================================================================================
//  Jugador MIDI
// =============================================================================================
class MidiPlayer : public AudioPlayer {
    MidiSong song;
    Synth syn;
    size_t evIdx = 0;
    int64_t cur = 0;            // muestras desde el inicio de la canción
    bool finishing = false;
    int64_t tailLeft = 0;
    int curRate = 48000;

    int64_t sampleOf(double t) const { return (int64_t)(t * curRate + 0.5); }
    void setRate(int r) { if (r != curRate) { curRate = r; syn.rate = r; } }
    void restart() {
        syn.reset();
        evIdx = 0; cur = 0; finishing = false;
        if (song.forceProgram >= 0) syn.ch[0].program = (uint8_t)song.forceProgram;
    }
public:
    explicit MidiPlayer(MidiSong &&s) : song(std::move(s)) { syn.rate = curRate; syn.reset(); initTables(); }
    int64_t durationUs() const override { return (int64_t)(song.length * 1e6); }
    int64_t timeUs(int rate) const override { return rate > 0 ? cur * 1000000LL / rate : 0; }
    void onStop() override { syn.allNotesOff(); }
    void seekUs(int64_t us, int rate) override {
        setRate(rate);
        int64_t target = std::max<int64_t>(0, std::min<int64_t>((int64_t)(us * (double)rate / 1e6), sampleOf(song.length)));
        syn.reset();
        evIdx = 0; finishing = false;
        while (evIdx < song.ev.size() && sampleOf(song.ev[evIdx].t) < target) {
            uint8_t k = song.ev[evIdx].st & 0xF0;
            if (k != 0x80 && k != 0x90) syn.event(song.ev[evIdx]);
            ++evIdx;
        }
        cur = target;
    }
    void mix(float *out, int frames, int rate) override {
        setRate(rate);
        const int64_t lengthS = std::max<int64_t>(1, sampleOf(song.length));
        int done = 0;
        while (done < frames) {
            if (finishing) {
                int n = (int)std::min<int64_t>(frames - done, tailLeft);
                if (n > 0) { syn.render(out + done * 2, n); done += n; tailLeft -= n; }
                if (tailLeft <= 0) { syn.allSoundOff(); playing = false; ended = true; restart(); return; }
                continue;
            }
            while (evIdx < song.ev.size() && sampleOf(song.ev[evIdx].t) <= cur) syn.event(song.ev[evIdx++]);
            if (cur >= lengthS) {
                syn.allNotesOff();
                if (loopsLeft == -1 || loopsLeft > 1) {
                    if (loopsLeft > 1) --loopsLeft;
                    syn.resetControllers();
                    evIdx = 0; cur = 0;
                    if (song.forceProgram >= 0) syn.ch[0].program = (uint8_t)song.forceProgram;
                } else { finishing = true; tailLeft = (int64_t)(song.tail * rate); }
                continue;
            }
            int64_t nextS = evIdx < song.ev.size() ? std::min(sampleOf(song.ev[evIdx].t), lengthS) : lengthS;
            int n = (int)std::max<int64_t>(1, std::min<int64_t>(std::min(frames - done, 128), nextS - cur));
            syn.render(out + done * 2, n);
            cur += n; done += n;
        }
    }
};

// =============================================================================================
//  Motor
// =============================================================================================
AudioEngine::AudioEngine() {}
AudioEngine::~AudioEngine() {}

void AudioEngine::setRate(int hz) { if (hz >= 8000 && hz <= 192000) rate_ = hz; }

int AudioEngine::add(std::unique_ptr<AudioPlayer> p) {
    int id = nextId_++;
    p->lastUse = ++clock_;
    players_[id] = std::move(p);
    evict();
    return id;
}

void AudioEngine::evict() {
    const size_t kMax = 48, kKeep = 32;
    if (players_.size() <= kMax) return;
    while (players_.size() > kKeep) {
        auto victim = players_.end();
        for (auto it = players_.begin(); it != players_.end(); ++it)
            if (!it->second->playing && (victim == players_.end() || it->second->lastUse < victim->second->lastUse)) victim = it;
        if (victim == players_.end()) break;
        players_.erase(victim);
    }
}

static bool isMidiHeader(const uint8_t *d, size_t n) {
    return (n >= 4 && memcmp(d, "MThd", 4) == 0) || (n >= 12 && memcmp(d, "RIFF", 4) == 0 && memcmp(d + 8, "RMID", 4) == 0);
}

int AudioEngine::openData(const uint8_t *data, size_t size) {
    if (!data || size < 12) return 0;
    std::unique_ptr<AudioPlayer> p;
    if (isMidiHeader(data, size)) {
        MidiSong s;
        if (!parseMidi(data, size, s)) return 0;
        p.reset(new MidiPlayer(std::move(s)));
    } else {
        WavData w;
        if (!decodeWav(data, size, w)) return 0;
        p.reset(new WavPlayer(std::move(w)));
    }
    Guard g;
    return add(std::move(p));
}

int AudioEngine::openTone(const uint8_t *seq, size_t size) {
    MidiSong s;
    if (!seq || !buildToneSong(seq, size, s)) return 0;
    std::unique_ptr<AudioPlayer> p(new MidiPlayer(std::move(s)));
    Guard g;
    return add(std::move(p));
}

bool AudioEngine::play(int h, int loops) {
    Guard g;
    auto it = players_.find(h);
    if (it == players_.end()) return false;
    AudioPlayer *p = it->second.get();
    p->lastUse = ++clock_;
    p->loopsLeft = loops == 0 ? 1 : loops;
    p->ended = false;
    p->playing = true;
    return true;
}

void AudioEngine::stop(int h) {
    Guard g;
    auto it = players_.find(h);
    if (it == players_.end()) return;
    if (it->second->playing) { it->second->playing = false; it->second->onStop(); }
}

void AudioEngine::close(int h) { Guard g; players_.erase(h); }

void AudioEngine::setVolume(int h, int level) {
    Guard g;
    auto it = players_.find(h);
    if (it != players_.end()) it->second->volume = (level < 0 ? 0 : level > 100 ? 100 : level) / 100.f;
}

int AudioEngine::state(int h) {
    Guard g;
    auto it = players_.find(h);
    return it == players_.end() ? -1 : (it->second->playing ? 1 : 0);
}

int64_t AudioEngine::timeUs(int h) {
    Guard g;
    auto it = players_.find(h);
    return it == players_.end() ? 0 : it->second->timeUs(rate_);
}

int64_t AudioEngine::durationUs(int h) {
    Guard g;
    auto it = players_.find(h);
    return it == players_.end() ? -1 : it->second->durationUs();
}

void AudioEngine::seekUs(int h, int64_t us) {
    Guard g;
    auto it = players_.find(h);
    if (it != players_.end()) it->second->seekUs(us, rate_);
}

void AudioEngine::playTone(int note, int ms, int volume) {
    if (note < 0 || note > 127 || ms <= 0) return;
    MidiSong s;
    s.forceProgram = 80; s.tail = 0.06;
    double len = std::min(ms, 60000) / 1000.0;
    s.ev.push_back({0, 0x90, (uint8_t)note, (uint8_t)std::max(1, std::min(127, volume * 127 / 100))});
    s.ev.push_back({len, 0x80, (uint8_t)note, 0});
    s.length = len + 0.01;
    std::unique_ptr<AudioPlayer> p(new MidiPlayer(std::move(s)));
    p->autoClose = true; p->playing = true;
    Guard g;
    add(std::move(p));
}

void AudioEngine::closeAll() { Guard g; players_.clear(); }
void AudioEngine::setMaster(int percent) { Guard g; master_ = percent < 0 ? 0 : percent > 100 ? 100 : percent; }
void AudioEngine::setPaused(bool p) { Guard g; paused_ = p; }

void AudioEngine::render(int16_t *out, int frames) {
    if (frames <= 0) return;
    mixbuf_.assign((size_t)frames * 2, 0.f);
    if (!paused_) {
        for (auto it = players_.begin(); it != players_.end();) {
            AudioPlayer *p = it->second.get();
            if (p->playing) p->mix(mixbuf_.data(), frames, rate_);
            if (p->autoClose && !p->playing) it = players_.erase(it); else ++it;
        }
    }
    const float mg = master_ / 100.f;
    for (int i = 0; i < frames * 2; ++i) {
        float x = mixbuf_[i] * mg;
        float a = x < 0 ? -x : x;
        if (a > 0.8f) { float s = 0.8f + 0.2f * tanhf((a - 0.8f) / 0.2f); x = x < 0 ? -s : s; }
        out[i] = (int16_t)(x * 32767.f);
    }
}

AudioEngine &audioEngine() {
    static AudioEngine e;
    return e;
}
