// J2U Emulator - interfaz principal (SDL2). Biblioteca de juegos, menús, ajustes y menú en juego.
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef __WIIU__
#include <coreinit/memory.h>
#include <gx2/display.h>          // GX2SetTVEnable / GX2SetDRCEnable: encender o apagar cada pantalla
#include "logo_bin.h"          // generado por bin2o a partir de data/logo.bin (logo PNG 256x256)
#include "cldc_bin.h"          // generado por bin2o a partir de data/cldc.bin (librería Java base)
#endif

#include "audio.h"
#include "axout.h"
#include "config.h"
#include "ftp_server.h"
#include "i18n.h"
#include "library.h"
#include "runtime.h"
#include "touchmap.h"

static const int SW = 1280, SH = 720;

// ----------------------------------------------------------------------------- tema
// ----------------------------------------------------------------------------- temas
// Todos los colores de la interfaz salen de aquí. Cambiar de tema solo reasigna estas variables: no cuesta nada en tiempo de ejecución.
struct Theme {
    const char *name; bool light;
    SDL_Color bg, panel, tile, accent, text, dim, top, onTop, scrim;
};
static const Theme kThemes[] = {
    // Temas inspirados en consolas de Nintendo (el tema 0 es el de Wii U). Orden de campos: nombre, claro, fondo, panel, ficha, acento, texto, texto tenue, barra superior, texto de la barra, velo.
    {"Wii U",           true,  {243, 247, 251, 255}, {255, 255, 255, 250}, {226, 237, 249, 255}, {0, 128, 192, 255},   {30, 46, 70, 255},    {94, 112, 136, 255},  {0, 128, 192, 255},  {255, 255, 255, 255}, {20, 40, 70, 130}},
    {"Super Nintendo",  true,  {212, 212, 218, 255}, {238, 238, 242, 250}, {190, 190, 202, 255}, {92, 68, 158, 255},   {38, 34, 58, 255},    {102, 98, 124, 255},  {92, 68, 158, 255},  {255, 255, 255, 255}, {40, 30, 70, 130}},
    {"Wii",             true,  {238, 242, 246, 255}, {255, 255, 255, 250}, {219, 228, 237, 255}, {32, 160, 220, 255},  {50, 62, 76, 255},    {118, 132, 146, 255}, {32, 160, 220, 255}, {255, 255, 255, 255}, {30, 50, 70, 120}},
};
static const int kThemeCount = (int)(sizeof(kThemes) / sizeof(kThemes[0]));
static const Theme *gTheme = &kThemes[0];
static SDL_Color C_BG1, C_PANEL, C_TILE, C_ACCENT, C_TEXT, C_DIM, C_TOP, C_ONTOP, C_SCRIM;
static void applyTheme(int i) {
    if (i < 0 || i >= kThemeCount) i = 0;
    gTheme = &kThemes[i];
    C_BG1 = gTheme->bg; C_PANEL = gTheme->panel; C_TILE = gTheme->tile; C_ACCENT = gTheme->accent; C_TEXT = gTheme->text;
    C_DIM = gTheme->dim; C_TOP = gTheme->top; C_ONTOP = gTheme->onTop; C_SCRIM = gTheme->scrim;
}

// ----------------------------------------------------------------------------- estado global
static SDL_Window *gWin;
static SDL_Renderer *gRen;
static std::map<int, TTF_Font *> gFonts;
static std::vector<uint8_t> gFontData;
static std::string gFontPath;
static bool gRunning = true;

struct TextKey {
    std::string s; int size;
    bool operator<(const TextKey &o) const {
        if (size != o.size) return size < o.size;
        return s < o.s;
    }
};
// El texto se renderiza UNA vez en blanco y se tiñe con SDL_SetTextureColorMod: cambiar la selección de un menú o el tema
// ya no vuelve a rasterizar ni a subir texturas (antes la clave incluía el color y cada resaltado generaba texto nuevo).
struct TextEntry { SDL_Texture *tex; SDL_Point sz; uint32_t used; };   // used = número de fotograma del último uso
static std::map<TextKey, TextEntry> gTextCache;
static uint32_t gFrameNo = 0;
static const size_t kTextCacheMax = 1200, kTextEvictStep = 48;
// Cuando la caché se llena se descartan SOLO los textos menos usados (de 48 en 48). Antes se destruía y rasterizaba todo de golpe
// al pasar de 700 textos, y ese fotograma se quedaba congelado.
static void evictText() {
    std::vector<std::map<TextKey, TextEntry>::iterator> v;
    v.reserve(gTextCache.size());
    for (auto it = gTextCache.begin(); it != gTextCache.end(); ++it) if (it->second.used + 1 < gFrameNo) v.push_back(it);
    size_t n = std::min(kTextEvictStep, v.size());
    if (!n) return;
    std::partial_sort(v.begin(), v.begin() + (long)n, v.end(), [](const std::map<TextKey, TextEntry>::iterator &a, const std::map<TextKey, TextEntry>::iterator &b) { return a->second.used < b->second.used; });
    for (size_t i = 0; i < n; ++i) { SDL_DestroyTexture(v[i]->second.tex); gTextCache.erase(v[i]); }
}
static std::map<TextKey, SDL_Point> gSizeCache;
// Medición (se vuelca a cache/ui_perf.log cuando un fotograma tarda mucho)
static double gTtfMs = 0, gTexMs = 0; static int gNewText = 0;
static inline double nowMsF() { return SDL_GetPerformanceCounter() * 1000.0 / (double)SDL_GetPerformanceFrequency(); }

static TTF_Font *font(int size) {
    auto it = gFonts.find(size);
    if (it != gFonts.end()) return it->second;
    TTF_Font *f = nullptr;
    if (!gFontData.empty()) f = TTF_OpenFontRW(SDL_RWFromConstMem(gFontData.data(), (int)gFontData.size()), 0, size);
    if (!f && !gFontPath.empty()) f = TTF_OpenFont(gFontPath.c_str(), size);
    if (f) { TTF_SetFontHinting(f, TTF_HINTING_NONE); TTF_SetFontKerning(f, 0); }   // menos trabajo por glifo
    gFonts[size] = f;
    return f;
}

static SDL_Point textSize(const std::string &s, int size) {
    SDL_Point p = {0, size};
    if (s.empty()) return p;
    TextKey k{s, size};
    auto ct = gTextCache.find(k);
    if (ct != gTextCache.end()) return ct->second.sz;
    auto it = gSizeCache.find(k);
    if (it != gSizeCache.end()) return it->second;
    TTF_Font *f = font(size);
    if (f) { double t0 = nowMsF(); TTF_SizeUTF8(f, s.c_str(), &p.x, &p.y); gTtfMs += nowMsF() - t0; }
    if (gSizeCache.size() > 4000) gSizeCache.clear();
    gSizeCache[k] = p;
    return p;
}

static SDL_Texture *textTexture(const std::string &s, int size, SDL_Point &sz) {
    TextKey k{s, size};
    auto it = gTextCache.find(k);
    if (it == gTextCache.end()) {
        TTF_Font *f = font(size);
        if (!f) return nullptr;
        double t0 = nowMsF();
        SDL_Surface *sf = TTF_RenderUTF8_Blended(f, s.c_str(), SDL_Color{255, 255, 255, 255});
        double t1 = nowMsF();
        if (!sf) return nullptr;
        SDL_Texture *t = SDL_CreateTextureFromSurface(gRen, sf);
        sz = SDL_Point{sf->w, sf->h};
        SDL_FreeSurface(sf);
        gTtfMs += t1 - t0; gTexMs += nowMsF() - t1; ++gNewText;
        if (!t) return nullptr;
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        if (gTextCache.size() >= kTextCacheMax) evictText();
        it = gTextCache.emplace(k, TextEntry{t, sz, gFrameNo}).first;
    }
    it->second.used = gFrameNo;
    sz = it->second.sz;
    return it->second.tex;
}

// anchor: 0 = izquierda, 1 = centro, 2 = derecha
static void drawText(const std::string &s, int size, SDL_Color c, int x, int y, int anchor = 0) {
    if (s.empty()) return;
    SDL_Point sz;
    SDL_Texture *t = textTexture(s, size, sz);
    if (!t) return;
    SDL_SetTextureColorMod(t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t, c.a);
    SDL_Rect d = {x, y, sz.x, sz.y};
    if (anchor == 1) d.x -= d.w / 2; else if (anchor == 2) d.x -= d.w;
    SDL_RenderCopy(gRen, t, nullptr, &d);
}

// Recorta con "..." para que quepa en maxW. El resultado se guarda: antes se recalculaba carácter a carácter en CADA fotograma
// para cada juego visible (cientos de mediciones por fotograma y la caché de tamaños se vaciaba de golpe).
static std::unordered_map<std::string, std::string> gFitCache;
static std::string fitText(const std::string &s, int size, int maxW) {
    if (s.empty()) return s;
    const std::string key = std::to_string(size) + ':' + std::to_string(maxW) + ':' + s;
    auto f = gFitCache.find(key);
    if (f != gFitCache.end()) return f->second;
    std::string out;
    if (textSize(s, size).x <= maxW) out = s;
    else {
        size_t lo = 1, hi = s.size();                     // longitud del prefijo más largo que cabe con "..."
        while (lo < hi) {
            size_t mid = (lo + hi + 1) / 2;
            if (textSize(s.substr(0, mid) + "...", size).x <= maxW) lo = mid; else hi = mid - 1;
        }
        while (lo > 1 && ((uint8_t)s[lo] & 0xC0) == 0x80) --lo;   // no cortar a mitad de un carácter UTF-8
        out = s.substr(0, lo) + "...";
    }
    if (gFitCache.size() > 3000) gFitCache.clear();
    gFitCache.emplace(key, out);
    return out;
}

static void setCol(SDL_Color c) { SDL_SetRenderDrawColor(gRen, c.r, c.g, c.b, c.a); }
static void fillRect(int x, int y, int w, int h, SDL_Color c) { setCol(c); SDL_Rect r = {x, y, w, h}; SDL_RenderFillRect(gRen, &r); }

static void fillRound(int x, int y, int w, int h, int r, SDL_Color c) {
    setCol(c);
    r = std::min(r, std::min(w, h) / 2);
    SDL_Rect mid = {x, y + r, w, h - 2 * r};
    SDL_RenderFillRect(gRen, &mid);
    // Las filas consecutivas con el mismo recorte se dibujan como un solo rectángulo (menos llamadas por esquina).
    int i = 0;
    while (i < r) {
        float dy = r - i - 0.5f;
        int dx = r - (int)std::sqrt((float)(r * r) - dy * dy);
        int k = i + 1;
        while (k < r) {
            float dy2 = r - k - 0.5f;
            if (r - (int)std::sqrt((float)(r * r) - dy2 * dy2) != dx) break;
            ++k;
        }
        int n = k - i;
        SDL_Rect t = {x + dx, y + i, w - 2 * dx, n}, b = {x + dx, y + h - i - n, w - 2 * dx, n};
        SDL_RenderFillRect(gRen, &t);
        SDL_RenderFillRect(gRen, &b);
        i = k;
    }
}

// Fondo plano: un solo borrado por fotograma (antes eran ~270 rectángulos de degradado).
static void drawBackground() {
    SDL_SetRenderDrawColor(gRen, C_BG1.r, C_BG1.g, C_BG1.b, 255);
    SDL_RenderClear(gRen);
}

// ----------------------------------------------------------------------------- entrada
enum Btn { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_OK, B_BACK, B_X, B_Y, B_PLUS, B_MINUS, B_L, B_R, B_ZL, B_ZR, B_COUNT };
static bool gHeld[B_COUNT];
static uint32_t gHeldSince[B_COUNT], gLastRepeat[B_COUNT];
static GlobalConfig gGlobal;
static std::vector<SDL_GameController *> gPads;

struct Face { int ok, back, x, y; };

// Botones de cara PARA LOS MENÚS (biblioteca, menú de cada juego, menú del emulador y menú en juego): FIJOS.
// A físico = aceptar, B físico = volver. No dependen de ningún ajuste.
// Comprobado en la consola del usuario: SDL numera por NOMBRE (el A físico llega como SDL "A" y el B físico como SDL "B").
// Si en otra consola saliera al revés, basta con intercambiar kMenuOkBtn y kMenuBackBtn (y kMenuXBtn / kMenuYBtn).
static const int kMenuOkBtn = SDL_CONTROLLER_BUTTON_A, kMenuBackBtn = SDL_CONTROLLER_BUTTON_B;
static const int kMenuXBtn = SDL_CONTROLLER_BUTTON_X, kMenuYBtn = SDL_CONTROLLER_BUTTON_Y;
static Face menuFace(int) { return Face{kMenuOkBtn, kMenuBackBtn, kMenuXBtn, kMenuYBtn}; }

// Botones de cara (A/B/X/Y) tal como los numera SDL en esta plataforma.
static Face gameFace() { return menuFace(0); }       // juegos y menús usan los mismos botones físicos: A = SDL ok, B = SDL back

// Botones que no son de cara: cruceta, +, -, gatillos superiores y clics de stick. -1 = no asignable.
static int mapOther(int sdlBtn) {
    switch (sdlBtn) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return PI_UP;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return PI_DOWN;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return PI_LEFT;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return PI_RIGHT;
        case SDL_CONTROLLER_BUTTON_START: return PI_PLUS;
        case SDL_CONTROLLER_BUTTON_BACK: return PI_MINUS;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return PI_L;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return PI_R;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: return PI_L3;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return PI_R3;
    }
    return -1;
}

// Botón físico (según SDL) -> entrada del mando (PadInput) PARA LOS JUEGOS. -1 = no asignable.
static int mapButton(int sdlBtn) {
    Face f = gameFace();
    if (sdlBtn == f.ok) return PI_A;
    if (sdlBtn == f.back) return PI_B;
    if (sdlBtn == f.x) return PI_X;
    if (sdlBtn == f.y) return PI_Y;
    return mapOther(sdlBtn);
}

static int menuButton(int sdlBtn, int kind) {
    Face f = menuFace(kind);
    if (sdlBtn == f.ok) return PI_A;
    if (sdlBtn == f.back) return PI_B;
    if (sdlBtn == f.x) return PI_X;
    if (sdlBtn == f.y) return PI_Y;
    return mapOther(sdlBtn);
}

// Entrada del mando -> botón de los menús (la navegación por menús es fija).
static int piToBtn(int pi) {
    switch (pi) {
        case PI_A: return B_OK;        case PI_B: return B_BACK;
        case PI_X: return B_X;         case PI_Y: return B_Y;
        case PI_UP: case PI_LS_UP: return B_UP;
        case PI_DOWN: case PI_LS_DOWN: return B_DOWN;
        case PI_LEFT: case PI_LS_LEFT: return B_LEFT;
        case PI_RIGHT: case PI_LS_RIGHT: return B_RIGHT;
        case PI_PLUS: return B_PLUS;   case PI_MINUS: return B_MINUS;
        case PI_L: return B_L;         case PI_R: return B_R;
        case PI_ZL: return B_ZL;       case PI_ZR: return B_ZR;
    }
    return -1;
}

// Qué mando es cada dispositivo abierto (por id de instancia): decide qué mapeo se usa.
static std::map<SDL_JoystickID, int> gPadKind;
static int gLastKind = PAD_GAMEPAD;            // último mando que se usó (se edita su mapeo por defecto)
static int gPadsSeen = 0;

