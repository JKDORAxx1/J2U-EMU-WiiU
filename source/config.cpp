#include <cctype>
#include <cstdio>
#include "config.h"
#include "runtime.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sys/stat.h>
#include <utility>
#include <vector>
#include "sync.h"

#ifndef J2ME_BASE
#ifdef __WIIU__
#define J2ME_BASE "fs:/vol/external01/wiiu/apps/J2MEWiiU"
#else
#define J2ME_BASE "./J2MEWiiU_data"
#endif
#endif

// Presets en formato vertical (ancho <= alto). La orientación (vertical/horizontal) se elige aparte y
// simplemente intercambia ancho y alto: 480x800 vertical = 800x480 horizontal.
const ResPreset RES_PRESETS[] = {
    {128, 128}, {128, 160}, {132, 176}, {176, 204}, {176, 208}, {176, 220},
    {208, 208}, {240, 240}, {240, 320}, {240, 360}, {240, 400}, {320, 320}, {320, 480}, {352, 416},
    {360, 360}, {360, 640}, {400, 800}, {480, 640}, {480, 800}, {480, 854}, {540, 960}, {600, 800},
    {600, 1024}, {640, 960}, {720, 1280}, {768, 1024}, {800, 1280}, {1080, 1920}};
const int RES_PRESET_COUNT = sizeof(RES_PRESETS) / sizeof(RES_PRESETS[0]);

KeyMap::KeyMap() { reset(); }

void KeyMap::reset() {
    for (int k = 0; k < PAD_KINDS; ++k) {
        int *m = key[k];
        for (int i = 0; i < PI_COUNT; ++i) m[i] = 0;
        m[PI_UP] = m[PI_LS_UP] = KEY_UP;
        m[PI_DOWN] = m[PI_LS_DOWN] = KEY_DOWN;
        m[PI_LEFT] = m[PI_LS_LEFT] = KEY_LEFT;
        m[PI_RIGHT] = m[PI_LS_RIGHT] = KEY_RIGHT;
        m[PI_A] = KEY_FIRE;
        m[PI_X] = KEY_SOFT_LEFT;
        m[PI_Y] = KEY_SOFT_RIGHT;
        m[PI_B] = KEY_NUM0;
        m[PI_L] = KEY_NUM1;
        m[PI_R] = KEY_NUM3;
        m[PI_ZL] = KEY_STAR;
        m[PI_ZR] = KEY_POUND;
    }
}

std::string cfgBaseDir() { return J2ME_BASE; }

// Diagnóstico de arranque: cada línea se escribe y se cierra al momento, así si el programa se cuelga o se cierra queda anotado hasta dónde llegó.
static bool gBootLogOn = true;
void bootLogEnable(bool on) { gBootLogOn = on; }
void bootLog(const char *msg) {
    static int lines = 0;
    if (!gBootLogOn || lines >= 300) return;
    FILE *f = fopen((std::string(J2ME_BASE) + "/cache/boot.log").c_str(), lines++ == 0 ? "w" : "a");
    if (!f) return;
    fprintf(f, "%s\n", msg);
    fclose(f);
}

void ensureDirs() {
    const char *subs[] = {"", "/games", "/config", "/saves", "/cache"};
    for (auto s : subs) {
        std::string p = std::string(J2ME_BASE) + s;
        mkdir(p.c_str(), 0777);
    }
}

typedef std::map<std::string, std::string> KV;

static void waitWrites();
static std::map<std::string, std::string> gLastWritten;     // último contenido escrito (o pendiente de escribir) por ruta

