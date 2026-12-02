// Mapeo táctil virtual: hace que el mando "toque" la pantalla del juego (para juegos J2ME que solo usan pointerPressed/Dragged/Released).
// Sin dependencias de SDL: lo usan main.cpp y las pruebas (tests/input_test.cpp).
#pragma once
#include <algorithm>
#include <cmath>
#include "config.h"

// ----------------------------------------------------------------------------- geometría
// (u,v) en [0,1] sobre la imagen del juego SIN girar  <->  píxel de pantalla. "rot" = cuartos de vuelta horarios de la imagen.
// (bx,by,bw,bh) = rectángulo que ocupa en pantalla la imagen YA girada (es el mismo que usa gameDest() en main.cpp).
inline void tmNormToScreen(double u, double v, int bx, int by, int bw, int bh, int rot, double &sx, double &sy) {
    double uw = (rot & 1) ? bh : bw, uh = (rot & 1) ? bw : bh;
    double x = (u - 0.5) * uw, y = (v - 0.5) * uh, dx, dy;
    switch (rot & 3) {
        case 1: dy = x; dx = -y; break;
        case 2: dx = -x; dy = -y; break;
        case 3: dy = -x; dx = y; break;
        default: dx = x; dy = y;
    }
    sx = bx + bw / 2.0 + dx; sy = by + bh / 2.0 + dy;
}
inline bool tmScreenToNorm(double sx, double sy, int bx, int by, int bw, int bh, int rot, double &u, double &v) {
    if (bw <= 0 || bh <= 0) return false;
    double dx = sx - (bx + bw / 2.0), dy = sy - (by + bh / 2.0), x, y;
    switch (rot & 3) {
        case 1: x = dy; y = -dx; break;
        case 2: x = -dx; y = -dy; break;
        case 3: x = -dy; y = dx; break;
        default: x = dx; y = dy;
    }
    double uw = (rot & 1) ? bh : bw, uh = (rot & 1) ? bw : bh;
    u = x / uw + 0.5; v = y / uh + 0.5;
    return true;
}
// Dirección vista en PANTALLA (derecha = +x, abajo = +y) -> dirección sobre la imagen del juego sin girar.
inline void tmRotateDir(int rot, float mx, float my, float &gx, float &gy) {
    switch (rot & 3) {
        case 1: gx = my; gy = -mx; break;
        case 2: gx = -mx; gy = -my; break;
        case 3: gx = -my; gy = mx; break;
        default: gx = mx; gy = my;
    }
}

// ----------------------------------------------------------------------------- un solo puntero
// J2ME solo tiene UN puntero. Varias fuentes (dedo, controles virtuales, cursor) se turnan: la última en pulsar manda;
// si otra estaba pulsada se le envía "soltar" antes. Una fuente desplazada NO recupera el puntero sola al moverse
// (si no, un stick y un botón se robarían el toque en cada fotograma); tiene que soltar y volver a pulsar.
enum { SRC_NONE = -1, SRC_FINGER = 1000, SRC_CURSOR = 1001 };      // 0..23 = índice del control virtual
typedef void (*PointerSink)(int x, int y, bool down);

struct PointerMux {
    PointerSink sink = nullptr;
    int active = SRC_NONE, lx = 0, ly = 0;
    void send(int x, int y, bool down) { lx = x; ly = y; if (sink) sink(x, y, down); }
    void press(int src, int x, int y) {
        if (active == src) { move(src, x, y); return; }
        if (active != SRC_NONE) send(lx, ly, false);
        active = src;
        send(x, y, true);
    }
    void move(int src, int x, int y) {
        if (active != src || (x == lx && y == ly)) return;
        send(x, y, true);
    }
    void release(int src) { releaseAt(src, lx, ly); }
    void releaseAt(int src, int x, int y) {
        if (active != src) return;
        active = SRC_NONE;
        send(x, y, false);
    }
    void releaseAll() { if (active != SRC_NONE) release(active); }
};

// ----------------------------------------------------------------------------- mapeador
class TouchMapper {
public:
    PointerMux mux;
    const GameConfig *cfg = nullptr;
    int gw = 240, gh = 320, rot = 0;                  // tamaño del juego y giro de la imagen (se actualizan con setGeometry)
    float cursorU = 0.5f, cursorV = 0.5f;             // posición del cursor libre (fracción de la imagen sin girar)
    bool cursorDown = false;

    TouchMapper(PointerSink sink, const GameConfig *c) { mux.sink = sink; cfg = c; }