static int detectKind(SDL_GameController *c) {
    const char *nm = SDL_GameControllerName(c);
    std::string n = nm ? nm : "";
    for (auto &ch : n) ch = (char)tolower((unsigned char)ch);
    if (n.find("pro") != std::string::npos || n.find("classic") != std::string::npos || n.find("wiimote") != std::string::npos ||
        n.find("nunchuk") != std::string::npos) return PAD_PRO;
    if (n.find("gamepad") != std::string::npos) return PAD_GAMEPAD;
#ifdef __WIIU__
    return gPadsSeen == 0 ? PAD_GAMEPAD : PAD_PRO;      // SDL numera primero el GamePad
#else
    return PAD_PRO;
#endif
}

static std::string gToastPending;
static void addPad(int deviceIndex) {
    if (!SDL_IsGameController(deviceIndex)) return;
    SDL_GameController *c = SDL_GameControllerOpen(deviceIndex);
    if (!c) return;
    SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
    if (gPadKind.count(id)) return;                      // ya estaba abierto
    gPads.push_back(c);
    gPadKind[id] = detectKind(c);
    ++gPadsSeen;
    const char *nm = SDL_GameControllerName(c);
    gToastPending = T("Mando: ") + (nm ? nm : "?") + T(gPadKind[id] == PAD_GAMEPAD ? "  (perfil GamePad)" : "  (perfil Mando Pro)");
}

static void removePad(SDL_JoystickID id) {
    SDL_GameController *c = SDL_GameControllerFromInstanceID(id);
    gPadKind.erase(id);
    if (c) {
        gPads.erase(std::remove(gPads.begin(), gPads.end(), c), gPads.end());
        SDL_GameControllerClose(c);
    }
}

static int kindOf(SDL_JoystickID id) {
    auto it = gPadKind.find(id);
    return it == gPadKind.end() ? PAD_PRO : it->second;
}

static void openPads() {
    for (int i = 0; i < SDL_NumJoysticks(); ++i) addPad(i);
}

// ----------------------------------------------------------------------------- audio (SDL)
static SDL_AudioDeviceID gAudioDev = 0;
// ---- Sonido de navegación (al pasar entre juegos / opciones) ----
// Es un "tic" corto y suave parecido al de la consola Nintendo Switch. Se genera por código (no hay archivo de Nintendo)
// y se mezcla aparte del motor de los juegos, así no le afectan ni el volumen del juego ni closeAll().
// Si existe SD:/wiiu/apps/J2MEWiiU/nav.wav se usa ese sonido en su lugar (WAV PCM de cualquier frecuencia, mono o estéreo).
static std::vector<int16_t> gNavSnd;               // estéreo intercalado, a la frecuencia del dispositivo; no cambia tras buildNavSound()
static std::atomic<int> gNavPos{-1};               // fotograma de audio por el que va (-1 = callado)
static uint32_t gNavLastMs = 0;

static void buildNavSound(int rate) {
    gNavSnd.clear();
    // 1) sonido propio del usuario
    {
        std::string p = cfgBaseDir() + "/nav.wav";
        if (FILE *f = fopen(p.c_str(), "rb")) {
            std::vector<uint8_t> raw; uint8_t tmp[4096]; size_t n;
            while (raw.size() < (4u << 20) && (n = fread(tmp, 1, sizeof tmp, f)) > 0) raw.insert(raw.end(), tmp, tmp + n);
            fclose(f);
            WavData w;
            if (decodeWav(raw.data(), raw.size(), w) && w.rate > 0 && (w.channels == 1 || w.channels == 2) && !w.pcm.empty()) {
                const int inFrames = (int)(w.pcm.size() / w.channels);
                const int outFrames = (int)((int64_t)inFrames * rate / w.rate);
                if (outFrames > 0 && outFrames < rate * 2) {
                    gNavSnd.resize((size_t)outFrames * 2);
                    for (int i = 0; i < outFrames; ++i) {
                        double src = (double)i * w.rate / rate; int i0 = std::min((int)src, inFrames - 1), i1 = std::min(i0 + 1, inFrames - 1);
                        double fr = src - i0;
                        for (int ch = 0; ch < 2; ++ch) {
                            int c = w.channels == 1 ? 0 : ch;
                            double a = w.pcm[(size_t)i0 * w.channels + c], b = w.pcm[(size_t)i1 * w.channels + c];
                            gNavSnd[(size_t)i * 2 + ch] = (int16_t)((a + (b - a) * fr) * 0.8);
                        }
                    }
                    return;
                }
            }
        }
    }
    // 2) sonido generado: parciales armónicos con ataque muy rápido y caída exponencial (suena a "tic" de cristal suave)
    const int frames = rate * 100 / 1000;           // 100 ms
    gNavSnd.resize((size_t)frames * 2);
    uint32_t rnd = 12345;
    for (int i = 0; i < frames; ++i) {
        const double t = (double)i / rate;
        const double env = (1.0 - std::exp(-t / 0.0012)) * std::exp(-t / 0.024);
        const double f = 1760.0 * (1.0 + 0.035 * std::exp(-t / 0.012));      // arranca un poco más agudo y baja: efecto "pop"
        double v = 0.62 * std::sin(2 * M_PI * f * t) + 0.26 * std::sin(2 * M_PI * f * 1.5 * t) + 0.12 * std::sin(2 * M_PI * f * 2.0 * t);
        rnd = rnd * 1664525u + 1013904223u;
        const double noise = ((rnd >> 16) / 32768.0 - 1.0) * std::exp(-t / 0.0006) * 0.18;   // microchasquido al inicio
        const int16_t s = (int16_t)std::max(-32767.0, std::min(32767.0, (v * env + noise) * 0.42 * 32767.0));
        gNavSnd[(size_t)i * 2] = s; gNavSnd[(size_t)i * 2 + 1] = s;
    }
}
static void mixNavSound(int16_t *out, int frames) {
    int p = gNavPos.load(std::memory_order_acquire);
    if (p < 0 || gNavSnd.empty()) return;
    const int total = (int)(gNavSnd.size() / 2), n = std::min(frames, total - p);
    for (int i = 0; i < n; ++i)
        for (int ch = 0; ch < 2; ++ch) {
            int v = out[i * 2 + ch] + gNavSnd[(size_t)(p + i) * 2 + ch];
            out[i * 2 + ch] = (int16_t)std::max(-32768, std::min(32767, v));
        }
    p += n;
    gNavPos.store(p >= total ? -1 : p, std::memory_order_release);
}
static bool gNavReady = false;
// Mismo mezclado que audioCallback, pero llamado desde el hilo de la salida AX propia (cuando el sonido va a una sola pantalla).
static void axRenderCb(int16_t *out, int frames) {
    if (gAudioDev) SDL_LockAudioDevice(gAudioDev);
    audioEngine().render(out, frames);
    mixNavSound(out, frames);
    if (gAudioDev) SDL_UnlockAudioDevice(gAudioDev);
}
static void playNavSound();                          // definida tras gGlobal / SDL_GetTicks
static void SDLCALL audioCallback(void *, Uint8 *stream, int len) { audioEngine().render((int16_t *)stream, len / 4); mixNavSound((int16_t *)stream, len / 4); }
static void audioLock() { if (gAudioDev) SDL_LockAudioDevice(gAudioDev); }
static void audioUnlock() { if (gAudioDev) SDL_UnlockAudioDevice(gAudioDev); }

static void initAudio() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_AudioSpec want, have;
    SDL_zero(want); SDL_zero(have);
    want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 2048; want.callback = audioCallback;
    gAudioDev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);     // sin cambios permitidos: SDL convierte si hace falta
    if (!gAudioDev) return;
    audioEngine().setRate(have.freq);
    audioSetLockHooks(audioLock, audioUnlock);
    buildNavSound(have.freq);
    gNavReady = !gNavSnd.empty();
    SDL_PauseAudioDevice(gAudioDev, 0);
}
static void playNavSound() {
    if (!gNavReady || !gAudioDev || !gGlobal.navSound) return;
    const uint32_t now = SDL_GetTicks();
    if (now - gNavLastMs < 25) return;               // si se mantiene pulsado el botón no se acumulan los sonidos
    gNavLastMs = now;
    gNavPos.store(0, std::memory_order_release);
}

// Sin dispositivo de audio: el motor avanza igualmente (para que los juegos reciban "fin de reproducción").
static void pumpSilentAudio() {
    if (gAudioDev) return;
    static uint32_t last = SDL_GetTicks();
    uint32_t now = SDL_GetTicks();
    int frames = (int)std::min<uint32_t>(now - last, 1000) * audioEngine().rate() / 1000;
    last = now;
    static int16_t buf[2 * 4096];
    while (frames > 0) { int n = std::min(frames, 4096); audioEngine().render(buf, n); frames -= n; }
}

// ----------------------------------------------------------------------------- menú genérico
struct Item {
    std::string label;
    std::function<std::string()> value;   // texto a la derecha (opcional)
    std::function<void(int)> change;      // dir: -1 / +1 (izq/der), 0 = confirmar (A)
};
struct Menu {
    std::string title, subtitle;
    std::vector<Item> items;
    int sel = 0, scroll = 0, width = 640;
};

// Diagnóstico en pantalla: si una acción o un fotograma tarda mucho, se muestra 12 s arriba a la izquierda (no hace falta leer la SD).
static FILE *gPerfLog = nullptr;     // cache/ui_perf.log (nada se muestra en pantalla)
static bool gDebugOverlay = false;   // se activa creando el archivo SD:/wiiu/apps/J2MEWiiU/debug.txt
static std::string gDiag; static uint32_t gDiagUntil = 0;
static void diagNote(const std::string &s) {
    if (gPerfLog) { fprintf(gPerfLog, "%s\n", s.c_str()); fflush(gPerfLog); }
    if (gDebugOverlay) { gDiag = s; gDiagUntil = SDL_GetTicks() + 12000; }
}
static void menuNav(Menu &m, Btn b) {
    int n = (int)m.items.size();
    if (!n) return;
    if (b == B_UP) { m.sel = (m.sel + n - 1) % n; if (n > 1) playNavSound(); return; }
    if (b == B_DOWN) { m.sel = (m.sel + 1) % n; if (n > 1) playNavSound(); return; }
    int dir = b == B_LEFT ? -1 : b == B_RIGHT ? +1 : b == B_OK ? 0 : 2;
    if (dir == 2) return;
    // Se copia el callback: puede reconstruir gMenu (y destruir el original) mientras se ejecuta.
    std::function<void(int)> fn = m.items[m.sel].change;
    if (fn) {
        std::string lbl = m.items[m.sel].label;
        double t0 = nowMsF();
        fn(dir);
        double dt = nowMsF() - t0;
        if (dt > 30) diagNote("ACCION '" + lbl + "' tardo " + std::to_string((int)dt) + " ms");
    }
}

// Opacidad del panel del menú en juego (0 = invisible, 255 = sólido). Con 200 el juego se adivina detrás sin que el texto pierda legibilidad.
// Los demás menús (biblioteca, emulador...) siguen opacos. Para cambiar cuánto se transparenta, basta con tocar este número.
static const int kInGamePanelAlpha = 200;
static const int kInGameTileAlpha = 225;      // fila seleccionada

// panelAlpha < 0: opaco como siempre (color del tema); >= 0: panel y fila seleccionada con esa opacidad (menú en juego).
static void drawMenu(Menu &m, int panelAlpha = -1) {
    SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRen, C_SCRIM.r, C_SCRIM.g, C_SCRIM.b, C_SCRIM.a);
    SDL_Rect all = {0, 0, SW, SH};
    SDL_RenderFillRect(gRen, &all);

    const int rowH = 54, maxRows = 9, headH = m.subtitle.empty() ? 80 : 108;
    int rows = std::min((int)m.items.size(), maxRows);
    int ph = headH + rows * rowH + 24, pw = m.width;
    int px = (SW - pw) / 2, py = (SH - ph) / 2;
    SDL_Color panelCol = C_PANEL, tileCol = C_TILE;
    if (panelAlpha >= 0) { panelCol.a = (Uint8)panelAlpha; tileCol.a = (Uint8)std::min(panelAlpha + 25, kInGameTileAlpha); }
    fillRound(px, py, pw, ph, 18, panelCol);
    drawText(m.title, 34, C_TEXT, px + 32, py + 18);
    if (!m.subtitle.empty()) drawText(fitText(m.subtitle, 20, pw - 64), 20, C_DIM, px + 32, py + 62);

    if (m.sel < m.scroll) m.scroll = m.sel;
    if (m.sel >= m.scroll + maxRows) m.scroll = m.sel - maxRows + 1;
    for (int i = 0; i < rows; ++i) {
        int idx = m.scroll + i;
        if (idx >= (int)m.items.size()) break;
        int ry = py + headH + i * rowH;
        bool sel = idx == m.sel;
        if (sel) fillRound(px + 14, ry, pw - 28, rowH - 6, 12, tileCol);
        if (sel) { SDL_Rect bar = {px + 14, ry + 10, 5, rowH - 26}; setCol(C_ACCENT); SDL_RenderFillRect(gRen, &bar); }
        drawText(m.items[idx].label, 26, sel ? C_TEXT : C_DIM, px + 36, ry + 8);
        if (m.items[idx].value) {
            std::string v = m.items[idx].value();
            if (sel && m.items[idx].change) v = "<  " + v + "  >";
            drawText(v, 24, sel ? C_ACCENT : C_DIM, px + pw - 36, ry + 9, 2);
        }
    }
    if ((int)m.items.size() > maxRows) {
        int total = (int)m.items.size();
        int bh = rows * rowH, th = std::max(30, bh * maxRows / total), ty = py + headH + (bh - th) * m.scroll / (total - maxRows);
        SDL_Rect t = {px + pw - 10, ty, 4, th};
        SDL_SetRenderDrawColor(gRen, 150, 158, 190, 160);
        SDL_RenderFillRect(gRen, &t);
    }
}

// ----------------------------------------------------------------------------- pantallas
enum Screen { S_LIBRARY, S_POPUP, S_SETTINGS, S_KEYMAP, S_APPMENU, S_PLAYING, S_INGAME, S_FTP, S_TOUCHMAP, S_TOUCHEDIT, S_ABOUT };

static Screen gScreen = S_LIBRARY;
static std::vector<GameInfo> gGames;
static std::map<std::string, SDL_Texture *> gIcons;
static int gSel = 0;
static float gScrollY = 0;
static Menu gMenu;
static GameConfig gCfg;                // config del juego seleccionado / en ejecución
static std::string gCfgId;
static std::unique_ptr<Runtime> gRt;
// Mapeo táctil virtual (ver touchmap.h). Todo toque que llega al juego pasa por gTm.mux: solo hay un puntero J2ME.
static void tmSinkFn(int x, int y, bool d) { if (gRt) gRt->pointerEvent(x, y, d); }
static TouchMapper gTm(tmSinkFn, &gCfg);
static void tmSync() { if (gRt) gTm.setGeometry(gRt->width(), gRt->height(), gCfg.rotation); }
static int gTeSel = -1;                                // editor: control seleccionado
static bool gTeDrag = false;                           // editor: arrastrando con el dedo
static float gTeGrabU = 0, gTeGrabV = 0;               // editor: desfase entre el dedo y el centro del control
static SDL_Texture *gGameTex = nullptr;
static int gGameTexW = 0, gGameTexH = 0;
static bool gTexFilter = false;
static bool gSettingsFromInGame = false;
static std::string gToast;
static uint32_t gToastUntil = 0;
static int gFpsShown = 0, gFpsCount = 0, gGameFps = 0;
static uint64_t gSerLast = 0;
static uint32_t gFpsT0 = 0;

