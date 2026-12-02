#include "runtime.h"
#include "jar.h"

// Runtime de marcador de posición: valida que el JAR abre y muestra un patrón animado
// con un cuadro que se mueve con la cruceta. NO ejecuta el código del juego.
class PlaceholderRuntime : public Runtime {
    int w = 240, h = 320;
    std::vector<uint32_t> fb;
    int frame = 0, px = 0, py = 0, vx = 0, vy = 0;
    bool paused = false, ok = false;
    std::string msg;

public:
    bool start(const GameInfo &g, const GameConfig &c) override {
        Jar jar;
        ok = jar.open(g.path);
        msg = ok ? "JAR cargado; falta el intérprete de bytecode" : "No se pudo abrir el JAR";
        resize(c.screenWidth, c.screenHeight);
        frame = 0;
        return ok;
    }
    void stop() override { fb.clear(); }
    void pause(bool p) override { paused = p; }
    void resize(int nw, int nh) override {
        w = nw; h = nh;
        fb.assign((size_t)w * h, 0xFF000000u);
        px = w / 2 - 8; py = h / 2 - 8;
    }
    void keyEvent(int k, bool d) override {
        int s = d ? 3 : 0;
        if (k == KEY_LEFT) vx = -s; else if (k == KEY_RIGHT) vx = s;
        else if (k == KEY_UP) vy = -s; else if (k == KEY_DOWN) vy = s;
    }
    void pointerEvent(int x, int y, bool d) override { if (d) { px = x - 8; py = y - 8; } }
    void update() override {
        if (paused || fb.empty()) return;
        ++frame;
        px += vx; py += vy;
        px = px < 0 ? 0 : (px > w - 16 ? w - 16 : px);
        py = py < 0 ? 0 : (py > h - 16 ? h - 16 : py);
        for (int y = 0; y < h; ++y) {
            uint32_t *row = &fb[(size_t)y * w];
            for (int x = 0; x < w; ++x) {
                bool border = x < 2 || y < 2 || x >= w - 2 || y >= h - 2;
                int g = ((x + frame) / 8 + y / 8) & 1 ? 0x30 : 0x20;
                row[x] = border ? 0xFFFFFFFFu : (0xFF000000u | (g << 16) | (g << 8) | (g + 0x20));
            }
        }
        for (int y = py; y < py + 16 && y < h; ++y)
            for (int x = px; x < px + 16 && x < w; ++x) fb[(size_t)y * w + x] = 0xFFFF5030u;
    }
    const uint32_t *pixels() const override { return fb.data(); }
    int width() const override { return w; }
    int height() const override { return h; }
    bool isReal() const override { return false; }
    std::string status() const override { return msg; }
};

Runtime *createJ2meRuntime();      // j2me_runtime.cpp
const uint8_t *g_cldcData = nullptr;
size_t g_cldcSize = 0;
void setCldcData(const uint8_t *data, size_t size) { g_cldcData = data; g_cldcSize = size; }
Runtime *createRuntime() { return g_cldcData ? createJ2meRuntime() : new PlaceholderRuntime(); }
