// Ejecuta un MIDlet con el runtime real en el PC y vuelca fotogramas (PPM) para revisarlos.
//   midprun <cldc.bin> <juego.jar> <frames> <dumpCada> <prefijoSalida> [tecla@frame...]
#include "../source/runtime.h"
#include "../source/audio.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <time.h>
#include <vector>
// Solo para pruebas en PC: JPEG/GIF/BMP con stb_image (en la Wii U lo aporta SDL_image).
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
static bool stbDecode(const uint8_t *d, size_t n, int &w, int &h, std::vector<uint32_t> &px) {
    int c; unsigned char *o = stbi_load_from_memory(d, (int)n, &w, &h, &c, 4);
    if (!o) return false;
    px.resize((size_t)w * h);
    for (size_t i = 0; i < px.size(); ++i) px[i] = 0xFF000000u | (o[i * 4] << 16) | (o[i * 4 + 1] << 8) | o[i * 4 + 2];
    stbi_image_free(o); return true;
}

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "uso\n"); return 2; }
    FILE *f = fopen(argv[1], "rb"); if (!f) return 2;
    static std::vector<uint8_t> cldc; uint8_t buf[8192]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) cldc.insert(cldc.end(), buf, buf + n);
    fclose(f);
    setCldcData(cldc.data(), cldc.size());
    setExtraImageDecoder(stbDecode);
    ensureDirs();
    GameInfo g; if (!loadGameInfo(argv[2], g)) { fprintf(stderr, "jar?\n"); return 2; }
    GameConfig cfg;
    if (getenv("CAP")) cfg.fpsLimit = atoi(getenv("CAP"));
    if (getenv("NOTIFY_PAUSE")) cfg.notifyPause = true;       // comportamiento antiguo: avisar con hideNotify/showNotify
    if (getenv("MIDLET")) cfg.midletIndex = atoi(getenv("MIDLET"));    // MIDlet-2, -3... del JAR (índice desde 0)
    if (getenv("RW")) cfg.screenWidth = atoi(getenv("RW"));
    if (getenv("RH")) cfg.screenHeight = atoi(getenv("RH"));
    Runtime *rt = createRuntime();
    if (!rt->start(g, cfg)) { fprintf(stderr, "start: %s\n", rt->status().c_str()); return 3; }
    int frames = atoi(argv[3]), every = atoi(argv[4]);
    struct Pt { int x, y, frame; bool down; };
    std::vector<Pt> pts;                                      // TOUCH="x,y@frame:1 x,y@frame:0": toques en la pantalla del juego
    if (getenv("TOUCH")) { std::string t = getenv("TOUCH"); size_t i = 0; while (i < t.size()) { size_t e = t.find(' ', i); if (e == std::string::npos) e = t.size(); int x, y, fr, d; if (sscanf(t.substr(i, e - i).c_str(), "%d,%d@%d:%d", &x, &y, &fr, &d) == 4) pts.push_back({x, y, fr, d != 0}); i = e + 1; } }
    struct Ev { int key, frame; bool down; };
    std::vector<Ev> evs;
    for (int i = 6; i < argc; ++i) { int k, fr, d; if (sscanf(argv[i], "%d@%d:%d", &k, &fr, &d) == 3) evs.push_back({k, fr, d != 0}); }
    // Audio: si AUDIO_OUT está definido, se renderiza el motor al ritmo del reloj real y se guarda como WAV
    const char *audioOut = getenv("AUDIO_OUT");
    std::vector<int16_t> pcm; long long rendered = 0;
    auto t0 = std::chrono::steady_clock::now();
    audioEngine().setRate(48000);
    auto pump = [&]() {
        if (!audioOut) return;
        double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        long long want = (long long)(el * 48000) - rendered;
        while (want > 0) { int n = want > 1024 ? 1024 : (int)want; int16_t b[2048]; audioEngine().render(b, n); pcm.insert(pcm.end(), b, b + n * 2); rendered += n; want -= n; }
    };
    double accMs = 0, maxMs = 0;
    for (int fr = 0; fr < frames && !rt->finished(); ++fr) {
        for (auto &e : evs) if (e.frame == fr) rt->keyEvent(e.key, e.down);
        for (auto &q : pts) if (q.frame == fr) rt->pointerEvent(q.x, q.y, q.down);
        // PAUSE_AT / RESUME_AT: imitan abrir y cerrar el menú en juego (+ y -) en esos fotogramas
        if (getenv("PAUSE_AT") && fr == atoi(getenv("PAUSE_AT"))) { fprintf(stderr, "[test] pause(true) en fotograma %d\n", fr); rt->pause(true); }
        if (getenv("RESUME_AT") && fr == atoi(getenv("RESUME_AT"))) { fprintf(stderr, "[test] pause(false) en fotograma %d\n", fr); rt->pause(false); }
        { auto a = std::chrono::steady_clock::now(); rt->update(); double ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count(); accMs += ms; if (ms > maxMs) maxMs = ms; if (fr % 100 == 99) { fprintf(stderr, "frames %d-%d: media %.2f ms/fotograma, max %.1f ms\n", fr-99, fr, accMs/100, maxMs); accMs = 0; maxMs = 0; } }
        pump();
        if (fr % every == every - 1) {
            std::string name = std::string(argv[5]) + std::to_string(fr) + ".ppm";
            FILE *o = fopen(name.c_str(), "wb");
            fprintf(o, "P6\n%d %d\n255\n", rt->width(), rt->height());
            const uint32_t *p = rt->pixels();
            for (int i = 0; i < rt->width() * rt->height(); ++i) { uint8_t c[3] = {(uint8_t)(p[i] >> 16), (uint8_t)(p[i] >> 8), (uint8_t)p[i]}; fwrite(c, 1, 3, o); }
            fclose(o);
        }
        if (fr % (getenv("SLEEPEVERY") ? atoi(getenv("SLEEPEVERY")) : 50) == 0) { struct timespec ts = {0, 16000000}; nanosleep(&ts, nullptr); }   // dejar pasar el tiempo real (Thread.sleep)
    }
    if (audioOut) {
        FILE *o = fopen(audioOut, "wb");
        uint32_t dl = (uint32_t)(pcm.size() * 2), sr = 48000, br = sr * 4, fl = 16, rl = 36 + dl; uint16_t ch = 2, bits = 16, ba = 4, fmt = 1;
        fwrite("RIFF", 1, 4, o); fwrite(&rl, 4, 1, o); fwrite("WAVEfmt ", 1, 8, o); fwrite(&fl, 4, 1, o); fwrite(&fmt, 2, 1, o); fwrite(&ch, 2, 1, o);
        fwrite(&sr, 4, 1, o); fwrite(&br, 4, 1, o); fwrite(&ba, 2, 1, o); fwrite(&bits, 2, 1, o); fwrite("data", 1, 4, o); fwrite(&dl, 4, 1, o);
        fwrite(pcm.data(), 2, pcm.size(), o); fclose(o);
    }
    fprintf(stderr, "status: %s finished=%d\n", rt->status().c_str(), (int)rt->finished());
    delete rt;
}