static void toast(const std::string &s, uint32_t ms = 2200) { gToast = s; gToastUntil = SDL_GetTicks() + ms; }

// Texto "ftp://IP:puerto" del servidor FTP (o "-" si está apagado).
static std::string ftpAddressText() {
    if (!ftpRunning()) return "-";
    std::string ip = ftpAddress(), port = std::to_string(ftpPort());
    return ip.empty() ? T("puerto ") + port + T(" (IP: Ajustes de Internet)") : "ftp://" + ip + ":" + port;
}

// Pausa/reanuda la VM al abrir/cerrar el menú en juego. Por defecto el juego NO se entera (sin hideNotify/showNotify):
// ver el comentario en J2meRuntime::pause. La opción "Avisar pausa al juego" (por juego) restaura el aviso.
static void pauseGame(bool p) {
    if (!gRt) return;
    gRt->setNotifyPause(gCfg.notifyPause);
    gRt->pause(p);
}


static void showBusy(const std::string &msg, bool startup = false);
static bool gStartingUp = true;        // true hasta entrar al bucle principal: los avisos de espera se dibujan sin la lista (que aún está vacía)
static void scanProgress(int done, int total);

static bool gScrollSnap = true;        // la próxima vez la lista salta a su sitio sin animar
static int gIconBudget = 8;            // texturas de icono que se pueden crear en este fotograma

static void reloadLibrary() {
    // Las texturas se borran DESPUES de escanear, no antes: mientras se escanea, scanProgress redibuja la lista vieja (cuyos iconPng
    // ya se liberaron) y iconFor guardaba "sin icono" para esos ids; al terminar, los juegos nuevos heredaban ese vacio y mostraban
    // solo la letra hasta la siguiente recarga.
    std::vector<GameInfo> fresh = scanGames(cfgBaseDir() + "/games", scanProgress);   // usa la caché: solo se abren los JAR nuevos o cambiados
    for (auto &kv : gIcons) if (kv.second) SDL_DestroyTexture(kv.second);
    gIcons.clear();
    gGames = std::move(fresh);
    if (gSel >= (int)gGames.size()) gSel = std::max(0, (int)gGames.size() - 1);
    gScrollSnap = true;
}

// El icono se decodifica y sube a la GPU la primera vez que se ve (máx. 8 por fotograma), no todos de golpe al cargar la biblioteca.
static SDL_Texture *iconFor(GameInfo &g) {
    auto it = gIcons.find(g.id);
    if (it != gIcons.end()) return it->second;
    if (gIconBudget <= 0) return nullptr;
    --gIconBudget;
    SDL_Texture *t = nullptr;
    if (!g.iconPng.empty()) {
        SDL_Surface *sf = IMG_Load_RW(SDL_RWFromConstMem(g.iconPng.data(), (int)g.iconPng.size()), 1);
        if (sf) { t = SDL_CreateTextureFromSurface(gRen, sf); SDL_FreeSurface(sf); }
        std::vector<uint8_t>().swap(g.iconPng);         // ya no hace falta
    }
    gIcons[g.id] = t;
    return t;
}

static SDL_Color hashColor(const std::string &s) {
    uint32_t h = 2166136261u;
    for (char c : s) { h ^= (uint8_t)c; h *= 16777619u; }
    if (gTheme->light) return SDL_Color{(Uint8)(176 + (h & 0x3F)), (Uint8)(190 + ((h >> 8) & 0x3F)), (Uint8)(208 + ((h >> 16) & 0x2F)), 255};
    return SDL_Color{(Uint8)(70 + (h & 0x5F)), (Uint8)(70 + ((h >> 8) & 0x5F)), (Uint8)(90 + ((h >> 16) & 0x6F)), 255};
}

// ----------------------------------------------------------------------------- vistas de la biblioteca
static const int kLibTop = 84, kLibBottom = 56;      // la biblioteca solo tiene la vista de lista

struct LibLayout { int cols, rows, cellW, cellH, icon, marginX, viewH, pad; };

// Medidas de la lista. La usan el dibujo y la navegación, así siempre coinciden.
static LibLayout libLayout() {
    LibLayout L{};
    const int n = (int)gGames.size();
    L.viewH = SH - kLibTop - kLibBottom;
    L.cols = 1; L.marginX = 40; L.cellW = SW - 2 * L.marginX; L.cellH = 78; L.icon = 62; L.pad = 10;
    L.rows = n ? (n + L.cols - 1) / L.cols : 0;
    return L;
}

static std::string firstChar(const std::string &name) {      // primer carácter (UTF-8) en mayúscula para el icono de reserva
    if (name.empty()) return "?";
    size_t n = 1;
    while (n < name.size() && n < 4 && ((uint8_t)name[n] & 0xC0) == 0x80) ++n;
    std::string c = name.substr(0, n);
    if (n == 1) c[0] = (char)toupper((unsigned char)c[0]);
    return c;
}

// Cuadro con el icono del juego (o una letra sobre un color si no tiene) dentro del rectángulo bx,by,box.
static void drawGameIcon(GameInfo &g, int bx, int by, int box, int inset) {
    fillRound(bx, by, box, box, std::max(6, box / 9), C_TILE);
    SDL_Texture *t = iconFor(g);
    if (t) {
        int tw, th;
        SDL_QueryTexture(t, nullptr, nullptr, &tw, &th);
        float sc = std::min((box - 2 * inset) / (float)tw, (box - 2 * inset) / (float)th);
        SDL_Rect d = {bx + box / 2 - (int)(tw * sc) / 2, by + box / 2 - (int)(th * sc) / 2, (int)(tw * sc), (int)(th * sc)};
        SDL_RenderCopy(gRen, t, nullptr, &d);
    } else {
        int in2 = std::max(3, inset - 4);
        fillRound(bx + in2, by + in2, box - 2 * in2, box - 2 * in2, std::max(4, box / 12), hashColor(g.name));
        const int fs = box >= 120 ? 40 : box >= 80 ? 34 : box >= 56 ? 26 : 20;   // tamaños de fuente ya usados en la interfaz
        std::string ch = firstChar(g.name);
        drawText(ch, fs, C_TEXT, bx + box / 2, by + box / 2 - textSize(ch, fs).y / 2, 1);
    }
}

static void drawLibItem(const LibLayout &L, int i, int r) {
    GameInfo &g = gGames[i];
    const bool sel = i == gSel;
    const int y = kLibTop + L.pad + r * L.cellH - (int)gScrollY;
    const int x = L.marginX, w = L.cellW, h = L.cellH - 8;
    fillRound(x, y, w, h, 14, sel ? C_ACCENT : C_PANEL);
    if (sel) fillRound(x + 3, y + 3, w - 6, h - 6, 12, C_TILE);
    const int ix = x + 12, iy = y + (h - L.icon) / 2, tx = ix + L.icon + 18;
    drawGameIcon(g, ix, iy, L.icon, 8);
    drawText(fitText(g.name, 26, w - (tx - x) - 24), 26, C_TEXT, tx, y + 12);
    std::string sub = g.vendor.empty() ? g.id : g.vendor + (g.version.empty() ? std::string() : "  v" + g.version);
    drawText(fitText(sub, 20, w - (tx - x) - 24), 20, C_DIM, tx, y + 44);
}

// Logo del emulador (PNG embebido). Se crea una vez, con filtro lineal para que escale suave.
static SDL_Texture *gLogoTex = nullptr;
static void drawLogo(int x, int y, int size) {
#ifdef __WIIU__
    if (!gLogoTex) {
        SDL_Surface *sf = IMG_Load_RW(SDL_RWFromConstMem(logo_bin, (int)logo_bin_size), 1);
        if (!sf) return;
        const char *old = SDL_GetHint(SDL_HINT_RENDER_SCALE_QUALITY);
        std::string prev = old ? old : "0";
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
        gLogoTex = SDL_CreateTextureFromSurface(gRen, sf);
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, prev.c_str());
        SDL_FreeSurface(sf);
        if (!gLogoTex) return;
        SDL_SetTextureBlendMode(gLogoTex, SDL_BLENDMODE_BLEND);
    }
    SDL_Rect d = {x, y, size, size};
    SDL_RenderCopy(gRen, gLogoTex, nullptr, &d);
#else
    (void)x; (void)y; (void)size;
#endif
}

static void drawLibrary() {
    drawBackground();
    SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
    // barra superior
    SDL_SetRenderDrawColor(gRen, C_TOP.r, C_TOP.g, C_TOP.b, 255);
    SDL_Rect top = {0, 0, SW, kLibTop};
    SDL_RenderFillRect(gRen, &top);
    drawLogo(24, 10, 64);
    drawText(T("J2U Emulator"), 40, C_ONTOP, 104, 18);
    drawText(std::to_string(gGames.size()) + T(gGames.size() == 1 ? " juego" : " juegos"), 22, C_ONTOP, SW - 44, 30, 2);
    if (ftpRunning()) drawText(T("FTP activo  ") + ftpAddressText(), 20, C_ONTOP, SW / 2 + 60, 33, 1);

    if (gGames.empty()) {
        drawText(T("No hay juegos todavia"), 38, C_TEXT, SW / 2, 270, 1);
        drawText(T("Copia tus archivos .jar a:"), 24, C_TEXT, SW / 2, 335, 1);
        drawText(cfgBaseDir() + "/games", 24, C_ACCENT, SW / 2, 372, 1);
        drawText(T("y pulsa + > Recargar biblioteca"), 24, C_TEXT, SW / 2, 420, 1);
    } else {
        const LibLayout L = libLayout();
        const int n = (int)gGames.size();
        const float total = (float)(L.rows * L.cellH + L.pad);
        float target = (gSel / L.cols) * L.cellH - (L.viewH - L.cellH) / 2.f;
        target = std::max(0.f, std::min(target, total - L.viewH));
        if (gScrollSnap) { gScrollY = target; gScrollSnap = false; }
        else { gScrollY += (target - gScrollY) * 0.25f; if (std::fabs(target - gScrollY) < 0.5f) gScrollY = target; }

        SDL_Rect clip = {0, kLibTop, SW, L.viewH};
        SDL_RenderSetClipRect(gRen, &clip);
        // Solo las filas visibles; el juego seleccionado se dibuja al final para que quede por encima de sus vecinos.
        const int firstRow = std::max(0, ((int)gScrollY - L.pad) / L.cellH - 1);
        const int lastRow = std::min(L.rows - 1, ((int)gScrollY + L.viewH) / L.cellH + 1);
        for (int r = firstRow; r <= lastRow; ++r) {
            int i = r;                                      // una columna: fila = índice del juego
            if (i >= n) break;
            if (i != gSel) drawLibItem(L, i, r);
        }
        if (gSel >= firstRow && gSel <= lastRow) drawLibItem(L, gSel, gSel);
        SDL_RenderSetClipRect(gRen, nullptr);

        if (total > L.viewH) {                              // barra de desplazamiento
            int bh = L.viewH - 8, th = std::max(30, (int)(bh * L.viewH / total));
            int ty = kLibTop + 4 + (int)((bh - th) * (gScrollY / (total - L.viewH)));
            fillRect(SW - 10, ty, 5, th, SDL_Color{150, 158, 190, 160});
        }
    }
    // barra inferior de ayuda: fondo sólido y botones resaltados, para que se lea bien con cualquier tema
    if (gGlobal.showHints) {
        const int by = SH - kLibBottom;
        fillRect(0, by, SW, kLibBottom, C_PANEL);
        fillRect(0, by, SW, 3, C_ACCENT);
        static const char *kKeys[3] = {"A", "X", "+"};
        static const char *kActs[3] = {"Opciones", "Jugar", "Menu del emulador"};
        const std::string acts[3] = {T(kActs[0]), T(kActs[1]), T(kActs[2])};
        const int fs = 24, chipPad = 12, gapKeyText = 10, gapItems = 38;
        int widths[3], total = 0;
        for (int i = 0; i < 3; ++i) {
            widths[i] = std::max(36, textSize(kKeys[i], fs).x + chipPad * 2) + gapKeyText + textSize(acts[i], fs).x;
            total += widths[i];
        }
        total += gapItems * 2;
        int x = (SW - total) / 2;
        for (int i = 0; i < 3; ++i) {
            const int chipW = std::max(36, textSize(kKeys[i], fs).x + chipPad * 2);
            fillRound(x, by + 9, chipW, 38, 10, C_ACCENT);
            drawText(kKeys[i], fs, SDL_Color{255, 255, 255, 255}, x + chipW / 2, by + 13, 1);
            drawText(acts[i], fs, C_TEXT, x + chipW + gapKeyText, by + 13);
            x += widths[i] + gapItems;
        }
    }
}

// --- construcción de menús ---
static const char *scaleNames[] = {"Ajustar", "Entero", "Estirar", "Original"};
static const int fpsChoices[] = {-1, 0, 15, 20, 30, 60};

// Los presets están en formato vertical (ancho <= alto); la orientación solo intercambia ancho y alto.
static bool isLandscape(const GameConfig &c) { return c.landscape; }

static int resIndex(const GameConfig &c) {
    int lo = std::min(c.screenWidth, c.screenHeight), hi = std::max(c.screenWidth, c.screenHeight);
    for (int i = 0; i < RES_PRESET_COUNT; ++i)
        if (RES_PRESETS[i].w == lo && RES_PRESETS[i].h == hi) return i;
    return -1;
}

static void cycleResolution(GameConfig &c, int d) {
    bool land = isLandscape(c);
    int i = resIndex(c);
    if (i < 0) i = d < 0 ? 0 : -1;
    i = (i + (d == 0 ? 1 : d) + RES_PRESET_COUNT) % RES_PRESET_COUNT;
    c.screenWidth = land ? RES_PRESETS[i].h : RES_PRESETS[i].w;
    c.screenHeight = land ? RES_PRESETS[i].w : RES_PRESETS[i].h;
}

static void toggleOrientation(GameConfig &c) { c.landscape = !c.landscape; std::swap(c.screenWidth, c.screenHeight); }

static std::string orientationName(const GameConfig &c) {
    return T(isLandscape(c) ? "Horizontal" : "Vertical");
}

static void stepSize(GameConfig &c, int &v, int d) {
    v = std::max(16, std::min(2048, v + 8 * (d == 0 ? 1 : d)));
    if (c.screenWidth != c.screenHeight) c.landscape = c.screenWidth > c.screenHeight;
}


static const char *targetNames[] = {"TV y GamePad", "Solo TV", "Solo GamePad"};
static const char *kRotNames[4] = {"0 grados", "90 grados (der.)", "180 grados", "270 grados (izq.)"};
static void cycleRotation(GameConfig &c, int d) { c.rotation = (c.rotation + (d == 0 ? 1 : d) + 4) % 4; }

static void applyResolution();