    void setGeometry(int w, int h, int r) { if (w > 0) gw = w; if (h > 0) gh = h; rot = r & 3; }
    bool enabled() const { return cfg && cfg->tmOn; }

    // ¿Esta entrada física la gestiona el mapeo táctil (y por tanto NO envía su tecla J2ME)?
    bool consumes(int pi) const {
        if (!enabled()) return false;
        for (const VirtualControl &c : cfg->tmControls) {
            if (c.type == VC_BUTTON && c.input == pi) return true;
            if (c.type == VC_STICK && stickUses(c.input, pi)) return true;
        }
        if (cfg->cursorStick != CURSOR_OFF) {
            if (pi == cfg->cursorClick) return true;
            if (stickUses(cfg->cursorStick == CURSOR_LEFT ? VS_LEFT : VS_RIGHT, pi)) return true;
        }
        return false;
    }

    // Entrada digital (botones, cruceta, gatillos, clics de stick y direcciones de stick).
    void input(int pi, bool down) {
        if (pi < 0 || pi >= PI_COUNT) return;
        padHeld[pi] = down;
        if (!cfg) return;
        for (size_t i = 0; i < cfg->tmControls.size() && i < (size_t)kMaxVirtualControls; ++i) {
            const VirtualControl &c = cfg->tmControls[i];
            if (c.type != VC_BUTTON || c.input != pi) continue;
            if (down && enabled()) { btnDown[i] = true; mux.press((int)i, px(c.x), py(c.y)); }
            else if (!down && btnDown[i]) { btnDown[i] = false; mux.release((int)i); }
        }
        if (pi == cfg->cursorClick) {
            if (down && enabled() && cfg->cursorStick != CURSOR_OFF) { cursorDown = true; mux.press(SRC_CURSOR, px(cursorU), py(cursorV)); }
            else if (!down && cursorDown) { cursorDown = false; mux.release(SRC_CURSOR); }
        }
    }
    // Ejes analógicos: 0 = stick izq. X, 1 = izq. Y, 2 = der. X, 3 = der. Y; valor -1..1 (Y positivo = abajo).
    void axis(int which, float v) { if (which >= 0 && which < 4) ax[which] = std::max(-1.f, std::min(1.f, v)); }

    // Una vez por fotograma de la interfaz (dt en segundos): mueve el cursor y convierte sticks en arrastres.
    void tick(float dt) {
        if (!enabled()) { if (anyMapped()) releaseMapped(); return; }      // con el mapeo apagado solo se sueltan SUS toques, nunca el del dedo
        if (dt > 0.1f) dt = 0.1f;
        if (cfg->cursorStick != CURSOR_OFF) {
            int o = cfg->cursorStick == CURSOR_LEFT ? 0 : 2;
            float sx = ax[o], sy = ax[o + 1], m = std::sqrt(sx * sx + sy * sy);
            if (m > kCursorDead) {
                float k = std::min(1.f, (m - kCursorDead) / (1.f - kCursorDead));
                k *= k;                                                     // curva: fino cerca del centro, rápido al final
                float speed = (0.25f + 0.15f * cfg->cursorSpeed) * k * dt;  // fracciones de pantalla por segundo
                float gx, gy;
                tmRotateDir(rot, sx / m * speed, sy / m * speed, gx, gy);
                cursorU = std::max(0.f, std::min(1.f, cursorU + gx));
                cursorV = std::max(0.f, std::min(1.f, cursorV + gy));
            }
            if (cursorDown) mux.move(SRC_CURSOR, px(cursorU), py(cursorV));
        }
        for (size_t i = 0; i < cfg->tmControls.size() && i < (size_t)kMaxVirtualControls; ++i) {
            const VirtualControl &c = cfg->tmControls[i];
            if (c.type != VC_STICK) continue;
            float vx = 0, vy = 0;
            stickVec(c.input, vx, vy);
            float m = std::sqrt(vx * vx + vy * vy);
            if (m > 1.f) { vx /= m; vy /= m; m = 1.f; }
            svx[i] = vx; svy[i] = vy;
            int cx = px(c.x), cy = py(c.y), tx, ty;
            target(c, vx, vy, tx, ty);
            if (!stickOn[i] && m > kStickOn) { stickOn[i] = true; mux.press((int)i, cx, cy); mux.move((int)i, tx, ty); }   // primero en el centro, luego arrastra
            else if (stickOn[i] && m < kStickOff) { stickOn[i] = false; svx[i] = svy[i] = 0; mux.move((int)i, cx, cy); mux.release((int)i); }
            else if (stickOn[i]) mux.move((int)i, tx, ty);
        }
    }

