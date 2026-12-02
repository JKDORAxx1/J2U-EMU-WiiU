// Renderiza un archivo WAV/MID/secuencia de tonos con el motor de audio y lo escribe como WAV 16 bits estéreo (para el PC).
//   audiotest <entrada> <salida.wav> [loops] [segundosMax] [rate] [tone]
#include "../source/audio.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "uso\n"); return 2; }
    FILE *f = fopen(argv[1], "rb"); if (!f) return 2;
    std::vector<uint8_t> data; uint8_t buf[65536]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) data.insert(data.end(), buf, buf + n);
    fclose(f);
    int loops = argc > 3 ? atoi(argv[3]) : 1;
    double maxSec = argc > 4 ? atof(argv[4]) : 30;
    int rate = argc > 5 ? atoi(argv[5]) : 48000;
    bool tone = argc > 6 && !strcmp(argv[6], "tone");
    AudioEngine &e = audioEngine();
    e.setRate(rate);
    int h = tone ? e.openTone(data.data(), data.size()) : e.openData(data.data(), data.size());
    if (!h) { fprintf(stderr, "FORMATO NO SOPORTADO\n"); return 3; }
    fprintf(stderr, "duracion=%lld us\n", (long long)e.durationUs(h));
    e.play(h, loops);
    std::vector<int16_t> out;
    int16_t blk[1024 * 2];
    while (e.state(h) == 1 && out.size() < (size_t)(maxSec * rate * 2)) { e.render(blk, 1024); out.insert(out.end(), blk, blk + 2048); }
    fprintf(stderr, "frames=%zu estado_final=%d\n", out.size() / 2, e.state(h));
    FILE *o = fopen(argv[2], "wb");
    uint32_t dl = (uint32_t)(out.size() * 2), sr = (uint32_t)rate, br = sr * 4; uint16_t ch = 2, bits = 16, ba = 4, fmt = 1; uint32_t fl = 16, rl = 36 + dl;
    fwrite("RIFF", 1, 4, o); fwrite(&rl, 4, 1, o); fwrite("WAVEfmt ", 1, 8, o); fwrite(&fl, 4, 1, o); fwrite(&fmt, 2, 1, o); fwrite(&ch, 2, 1, o);
    fwrite(&sr, 4, 1, o); fwrite(&br, 4, 1, o); fwrite(&ba, 2, 1, o); fwrite(&bits, 2, 1, o); fwrite("data", 1, 4, o); fwrite(&dl, 4, 1, o);
    fwrite(out.data(), 2, out.size(), o); fclose(o);
}