static void addDisplayItems(Menu &m, bool live) {
    GameConfig &c = gCfg;
    m.items.push_back({T("Resolucion del juego"), [&c] { return std::to_string(c.screenWidth) + "x" + std::to_string(c.screenHeight); },
        [&c, live](int d) { cycleResolution(c, d); if (live) applyResolution(); }});
    m.items.push_back({T("Orientacion"), [&c] { return orientationName(c); },
        [&c, live](int) { toggleOrientation(c); if (live) applyResolution(); }});
    m.items.push_back({T("Ancho personalizado"), [&c] { return std::to_string(c.screenWidth); },
        [&c, live](int d) { stepSize(c, c.screenWidth, d); if (live) applyResolution(); }});
    m.items.push_back({T("Alto personalizado"), [&c] { return std::to_string(c.screenHeight); },
        [&c, live](int d) { stepSize(c, c.screenHeight, d); if (live) applyResolution(); }});
    if (live) m.items.push_back({T("Rotar imagen"), [&c] { return T(kRotNames[c.rotation]); }, [&c](int d) { cycleRotation(c, d); }});
    m.items.push_back({T("Modo de escala"), [&c] { return T(scaleNames[c.scaleMode]); },
        [&c](int d) { c.scaleMode = (c.scaleMode + (d == 0 ? 1 : d) + SCALE_COUNT) % SCALE_COUNT; }});
    m.items.push_back({T("Mantener proporcion"), [&c] { return T(c.keepAspect ? "Si" : "No"); },
        [&c](int) { c.keepAspect = !c.keepAspect; }});
    m.items.push_back({T("Filtro suave"), [&c] { return T(c.filter ? "Si" : "No"); },
        [&c](int) { c.filter = !c.filter; }});
    if (live) {
        m.items.push_back({T("Mostrar en"), [&c] { return T(targetNames[c.target]); },
            [&c](int d) { c.target = (c.target + (d == 0 ? 1 : d) + TARGET_COUNT) % TARGET_COUNT; }});
        m.items.push_back({T("Zoom en TV"), [&c] { return std::to_string(c.tvZoom) + "%"; },
            [&c](int d) { c.tvZoom = std::max(50, std::min(200, c.tvZoom + 5 * (d == 0 ? 1 : d))); }});
        m.items.push_back({T("Zoom en GamePad"), [&c] { return std::to_string(c.padZoom) + "%"; },
            [&c](int d) { c.padZoom = std::max(50, std::min(200, c.padZoom + 5 * (d == 0 ? 1 : d))); }});
    }
    m.items.push_back({T("Mostrar FPS"), [&c] { return T(c.showFps ? "Si" : "No"); },
        [&c](int) { c.showFps = !c.showFps; }});
    m.items.push_back({T("Ajuste de fps"), [&c] { return c.fpsLimit < 0 ? T("Automatico") : c.fpsLimit ? std::to_string(c.fpsLimit) + " fps" : T("Sin limite"); },
        [&c](int d) {
            int n = sizeof(fpsChoices) / sizeof(int), i = 0;
            for (int k = 0; k < n; ++k) if (fpsChoices[k] == c.fpsLimit) i = k;
            c.fpsLimit = fpsChoices[(i + (d == 0 ? 1 : d) + n) % n];
        }});
}

static void buildInGame();

// ---------------------------------------------------------------- mapeo de botones
static const char *kPiNames[PI_COUNT] = {
    "Boton A", "Boton B", "Boton X", "Boton Y", "Boton L", "Boton R", "Boton ZL", "Boton ZR",
    "Cruceta arriba", "Cruceta abajo", "Cruceta izquierda", "Cruceta derecha", "Boton + (Start)", "Boton - (Select)",
    "Stick izq. arriba", "Stick izq. abajo", "Stick izq. izquierda", "Stick izq. derecha",
    "Stick der. arriba", "Stick der. abajo", "Stick der. izquierda", "Stick der. derecha",
    "Click stick izq. (L3)", "Click stick der. (R3)"};
static const char *kKindNames[PAD_KINDS] = {"Wii U GamePad", "Mando Pro de Wii U"};
static const int kKeyChoices[] = {0, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_FIRE, KEY_SOFT_LEFT, KEY_SOFT_RIGHT,
                                  KEY_NUM1, KEY_NUM2, KEY_NUM3, KEY_NUM4, KEY_NUM5, KEY_NUM6, KEY_NUM7, KEY_NUM8, KEY_NUM9,
                                  KEY_NUM0, KEY_STAR, KEY_POUND};
static const int kKeyChoiceCount = sizeof(kKeyChoices) / sizeof(kKeyChoices[0]);

static std::string keyNameEs(int k) {
    switch (k) {
        case 0: return "Ninguna";
        case KEY_UP: return "Arriba";        case KEY_DOWN: return "Abajo";
        case KEY_LEFT: return "Izquierda";   case KEY_RIGHT: return "Derecha";
        case KEY_FIRE: return "OK (Fire)";
        case KEY_SOFT_LEFT: return "Softkey izq.";  case KEY_SOFT_RIGHT: return "Softkey der.";
        case KEY_STAR: return "*";           case KEY_POUND: return "#";
    }
    if (k >= KEY_NUM0 && k <= KEY_NUM9) return std::string(1, (char)k);
    return "?";
}

static std::string keyName(int k) { return T(keyNameEs(k).c_str()); }

static std::string detectedPads() {
    int n[PAD_KINDS] = {0, 0};
    for (auto &kv : gPadKind) ++n[kv.second];
    if (!n[0] && !n[1]) return T("ningun mando detectado");
    std::string s;
    if (n[PAD_GAMEPAD]) s += "GamePad";
    if (n[PAD_PRO]) s += std::string(s.empty() ? "" : " + ") + T("Mando Pro") + (n[PAD_PRO] > 1 ? " x" + std::to_string(n[PAD_PRO]) : "");
    return T("detectado: ") + s;
}

static int gSettingsKeymapIdx = 0, gSettingsTmIdx = 0;
static void buildTouchMap(int sel = 0);
static void openTouchEditor();
static void buildSettings(bool fromInGame, int sel = 0);

static void buildKeyMap(int kind, int sel = 0) {
    gMenu = Menu();
    gMenu.title = T("Mapeo de botones");
    gMenu.subtitle = T(kKindNames[kind]) + "  -  " + detectedPads();
    gMenu.width = 800;
    gMenu.sel = sel;
    gMenu.items.push_back({T("Mando que se edita"), [kind] { return T(kKindNames[kind]); }, [kind](int) { buildKeyMap(1 - kind, 0); }});
    for (int pi = 0; pi < PI_COUNT; ++pi) {
        gMenu.items.push_back({T(kPiNames[pi]), [kind, pi] { return keyName(gCfg.keymap.key[kind][pi]); },
            [kind, pi](int d) {
                int cur = gCfg.keymap.key[kind][pi], idx = 0;
                for (int i = 0; i < kKeyChoiceCount; ++i) if (kKeyChoices[i] == cur) idx = i;
                idx = (idx + (d == 0 ? 1 : d) + kKeyChoiceCount) % kKeyChoiceCount;
                gCfg.keymap.key[kind][pi] = kKeyChoices[idx];
            }});
    }
    gMenu.items.push_back({T("Restablecer este mando"), nullptr, [kind](int) {
        KeyMap def;
        for (int i = 0; i < PI_COUNT; ++i) gCfg.keymap.key[kind][i] = def.key[kind][i];
        toast(T("Mapeo restablecido"));
    }});
    gMenu.items.push_back({T("Copiar al otro mando"), nullptr, [kind](int) {
        for (int i = 0; i < PI_COUNT; ++i) gCfg.keymap.key[1 - kind][i] = gCfg.keymap.key[kind][i];
        toast(T("Copiado a: ") + T(kKindNames[1 - kind]));
    }});
    gMenu.items.push_back({T("Usar en todos los juegos"), nullptr, [](int) {
        gGlobal.keymap = gCfg.keymap;
        saveGlobalConfig(gGlobal);
        toast(T("Mapeo guardado como predeterminado"));
    }});
    gMenu.items.push_back({T("Volver"), nullptr, [](int) {
        saveGameConfig(gCfgId, gCfg);
        buildSettings(gSettingsFromInGame, gSettingsKeymapIdx);
        gScreen = S_SETTINGS;
    }});
}

// ---------------------------------------------------------------- mapeo táctil virtual: menú
// Entradas del mando que se pueden usar como botón táctil / clic del cursor (en este orden al cambiar con izquierda/derecha).
static const int kTmInputs[] = {PI_A, PI_B, PI_X, PI_Y, PI_L, PI_R, PI_ZL, PI_ZR, PI_UP, PI_DOWN, PI_LEFT, PI_RIGHT, PI_PLUS, PI_MINUS, PI_L3, PI_R3};
static const int kTmInputCount = (int)(sizeof(kTmInputs) / sizeof(kTmInputs[0]));
static int nextTmInput(int cur, int dir) {
    int idx = 0;
    for (int i = 0; i < kTmInputCount; ++i) if (kTmInputs[i] == cur) idx = i;
    return kTmInputs[(idx + (dir == 0 ? 1 : dir) + kTmInputCount) % kTmInputCount];
}
static const char *kCursorNames[CURSOR_COUNT] = {"No", "Stick izq.", "Stick der."};
static const char *kTmTemplates[] = {"Stick izq. + A/B/X/Y", "Cruceta + A/B/X/Y", "Solo cursor (stick der.)"};
static const int kTmTemplateCount = 3;
static int gTmTemplate = 0;

static void tmAddCtl(int type, int input, float x, float y, float r) {
    VirtualControl c; c.type = type; c.input = input; c.x = x; c.y = y; c.r = r;
    gCfg.tmControls.push_back(c);
}
static void tmApplyTemplate(int t) {
    gTm.releaseAll();
    gCfg.tmControls.clear();
    gCfg.cursorStick = CURSOR_OFF;
    if (t == 0 || t == 1) {
        tmAddCtl(VC_STICK, t == 0 ? VS_LEFT : VS_DPAD, 0.18f, 0.78f, 0.14f);
        tmAddCtl(VC_BUTTON, PI_A, 0.92f, 0.80f, 0.065f);     // mismo rombo que los botones del mando
        tmAddCtl(VC_BUTTON, PI_B, 0.82f, 0.90f, 0.065f);
        tmAddCtl(VC_BUTTON, PI_X, 0.82f, 0.70f, 0.065f);
        tmAddCtl(VC_BUTTON, PI_Y, 0.72f, 0.80f, 0.065f);
    } else {
        gCfg.cursorStick = CURSOR_RIGHT;
        gCfg.cursorClick = PI_ZR;
    }
    gCfg.tmOn = true;
    gCfg.tmShow = true;
}

static void buildTouchMap(int sel) {
    gMenu = Menu();
    gMenu.title = T("Mapeo virtual");
    gMenu.subtitle = T("Para juegos tactiles: el mando toca la pantalla del juego");
    gMenu.width = 820;
    gMenu.sel = sel;
    GameConfig &c = gCfg;
    gMenu.items.push_back({T("Activar mapeo virtual"), [&c] { return T(c.tmOn ? "Si" : "No"); }, [&c](int) { c.tmOn = !c.tmOn; if (!c.tmOn) gTm.releaseAll(); }});
    gMenu.items.push_back({T("Mostrar controles en pantalla"), [&c] { return T(c.tmShow ? "Si" : "No"); }, [&c](int) { c.tmShow = !c.tmShow; }});
    gMenu.items.push_back({T("Opacidad"), [&c] { return std::to_string(c.tmAlpha) + "%"; },
        [&c](int d) { int v = c.tmAlpha + 10 * (d == 0 ? 1 : d); if (v > 100) v = d == 0 ? 20 : 100; c.tmAlpha = std::max(20, v); }});
    gMenu.items.push_back({T("Editar controles en pantalla..."), [&c] { return std::to_string(c.tmControls.size()) + T(" controles"); }, [](int) { openTouchEditor(); }});
    gMenu.items.push_back({T("Plantilla (A = aplicar)"), [] { return T(kTmTemplates[gTmTemplate]); },
        [](int d) {
            if (d == 0) { tmApplyTemplate(gTmTemplate); toast(T("Plantilla aplicada: ") + T(kTmTemplates[gTmTemplate])); }
            else gTmTemplate = (gTmTemplate + d + kTmTemplateCount) % kTmTemplateCount;
        }});
    gMenu.items.push_back({T("Cursor libre con stick"), [&c] { return T(kCursorNames[c.cursorStick]); },
        [&c](int d) { gTm.releaseAll(); c.cursorStick = (c.cursorStick + (d == 0 ? 1 : d) + CURSOR_COUNT) % CURSOR_COUNT; }});
    gMenu.items.push_back({T("Boton de clic del cursor"), [&c] { return T(kPiNames[c.cursorClick]); },
        [&c](int d) { gTm.releaseAll(); c.cursorClick = nextTmInput(c.cursorClick, d); }});
    gMenu.items.push_back({T("Velocidad del cursor"), [&c] { return std::to_string(c.cursorSpeed); },
        [&c](int d) { int v = c.cursorSpeed + (d == 0 ? 1 : d); if (v > 10) v = d == 0 ? 1 : 10; c.cursorSpeed = std::max(1, v); }});
    gMenu.items.push_back({T("Quitar todos los controles"), nullptr, [&c](int) { gTm.releaseAll(); c.tmControls.clear(); gTeSel = -1; toast(T("Controles eliminados")); }});
    gMenu.items.push_back({T("Volver"), nullptr, [](int) {
        saveGameConfig(gCfgId, gCfg);
        buildSettings(gSettingsFromInGame, gSettingsTmIdx);
        gScreen = S_SETTINGS;
    }});
}

static void applyVolume() { audioEngine().setMaster(gCfg.volume); }

static void buildSettings(bool fromInGame, int sel) {
    gSettingsFromInGame = fromInGame;
    gMenu = Menu();
    gMenu.sel = sel;
    gMenu.title = T("Ajustes");
    gMenu.subtitle = gCfgId;
    gMenu.width = 760;
    addDisplayItems(gMenu, fromInGame);
    GameConfig &c = gCfg;
    // Paquetes con varios juegos en un JAR (p. ej. Hot Pursuit + Shift): elegir cuál se ejecuta al pulsar Jugar. Cambia al reiniciar el juego.
    for (const GameInfo &g : gGames) {
        if (g.id != gCfgId || g.midlets.size() < 2 || fromInGame) continue;
        const std::vector<GameInfo::Midlet> mids = g.midlets;
        gMenu.items.push_back({T("Juego del paquete (MIDlet)"), [&c, mids] { return mids[(size_t)std::min(std::max(c.midletIndex, 0), (int)mids.size() - 1)].name; },
            [&c, mids](int d) { c.midletIndex = (std::min(std::max(c.midletIndex, 0), (int)mids.size() - 1) + (d == 0 ? 1 : d) + (int)mids.size()) % (int)mids.size(); }});
        break;
    }
    gMenu.items.push_back({T("Tamano de fuente (medio)"), [&c] { return std::to_string(c.fontMedium); },
        [&c](int d) { c.fontMedium = std::max(8, std::min(28, c.fontMedium + (d == 0 ? 1 : d))); c.fontSmall = std::max(6, c.fontMedium - 2); c.fontLarge = c.fontMedium + 4; }});
    gMenu.items.push_back({T("Suavizado de fuente"), [&c] { return T(c.fontAA ? "Si" : "No"); }, [&c](int) { c.fontAA = !c.fontAA; }});
    gMenu.items.push_back({T("Entrada tactil (GamePad)"), [&c] { return T(c.touchInput ? "Si" : "No"); }, [&c](int) { c.touchInput = !c.touchInput; }});
    gMenu.items.push_back({T("Volumen del audio"), [&c] { return std::to_string(c.volume) + "%"; },
        [&c](int d) {
            int v = c.volume + 10 * (d == 0 ? 1 : d);
            if (d == 0 && v > 100) v = 0;
            c.volume = std::max(0, std::min(100, v));
            applyVolume();
        }});
    gMenu.items.push_back({T("Avisar pausa al juego"), [&c] { return T(c.notifyPause ? "Si" : "No"); }, [&c](int) { c.notifyPause = !c.notifyPause; }});
    gSettingsKeymapIdx = (int)gMenu.items.size();
    gMenu.items.push_back({T("Mapeo de botones..."), nullptr, [](int) { buildKeyMap(gLastKind, 0); gScreen = S_KEYMAP; }});
    gSettingsTmIdx = (int)gMenu.items.size();
    if (fromInGame) gMenu.items.push_back({T("Mapeo virtual..."), nullptr, [](int) { buildTouchMap(0); gScreen = S_TOUCHMAP; }});
    gMenu.items.push_back({T("Restablecer valores"), nullptr, [&c](int) { gTm.releaseAll(); c = GameConfig(); c.keymap = gGlobal.keymap; applyVolume(); toast(T("Ajustes restablecidos")); }});
    gMenu.items.push_back({T("Guardar y volver"), nullptr, [](int) {
        saveGameConfig(gCfgId, gCfg);
        toast(T("Ajustes guardados"), gSettingsFromInGame ? 1000 : 2200);   // en el menú en juego el aviso dura 1 segundo
        if (gSettingsFromInGame) { buildInGame(); gScreen = S_INGAME; } else gScreen = S_LIBRARY;
    }});
}