static KV parseKV(const std::string &text) {
    KV m;
    size_t i = 0;
    while (i < text.size()) {
        size_t e = text.find('\n', i);
        if (e == std::string::npos) e = text.size();
        std::string line = text.substr(i, e - i);
        i = e + 1;
        while (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        m[line.substr(0, eq)] = line.substr(eq + 1);
    }
    return m;
}
static KV readKV(const std::string &path) {
    // Si ya se escribió (o está en cola para escribirse) se usa ese contenido: leer NO espera a la SD.
    // Antes se esperaba aquí a que el hilo de escritura terminara y el menú/arranque del juego se quedaba congelado.
    auto lw = gLastWritten.find(path);
    if (lw != gLastWritten.end()) return parseKV(lw->second);
    std::string text;
    if (FILE *f = fopen(path.c_str(), "rb")) {
        char buf[2048]; size_t n;
        while ((n = fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
        fclose(f);
    }
    // Se recuerda lo leído (también si el archivo no existe: ""). Así writeIfChanged() no tiene que leer la SD al guardar:
    // esa lectura se quedaba esperando a que acabara una escritura grande en curso (p. ej. la caché de la biblioteca del primer arranque)
    // y la interfaz parecía congelada.
    gLastWritten[path] = text;
    return parseKV(text);
}
static int gi(KV &m, const char *k, int d) { return m.count(k) ? atoi(m[k].c_str()) : d; }

// "keymapN=a,b,c,..." (una línea por mando). Los valores desconocidos se ignoran.
static void loadKeyMap(KV &m, KeyMap &km) {
    for (int k = 0; k < PAD_KINDS; ++k) {
        std::string name = "keymap" + std::to_string(k);
        if (!m.count(name)) continue;
        const char *p = m[name].c_str();
        for (int i = 0; i < PI_COUNT && *p; ++i) {
            char *end;
            long v = strtol(p, &end, 10);
            if (end == p) break;
            bool valid = v == 0 || (v >= -7 && v <= -1) || v == 35 || v == 42 || (v >= 48 && v <= 57);
            if (valid) km.key[k][i] = (int)v;
            p = *end == ',' ? end + 1 : end;
        }
    }
}
[[maybe_unused]] static void saveKeyMap(FILE *f, const KeyMap &km) {
    for (int k = 0; k < PAD_KINDS; ++k) {
        fprintf(f, "keymap%d=", k);
        for (int i = 0; i < PI_COUNT; ++i) fprintf(f, "%s%d", i ? "," : "", km.key[k][i]);
        fprintf(f, "\n");
    }
}


// Escribir en la SD es lento en Wii U (fopen "w" trunca y fclose vuelca a la tarjeta: puede tardar cientos de ms).
// Se construye el contenido en memoria y solo se escribe si difiere de lo último escrito/leído para esa ruta.
// Escritura en segundo plano: escribir en la SD de la Wii U puede tardar segundos y antes bloqueaba la interfaz (el menú "se congelaba").
static Mtx gWq;
static std::vector<std::pair<std::string, std::string>> gWpending;
static Thr gWthread;
static bool gWstop = false, gWstarted = false, gWbusy = false;
static int writerMain(void *) {
    for (;;) {
        std::vector<std::pair<std::string, std::string>> work;
        gWq.lock();
        work.swap(gWpending);
        bool stop = gWstop;
        gWbusy = !work.empty();
        gWq.unlock();
        if (work.empty()) { if (stop) return 0; sleepMs(15); continue; }
        for (auto &w : work) {
            if (FILE *f = fopen(w.first.c_str(), "wb")) { fwrite(w.second.data(), 1, w.second.size(), f); fclose(f); }
        }
        gWq.lock(); gWbusy = false; gWq.unlock();
    }
}
static bool gWthreadOk = false;
static bool startWriter() {                       // solo desde el hilo principal
    if (gWstarted) return gWthreadOk;
    gWstarted = true;
    gWthreadOk = gWthread.start(writerMain, nullptr, 256u * 1024u, "J2U-Writer");     // 256 KB de pila: basta para fopen/fwrite
    return gWthreadOk;
}
// El hilo de escritura se crea al arrancar (main), no al primer "Guardar": crear un hilo justo al pulsar Guardar (con el menú abierto
// o con un juego en marcha y la memoria ya muy usada) era un punto de bloqueo innecesario.
void startConfigWriter() { startWriter(); }
static void writeNow(const std::string &path, const std::string &content) {
    if (FILE *f = fopen(path.c_str(), "wb")) { fwrite(content.data(), 1, content.size(), f); fclose(f); }
}
static void enqueueWrite(const std::string &path, const std::string &content) {
    gWq.lock(); const bool stopped = gWstop; gWq.unlock();
    if (stopped || !startWriter()) { writeNow(path, content); return; }   // hilo ya detenido (salida) o sin hilo: escribir aquí mismo
    gWq.lock();
    bool found = false;
    for (auto &w : gWpending) if (w.first == path) { w.second = content; found = true; break; }
    if (!found) gWpending.emplace_back(path, content);
    gWq.unlock();
}
static void waitWrites() {            // solo al BORRAR un .cfg: que no haya escrituras pendientes o en curso
    for (int i = 0; i < 600; ++i) {                  // 3 s como máximo (antes 10 s con la interfaz parada)
        gWq.lock(); bool idle = gWpending.empty() && !gWbusy; gWq.unlock();
        if (idle) return;
        sleepMs(5);
    }
}
void waitConfigWrites() { waitWrites(); }
void flushConfigWrites() {            // al salir: espera a que se termine de escribir todo lo pendiente
    if (!gWstarted) return;
    gWq.lock(); gWstop = true; gWq.unlock();
    gWthread.join();
}
void writeFileAsync(const std::string &path, const std::string &content) { enqueueWrite(path, content); }
// Escritura inmediata (hilo principal). Para archivos grandes que se escriben mientras se muestra un aviso de espera:
// en segundo plano competían con las lecturas de la interfaz por la SD y la congelaban.
void writeFileSync(const std::string &path, const std::string &content) { writeNow(path, content); }
static bool writeIfChanged(const std::string &path, const std::string &content) {
    auto it = gLastWritten.find(path);
    if (it == gLastWritten.end()) {                      // nunca se leyó ni se escribió: se escribe (sin leer la SD desde la interfaz)
        gLastWritten.emplace(path, content);
        enqueueWrite(path, content);
        return true;
    }
    if (it->second == content) return true;              // sin cambios: no se toca la SD
    it->second = content;
    enqueueWrite(path, content);                         // la escritura real (lenta en la SD de la Wii U) se hace en otro hilo
    return true;
}
static std::string keyMapText(const KeyMap &km) {
    std::string s;
    for (int k = 0; k < PAD_KINDS; ++k) {
        s += "keymap" + std::to_string(k) + "=";
        for (int i = 0; i < PI_COUNT; ++i) s += (i ? "," : "") + std::to_string(km.key[k][i]);
        s += "\n";
    }
    return s;
}

// Mapeo táctil virtual: "tmOn/tmShow/tmAlpha/cursor*" y una línea "tmN=tipo,entrada,x,y,r" por control (x, y, r en milésimas).
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void loadTouchMap(KV &m, GameConfig &c) {
    c.tmOn = gi(m, "tmOn", c.tmOn) != 0;
    c.tmShow = gi(m, "tmShow", c.tmShow) != 0;
    c.tmAlpha = clampi(gi(m, "tmAlpha", c.tmAlpha), 20, 100);
    c.cursorStick = clampi(gi(m, "cursorStick", c.cursorStick), 0, CURSOR_COUNT - 1);
    int click = gi(m, "cursorClick", c.cursorClick);
    if (isTouchButtonInput(click)) c.cursorClick = click;
    c.cursorSpeed = clampi(gi(m, "cursorSpeed", c.cursorSpeed), 1, 10);
    c.tmControls.clear();
    for (int i = 0; i < kMaxVirtualControls; ++i) {
        std::string key = "tm" + std::to_string(i);
        if (!m.count(key)) continue;
        int t, in, x, y, r;
        if (sscanf(m[key].c_str(), "%d,%d,%d,%d,%d", &t, &in, &x, &y, &r) != 5) continue;
        if (t == VC_BUTTON ? !isTouchButtonInput(in) : (t != VC_STICK || in < 0 || in >= VS_COUNT)) continue;
        VirtualControl v;
        v.type = t; v.input = in;
        v.x = clampi(x, 0, 1000) / 1000.f; v.y = clampi(y, 0, 1000) / 1000.f; v.r = clampi(r, 20, 400) / 1000.f;
        c.tmControls.push_back(v);
    }
}
static std::string touchMapText(const GameConfig &c) {
    std::string s = "tmOn=" + std::to_string(c.tmOn) + "\ntmShow=" + std::to_string(c.tmShow) + "\ntmAlpha=" + std::to_string(c.tmAlpha) +
                    "\ncursorStick=" + std::to_string(c.cursorStick) + "\ncursorClick=" + std::to_string(c.cursorClick) +
                    "\ncursorSpeed=" + std::to_string(c.cursorSpeed) + "\n";
    int n = 0;
    for (const VirtualControl &v : c.tmControls) {
        if (n >= kMaxVirtualControls) break;
        char b[96];
        snprintf(b, sizeof b, "tm%d=%d,%d,%d,%d,%d\n", n++, v.type, v.input, (int)(v.x * 1000 + 0.5f), (int)(v.y * 1000 + 0.5f), (int)(v.r * 1000 + 0.5f));
        s += b;
    }
    return s;
}

static std::string gamePath(const std::string &id) { return std::string(J2ME_BASE) + "/config/" + id + ".cfg"; }

// Si el juego aún no tiene ajustes, deduce la resolución de un "480x800" / "240x320" en el nombre del JAR.
static bool resolutionFromName(const std::string &id, GameConfig &c) {
    for (size_t i = 0; i < id.size(); ++i) {
        if (!isdigit((unsigned char)id[i]) || (i > 0 && isdigit((unsigned char)id[i - 1]))) continue;
        int w = 0, h = 0, n = 0;
        if (sscanf(id.c_str() + i, "%d%*1[xX]%d%n", &w, &h, &n) >= 2 && w >= 96 && w <= 1920 && h >= 96 && h <= 1920) {
            size_t e = i + n;
            if (e < id.size() && isdigit((unsigned char)id[e])) continue;
            c.screenWidth = w; c.screenHeight = h; c.landscape = w > h;
            return true;
        }
    }
    return false;
}

// Juegos que no funcionan con la resolución vertical de siempre (primer arranque, sin ajustes guardados):
// Need for Speed Undercover "Velocity" (versión N97) solo se dibuja en horizontal y muestra "Please rotate the screen" en vertical.
struct KnownRes { const char *midletClass; int w, h; };
static const KnownRes kKnownRes[] = {
    {"com.ea.nfsmw2.MonkeyApp", 640, 360},
};
// Pistas en el nombre del archivo para móviles de pantalla horizontal (p. ej. "..._n97_...").
static bool deviceHintFromName(const std::string &id, GameConfig &c) {
    std::string low; for (char ch : id) low += (char)tolower((unsigned char)ch);
    size_t p = low.find("n97");
    if (p == std::string::npos) return false;
    bool before = p == 0 || !isalnum((unsigned char)low[p - 1]), after = p + 3 >= low.size() || !isalnum((unsigned char)low[p + 3]);
    if (!before || !after) return false;                   // "n97" suelto, no dentro de otra palabra ("gran97x")
    c.screenWidth = 640; c.screenHeight = 360; c.landscape = true;
    return true;
}

bool loadGameConfig(const std::string &id, GameConfig &c, const std::string &midletClass) {
    KV m = readKV(gamePath(id));
    if (m.empty()) {
        // 1.º un "480x800" en el nombre, 2.º la tabla de juegos conocidos, 3.º pistas del nombre del archivo
        if (!resolutionFromName(id, c)) {
            bool found = false;
            for (const KnownRes &k : kKnownRes) if (!midletClass.empty() && midletClass == k.midletClass) { c.screenWidth = k.w; c.screenHeight = k.h; c.landscape = k.w > k.h; found = true; break; }
            if (!found) deviceHintFromName(id, c);
        }
        return false;
    }
    c.screenWidth = gi(m, "screenWidth", c.screenWidth);
    c.screenHeight = gi(m, "screenHeight", c.screenHeight);
    c.landscape = gi(m, "landscape", c.screenWidth > c.screenHeight);
    c.scaleMode = gi(m, "scaleMode", c.scaleMode) % SCALE_COUNT;
    c.keepAspect = gi(m, "keepAspect", c.keepAspect);
    c.filter = gi(m, "filter", c.filter);
    c.target = gi(m, "target", c.target) % TARGET_COUNT;
    c.tvZoom = gi(m, "tvZoom", c.tvZoom);
    c.padZoom = gi(m, "padZoom", c.padZoom);
    c.showFps = gi(m, "showFps", c.showFps);
    c.fpsLimit = gi(m, "fpsLimit2", c.fpsLimit);       // clave nueva: el antiguo "fpsLimit" (60 por defecto) no distinguía Auto
    c.rotation = ((gi(m, "rotation", c.rotation) % 4) + 4) % 4;
    c.fontSmall = gi(m, "fontSmall", c.fontSmall);
    c.fontMedium = gi(m, "fontMedium", c.fontMedium);
    c.fontLarge = gi(m, "fontLarge", c.fontLarge);
    c.fontAA = gi(m, "fontAA", c.fontAA);
    c.touchInput = gi(m, "touchInput", c.touchInput);
    c.backgroundColor = gi(m, "backgroundColor", c.backgroundColor);
    c.volume = gi(m, "volume", c.volume);
    c.notifyPause = gi(m, "notifyPause", c.notifyPause);
    c.midletIndex = gi(m, "midlet", c.midletIndex);
    if (c.midletIndex < 0 || c.midletIndex > 31) c.midletIndex = 0;
    if (c.volume < 0 || c.volume > 100) c.volume = 100;
    loadKeyMap(m, c.keymap);
    loadTouchMap(m, c);
    if (c.screenWidth < 16 || c.screenWidth > 2048) c.screenWidth = 240;
    if (c.screenHeight < 16 || c.screenHeight > 2048) c.screenHeight = 320;
    if (c.screenWidth != c.screenHeight) c.landscape = c.screenWidth > c.screenHeight;
    return true;
}

bool saveGameConfig(const std::string &id, const GameConfig &c) {
    char buf[768];
    snprintf(buf, sizeof buf, "screenWidth=%d\nscreenHeight=%d\nscaleMode=%d\nkeepAspect=%d\nfilter=%d\ntarget=%d\n"
               "tvZoom=%d\npadZoom=%d\nshowFps=%d\nfpsLimit2=%d\nfontSmall=%d\nfontMedium=%d\nfontLarge=%d\n"
               "fontAA=%d\ntouchInput=%d\nbackgroundColor=%d\nvolume=%d\nlandscape=%d\nrotation=%d\nnotifyPause=%d\nmidlet=%d\n",
            c.screenWidth, c.screenHeight, c.scaleMode, c.keepAspect, c.filter, c.target, c.tvZoom, c.padZoom,
            c.showFps, c.fpsLimit, c.fontSmall, c.fontMedium, c.fontLarge, c.fontAA, c.touchInput, c.backgroundColor,
            c.volume, c.landscape, c.rotation, c.notifyPause, c.midletIndex);
    return writeIfChanged(gamePath(id), std::string(buf) + keyMapText(c.keymap) + touchMapText(c));
}

bool deleteGameConfig(const std::string &id) {
    const std::string path = gamePath(id);
    waitWrites();                                        // que no quede una escritura pendiente que "resucite" el archivo
    gLastWritten.erase(path);                            // si el juego se vuelve a instalar, sus ajustes se escribirán de nuevo
    bool existed = false;
    if (FILE *f = fopen(path.c_str(), "rb")) { fclose(f); existed = true; }
    return !existed || remove(path.c_str()) == 0;
}

bool loadGlobalConfig(GlobalConfig &c) {
    KV m = readKV(std::string(J2ME_BASE) + "/config/global.cfg");
    if (m.empty()) return false;
    c.showHints = gi(m, "showHints", c.showHints);
    c.navSound = gi(m, "navSound", c.navSound) != 0;
    c.audioFollow = gi(m, "audioFollow", c.audioFollow) != 0;
    c.theme = gi(m, "theme", c.theme);
    // Se quitó el tema "Nintendo Switch" (antes índice 1): los ajustes antiguos (sin "themeV") se renumeran.
    if (!m.count("themeV")) { if (c.theme == 1) c.theme = 0; else if (c.theme > 1) c.theme -= 1; }
    if (c.theme < 0 || c.theme > 2) c.theme = 0;
    c.lang = gi(m, "lang", c.lang);
    if (c.lang < 0 || c.lang > 1) c.lang = 0;
    c.ftpPort = gi(m, "ftpPort", c.ftpPort);
    if (c.ftpPort < 0 || c.ftpPort > 65535) c.ftpPort = 0;
    loadKeyMap(m, c.keymap);
    return true;
}

bool saveGlobalConfig(const GlobalConfig &c) {
    char buf[240];
    snprintf(buf, sizeof buf, "showHints=%d\ntheme=%d\nthemeV=2\nnavSound=%d\naudioFollow=%d\nlang=%d\nftpPort=%d\n", c.showHints, c.theme, c.navSound ? 1 : 0, c.audioFollow ? 1 : 0, c.lang, c.ftpPort);
    return writeIfChanged(std::string(J2ME_BASE) + "/config/global.cfg", std::string(buf) + keyMapText(c.keymap));
}