    // Suelta todo lo que el mapeo tenga pulsado (al abrir el menú, desactivar el mapeo o cerrar el juego).
    void releaseAll() {
        mux.releaseAll();
        for (int i = 0; i < kMaxVirtualControls; ++i) { btnDown[i] = stickOn[i] = false; svx[i] = svy[i] = 0; }
        cursorDown = false;
    }
    // Estado limpio al empezar/terminar un juego (no envía nada: el runtime puede no existir).
    void reset() {
        mux.active = SRC_NONE; mux.lx = mux.ly = 0;
        for (int i = 0; i < kMaxVirtualControls; ++i) { btnDown[i] = stickOn[i] = false; svx[i] = svy[i] = 0; }
        for (int i = 0; i < PI_COUNT; ++i) padHeld[i] = false;
        for (float &a : ax) a = 0;
        cursorDown = false; cursorU = cursorV = 0.5f;
    }
    // Igual que releaseAll(), pero sin tocar el puntero del DEDO. Con el mapeo desactivado (el valor por defecto) tick() llamaba a releaseAll()
    // en cada fotograma y soltaba también el toque del GamePad: el juego recibía "pulsar" y "soltar" casi a la vez, y arrastrar o mantener no funcionaba.
    void releaseMapped() {
        if (mux.active != SRC_NONE && mux.active != SRC_FINGER) mux.release(mux.active);
        for (int i = 0; i < kMaxVirtualControls; ++i) { btnDown[i] = stickOn[i] = false; svx[i] = svy[i] = 0; }
        cursorDown = false;
    }
    bool anyMapped() const {
        if ((mux.active != SRC_NONE && mux.active != SRC_FINGER) || cursorDown) return true;
        for (int i = 0; i < kMaxVirtualControls; ++i) if (btnDown[i] || stickOn[i]) return true;
        return false;
    }
    bool anyActive() const {
        if (mux.active != SRC_NONE || cursorDown) return true;
        for (int i = 0; i < kMaxVirtualControls; ++i) if (btnDown[i] || stickOn[i]) return true;
        return false;
    }

    // Para dibujar
    bool pressed(int i) const { return i >= 0 && i < kMaxVirtualControls && (btnDown[i] || stickOn[i]); }
    float vecX(int i) const { return i >= 0 && i < kMaxVirtualControls ? svx[i] : 0.f; }
    float vecY(int i) const { return i >= 0 && i < kMaxVirtualControls ? svy[i] : 0.f; }

    static bool stickUses(int src, int pi) {
        switch (src) {
            case VS_LEFT: return pi >= PI_LS_UP && pi <= PI_LS_RIGHT;
            case VS_RIGHT: return pi >= PI_RS_UP && pi <= PI_RS_RIGHT;
            case VS_DPAD: return pi >= PI_UP && pi <= PI_RIGHT;
        }
        return false;
    }

private:
    static constexpr float kStickOn = 0.35f, kStickOff = 0.20f, kCursorDead = 0.15f;
    bool padHeld[PI_COUNT] = {};
    float ax[4] = {};
    bool btnDown[kMaxVirtualControls] = {}, stickOn[kMaxVirtualControls] = {};
    float svx[kMaxVirtualControls] = {}, svy[kMaxVirtualControls] = {};

    int px(float u) const { return std::max(0, std::min(gw - 1, (int)std::floor(u * gw))); }
    int py(float v) const { return std::max(0, std::min(gh - 1, (int)std::floor(v * gh))); }
    void stickVec(int src, float &vx, float &vy) const {
        if (src == VS_LEFT) { vx = ax[0]; vy = ax[1]; }
        else if (src == VS_RIGHT) { vx = ax[2]; vy = ax[3]; }
        else {
            vx = (padHeld[PI_RIGHT] ? 1.f : 0.f) - (padHeld[PI_LEFT] ? 1.f : 0.f);
            vy = (padHeld[PI_DOWN] ? 1.f : 0.f) - (padHeld[PI_UP] ? 1.f : 0.f);
        }
    }
    // Punto del juego (píxeles) al que se arrastra el toque para una inclinación (vx,vy) vista en pantalla.
    void target(const VirtualControl &c, float vx, float vy, int &tx, int &ty) const {
        float gx, gy;
        tmRotateDir(rot, vx, vy, gx, gy);
        float rad = c.r * (float)std::min(gw, gh);
        tx = std::max(0, std::min(gw - 1, (int)std::floor(c.x * gw + gx * rad)));
        ty = std::max(0, std::min(gh - 1, (int)std::floor(c.y * gh + gy * rad)));
    }
};