static void buildDeleteConfirm();
static void startGame(const GameInfo &g);
static void stopGame();
static void resetGameKeys();

static void buildPopup() {
    const GameInfo &g = gGames[gSel];
    gMenu = Menu();
    gMenu.title = g.name;
    gMenu.subtitle = g.vendor.empty() ? g.id : (g.vendor + (g.version.empty() ? "" : "  v" + g.version));
    gMenu.width = 520;
    gMenu.items.push_back({T("Jugar"), nullptr, [](int) { startGame(gGames[gSel]); }});
    gMenu.items.push_back({T("Ajustes"), nullptr, [](int) {
        gCfg = GameConfig(); gCfg.keymap = gGlobal.keymap; gCfgId = gGames[gSel].id; loadGameConfig(gCfgId, gCfg, gGames[gSel].midletClass);
        buildSettings(false); gScreen = S_SETTINGS;
    }});
    gMenu.items.push_back({T("Eliminar juego..."), nullptr, [](int) { buildDeleteConfirm(); }});
    gMenu.items.push_back({T("Cerrar"), nullptr, [](int) { gScreen = S_LIBRARY; }});
}

// Quita el juego de la lista sin volver a leer todos los JAR (reloadLibrary los relee uno a uno y tarda).
static void removeFromLibrary(const std::string &id) {
    for (size_t i = 0; i < gGames.size(); ++i) {
        if (gGames[i].id != id) continue;
        auto it = gIcons.find(id);
        if (it != gIcons.end()) { if (it->second) SDL_DestroyTexture(it->second); gIcons.erase(it); }
        gGames.erase(gGames.begin() + (long)i);
        break;
    }
    if (gSel >= (int)gGames.size()) gSel = std::max(0, (int)gGames.size() - 1);
}

static void doDeleteGame(GameInfo g) {            // por valor: la lista de juegos cambia durante el borrado
    showBusy(T("Eliminando juego..."));
    DeleteReport r = deleteGame(g);
    if (r.jar) removeFromLibrary(g.id);             // el .jar ya no está: sale de la biblioteca aunque algo de lo demás haya fallado
    gScreen = S_LIBRARY;
    if (r.ok) toast(T("Eliminado: ") + g.name);
    else if (r.jar) toast(T("Juego eliminado, pero: ") + T(r.error));
    else toast(T("No se pudo eliminar: ") + T(r.error));
}

static void buildDeleteConfirm() {
    const GameInfo g = gGames[gSel];
    gMenu = Menu();
    gMenu.title = T("Eliminar juego?");
    gMenu.subtitle = fitText(g.name, 20, 330) + T(": se borran el juego, sus partidas, ajustes y log");
    gMenu.width = 860;
    gMenu.items.push_back({T("Cancelar"), nullptr, [](int) { buildPopup(); }});            // la opción marcada por defecto es la segura
    gMenu.items.push_back({T("Si, eliminar todo"), nullptr, [g](int) { doDeleteGame(g); }});
}

// ---------------------------------------------------------------- servidor FTP (recibir juegos desde otro dispositivo)
static int gFtpSeen = 0;                           // valor de ftpChanges() cuando se leyó la biblioteca por última vez
static void refreshLibraryAfterFtp() {
    if (ftpChanges() == gFtpSeen) return;
    gFtpSeen = ftpChanges();
    showBusy(T("Actualizando biblioteca..."));
    reloadLibrary();
}

// Puertos que se pueden elegir con izquierda/derecha. 0 = Automatico (21, luego 2121, luego 5000).
// Si FTPiiU (plugin de Aroma) ya usa el 21, la consola no puede abrirlo dos veces: se elige otro puerto aqui.
static const int kFtpPorts[] = {0, 21, 2121, 5000, 8021, 2221};
static const int kFtpPortCount = (int)(sizeof kFtpPorts / sizeof kFtpPorts[0]);
static void toggleFtp();
static void changeFtpPort(int dir) {
    int i = 0;
    for (int k = 0; k < kFtpPortCount; ++k) if (kFtpPorts[k] == gGlobal.ftpPort) i = k;
    i = (i + kFtpPortCount + (dir == 0 ? 1 : dir)) % kFtpPortCount;
    gGlobal.ftpPort = kFtpPorts[i];
    saveGlobalConfig(gGlobal);
    if (ftpRunning()) {                               // el cambio se aplica al momento: se reinicia el servidor con el puerto nuevo
        toggleFtp();                                  // apaga
        toggleFtp();                                  // enciende
    }
}

static void toggleFtp() {
    if (ftpRunning()) {
        showBusy(T("Deteniendo servidor FTP..."));
        ftpStop();
        toast(T("Servidor FTP apagado"));
        return;
    }
    showBusy(T("Iniciando servidor FTP..."));
    std::string err;
    if (ftpStart(cfgBaseDir() + "/games", err, gGlobal.ftpPort)) toast(T("Servidor FTP encendido"));
    else toast(T("No se pudo iniciar el FTP: ") + T(err));
}

static void buildAppMenu(int sel = 0);
static void warmAllMenus();
// Cambia el idioma de la interfaz (Español <-> English), lo guarda y reconstruye el menú manteniendo la fila marcada.
static void changeLanguage(int dir) {
    gGlobal.lang = (gGlobal.lang + LANG_COUNT + dir) % LANG_COUNT;
    setLanguage(gGlobal.lang);
    saveGlobalConfig(gGlobal);
    const int keep = gMenu.sel;
    warmAllMenus();                                 // rasteriza los textos nuevos de todos los menús (como al arrancar)
    buildAppMenu(keep);
}
static int gAppMenuFtpIdx = 0, gAppMenuAboutIdx = 0;
static const char *kAppVersion = "1.4.7";          // versión del emulador: se cambia solo aquí

static void buildAbout() {
    gMenu = Menu();
    gMenu.title = T("Acerca de");
    gMenu.width = 760;
    gMenu.items.push_back({T("Autor"), [] { return std::string("JK DORA/Luis Rojas"); }, nullptr});
    gMenu.items.push_back({T("Hecho en colaboracion con"), [] { return std::string("Claude AI"); }, nullptr});
    gMenu.items.push_back({T("Volver"), nullptr, [](int) { buildAppMenu(gAppMenuAboutIdx); gScreen = S_APPMENU; }});
    gMenu.sel = 2;                                  // "Volver" marcado: A cierra la pantalla
}
static void leaveFtpMenu() {
    refreshLibraryAfterFtp();                      // si llegaron juegos nuevos (o se borraron), aparecen al salir
    buildAppMenu(gAppMenuFtpIdx);
    gScreen = S_APPMENU;
}

static void buildFtpMenu(int sel = 0) {
    gMenu = Menu();
    gMenu.sel = sel;
    gMenu.title = T("Servidor FTP");
    gMenu.subtitle = T("Misma red wifi: abre esa direccion en el PC/movil y copia los .jar");
    gMenu.width = 860;
    gMenu.items.push_back({T("Servidor"), [] { return T(ftpRunning() ? "Encendido" : "Apagado"); }, [](int) { toggleFtp(); }});
    gMenu.items.push_back({T("IP de la consola"), [] {
        if (!ftpRunning()) return std::string("-");
        std::string ip = ftpAddress();
        return ip.empty() ? T("no disponible (ver Ajustes de Internet)") : ip;
    }, nullptr});
    gMenu.items.push_back({T("Puerto"), [] {
        if (ftpRunning()) return std::to_string(ftpPort());
        return gGlobal.ftpPort ? std::to_string(gGlobal.ftpPort) : T("Automatico");
    }, [](int d) { changeFtpPort(d); }});
    gMenu.items.push_back({T("Escribe en el PC o movil"), [] { return ftpAddressText(); }, nullptr});
    gMenu.items.push_back({T("Usuario y clave"), [] { return T("cualquiera (acceso libre)"); }, nullptr});
    gMenu.items.push_back({T("Conexiones"), [] { return std::to_string(ftpClients()); }, nullptr});
    gMenu.items.push_back({T("Archivos recibidos"), [] { return std::to_string(ftpReceived()); }, nullptr});
    gMenu.items.push_back({T("Ultimo archivo"), [] { std::string f = ftpLastFile(); return f.empty() ? std::string("-") : fitText(f, 24, 420); }, nullptr});
    gMenu.items.push_back({T("Volver"), nullptr, [](int) { leaveFtpMenu(); }});
}

static void buildAppMenu(int sel) {
    gMenu = Menu();
    gMenu.title = T("Menu del emulador");
    gMenu.width = 640;
    gMenu.sel = sel;
    // "Language" se escribe igual en todos los idiomas (no se traduce) para que se encuentre aunque la interfaz esté en otro idioma.
    gMenu.items.push_back({"Language", [] { return std::string(languageName(gGlobal.lang)); }, [](int d) { changeLanguage(d == 0 ? 1 : d); }});
    gMenu.items.push_back({T("Tema"), [] { return std::string(gTheme->name); },
        [](int d) { gGlobal.theme = (gGlobal.theme + kThemeCount + (d == 0 ? 1 : d)) % kThemeCount; applyTheme(gGlobal.theme); }});
    gMenu.items.push_back({T("Mostrar ayudas"), [] { return T(gGlobal.showHints ? "Si" : "No"); }, [](int) { gGlobal.showHints = !gGlobal.showHints; }});
    gMenu.items.push_back({T("Sonido al navegar"), [] { return T(gGlobal.navSound ? "Si" : "No"); }, [](int) { gGlobal.navSound = !gGlobal.navSound; playNavSound(); }});
    gMenu.items.push_back({T("Sonido segun la pantalla"), [] { return T(gGlobal.audioFollow ? "Si" : "No"); }, [](int) { gGlobal.audioFollow = !gGlobal.audioFollow; }});
    gMenu.items.push_back({T("Recargar biblioteca"), nullptr, [](int) { gScreen = S_LIBRARY; showBusy(T("Recargando biblioteca...")); reloadLibrary(); toast(T("Biblioteca recargada")); }});
    gAppMenuFtpIdx = (int)gMenu.items.size();
    gMenu.items.push_back({T("Servidor FTP (recibir juegos)..."), nullptr, [](int) { buildFtpMenu(); gScreen = S_FTP; }});
    gMenu.items.push_back({T("Version del emulador"), [] { return std::string(kAppVersion); }, nullptr});
    gAppMenuAboutIdx = (int)gMenu.items.size();
    gMenu.items.push_back({T("Acerca de"), nullptr, [](int) { buildAbout(); gScreen = S_ABOUT; }});
    gMenu.items.push_back({T("Guardar y volver"), nullptr, [](int) { saveGlobalConfig(gGlobal); gScreen = S_LIBRARY; }});
    gMenu.items.push_back({T("Salir del emulador"), nullptr, [](int) { saveGlobalConfig(gGlobal); gRunning = false; }});
}

static void buildInGame() {
    gMenu = Menu();
    gMenu.title = T("Menu en juego");
    gMenu.subtitle = gCfgId;
    gMenu.width = 620;
    gMenu.items.push_back({T("Continuar"), nullptr, [](int) { pauseGame(false); gScreen = S_PLAYING; }});
    // Todo lo demas (FPS, volumen, mapeos, pantalla, zoom, rotacion, resolucion...) esta dentro de Ajustes, sin repetir opciones.
    gMenu.items.push_back({T("Ajustes"), nullptr, [](int) { buildSettings(true); gScreen = S_SETTINGS; }});
    gMenu.items.push_back({T("Cerrar juego y volver al menu"), nullptr, [](int) { stopGame(); }});
}

// --- ejecución del juego ---
static void ensureGameTexture() {
    int w = gRt->width(), h = gRt->height();
    if (gGameTex && gGameTexW == w && gGameTexH == h && gTexFilter == gCfg.filter) return;
    if (gGameTex) SDL_DestroyTexture(gGameTex);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, gCfg.filter ? "1" : "0");
    gGameTex = SDL_CreateTexture(gRen, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    gGameTexW = w; gGameTexH = h; gTexFilter = gCfg.filter;
}

static void applyResolution() { if (gRt) { gRt->resize(gCfg.screenWidth, gCfg.screenHeight); ensureGameTexture(); } }

// Dibuja un fotograma con un aviso y lo presenta YA: las operaciones largas de después (leer el JAR de la SD, arrancar la VM)
// bloquean el bucle principal y sin esto la pantalla parece congelada.
// startup = antes de entrar al bucle (primer arranque): no hay lista que dibujar, solo el fondo, el logo y el aviso.
static void showBusy(const std::string &msg, bool startup) {
    if (startup || gStartingUp) {
        drawBackground();
        SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRen, C_TOP.r, C_TOP.g, C_TOP.b, 255);
        SDL_Rect top = {0, 0, SW, kLibTop};
        SDL_RenderFillRect(gRen, &top);
        drawLogo(24, 10, 64);
        drawText(T("J2U Emulator"), 40, C_ONTOP, 104, 18);
    } else {
        drawLibrary();
        SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRen, C_SCRIM.r, C_SCRIM.g, C_SCRIM.b, C_SCRIM.a);
        SDL_Rect all = {0, 0, SW, SH};
        SDL_RenderFillRect(gRen, &all);
    }
    int w = textSize(msg, 30).x + 80;
    fillRound((SW - w) / 2, SH / 2 - 40, w, 80, 18, C_PANEL);
    drawText(msg, 30, C_TEXT, SW / 2, SH / 2 - 20, 1);
    SDL_RenderPresent(gRen);
    SDL_PumpEvents();      // mantiene viva la consola (botón HOME, etc.) durante operaciones largas; los eventos se atienden luego
}

// Avance de la lectura de JAR nuevos (primer arranque o juegos añadidos): se redibuja el aviso como mucho cada ~120 ms.
static void scanProgress(int done, int total) {
    static uint32_t last = 0;
    const uint32_t now = SDL_GetTicks();
    if (done != 0 && done != total && now - last < 120) return;
    last = now;
    showBusy(T("Leyendo juegos nuevos...  ") + std::to_string(done) + " / " + std::to_string(total));
}

static void warmMenu(const Menu &mn) {
    SDL_Point sz;
    if (!mn.title.empty()) textTexture(mn.title, 34, sz);
    if (!mn.subtitle.empty()) textTexture(fitText(mn.subtitle, 20, mn.width - 64), 20, sz);
    for (auto &it : mn.items) {
        textTexture(it.label, 26, sz);
        if (it.value) { std::string v = it.value(); textTexture(v, 24, sz); if (it.change) textTexture("<  " + v + "  >", 24, sz); }
    }
}
// Rasteriza de antemano los textos de todos los menús: así abrir un menú no genera decenas de texturas en un solo fotograma.
static void warmAllMenus() {
    showBusy(T("Preparando interfaz..."));
    Menu keep = std::move(gMenu);
    buildAppMenu(); warmMenu(gMenu);
    buildInGame(); warmMenu(gMenu);
    buildSettings(false); warmMenu(gMenu);
    buildKeyMap(0); warmMenu(gMenu);
    buildKeyMap(1); warmMenu(gMenu);
    buildTouchMap(); warmMenu(gMenu);
    buildFtpMenu(); warmMenu(gMenu);
    if (!gGames.empty()) { buildPopup(); warmMenu(gMenu); buildDeleteConfirm(); warmMenu(gMenu); }
    gMenu = std::move(keep);
}

// Detiene y libera el juego. Si su hilo no responde (stuck), se abandona sin destruirlo: destruirlo mientras el hilo aún lo usa
// colgaría o cerraría la consola; abandonarlo solo pierde algo de memoria hasta salir del emulador.
static void releaseRuntime() {
    if (!gRt) return;
    gRt->stop();
    if (gRt->stuck()) { (void)gRt.release(); toast(T("El juego no respondio al cerrarse")); }
    else gRt.reset();
}

static std::string gLoadingName;
static void startGame(const GameInfo &g) {
    showBusy(T("Iniciando juego..."));                  // sin esto la pantalla parecía congelada mientras se leía todo
    gLoadingName = g.name;
    gCfg = GameConfig();
    gCfg.keymap = gGlobal.keymap;
    gCfgId = g.id;
    loadGameConfig(gCfgId, gCfg, g.midletClass);
    applyVolume();
    resetGameKeys();
    gTm.reset();
    if (ftpRunning()) { ftpStop(); toast(T("Servidor FTP apagado para jugar")); }
    gRt.reset(createRuntime());
    if (!gRt->start(g, gCfg)) { const std::string why = gRt->status(); releaseRuntime(); toast(T("No se pudo iniciar: ") + T(why)); gScreen = S_LIBRARY; return; }
    gRt->setNotifyPause(gCfg.notifyPause);
    ensureGameTexture();
    gFpsT0 = SDL_GetTicks(); gFpsCount = 0; gFpsShown = 0; gGameFps = 0; gSerLast = gRt->frameSerial();
    gScreen = S_PLAYING;
}

static void stopGame() {
    releaseRuntime();
    resetGameKeys();
    gTm.reset();
    if (gGameTex) { SDL_DestroyTexture(gGameTex); gGameTex = nullptr; }
    saveGameConfig(gCfgId, gCfg);
    gScreen = S_LIBRARY;
    refreshLibraryAfterFtp();                       // por si llegaron juegos por FTP antes de arrancar este
    toast(T("Juego cerrado"));
}

// Rectángulo que ocupa en pantalla la imagen YA girada (si gira 90/270 grados, ancho y alto se intercambian).
static SDL_Rect gameDestFor(int w, int h) {
    if (gCfg.rotation & 1) std::swap(w, h);
    float zoom = (gCfg.target == TARGET_GAMEPAD ? gCfg.padZoom : gCfg.tvZoom) / 100.f;
    float sx = SW / (float)w, sy = SH / (float)h, dw, dh;
    switch (gCfg.scaleMode) {
        case SCALE_STRETCH: dw = SW; dh = SH; break;
        case SCALE_ORIGINAL: dw = (float)w; dh = (float)h; break;
        case SCALE_INTEGER: { float s = std::max(1.f, std::floor(std::min(sx, sy))); dw = w * s; dh = h * s; break; }
        default:
            if (gCfg.keepAspect) { float s = std::min(sx, sy); dw = w * s; dh = h * s; }
            else { dw = SW; dh = SH; }
    }
    dw *= zoom; dh *= zoom;
    return SDL_Rect{(int)((SW - dw) / 2), (int)((SH - dh) / 2), (int)dw, (int)dh};
}
static SDL_Rect gameDest() { return gameDestFor(gRt->width(), gRt->height()); }

// Giro de la imagen. "bbox" es el rectángulo ya girado que ocupa en pantalla; el rectángulo sin girar (el que se
// le pasa a SDL_RenderCopyEx, que gira alrededor de su centro) tiene ancho y alto intercambiados si el giro es de 90/270.
static SDL_Rect unrotatedRect(const SDL_Rect &bbox, int rot) {
    if (!(rot & 1)) return bbox;
    int cx = bbox.x + bbox.w / 2, cy = bbox.y + bbox.h / 2;
    return SDL_Rect{cx - bbox.h / 2, cy - bbox.w / 2, bbox.h, bbox.w};
}

// Punto de pantalla -> píxel del juego deshaciendo el giro. false si no hay área.
static bool screenToGame(int sx, int sy, const SDL_Rect &bbox, int rot, int gw, int gh, int &gx, int &gy) {
    if (bbox.w <= 0 || bbox.h <= 0 || gw <= 0 || gh <= 0) return false;
    double cx = bbox.x + bbox.w / 2.0, cy = bbox.y + bbox.h / 2.0, dx = sx - cx, dy = sy - cy, x, y;
    switch (rot & 3) {
        case 1: x = dy; y = -dx; break;
        case 2: x = -dx; y = -dy; break;
        case 3: x = -dy; y = dx; break;
        default: x = dx; y = dy;
    }
    double uw = (rot & 1) ? bbox.h : bbox.w, uh = (rot & 1) ? bbox.w : bbox.h;
    gx = (int)std::floor((x + uw / 2) * gw / uw);
    gy = (int)std::floor((y + uh / 2) * gh / uh);
    return true;
}

// ---------------------------------------------------------------- mapeo táctil virtual: dibujo
static const char *kPiShort[PI_COUNT] = {"A", "B", "X", "Y", "L", "R", "ZL", "ZR", "Arr", "Aba", "Izq", "Der", "+", "-",
                                         "LS", "LS", "LS", "LS", "RS", "RS", "RS", "RS", "L3", "R3"};
static const char *kStickShort[VS_COUNT] = {"Stick izq.", "Stick der.", "Cruceta"};
static SDL_Color rgba(int r, int g, int b, int a) { return SDL_Color{(Uint8)r, (Uint8)g, (Uint8)b, (Uint8)std::max(0, std::min(255, a))}; }
static void tmCircle(double cx, double cy, int r, SDL_Color c) { r = std::max(2, r); fillRound((int)cx - r, (int)cy - r, 2 * r, 2 * r, r, c); }
static void tmLabel(const std::string &t, int maxW, int fs, int cx, int cy) {
    fs = std::max(12, fs & ~1);
    while (fs > 12 && textSize(t, fs).x > maxW) fs -= 2;
    int ty = cy - textSize(t, fs).y / 2;
    drawText(t, fs, rgba(0, 0, 0, 230), cx + 2, ty + 2, 1);      // sombra: se lee sobre cualquier fondo
    drawText(t, fs, rgba(255, 255, 255, 255), cx, ty, 1);
}

// d = rectángulo de la imagen ya girada. editing = dibujar todos los controles bien visibles y marcar el seleccionado.
static void drawTouchOverlay(const SDL_Rect &d, bool editing) {
    const bool showCtl = editing || (gCfg.tmOn && gCfg.tmShow);
    const bool showCursor = !editing && gCfg.tmOn && gCfg.cursorStick != CURSOR_OFF;
    if (!showCtl && !showCursor) return;
    SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
    int a = std::max(20, gCfg.tmAlpha) * 255 / 100;
    if (editing) a = std::max(a, 170);
    const int base = std::min(d.w, d.h), rot = gCfg.rotation;
    if (showCtl) for (size_t i = 0; i < gCfg.tmControls.size(); ++i) {
        const VirtualControl &c = gCfg.tmControls[i];
        double sx, sy;
        tmNormToScreen(c.x, c.y, d.x, d.y, d.w, d.h, rot, sx, sy);
        const int R = std::max(10, (int)(c.r * base));
        const bool pr = !editing && gTm.pressed((int)i), sel = editing && (int)i == gTeSel;
        if (sel) tmCircle(sx, sy, R + 7, rgba(255, 255, 255, 210));
        if (c.type == VC_BUTTON) {
            tmCircle(sx, sy, R, rgba(C_ACCENT.r, C_ACCENT.g, C_ACCENT.b, a));
            tmCircle(sx, sy, R - 3, pr ? rgba(C_ACCENT.r, C_ACCENT.g, C_ACCENT.b, a) : rgba(15, 18, 30, a * 8 / 10));
            tmLabel(T(kPiShort[c.input]), 2 * R - 8, (int)(R * 0.8), (int)sx, (int)sy);
        } else {
            tmCircle(sx, sy, R, rgba(C_ACCENT.r, C_ACCENT.g, C_ACCENT.b, a * 7 / 10));
            tmCircle(sx, sy, R - 3, rgba(15, 18, 30, a * 45 / 100));
            const int kr = std::max(6, (int)(R * 0.38));
            const double kx = sx + gTm.vecX((int)i) * (R - kr), ky = sy + gTm.vecY((int)i) * (R - kr);
            tmCircle(kx, ky, kr, rgba(C_ACCENT.r, C_ACCENT.g, C_ACCENT.b, pr ? 255 : a));
            if (editing) {
                int lw = textSize(T(kStickShort[c.input]), 20).x + 20;
                fillRound((int)sx - lw / 2, (int)sy + R + 4, lw, 28, 10, rgba(0, 0, 0, 200));
                tmLabel(T(kStickShort[c.input]), 4 * R, 20, (int)sx, (int)sy + R + 18);
            }
        }
    }
    if (showCursor) {
        double cx, cy;
        tmNormToScreen(gTm.cursorU, gTm.cursorV, d.x, d.y, d.w, d.h, rot, cx, cy);
        const int x = (int)cx, y = (int)cy;
        SDL_Rect h1 = {x - 20, y - 3, 40, 7}, v1 = {x - 3, y - 20, 7, 40}, h2 = {x - 17, y - 1, 34, 3}, v2 = {x - 1, y - 17, 3, 34};
        setCol(rgba(0, 0, 0, 200)); SDL_RenderFillRect(gRen, &h1); SDL_RenderFillRect(gRen, &v1);
        setCol(rgba(255, 255, 255, 255)); SDL_RenderFillRect(gRen, &h2); SDL_RenderFillRect(gRen, &v2);
        if (gTm.cursorDown) tmCircle(cx, cy, 13, rgba(C_ACCENT.r, C_ACCENT.g, C_ACCENT.b, 210));
    }
}

static void drawGame(bool overlay = true) {
    setCol(SDL_Color{(Uint8)(gCfg.backgroundColor >> 16), (Uint8)(gCfg.backgroundColor >> 8), (Uint8)gCfg.backgroundColor, 255});
    SDL_RenderClear(gRen);
    ensureGameTexture();
    static uint64_t sUpSerial = ~0ull; static SDL_Texture *sUpTex = nullptr;
    uint64_t ser = gRt->frameSerial();
    if (ser == 0 || ser != sUpSerial || gGameTex != sUpTex) {      // solo se sube la imagen si el juego dibujó algo nuevo
        SDL_UpdateTexture(gGameTex, nullptr, gRt->pixels(), gRt->width() * 4);
        sUpSerial = ser; sUpTex = gGameTex;
    }
    SDL_Rect d = gameDest();
    SDL_Rect u = unrotatedRect(d, gCfg.rotation);
    SDL_RenderCopyEx(gRen, gGameTex, nullptr, &u, gCfg.rotation * 90.0, nullptr, SDL_FLIP_NONE);
    if (overlay) drawTouchOverlay(d, false);
    if (!gRt->isReal()) {
        SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRen, 0, 0, 0, 160);
        SDL_Rect b = {0, SH - 44, SW, 44};
        SDL_RenderFillRect(gRen, &b);
        drawText(T("Modo prueba: falta el interprete de bytecode J2ME (el juego aun no se ejecuta). ") + T(gRt->status()), 18, C_ACCENT, SW / 2, SH - 34, 1);
    }
    if (gCfg.showFps) {
        fillRound(14, 12, 410, 40, 10, SDL_Color{0, 0, 0, 170});
        drawText(std::to_string(gFpsShown) + T(" FPS  |  juego ") + std::to_string(gGameFps) + (gCfg.fpsLimit < 0 ? T("  (auto ") + std::to_string(gRt->currentFpsCap()) + ")" : std::string()), 24, C_ACCENT, 28, 17);
    }
}

// Mientras la VM carga el juego (leer el JAR de la SD, arrancar) se muestra un aviso con un indicador giratorio.
static void drawLoading() {
    SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
    fillRect(0, 0, SW, SH, SDL_Color{0, 0, 0, 150});
    const int w = 520, h = 170, x = (SW - w) / 2, y = (SH - h) / 2;
    fillRound(x, y, w, h, 18, C_PANEL);
    drawText(T("Cargando juego..."), 30, C_TEXT, SW / 2, y + 22, 1);
    drawText(fitText(gLoadingName, 22, w - 40), 22, C_DIM, SW / 2, y + 66, 1);
    const int t = (int)(SDL_GetTicks() / 90) % 12;
    for (int i = 0; i < 12; ++i) {
        double a = i * 3.14159265 / 6.0;
        int age = (t - i + 12) % 12;
        SDL_Color c = C_ACCENT; c.a = (Uint8)(255 - age * 18);
        fillRound((int)(SW / 2 + std::sin(a) * 26) - 5, (int)(y + 128 - std::cos(a) * 26) - 5, 10, 10, 5, c);
    }
}

// ---------------------------------------------------------------- mapeo táctil virtual: editor en pantalla
static SDL_Rect teDest() { return gRt ? gameDest() : gameDestFor(gCfg.screenWidth, gCfg.screenHeight); }
static int teFreeInput() {                                   // primera entrada de botón que aún no usa ningún control
    for (int i = 0; i < kTmInputCount; ++i) {
        bool used = false;
        for (const VirtualControl &c : gCfg.tmControls) if (c.type == VC_BUTTON && c.input == kTmInputs[i]) used = true;
        if (!used) return kTmInputs[i];
    }
    return PI_A;
}
static void teAdd(int type) {
    int n = (int)gCfg.tmControls.size();
    if (n >= kMaxVirtualControls) { toast(T("Maximo de controles alcanzado")); return; }
    VirtualControl c;
    c.type = type;
    c.input = type == VC_STICK ? VS_LEFT : teFreeInput();
    c.r = type == VC_STICK ? 0.16f : 0.07f;
    c.x = 0.5f + 0.07f * (n % 5 - 2);                        // escalonados para no apilarse
    c.y = 0.5f + 0.07f * ((n / 5) % 4 - 1);
    gCfg.tmControls.push_back(c);
    gTeSel = n;
}
static void teMove(float mx, float my) {                     // mx,my: dirección en PANTALLA (fracción de la imagen)
    if (gTeSel < 0 || gTeSel >= (int)gCfg.tmControls.size()) return;
    VirtualControl &c = gCfg.tmControls[gTeSel];
    float gx, gy;
    tmRotateDir(gCfg.rotation, mx, my, gx, gy);
    c.x = std::max(0.f, std::min(1.f, c.x + gx));
    c.y = std::max(0.f, std::min(1.f, c.y + gy));
}
static void openTouchEditor() {
    gTm.releaseAll();
    if (gTeSel >= (int)gCfg.tmControls.size()) gTeSel = (int)gCfg.tmControls.size() - 1;
    if (gTeSel < 0 && !gCfg.tmControls.empty()) gTeSel = 0;
    gTeDrag = false;
    gScreen = S_TOUCHEDIT;
}
static void teButton(Btn b) {
    int n = (int)gCfg.tmControls.size();
    bool has = gTeSel >= 0 && gTeSel < n;
    switch (b) {
        case B_BACK: case B_PLUS: gTeDrag = false; saveGameConfig(gCfgId, gCfg); buildTouchMap(3); gScreen = S_TOUCHMAP; break;
        case B_L: if (n) gTeSel = (gTeSel <= 0 ? n : gTeSel) - 1; break;
        case B_R: if (n) gTeSel = (gTeSel + 1) % n; break;
        case B_UP: case B_DOWN: case B_LEFT: case B_RIGHT: {
            // Velocidad creciente mientras se mantiene la cruceta
            float k = 1.f + std::min(5.f, (SDL_GetTicks() - gHeldSince[b]) / 500.f), st = 0.006f * k;
            teMove(b == B_LEFT ? -st : b == B_RIGHT ? st : 0.f, b == B_UP ? -st : b == B_DOWN ? st : 0.f);
            break;
        }
        case B_ZL: case B_ZR:
            if (has) { float &r = gCfg.tmControls[gTeSel].r; r = std::max(0.02f, std::min(0.40f, r + (b == B_ZR ? 0.01f : -0.01f))); }
            break;
        case B_X:
            if (has) {
                VirtualControl &c = gCfg.tmControls[gTeSel];
                c.input = c.type == VC_STICK ? (c.input + 1) % VS_COUNT : nextTmInput(c.input, 1);
            }
            break;
        case B_OK: teAdd(VC_BUTTON); break;
        case B_Y: teAdd(VC_STICK); break;
        case B_MINUS:
            if (has) { gCfg.tmControls.erase(gCfg.tmControls.begin() + gTeSel); gTeSel = std::min(gTeSel, n - 2); }
            break;
        default: break;
    }
}
// Dedo sobre el editor (coordenadas de pantalla): tocar selecciona, arrastrar mueve.
static void teFinger(int type, int sx, int sy) {
    SDL_Rect d = teDest();
    double u, v;
    if (!tmScreenToNorm(sx, sy, d.x, d.y, d.w, d.h, gCfg.rotation, u, v)) return;
    if (type == SDL_FINGERDOWN) {
        gTeSel = -1; gTeDrag = false;
        int base = std::min(d.w, d.h);
        for (int i = (int)gCfg.tmControls.size() - 1; i >= 0; --i) {            // el de encima primero
            const VirtualControl &c = gCfg.tmControls[i];
            double cx, cy;
            tmNormToScreen(c.x, c.y, d.x, d.y, d.w, d.h, gCfg.rotation, cx, cy);
            double R = std::max(10, (int)(c.r * base)) + 10;
            if ((sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) <= R * R) { gTeSel = i; gTeDrag = true; gTeGrabU = (float)(c.x - u); gTeGrabV = (float)(c.y - v); break; }
        }
    } else if (type == SDL_FINGERMOTION && gTeDrag && gTeSel >= 0 && gTeSel < (int)gCfg.tmControls.size()) {
        VirtualControl &c = gCfg.tmControls[gTeSel];
        c.x = std::max(0.f, std::min(1.f, (float)u + gTeGrabU));
        c.y = std::max(0.f, std::min(1.f, (float)v + gTeGrabV));
    } else if (type == SDL_FINGERUP) gTeDrag = false;
}
// El panel de instrucciones va arriba, o abajo si el control seleccionado está en la mitad superior (para no taparlo).
static bool teLegendAtBottom() {
    if (gTeSel < 0 || gTeSel >= (int)gCfg.tmControls.size()) return false;
    SDL_Rect d = teDest();
    double sx, sy;
    tmNormToScreen(gCfg.tmControls[gTeSel].x, gCfg.tmControls[gTeSel].y, d.x, d.y, d.w, d.h, gCfg.rotation, sx, sy);
    return sy < SH / 2.0;
}
static void drawTouchEditor() {
    SDL_Rect d = teDest();
    if (gRt) drawGame(false);
    else {
        fillRect(0, 0, SW, SH, SDL_Color{12, 14, 22, 255});
        fillRect(d.x, d.y, d.w, d.h, SDL_Color{34, 38, 54, 255});
        drawText(T("Vista previa (no hay juego en marcha)"), 22, rgba(190, 195, 210, 255), SW / 2, d.y + 14, 1);
    }
    drawTouchOverlay(d, true);

    // Colores explícitos (no del tema): el panel es siempre oscuro y el texto siempre blanco, así se lee con cualquier tema o juego.
    const int n = (int)gCfg.tmControls.size();
    const int PH = 138, py = teLegendAtBottom() ? SH - PH : 0;
    SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
    fillRect(0, py, SW, PH, rgba(8, 10, 18, 240));
    fillRect(0, teLegendAtBottom() ? py : py + PH - 3, SW, 3, C_ACCENT);

    std::string info = T("MAPEO VIRTUAL  -  ");
    if (gTeSel >= 0 && gTeSel < n) {
        const VirtualControl &c = gCfg.tmControls[gTeSel];
        info += T("Control ") + std::to_string(gTeSel + 1) + T(" de ") + std::to_string(n) + ": " +
                (c.type == VC_STICK ? T("joystick (") + T(kStickShort[c.input]) + ")" : T("boton ") + T(kPiNames[c.input])) +
                T("   tamano ") + std::to_string((int)(c.r * 100)) + "%";
    } else info += T(n ? "toca un control o elige uno con L / R" : "no hay controles: pulsa A (boton) o Y (joystick) para crear uno");
    drawText(fitText(info, 26, SW - 40), 26, C_ACCENT, 20, py + 10);

    struct Row { const char *key, *what; };
    static const Row rows[2][4] = {
        {{"Cruceta / dedo", "mover"}, {"ZL / ZR", "tamano"}, {"A", "anadir boton"}, {"-", "borrar control"}},
        {{"L / R", "elegir control"}, {"X", "cambiar entrada"}, {"Y", "anadir joystick"}, {"B / +", "guardar y salir"}}};
    const int colW = (SW - 40) / 4;
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 4; ++c) {
        const int x = 20 + c * colW, y = py + 52 + r * 40;
        const std::string rkey = T(rows[r][c].key), rwhat = T(rows[r][c].what);
        const int kw = textSize(rkey, 22).x + 20;
        fillRound(x, y, kw, 32, 9, C_TOP);                                   // la "tecla", con la pareja de colores del tema
        drawText(rkey, 22, C_ONTOP, x + 10, y + 3);
        drawText(fitText(rwhat, 22, colW - kw - 18), 22, rgba(255, 255, 255, 255), x + kw + 8, y + 3);
    }
}

// ----------------------------------------------------------------------------- eventos
static void onPress(Btn b);

// Estado de teclas: una tecla J2ME puede venir de varias entradas físicas (p. ej. cruceta y stick);
// se envía "pulsada" con la primera y "soltada" cuando se suelta la última.
static bool gPiHeld[PI_COUNT];
static int gPiKey[PI_COUNT];                 // tecla J2ME enviada al pulsar (para soltar exactamente esa)
static std::map<int, int> gKeyCount;

static void resetGameKeys() {
    for (int i = 0; i < PI_COUNT; ++i) gPiKey[i] = 0;
    gKeyCount.clear();
}

static void sendGameKey(int pi, bool down, int kind) {
    if (!gRt) { gPiKey[pi] = 0; return; }
    if (down) {
        int k = gCfg.keymap.key[kind][pi];
        gPiKey[pi] = k;
        if (k && gKeyCount[k]++ == 0) gRt->keyEvent(k, true);
    } else {
        int k = gPiKey[pi];
        gPiKey[pi] = 0;
        if (k && --gKeyCount[k] <= 0) { gKeyCount[k] = 0; gRt->keyEvent(k, false); }
    }
}

static void releaseAllGameKeys() {
    for (int i = 0; i < PI_COUNT; ++i) if (gPiKey[i]) sendGameKey(i, false, 0);
}

static void padInput(int pi, bool down, int kind) {
    if (pi < 0 || pi >= PI_COUNT || gPiHeld[pi] == down) return;
    gPiHeld[pi] = down;
    if (down) gLastKind = kind;
    int b = piToBtn(pi);
    if (b >= 0) gHeld[b] = down;
    if (!down) { gTm.input(pi, false); sendGameKey(pi, false, kind); return; }
    if (b >= 0) gHeldSince[b] = gLastRepeat[b] = SDL_GetTicks();
    if (gScreen == S_PLAYING && gRt) {
        // Combinación para abrir el menú en juego: + y - a la vez
        if ((pi == PI_PLUS && gPiHeld[PI_MINUS]) || (pi == PI_MINUS && gPiHeld[PI_PLUS])) {
            releaseAllGameKeys();
            gTm.releaseAll();
            pauseGame(true);
            buildInGame();
            gScreen = S_INGAME;
        } else {
            // Mapeo táctil: si la entrada está asignada a un control virtual, toca la pantalla en vez de enviar su tecla.
            tmSync();
            gTm.input(pi, true);
            if (!gTm.consumes(pi)) sendGameKey(pi, true, kind);
        }
    } else if (b >= 0) onPress((Btn)b);
}

static void onPress(Btn b) {
    switch (gScreen) {
        case S_LIBRARY: {
            int n = (int)gGames.size();
            if (b == B_PLUS) { buildAppMenu(); gScreen = S_APPMENU; break; }
            if (!n) break;
            const LibLayout L = libLayout();
            const int cols = L.cols, page = std::max(1, L.viewH / L.cellH);   // page = filas visibles
            const int selBefore = gSel;
            if (b == B_LEFT) gSel = std::max(0, gSel - page);
            else if (b == B_RIGHT) gSel = std::min(n - 1, gSel + page);
            else if (b == B_UP) gSel = gSel - cols >= 0 ? gSel - cols : gSel;
            else if (b == B_DOWN) gSel = gSel + cols < n ? gSel + cols : (gSel / cols < (n - 1) / cols ? n - 1 : gSel);
            else if (b == B_L) gSel = std::max(0, gSel - cols * page);
            else if (b == B_R) gSel = std::min(n - 1, gSel + cols * page);
            else if (b == B_OK) { buildPopup(); gScreen = S_POPUP; }
            else if (b == B_X) startGame(gGames[gSel]);
            if (gSel != selBefore) playNavSound();          // sonido al pasar de un juego a otro
            break;
        }
        case S_POPUP:
            if (b == B_BACK) gScreen = S_LIBRARY; else menuNav(gMenu, b);
            break;
        case S_SETTINGS:
            if (b == B_BACK) { saveGameConfig(gCfgId, gCfg); gScreen = gSettingsFromInGame ? S_INGAME : S_LIBRARY; if (gSettingsFromInGame) buildInGame(); }
            else menuNav(gMenu, b);
            break;
        case S_TOUCHMAP:
            if (b == B_BACK) { saveGameConfig(gCfgId, gCfg); buildSettings(gSettingsFromInGame, gSettingsTmIdx); gScreen = S_SETTINGS; }
            else menuNav(gMenu, b);
            break;
        case S_TOUCHEDIT: teButton(b); break;
        case S_KEYMAP:
            if (b == B_BACK) { saveGameConfig(gCfgId, gCfg); buildSettings(gSettingsFromInGame, gSettingsKeymapIdx); gScreen = S_SETTINGS; }
            else menuNav(gMenu, b);
            break;
        case S_APPMENU:
            if (b == B_BACK || b == B_PLUS) { saveGlobalConfig(gGlobal); gScreen = S_LIBRARY; } else menuNav(gMenu, b);
            break;
        case S_FTP:
            if (b == B_BACK) leaveFtpMenu(); else menuNav(gMenu, b);
            break;
        case S_ABOUT:
            if (b == B_BACK) { buildAppMenu(gAppMenuAboutIdx); gScreen = S_APPMENU; } else menuNav(gMenu, b);
            break;
        case S_INGAME:
            if (b == B_BACK) { pauseGame(false); gScreen = S_PLAYING; } else menuNav(gMenu, b);
            break;
        case S_PLAYING:
            break;          // las teclas del juego se gestionan en padInput()
    }
}

// Entrada con la que se pulsó cada botón físico (mando, botón SDL). Se usa al soltarlo: así la liberación coincide con la
// pulsación aunque la pantalla haya cambiado entre medias (p. ej. A en el menú arranca el juego y se suelta ya jugando).
static std::map<std::pair<int, int>, int> gDownPi;

static void onPadButton(SDL_JoystickID id, int btn, bool down) {
    int kind = kindOf(id);
    auto key = std::make_pair((int)id, btn);
    if (!down) {
        auto it = gDownPi.find(key);
        if (it == gDownPi.end()) return;              // liberación sin pulsación registrada
        int pi = it->second;
        gDownPi.erase(it);
        padInput(pi, false, kind);
        return;
    }
    // En juego rige el mapeo del juego; en cualquier menú (emulador o en juego) A acepta y B vuelve.
    int pi = gScreen == S_PLAYING ? mapButton(btn) : menuButton(btn, kind);
    gDownPi[key] = pi;
    padInput(pi, true, kind);
}

// Dedo del GamePad -> puntero del juego. Va por el árbitro del puntero: el dedo y los controles virtuales comparten el único puntero J2ME.
static void gameFinger(const SDL_Event &e) {
    const bool playing = gScreen == S_PLAYING && gRt && gCfg.touchInput;
    int gx = 0, gy = 0;
    const bool ok = playing && screenToGame((int)(e.tfinger.x * SW), (int)(e.tfinger.y * SH), gameDest(), gCfg.rotation, gRt->width(), gRt->height(), gx, gy);
    if (e.type == SDL_FINGERUP) {
        // Soltar SIEMPRE, aunque ya no se esté en el juego o el tamaño aún no se conozca: si el "soltar" se pierde, el juego se queda con el
        // puntero pulsado y los siguientes toques llegan como arrastres sin "pulsar" (el táctil parece no funcionar hasta abrir el menú).
        if (ok) gTm.mux.releaseAt(SRC_FINGER, gx, gy); else gTm.mux.release(SRC_FINGER);
        return;
    }
    if (!ok) return;
    if (e.type == SDL_FINGERDOWN) gTm.mux.press(SRC_FINGER, gx, gy);
    else if (gTm.mux.active == SRC_NONE) gTm.mux.press(SRC_FINGER, gx, gy);
    else gTm.mux.move(SRC_FINGER, gx, gy);
}

static void handleEvent(const SDL_Event &e) {
    if (e.type == SDL_QUIT) { gRunning = false; return; }
    if (e.type == SDL_CONTROLLERDEVICEADDED) {
        addPad(e.cdevice.which);
    } else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
        for (int i = 0; i < PI_COUNT; ++i) if (gPiHeld[i]) padInput(i, false, PAD_PRO);
        for (int i = 0; i < 4; ++i) gTm.axis(i, 0);
        for (auto it = gDownPi.begin(); it != gDownPi.end();) it = it->first.first == (int)e.cdevice.which ? gDownPi.erase(it) : std::next(it);
        removePad(e.cdevice.which);
    } else if (e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_CONTROLLERBUTTONUP) {
        onPadButton(e.cbutton.which, e.cbutton.button, e.type == SDL_CONTROLLERBUTTONDOWN);
    } else if (e.type == SDL_CONTROLLERAXISMOTION) {
        static const int dead = 16000;
        int k = kindOf(e.caxis.which), v = e.caxis.value;
        switch (e.caxis.axis) {                       // valor analógico para el cursor / joysticks táctiles
            case SDL_CONTROLLER_AXIS_LEFTX: gTm.axis(0, v / 32767.f); break;
            case SDL_CONTROLLER_AXIS_LEFTY: gTm.axis(1, v / 32767.f); break;
            case SDL_CONTROLLER_AXIS_RIGHTX: gTm.axis(2, v / 32767.f); break;
            case SDL_CONTROLLER_AXIS_RIGHTY: gTm.axis(3, v / 32767.f); break;
            default: break;
        }
        switch (e.caxis.axis) {
            case SDL_CONTROLLER_AXIS_LEFTX: padInput(PI_LS_LEFT, v < -dead, k); padInput(PI_LS_RIGHT, v > dead, k); break;
            case SDL_CONTROLLER_AXIS_LEFTY: padInput(PI_LS_UP, v < -dead, k); padInput(PI_LS_DOWN, v > dead, k); break;
            case SDL_CONTROLLER_AXIS_RIGHTX: padInput(PI_RS_LEFT, v < -dead, k); padInput(PI_RS_RIGHT, v > dead, k); break;
            case SDL_CONTROLLER_AXIS_RIGHTY: padInput(PI_RS_UP, v < -dead, k); padInput(PI_RS_DOWN, v > dead, k); break;
            case SDL_CONTROLLER_AXIS_TRIGGERLEFT: padInput(PI_ZL, v > 12000, k); break;
            case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: padInput(PI_ZR, v > 12000, k); break;
        }
    } else if ((e.type == SDL_FINGERDOWN || e.type == SDL_FINGERMOTION || e.type == SDL_FINGERUP) && gScreen == S_TOUCHEDIT) {
        teFinger(e.type, (int)(e.tfinger.x * SW), (int)(e.tfinger.y * SH));
    } else if (e.type == SDL_FINGERDOWN || e.type == SDL_FINGERMOTION || e.type == SDL_FINGERUP) {
        gameFinger(e);
    }
}

static void repeatHeld() {
    // Repetición de teclas para navegar menús con la cruceta mantenida
    if (gScreen == S_PLAYING) return;
    uint32_t now = SDL_GetTicks();
    for (int b : {B_UP, B_DOWN, B_LEFT, B_RIGHT})
        if (gHeld[b] && now - gHeldSince[b] > 380 && now - gLastRepeat[b] > 80) { gLastRepeat[b] = now; onPress((Btn)b); }
}

// ----------------------------------------------------------------------------- imágenes para los juegos
static bool sdlDecode(const uint8_t *data, size_t size, int &w, int &h, std::vector<uint32_t> &argb) {
    SDL_Surface *s = IMG_Load_RW(SDL_RWFromConstMem(data, (int)size), 1);
    if (!s) return false;
    SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(s);
    if (!c) return false;
    w = c->w; h = c->h;
    argb.resize((size_t)w * h);
    for (int y = 0; y < h; ++y) memcpy(&argb[(size_t)y * w], (const uint8_t *)c->pixels + (size_t)y * c->pitch, (size_t)w * 4);
    SDL_FreeSurface(c);
    return true;
}

// ----------------------------------------------------------------------------- fuente y arranque
static void loadFont() {
#ifdef __WIIU__
    void *addr = nullptr;
    uint32_t size = 0;
    if (OSGetSharedData(OS_SHAREDDATATYPE_FONT_STANDARD, 0, &addr, &size) && addr && size)
        gFontData.assign((uint8_t *)addr, (uint8_t *)addr + size);   // fuente del sistema (TTF)
#endif
    if (gFontData.empty()) gFontPath = cfgBaseDir() + "/font.ttf";   // alternativa: pon un .ttf aquí
}

// ---- Selección de pantalla (TV / GamePad / ambas) ----
// SDL2 en Wii U copia SIEMPRE la misma imagen a la TV y al GamePad, así que "Mostrar en" no tenía efecto.
// Ahora se enciende o apaga cada pantalla con GX2SetTVEnable / GX2SetDRCEnable: la que no se elige queda apagada.
// Con el menú en juego abierto (+ y -) siempre se encienden las dos, para no quedarse sin ver el menú.
static int gAppliedTarget = -1;
// Sonido solo por la pantalla elegida: se arranca la salida AX propia hacia TV o GamePad y se pausa la de SDL (que sale por las dos).
static int gRouteWanted = -1;
static void applyAudioRoute(int t) {
    if (!gAudioDev || t == gRouteWanted) return;
    gRouteWanted = t;
    if (t == TARGET_BOTH) { axOutStop(); SDL_PauseAudioDevice(gAudioDev, 0); return; }
    if (axOutRunning()) axOutStop();
    if (axOutStart(t == TARGET_TV ? AXOUT_TV : AXOUT_GAMEPAD, audioEngine().rate(), axRenderCb)) SDL_PauseAudioDevice(gAudioDev, 1);
    else { SDL_PauseAudioDevice(gAudioDev, 0); toast(T("No se pudo separar el sonido: suena por TV y GamePad")); }
}
static void applyScreenTarget(int t) {
#ifdef __WIIU__
    GX2SetTVEnable(t != TARGET_GAMEPAD ? GX2_TRUE : GX2_FALSE);
    GX2SetDRCEnable(t != TARGET_TV ? GX2_TRUE : GX2_FALSE);
#endif
    gAppliedTarget = t;
}
static void updateScreenTarget() {
    static int refresh = 0;
    applyAudioRoute(gGlobal.audioFollow && gRt ? gCfg.target : (int)TARGET_BOTH);    // el sonido sigue a la pantalla elegida, también con el menú en juego abierto
    const int want = (gScreen == S_PLAYING && gRt) ? gCfg.target : (int)TARGET_BOTH;
    if (want == gAppliedTarget) { if (want != TARGET_BOTH && ++refresh >= 120) { refresh = 0; applyScreenTarget(want); } return; }   // por si SDL vuelve a encender la pantalla
    refresh = 0;
    applyScreenTarget(want);
    if (want == TARGET_TV) toast(T("Mostrando solo en la TV (GamePad apagado). Con + y - vuelve a encenderse"));
    else if (want == TARGET_GAMEPAD) toast(T("Mostrando solo en el GamePad (TV apagada). Con + y - vuelve a encenderse"));
}

int main(int, char **) {
    ensureDirs();
    bootLog("1 main: inicio");
    startConfigWriter();                       // el hilo que escribe los ajustes se crea ya, no al primer "Guardar"
    loadGlobalConfig(gGlobal);
    applyTheme(gGlobal.theme);
    setLanguage(gGlobal.lang);

    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    bootLog("2 ajustes cargados");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) != 0) { bootLog("SDL_Init fallo"); return 1; }
    bootLog("3 SDL_Init ok");
    initAudio();
    TTF_Init();
    IMG_Init(IMG_INIT_PNG);
    gWin = SDL_CreateWindow("J2U Emulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SW, SH, SDL_WINDOW_SHOWN);
    gRen = SDL_CreateRenderer(gWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!gWin || !gRen) { bootLog("ventana/renderer fallo"); return 2; }
    bootLog("4 ventana y renderer ok");
    SDL_RenderSetLogicalSize(gRen, SW, SH);
    SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);

    loadFont();
#ifdef __WIIU__
    setCldcData(reinterpret_cast<const uint8_t *>(cldc_bin), (size_t)cldc_bin_size);
#else
    static std::vector<uint8_t> hostCldc;          // compilación de prueba en PC: data/cldc.bin junto al ejecutable
    if (FILE *cf = fopen("data/cldc.bin", "rb")) {
        uint8_t tmp[8192]; size_t n;
        while ((n = fread(tmp, 1, sizeof tmp, cf)) > 0) hostCldc.insert(hostCldc.end(), tmp, tmp + n);
        fclose(cf);
        setCldcData(hostCldc.data(), hostCldc.size());
    }
#endif
    setExtraImageDecoder(sdlDecode);
    bootLog("5 fuente y CLDC listos");
    openPads();
    bootLog("6 mandos abiertos");
    showBusy(T("Buscando juegos..."), true);      // antes: pantalla negra hasta terminar de leer la SD (con muchos juegos, en el primer arranque, parecía colgado)
    reloadLibrary();
    bootLog("7 biblioteca cargada");
    warmAllMenus();
    gStartingUp = false;
    bootLog("8 menus preparados; entrando al bucle");

    uint32_t lastStep = SDL_GetTicks();
    // El registro de fotogramas lentos (ui_perf.log + aviso en pantalla) solo se activa si existe SD:/wiiu/apps/J2MEWiiU/debug.txt.
    // Escribir y vaciar un archivo en la SD desde el hilo de dibujo era, por sí mismo, una causa de congelamientos.
    FILE *perf = nullptr;
    if (FILE *df = fopen((cfgBaseDir() + "/debug.txt").c_str(), "rb")) {
        fclose(df); gDebugOverlay = true;
        perf = fopen((cfgBaseDir() + "/cache/ui_perf.log").c_str(), "w");
    }
    gPerfLog = perf;
    while (gRunning) {
        const uint32_t fT0 = SDL_GetTicks(); gTtfMs = gTexMs = 0; gNewText = 0;
        ++gFrameNo; gIconBudget = 8;
        SDL_Event e;
        while (SDL_PollEvent(&e)) handleEvent(e);
        const uint32_t fT1 = SDL_GetTicks();
        updateScreenTarget();
        repeatHeld();
        pumpSilentAudio();
        if (!gToastPending.empty()) { toast(gToastPending); gToastPending.clear(); }

        // Mapeo táctil virtual: cursor y joysticks se actualizan cada fotograma de la interfaz
        {
            static uint32_t lastTm = SDL_GetTicks();
            uint32_t tn = SDL_GetTicks();
            if (gScreen == S_PLAYING && gRt) { tmSync(); gTm.tick((tn - lastTm) / 1000.f); }
            lastTm = tn;
        }

        // Paso del juego a la frecuencia pedida
        if (gScreen == S_PLAYING && gRt) {
            uint32_t now = SDL_GetTicks();
            uint32_t interval = gCfg.fpsLimit > 0 ? 1000 / gCfg.fpsLimit : 0;
            if (now - lastStep + (interval > 4 ? 2 : 0) >= interval) {   // tolerancia: con vsync de 16,67 ms un paso de 15 ms no debe perder un fotograma
                lastStep = now;
                gRt->setFpsCap(gCfg.fpsLimit);
                gRt->update();
                ++gFpsCount;
                if (gRt->finished()) {                 // notifyDestroyed(), todos los hilos acabaron o hubo un error
                    std::string why = gRt->status();
                    stopGame();
                    toast(T("El juego termino: ") + T(why));
                    continue;
                }
            }
            if (now - gFpsT0 >= 1000) { gFpsShown = gFpsCount; gFpsCount = 0; gFpsT0 = now; uint64_t s = gRt->frameSerial(); gGameFps = (int)(s - gSerLast); gSerLast = s; }
        }

        SDL_SetRenderDrawColor(gRen, 0, 0, 0, 255);
        SDL_RenderClear(gRen);
        const Screen base = gScreen;
        if (base == S_PLAYING || base == S_INGAME) { if (gRt) drawGame(); if (base == S_PLAYING && gRt && gRt->loading()) drawLoading(); if (base == S_INGAME) drawMenu(gMenu, kInGamePanelAlpha); }
        else if (base == S_TOUCHEDIT) drawTouchEditor();
        else if ((base == S_SETTINGS || base == S_KEYMAP || base == S_TOUCHMAP) && gSettingsFromInGame && gRt) { drawGame(); drawMenu(gMenu, kInGamePanelAlpha); }
        else {
            drawLibrary();
            if (base != S_LIBRARY) drawMenu(gMenu);
            if (base == S_ABOUT) drawLogo((SW - 124) / 2, 100, 124);   // logo grande sobre el panel de "Acerca de"
        }
        if (SDL_GetTicks() < gToastUntil) {
            int w = textSize(gToast, 24).x + 56;
            fillRound((SW - w) / 2, SH - 120, w, 52, 14, SDL_Color{C_TOP.r, C_TOP.g, C_TOP.b, 240});
            drawText(gToast, 24, C_ONTOP, SW / 2, SH - 109, 1);
        }
        if (gDebugOverlay && SDL_GetTicks() < gDiagUntil) {
            std::string dt = fitText(gDiag, 18, 1230);
            int w = textSize(dt, 18).x + 24;
            SDL_SetRenderDrawBlendMode(gRen, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(gRen, 0, 0, 0, 200);
            SDL_Rect bx = {8, 8, w, 32};
            SDL_RenderFillRect(gRen, &bx);
            drawText(dt, 18, SDL_Color{255, 230, 80, 255}, 20, 14);
        }
        const uint32_t fT2 = SDL_GetTicks();
        SDL_RenderPresent(gRen);
        const uint32_t fT3 = SDL_GetTicks();
        { static int fr = 0; if (fr < 3) { char b[48]; snprintf(b, sizeof b, "9 fotograma %d presentado", ++fr); bootLog(b); if (fr == 3) bootLogEnable(false); } }   // boot.log solo cubre el arranque
        if (fT3 - fT0 > 150) {
            char b[200];
            snprintf(b, sizeof b, "FOTOGRAMA lento %ums: eventos=%u dibujo=%u present=%u | textos nuevos=%d (ttf %.0f tex %.0f ms)",
                     fT3 - fT0, fT1 - fT0, fT2 - fT1, fT3 - fT2, gNewText, gTtfMs, gTexMs);
            diagNote(b);
        }
        if (perf && fT3 - fT0 > 100) {      // fotograma lento: se anota dónde se fue el tiempo
            fprintf(perf, "t=%u pantalla=%d total=%ums | eventos+logica=%ums dibujo=%ums present=%ums | textos nuevos=%d (rasterizar %.0fms, textura %.0fms)\n",
                    fT3, (int)gScreen, fT3 - fT0, fT1 - fT0, fT2 - fT1, fT3 - fT2, gNewText, gTtfMs, gTexMs);
            fflush(perf);
        }
    }
    if (perf) fclose(perf);
    ftpStop();
    if (gRt) stopGame();                            // guarda los ajustes del juego en marcha ANTES de vaciar la cola de escritura
    flushConfigWrites();
    applyScreenTarget(TARGET_BOTH);                 // nunca dejar una pantalla apagada al salir
    applyAudioRoute(TARGET_BOTH);
    for (auto &kv : gIcons) if (kv.second) SDL_DestroyTexture(kv.second);
    if (gLogoTex) SDL_DestroyTexture(gLogoTex);
    for (auto &kv : gTextCache) SDL_DestroyTexture(kv.second.tex);
    for (auto &kv : gFonts) if (kv.second) TTF_CloseFont(kv.second);
    for (auto *c : gPads) SDL_GameControllerClose(c);
    audioSetLockHooks(nullptr, nullptr);
    if (gAudioDev) SDL_CloseAudioDevice(gAudioDev);
    IMG_Quit(); TTF_Quit();
    SDL_DestroyRenderer(gRen); SDL_DestroyWindow(gWin); SDL_Quit();
    return 0;
}
