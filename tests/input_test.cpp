// Prueba lógica del mapeo de botones: incluye main.cpp con SDL "falso" (stub) y simula eventos de mando.
#define main app_main
#include "../source/main.cpp"
#undef main
#include <cstdio>
#include <cstdlib>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

// ---- SDL falso (solo lo que toca la lógica de entrada) ----
int SDL_Init(Uint32) { return 0; } int SDL_InitSubSystem(Uint32) { return 0; } void SDL_Quit() {} bool SDL_SetHint(const char *, const char *) { return true; }
static Uint32 gFakeTicks = 1000; Uint32 SDL_GetTicks() { return gFakeTicks; } int SDL_PollEvent(SDL_Event *) { return 0; } void SDL_PumpEvents() {}
int SDL_NumJoysticks() { return 0; } int SDL_IsGameController(int) { return 1; }
static const char *gNameFor[4] = {"Wii U GamePad", "Wii U Pro Controller", "Mando raro", "Wiimote"};
struct SDL_GameController { int idx; };
SDL_GameController *SDL_GameControllerOpen(int i) { static SDL_GameController c[4]; c[i].idx = i; return &c[i]; }
void SDL_GameControllerClose(SDL_GameController *) {}
const char *SDL_GameControllerName(SDL_GameController *c) { return gNameFor[c->idx]; }
SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *c) { return (SDL_Joystick *)c; }
SDL_JoystickID SDL_JoystickInstanceID(SDL_Joystick *j) { return 100 + ((SDL_GameController *)j)->idx; }
SDL_GameController *SDL_GameControllerFromInstanceID(SDL_JoystickID id) { return SDL_GameControllerOpen(id - 100); }
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *, int, const SDL_AudioSpec *, SDL_AudioSpec *, int) { return 0; }
void SDL_PauseAudioDevice(SDL_AudioDeviceID, int) {} void SDL_CloseAudioDevice(SDL_AudioDeviceID) {} void SDL_LockAudioDevice(SDL_AudioDeviceID) {} void SDL_UnlockAudioDevice(SDL_AudioDeviceID) {}
// el resto de funciones de SDL/TTF/IMG que main.cpp referencia pero este test no ejecuta
SDL_Window *SDL_CreateWindow(const char *, int, int, int, int, Uint32) { return nullptr; } void SDL_DestroyWindow(SDL_Window *) {}
SDL_Renderer *SDL_CreateRenderer(SDL_Window *, int, Uint32) { return nullptr; } void SDL_DestroyRenderer(SDL_Renderer *) {}
int SDL_RenderSetLogicalSize(SDL_Renderer *, int, int) { return 0; } int SDL_SetRenderDrawBlendMode(SDL_Renderer *, int) { return 0; }
int SDL_SetRenderDrawColor(SDL_Renderer *, Uint8, Uint8, Uint8, Uint8) { return 0; } int SDL_RenderClear(SDL_Renderer *) { return 0; } void SDL_RenderPresent(SDL_Renderer *) {}
int SDL_RenderFillRect(SDL_Renderer *, const SDL_Rect *) { return 0; } int SDL_RenderCopy(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *) { return 0; }
int SDL_RenderSetClipRect(SDL_Renderer *, const SDL_Rect *) { return 0; }
int SDL_RenderCopyEx(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *, double, const SDL_Point *, SDL_RendererFlip) { return 0; }
SDL_Texture *SDL_CreateTexture(SDL_Renderer *, Uint32, int, int, int) { return nullptr; } SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *, SDL_Surface *) { return nullptr; }
void SDL_DestroyTexture(SDL_Texture *) {} int SDL_QueryTexture(SDL_Texture *, Uint32 *, int *, int *, int *) { return 0; } int SDL_UpdateTexture(SDL_Texture *, const SDL_Rect *, const void *, int) { return 0; }
void SDL_FreeSurface(SDL_Surface *) {} SDL_Surface *SDL_ConvertSurfaceFormat(SDL_Surface *, Uint32, Uint32) { return nullptr; } SDL_RWops *SDL_RWFromConstMem(const void *, int) { return nullptr; }
int IMG_Init(int) { return 0; } void IMG_Quit() {} SDL_Surface *IMG_Load_RW(SDL_RWops *, int) { return nullptr; }
int SDL_SetTextureColorMod(SDL_Texture *, Uint8, Uint8, Uint8) { return 0; } int SDL_SetTextureAlphaMod(SDL_Texture *, Uint8) { return 0; } int SDL_SetTextureBlendMode(SDL_Texture *, int) { return 0; }
Uint64 SDL_GetPerformanceCounter() { return 0; } Uint64 SDL_GetPerformanceFrequency() { return 1; }
void TTF_SetFontHinting(TTF_Font *, int) {} void TTF_SetFontKerning(TTF_Font *, int) {}
int TTF_Init() { return 0; } void TTF_Quit() {} TTF_Font *TTF_OpenFont(const char *, int) { return nullptr; } TTF_Font *TTF_OpenFontRW(SDL_RWops *, int, int) { return nullptr; } void TTF_CloseFont(TTF_Font *) {}
SDL_Surface *TTF_RenderUTF8_Blended(TTF_Font *, const char *, SDL_Color) { return nullptr; } int TTF_SizeUTF8(TTF_Font *, const char *, int *, int *) { return 0; }

// ---- Runtime falso que registra las teclas ----
struct FakeRt : Runtime {
    std::vector<std::pair<int, bool>> keys; bool paused_ = false, notify_ = false;
    bool start(const GameInfo &, const GameConfig &) override { return true; }
    void stop() override {} void pause(bool p) override { paused_ = p; } void setNotifyPause(bool b) override { notify_ = b; }
    void update() override {} bool finished() const override { return false; }
    void keyEvent(int k, bool d) override { keys.push_back({k, d}); }
    std::vector<std::string> ptr; bool ptrDown_ = false;   // "D x,y" = pulsar, "M x,y" = arrastrar, "U x,y" = soltar (igual que el runtime real)
    void pointerEvent(int x, int y, bool d) override {
        char b[32]; snprintf(b, sizeof b, "%c %d,%d", d ? (ptrDown_ ? 'M' : 'D') : 'U', x, y); ptr.push_back(b); ptrDown_ = d;
    }
    int width() const override { return 240; } int height() const override { return 320; }
    void resize(int, int) override {} std::string status() const override { return ""; }
    const uint32_t *pixels() const override { return nullptr; } bool isReal() const override { return true; }
};
Runtime *createRuntime() { return new FakeRt; }

static int fails = 0;
#define CHECK(c, msg) do { bool ok_ = (c); printf("%s %s\n", ok_ ? "OK  " : "MAL ", msg); if (!ok_) ++fails; } while (0)
static FakeRt *rt() { return (FakeRt *)gRt.get(); }
static void btn(int id, int sdlBtn, bool down) { SDL_Event e; memset(&e, 0, sizeof e); e.type = down ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP; e.cbutton.which = id; e.cbutton.button = sdlBtn; handleEvent(e); }
static void axis(int id, int ax, int v) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_CONTROLLERAXISMOTION; e.caxis.which = id; e.caxis.axis = ax; e.caxis.value = v; handleEvent(e); }
static void added(int idx) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_CONTROLLERDEVICEADDED; e.cdevice.which = idx; handleEvent(e); }
static std::string keys() { std::string s; for (auto &k : rt()->keys) s += (k.second ? "+" : "-") + std::to_string(k.first) + " "; return s; }
static void clear() { rt()->keys.clear(); }
// En PC (sin __WIIU__): A=SDL_A, B=SDL_B, X=SDL_X, Y=SDL_Y

int main() {
    gCfg = GameConfig(); gGlobal = GlobalConfig();
    added(0); added(1); added(2);
    CHECK(gPadKind[100] == PAD_GAMEPAD, "'Wii U GamePad' se detecta como GamePad");
    CHECK(gPadKind[101] == PAD_PRO, "'Wii U Pro Controller' se detecta como Mando Pro");
    CHECK(gPadKind[102] == PAD_PRO, "mando desconocido -> perfil Mando Pro (PC)");
    added(0); CHECK(gPads.size() == 3, "reabrir el mismo mando no lo duplica");
    gRt.reset(new FakeRt); gScreen = S_PLAYING;

    // 1) valores por defecto = comportamiento anterior
    btn(100, SDL_CONTROLLER_BUTTON_A, true);  btn(100, SDL_CONTROLLER_BUTTON_A, false);
    btn(100, SDL_CONTROLLER_BUTTON_DPAD_UP, true); btn(100, SDL_CONTROLLER_BUTTON_DPAD_UP, false);
    btn(100, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, true); btn(100, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, false);
    axis(100, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 30000); axis(100, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0);
    CHECK(keys() == "+-5 --5 +-1 --1 +49 -49 +35 -35 ", ("defecto: A=OK, cruceta arriba, L=1, ZR=#  -> " + keys()).c_str());

    // 2) stick izquierdo = flechas; stick y cruceta a la vez no sueltan antes de tiempo
    clear();
    axis(100, SDL_CONTROLLER_AXIS_LEFTX, 30000);
    btn(100, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true);
    axis(100, SDL_CONTROLLER_AXIS_LEFTX, 0);
    CHECK(keys() == "+-4 ", ("stick+cruceta derecha: una sola pulsación y NO se suelta al soltar el stick -> " + keys()).c_str());
    btn(100, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, false);
    CHECK(keys() == "+-4 --4 ", "se suelta al soltar el último");

    // 3) remapeo por mando: GamePad A -> '5', Pro A -> sigue OK
    clear();
    gCfg.keymap.key[PAD_GAMEPAD][PI_A] = KEY_NUM5;
    btn(100, SDL_CONTROLLER_BUTTON_A, true); btn(100, SDL_CONTROLLER_BUTTON_A, false);
    btn(101, SDL_CONTROLLER_BUTTON_A, true); btn(101, SDL_CONTROLLER_BUTTON_A, false);
    CHECK(keys() == "+53 -53 +-5 --5 ", ("mapeos independientes GamePad/Pro -> " + keys()).c_str());

    // 4) sin asignar = no envía nada; stick derecho asignable
    clear();
    gCfg.keymap.key[PAD_PRO][PI_RS_UP] = KEY_NUM2;
    gCfg.keymap.key[PAD_PRO][PI_B] = 0;
    axis(101, SDL_CONTROLLER_AXIS_RIGHTY, -30000); axis(101, SDL_CONTROLLER_AXIS_RIGHTY, 0);
    btn(101, SDL_CONTROLLER_BUTTON_B, true); btn(101, SDL_CONTROLLER_BUTTON_B, false);
    CHECK(keys() == "+50 -50 ", ("stick derecho->2 y botón sin asignar no envía nada -> " + keys()).c_str());

    // 5) cambiar el mapeo con el botón pulsado: se suelta la tecla que se pulsó
    clear();
    btn(100, SDL_CONTROLLER_BUTTON_X, true);
    gCfg.keymap.key[PAD_GAMEPAD][PI_X] = KEY_NUM9;
    btn(100, SDL_CONTROLLER_BUTTON_X, false);
    CHECK(keys() == "+-6 --6 ", ("la liberación usa la tecla pulsada originalmente -> " + keys()).c_str());

    // 6) L3 / R3 asignables
    clear();
    gCfg.keymap.key[PAD_GAMEPAD][PI_L3] = KEY_STAR;
    btn(100, SDL_CONTROLLER_BUTTON_LEFTSTICK, true); btn(100, SDL_CONTROLLER_BUTTON_LEFTSTICK, false);
    CHECK(keys() == "+42 -42 ", "L3 -> *");

    // 7) combo + y - abre el menú, suelta teclas y no filtra teclas al juego
    clear();
    btn(100, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, true);
    btn(100, SDL_CONTROLLER_BUTTON_START, true);
    btn(100, SDL_CONTROLLER_BUTTON_BACK, true);
    CHECK(gScreen == S_INGAME && rt()->paused_, "+ y - abren el menú en juego y pausan");
    CHECK(keys() == "+49 +-... " || keys() == "+49 -49 ", ("al abrir el menú se suelta lo pulsado (L) -> " + keys()).c_str());
    clear();
    btn(100, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, false); btn(100, SDL_CONTROLLER_BUTTON_START, false); btn(100, SDL_CONTROLLER_BUTTON_BACK, false);
    CHECK(keys() == "", "soltar botones en el menú no envía teclas al juego");

    // 8) navegar el menú: abajo cambia la selección; B (atrás) vuelve al juego
    int sel0 = gMenu.sel;
    btn(100, SDL_CONTROLLER_BUTTON_DPAD_DOWN, true); btn(100, SDL_CONTROLLER_BUTTON_DPAD_DOWN, false);
    CHECK(gMenu.sel == sel0 + 1, "cruceta navega por el menú");
    btn(100, SDL_CONTROLLER_BUTTON_B, true); btn(100, SDL_CONTROLLER_BUTTON_B, false);
    CHECK(gScreen == S_PLAYING && !rt()->paused_, "B cierra el menú y reanuda");

    // 9) pantalla de mapeo: entrar desde Ajustes, cambiar un valor y que se guarde en gCfg
    gCfg = GameConfig(); gCfgId = "test"; gScreen = S_SETTINGS; gSettingsFromInGame = false; buildSettings(false);
    int idx = -1; for (size_t i = 0; i < gMenu.items.size(); ++i) if (gMenu.items[i].label == "Mapeo de botones...") idx = (int)i;
    CHECK(idx >= 0, "Ajustes contiene 'Mapeo de botones...'");
    gMenu.sel = idx; gLastKind = PAD_PRO;
    btn(101, SDL_CONTROLLER_BUTTON_A, true); btn(101, SDL_CONTROLLER_BUTTON_A, false);
    CHECK(gScreen == S_KEYMAP, "A abre el mapeo");
    CHECK(gMenu.items[0].value() == kKindNames[PAD_PRO], "se edita el mando que se está usando (Pro)");
    CHECK((int)gMenu.items.size() == 1 + PI_COUNT + 4, "filas: mando + entradas + 4 acciones");
    gMenu.sel = 1 + PI_B;                                   // fila "Boton B"
    CHECK(gMenu.items[gMenu.sel].value() == "Ninguna" || gMenu.items[gMenu.sel].value() == "0", "B por defecto: tecla 0 (según ajuste) o ninguna");
    std::string before = gMenu.items[gMenu.sel].value();
    btn(101, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true); btn(101, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, false);
    CHECK(gMenu.items[gMenu.sel].value() != before && gCfg.keymap.key[PAD_PRO][PI_B] != KEY_NUM0, ("derecha cicla el valor: " + before + " -> " + gMenu.items[gMenu.sel].value()).c_str());
    // ciclo completo: tras 20 pulsaciones vuelve al valor inicial
    int start = gCfg.keymap.key[PAD_PRO][PI_B];
    for (int i = 0; i < kKeyChoiceCount; ++i) { btn(101, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true); btn(101, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, false); }
    CHECK(gCfg.keymap.key[PAD_PRO][PI_B] == start, "el ciclo recorre todas las opciones y vuelve");
    for (int i = 0; i < 3; ++i) { btn(101, SDL_CONTROLLER_BUTTON_DPAD_LEFT, true); btn(101, SDL_CONTROLLER_BUTTON_DPAD_LEFT, false); }
    // cambiar de mando
    gMenu.sel = 0;
    btn(101, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true); btn(101, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, false);
    CHECK(gMenu.items[0].value() == kKindNames[PAD_GAMEPAD], "la primera fila alterna GamePad / Mando Pro");
    // restablecer + copiar
    gCfg.keymap.key[PAD_GAMEPAD][PI_A] = KEY_NUM7;
    gMenu.sel = 1 + PI_COUNT;                               // "Restablecer este mando"
    btn(100, SDL_CONTROLLER_BUTTON_A, true); btn(100, SDL_CONTROLLER_BUTTON_A, false);
    CHECK(gCfg.keymap.key[PAD_GAMEPAD][PI_A] == KEY_FIRE, "Restablecer devuelve los valores originales");
    gCfg.keymap.key[PAD_GAMEPAD][PI_A] = KEY_NUM7;
    gMenu.sel = 2 + PI_COUNT;                               // "Copiar al otro mando"
    btn(100, SDL_CONTROLLER_BUTTON_A, true); btn(100, SDL_CONTROLLER_BUTTON_A, false);
    CHECK(gCfg.keymap.key[PAD_PRO][PI_A] == KEY_NUM7, "Copiar al otro mando");
    // atrás vuelve a Ajustes con el cursor en el mapeo
    btn(100, SDL_CONTROLLER_BUTTON_B, true); btn(100, SDL_CONTROLLER_BUTTON_B, false);
    CHECK(gScreen == S_SETTINGS && gMenu.items[gMenu.sel].label == "Mapeo de botones...", "B vuelve a Ajustes con el cursor en 'Mapeo de botones...'");

    // 9b) resoluciones y orientación
    {
        bool has480x800 = false; for (int i = 0; i < RES_PRESET_COUNT; ++i) if (RES_PRESETS[i].w == 480 && RES_PRESETS[i].h == 800) has480x800 = true;
        CHECK(has480x800, "existe el preset 480x800");
        GameConfig c; c.screenWidth = 240; c.screenHeight = 320;
        CHECK(orientationName(c) == "Vertical", "240x320 es vertical");
        toggleOrientation(c);
        CHECK(c.screenWidth == 320 && c.screenHeight == 240 && orientationName(c) == "Horizontal", "orientación horizontal intercambia ancho y alto");
        for (int i = 0; i < 40; ++i) { cycleResolution(c, 1); if (c.screenWidth == 800 && c.screenHeight == 480) break; }
        CHECK(c.screenWidth == 800 && c.screenHeight == 480, "al recorrer los presets en horizontal se llega a 800x480");
        toggleOrientation(c);
        CHECK(c.screenWidth == 480 && c.screenHeight == 800, "y en vertical es 480x800");
        std::vector<std::pair<int,int>> seen; GameConfig d; d.screenWidth = 240; d.screenHeight = 320;
        for (int i = 0; i < RES_PRESET_COUNT; ++i) { cycleResolution(d, 1); seen.push_back({d.screenWidth, d.screenHeight}); }
        CHECK(d.screenWidth == 240 && d.screenHeight == 320 && (int)seen.size() == RES_PRESET_COUNT, "el ciclo de presets vuelve al inicio");
        bool allPortrait = true; for (auto &p2 : seen) if (p2.first > p2.second) allPortrait = false;
        CHECK(allPortrait, "el ciclo respeta la orientación vertical");
        { // la orientación horizontal se conserva al pasar por resoluciones cuadradas
            GameConfig q; q.screenWidth = 320; q.screenHeight = 240; q.landscape = true;
            bool kept = true; for (int i = 0; i < RES_PRESET_COUNT; ++i) { cycleResolution(q, 1); if (q.screenWidth < q.screenHeight) kept = false; }
            CHECK(kept, "ciclar presets en horizontal no pierde la orientación (resoluciones cuadradas incluidas)");
            GameConfig sq; sq.screenWidth = 240; sq.screenHeight = 240; toggleOrientation(sq);
            CHECK(sq.landscape && orientationName(sq) == "Horizontal", "cuadrada también recuerda horizontal");
            system("rm -rf ./J2MEWiiU_data"); ensureDirs(); saveGameConfig("o", sq);
            GameConfig lo; loadGameConfig("o", lo); CHECK(lo.landscape, "la orientación se guarda en la configuración");
            system("rm -rf ./J2MEWiiU_data");
        }
        GameConfig e; e.screenWidth = 250; e.screenHeight = 333; cycleResolution(e, 1);
        CHECK(resIndex(e) == 0, "resolución personalizada + siguiente = primer preset");
        stepSize(e, e.screenWidth, -1); stepSize(e, e.screenHeight, 1);
        CHECK(e.screenWidth == 128 - 8 && e.screenHeight == 128 + 8, "ancho/alto personalizados cambian en pasos de 8");
        GameConfig f; f.screenWidth = 16; stepSize(f, f.screenWidth, -1);
        CHECK(f.screenWidth == 16, "el ancho mínimo es 16");
        // los menús contienen las opciones nuevas
        gCfg = GameConfig(); gCfgId = "t"; buildSettings(false);
        bool o = false, w = false, h = false;
        for (auto &it : gMenu.items) { o |= it.label == "Orientacion"; w |= it.label == "Ancho personalizado"; h |= it.label == "Alto personalizado"; }
        CHECK(o && w && h, "Ajustes tiene Orientacion, Ancho y Alto personalizados");
        gRt.reset(new FakeRt); buildInGame();
        bool oi = false; for (auto &it : gMenu.items) oi |= it.label == "Orientacion";
        CHECK(oi, "el menú en juego tiene Orientacion");
        for (size_t i = 0; i < gMenu.items.size(); ++i) if (gMenu.items[i].label == "Orientacion") { gCfg.screenWidth = 240; gCfg.screenHeight = 320; gMenu.items[i].change(0); }
        CHECK(gCfg.screenWidth == 320 && gCfg.screenHeight == 240, "Orientacion en juego cambia a horizontal");
    }

    // 9c) giro de la imagen
    {
        // juego 240x320 mostrado en un rectángulo centrado de 480x360 (giro 90/270) o 360x480 (giro 0/180)
        auto at = [](int sx, int sy, SDL_Rect bb, int rot) { int x = -1, y = -1; screenToGame(sx, sy, bb, rot, 240, 320, x, y); return std::make_pair(x, y); };
        SDL_Rect up = {460, 120, 360, 480};      // vertical: 360x480 (proporción 3:4 = 240:320)
        SDL_Rect sd = {400, 180, 480, 360};      // girado 90/270: 480x360
        CHECK(at(461, 121, up, 0) == std::make_pair(0, 0) && at(818, 598, up, 0).first >= 238, "giro 0: esquina sup-izq = (0,0)");
        auto a1 = at(878, 181, sd, 1);           // esquina sup-der de la pantalla = sup-izq del juego
        CHECK(a1.first <= 1 && a1.second <= 1, "giro 90: la esquina sup-izq del juego queda arriba a la derecha");
        auto a1b = at(401, 538, sd, 1);          // inf-izq de la pantalla = inf-der del juego
        CHECK(a1b.first >= 238 && a1b.second >= 318, "giro 90: la esquina inf-der del juego queda abajo a la izquierda");
        auto a2 = at(461, 121, up, 2);           // sup-izq de la pantalla = inf-der del juego
        CHECK(a2.first >= 238 && a2.second >= 318, "giro 180: esquina sup-izq de la pantalla = inf-der del juego");
        auto a3 = at(401, 181, sd, 3);           // 270 horario = 90 antihorario: sup-izq de la pantalla = sup-der del juego
        CHECK(a3.first >= 238 && a3.second <= 1, "giro 270: esquina sup-izq de la pantalla = sup-der del juego");
        // el centro siempre es el centro
        bool centers = true;
        for (int r = 0; r < 4; ++r) { auto c = at(640, 360, (r & 1) ? sd : up, r); if (std::abs(c.first - 120) > 1 || std::abs(c.second - 160) > 1) centers = false; }
        CHECK(centers, "el centro de la pantalla es el centro del juego con cualquier giro");
        // ida y vuelta: un punto del juego dibujado con giro r (rotación horaria alrededor del centro) vuelve a su sitio
        bool roundTrip = true;
        for (int r = 0; r < 4; ++r) {
            SDL_Rect bb = (r & 1) ? sd : up; SDL_Rect u = unrotatedRect(bb, r);
            double uw = u.w, uh = u.h, ucx = u.x + uw / 2, ucy = u.y + uh / 2;
            for (int gx0 = 10; gx0 < 240; gx0 += 70) for (int gy0 = 10; gy0 < 320; gy0 += 90) {
                double px = u.x + (gx0 + 0.5) * uw / 240, py = u.y + (gy0 + 0.5) * uh / 320;     // posición sin girar
                double th = r * 3.14159265358979 / 2, c = cos(th), s2 = sin(th);
                double rx = ucx + (px - ucx) * c - (py - ucy) * s2, ry = ucy + (px - ucx) * s2 + (py - ucy) * c;  // girado en pantalla
                auto g = at((int)lround(rx), (int)lround(ry), bb, r);
                if (std::abs(g.first - gx0) > 1 || std::abs(g.second - gy0) > 1) roundTrip = false;
            }
        }
        CHECK(roundTrip, "tocar donde se dibuja un píxel lo devuelve a ese píxel (giros 0/90/180/270)");
        SDL_Rect ur = unrotatedRect(SDL_Rect{400, 180, 480, 360}, 1);
        CHECK(ur.w == 360 && ur.h == 480 && ur.x + ur.w / 2 == 640 && ur.y + ur.h / 2 == 360, "rect sin girar: ancho/alto intercambiados y mismo centro");
        GameConfig c; c.rotation = 0;
        for (int i = 0; i < 4; ++i) cycleRotation(c, 1);
        CHECK(c.rotation == 0, "4 giros a la derecha = vuelta completa");
        cycleRotation(c, -1);
        CHECK(c.rotation == 3, "girar a la izquierda desde 0 = 270");
        gCfg = GameConfig(); gCfgId = "t"; buildSettings(false);
        bool r1 = false; for (auto &it : gMenu.items) r1 |= it.label == "Rotar imagen";
        gRt.reset(new FakeRt); buildInGame();
        bool r2 = false; for (auto &it : gMenu.items) r2 |= it.label == "Rotar imagen";
        CHECK(r1 && r2, "'Rotar imagen' está en Ajustes y en el menú en juego");
        system("rm -rf ./J2MEWiiU_data"); ensureDirs();
        GameConfig sv; sv.rotation = 3; saveGameConfig("rot", sv); GameConfig ld; loadGameConfig("rot", ld);
        CHECK(ld.rotation == 3, "el giro se guarda en la configuración del juego");
        FILE *f2 = fopen("./J2MEWiiU_data/config/rot2.cfg", "w"); fprintf(f2, "rotation=-1\n"); fclose(f2);
        GameConfig l2; loadGameConfig("rot2", l2); CHECK(l2.rotation == 3, "valores fuera de rango se normalizan");
        system("rm -rf ./J2MEWiiU_data");
    }

    // 10) persistencia en disco (config.cpp)
    system("rm -rf ./J2MEWiiU_data"); ensureDirs();
    gCfg = GameConfig(); gCfg.keymap.key[PAD_PRO][PI_ZL] = KEY_NUM8; gCfg.keymap.key[PAD_GAMEPAD][PI_RS_DOWN] = KEY_DOWN; gCfg.volume = 40;
    saveGameConfig("x", gCfg);
    GameConfig back; loadGameConfig("x", back);
    CHECK(back.keymap.key[PAD_PRO][PI_ZL] == KEY_NUM8 && back.keymap.key[PAD_GAMEPAD][PI_RS_DOWN] == KEY_DOWN && back.volume == 40, "guardar/cargar mapeo y volumen");
    GameConfig old; FILE *f = fopen("./J2MEWiiU_data/config/old.cfg", "w"); fprintf(f, "screenWidth=176\nscreenHeight=208\n"); fclose(f);
    old.keymap = gGlobal.keymap; loadGameConfig("old", old);
    CHECK(old.keymap.key[PAD_GAMEPAD][PI_A] == KEY_FIRE && old.volume == 100, "config antigua sin mapeo -> valores por defecto");
    gGlobal.keymap.key[PAD_PRO][PI_Y] = KEY_NUM6; saveGlobalConfig(gGlobal);
    GlobalConfig g2; loadGlobalConfig(g2);
    CHECK(g2.keymap.key[PAD_PRO][PI_Y] == KEY_NUM6, "mapeo predeterminado global se guarda");
    f = fopen("./J2MEWiiU_data/config/bad.cfg", "w"); fprintf(f, "keymap0=999,abc,-5,,3\nkeymap1=1\n"); fclose(f);
    GameConfig bad; loadGameConfig("bad", bad);
    CHECK(bad.keymap.key[PAD_GAMEPAD][PI_A] == KEY_FIRE && bad.keymap.key[PAD_PRO][PI_A] == KEY_FIRE && bad.keymap.key[PAD_GAMEPAD][PI_X] == KEY_SOFT_LEFT, "valores inválidos o archivo corrupto: se conservan los valores por defecto");

    // 11) A/B FIJOS en los menús: A acepta, B vuelve (biblioteca, popup del juego, menú del emulador, menú en juego).
    {
        const int OK_ = kMenuOkBtn, BK_ = kMenuBackBtn;
        auto tap = [](int id, int b) { btn(id, b, true); btn(id, b, false); };
        auto reset = [&] {
            for (int i = 0; i < PI_COUNT; ++i) if (gPiHeld[i]) padInput(i, false, PAD_GAMEPAD);
            gDownPi.clear(); gScreen = S_LIBRARY; gGames.clear(); GameInfo gi; gi.id = "g"; gi.name = "Juego"; gGames.push_back(gi); gSel = 0;
            gGlobal = GlobalConfig(); gCfg = GameConfig(); gRt.reset(new FakeRt);
        };
        for (int swap = 0; swap < 1; ++swap) {
            std::string t = "";
            reset();
            tap(100, OK_); CHECK(gScreen == S_POPUP, ("11a: A abre el menu del juego" + t).c_str());
            tap(100, BK_); CHECK(gScreen == S_LIBRARY, ("11a: B cierra el menu del juego" + t).c_str());
            tap(101, OK_); tap(101, BK_); CHECK(gScreen == S_LIBRARY, ("11a: igual con el Mando Pro" + t).c_str());
            tap(100, OK_); gMenu.sel = 1; tap(100, OK_);
            CHECK(gScreen == S_SETTINGS, ("11b: A elige 'Ajustes'" + t).c_str());
            tap(100, BK_); CHECK(gScreen == S_LIBRARY, ("11b: B sale de Ajustes" + t).c_str());
            btn(100, SDL_CONTROLLER_BUTTON_START, true); btn(100, SDL_CONTROLLER_BUTTON_START, false);
            CHECK(gScreen == S_APPMENU, "11c: + abre el menu del emulador");
            tap(100, BK_); CHECK(gScreen == S_LIBRARY, ("11c: B cierra el menu del emulador" + t).c_str());
            tap(100, OK_); gMenu.sel = 0; tap(100, OK_);
            CHECK(gScreen == S_PLAYING, ("11d: A en 'Jugar' arranca el juego" + t).c_str());
            bool stuck = false; for (int i = 0; i < PI_COUNT; ++i) if (gPiHeld[i]) stuck = true;
            CHECK(!stuck, "11d: soltar A tras arrancar no deja botones pegados");
            clear();
            btn(100, SDL_CONTROLLER_BUTTON_START, true); btn(100, SDL_CONTROLLER_BUTTON_BACK, true);
            btn(100, SDL_CONTROLLER_BUTTON_START, false); btn(100, SDL_CONTROLLER_BUTTON_BACK, false);
            CHECK(gScreen == S_INGAME && keys() == "", "11e: + y - abren el menu en juego sin enviar teclas");
            gMenu.sel = 1; bool fps0 = gCfg.showFps;
            tap(100, OK_); CHECK(gCfg.showFps != fps0 && gScreen == S_INGAME, ("11e: A acepta una opcion del menu en juego" + t).c_str());
            tap(100, BK_); CHECK(gScreen == S_PLAYING && !rt()->paused_, ("11e: B cierra el menu en juego y reanuda" + t).c_str());
        }
        // en juego el mapeo del juego no cambia (PC: A=FIRE)
        reset(); gScreen = S_PLAYING; clear(); tap(100, SDL_CONTROLLER_BUTTON_A);
        CHECK(keys() == "+-5 --5 ", "11f: en juego SDL A sigue siendo FIRE");
        // ya no existe ninguna opción para cambiar los botones de los menús
        reset(); buildAppMenu();
        bool any = false; for (auto &it : gMenu.items) if (it.label.find("Calibrar") != std::string::npos || it.label.find("Intercambiar") != std::string::npos) any = true;
        CHECK(!any, "11g: el menu del emulador no tiene opciones para cambiar A/B");
        reset();
    }

    // ------------------------------------------------------------------ 12) Eliminar juegos desde el emulador
    {
        system("rm -rf ./J2MEWiiU_data"); ensureDirs();
        const std::string base = cfgBaseDir();
        auto touch = [](const std::string &p, const char *txt) { FILE *f = fopen(p.c_str(), "wb"); if (f) { fputs(txt, f); fclose(f); } };
        auto exists = [](const std::string &p) { struct stat st; return stat(p.c_str(), &st) == 0; };
        auto mkgame = [&](const std::string &id) {
            GameInfo g; g.id = id; g.name = "Juego " + id; g.path = base + "/games/" + id + ".jar";
            touch(g.path, "jar"); touch(base + "/games/" + id + ".jad", "jad"); touch(base + "/cache/" + id + ".log", "log");
            mkdir((base + "/saves/" + id).c_str(), 0777);
            touch(base + "/saves/" + id + "/score.rms", "rms"); touch(base + "/saves/" + id + "/otro.rms", "rms");
            mkdir((base + "/saves/" + id + "/sub").c_str(), 0777); touch(base + "/saves/" + id + "/sub/x.rms", "rms");
            GameConfig c; c.volume = 33; saveGameConfig(id, c); waitConfigWrites();   // la lectura ya no espera a la SD (sirve lo último guardado): aquí se espera para que el .cfg exista en disco
            return g;
        };
        auto all = [&](const std::string &id) {   // ¿queda algo de este juego?
            return exists(base + "/games/" + id + ".jar") || exists(base + "/games/" + id + ".jad") || exists(base + "/cache/" + id + ".log") ||
                   exists(base + "/config/" + id + ".cfg") || exists(base + "/saves/" + id);
        };
        auto tap = [](int id, int b) { btn(id, b, true); btn(id, b, false); };
        const int OK_ = kMenuOkBtn, BK_ = kMenuBackBtn;
        gRt.reset(); gDownPi.clear(); gGlobal = GlobalConfig();
        gGames.clear(); gGames.push_back(mkgame("Aaa")); gGames.push_back(mkgame("Bbb")); gGames.push_back(mkgame("Ccc"));
        gSel = 1; gScreen = S_LIBRARY;

        tap(100, OK_); CHECK(gScreen == S_POPUP, "12a: A abre el menu del juego");
        int del = -1; for (int i = 0; i < (int)gMenu.items.size(); ++i) if (gMenu.items[i].label.find("Eliminar") == 0) del = i;
        CHECK(del >= 0, "12a: el menu del juego tiene 'Eliminar juego...'");
        gMenu.sel = del; tap(100, OK_);
        CHECK(gScreen == S_POPUP && gMenu.title == "Eliminar juego?" && gMenu.sel == 0 && gMenu.items[0].label == "Cancelar", "12b: pide confirmacion y la opcion marcada es 'Cancelar'");
        tap(100, OK_);
        CHECK(gMenu.title == "Juego Bbb" && gGames.size() == 3 && all("Bbb"), "12c: 'Cancelar' vuelve al menu del juego sin borrar nada");
        gMenu.sel = del; tap(100, OK_); tap(100, BK_);
        CHECK(gScreen == S_LIBRARY && gGames.size() == 3 && all("Bbb"), "12c: B en la confirmacion tampoco borra");

        tap(100, OK_); gMenu.sel = del; tap(100, OK_); gMenu.sel = 1; tap(100, OK_);        // Si, eliminar todo
        CHECK(gScreen == S_LIBRARY, "12d: tras eliminar se vuelve a la biblioteca");
        CHECK(!exists(base + "/games/Bbb.jar") && !exists(base + "/games/Bbb.jad"), "12d: borra el .jar y el .jad");
        CHECK(!exists(base + "/config/Bbb.cfg"), "12d: borra su config");
        CHECK(!exists(base + "/cache/Bbb.log"), "12d: borra su log");
        CHECK(!exists(base + "/saves/Bbb"), "12d: borra su carpeta de saves (con subcarpetas)");
        CHECK(all("Aaa") && all("Ccc"), "12d: NO toca los datos de los demas juegos");
        CHECK(gGames.size() == 2 && gGames[0].id == "Aaa" && gGames[1].id == "Ccc" && gSel == 1, "12e: sale de la lista y la seleccion queda en un juego valido");

        // el ultimo de la lista: la seleccion no se sale de rango; y se puede vaciar la biblioteca
        tap(100, OK_); gMenu.sel = del; tap(100, OK_); gMenu.sel = 1; tap(100, OK_);
        CHECK(gGames.size() == 1 && gSel == 0 && !all("Ccc"), "12f: borrar el ultimo deja la seleccion en rango");
        tap(100, OK_); gMenu.sel = del; tap(100, OK_); gMenu.sel = 1; tap(100, OK_);
        CHECK(gGames.empty() && gSel == 0 && !all("Aaa"), "12f: se puede vaciar la biblioteca");

        // Reinstalar un juego con los mismos ajustes: el .cfg tiene que volver a crearse (config.cpp recuerda lo ultimo escrito)
        GameInfo again = mkgame("Zzz"); GameConfig c2; c2.volume = 33;
        DeleteReport rr = deleteGame(again);
        CHECK(rr.ok && rr.jar && rr.jad && rr.config && rr.log && rr.saveFiles == 3 && !all("Zzz"), "12g: deleteGame informa de lo borrado (3 archivos de saves)");
        saveGameConfig("Zzz", c2); GameConfig chk; bool got = loadGameConfig("Zzz", chk); waitConfigWrites();
        CHECK(got && exists(base + "/config/Zzz.cfg") && chk.volume == 33, "12g: al reinstalar, los mismos ajustes se vuelven a escribir (no queda la cache de 'sin cambios')");
        deleteGame(again);

        // Proteccion: un id peligroso ("..jar" da id ".") no puede borrar la carpeta saves entera
        GameInfo evil = mkgame("Ddd"); touch(base + "/games/..jar", "x");
        GameInfo e1; e1.id = "."; e1.path = base + "/games/..jar"; e1.name = "malo";
        DeleteReport r1 = deleteGame(e1);
        CHECK(!r1.ok && !r1.jar && exists(base + "/games/..jar") && all("Ddd"), "12h: id '.' se rechaza y no se borra nada");
        GameInfo e2 = e1; e2.id = ".."; CHECK(!deleteGame(e2).ok && all("Ddd"), "12h: id '..' se rechaza");
        GameInfo e3 = e1; e3.id = "a/b"; CHECK(!deleteGame(e3).ok && all("Ddd"), "12h: id con '/' se rechaza");
        // Si el .jar no se puede borrar, NO se pierden las partidas
        GameInfo noJar = mkgame("Eee"); noJar.path = base + "/games"; // una carpeta no se borra con remove() si no esta vacia
        DeleteReport r4 = deleteGame(noJar);
        CHECK(!r4.ok && !r4.jar && exists(base + "/saves/Eee/score.rms") && exists(base + "/config/Eee.cfg"), "12i: si falla el .jar no se tocan partidas ni ajustes");
        system("rm -rf ./J2MEWiiU_data");
    }

    // ------------------------------------------------------------------ 13) Menu en juego: pausar NO avisa al juego (hideNotify/showNotify) salvo opcion
    {
        gRt.reset(new FakeRt); gCfg = GameConfig(); gCfgId = "t"; gScreen = S_PLAYING;
        CHECK(!gCfg.notifyPause, "13a: por defecto no se avisa de la pausa al juego");
        pauseGame(true);
        CHECK(rt()->paused_ && !rt()->notify_, "13b: abrir el menu pausa la VM sin pedir aviso");
        pauseGame(false);
        CHECK(!rt()->paused_ && !rt()->notify_, "13b: cerrar el menu reanuda sin pedir aviso");
        gCfg.notifyPause = true; pauseGame(true);
        CHECK(rt()->paused_ && rt()->notify_, "13c: con la opcion activada se pide el aviso");
        pauseGame(false);
        gCfg = GameConfig(); buildSettings(false);
        bool has = false; for (auto &it : gMenu.items) has |= it.label == "Avisar pausa al juego";
        CHECK(has, "13d: la opcion esta en Ajustes");
        system("rm -rf ./J2MEWiiU_data"); ensureDirs();
        GameConfig a; a.notifyPause = true; saveGameConfig("np", a); GameConfig b; loadGameConfig("np", b);
        CHECK(b.notifyPause, "13e: la opcion se guarda por juego");
        FILE *fo = fopen("./J2MEWiiU_data/config/viejo.cfg", "w"); fprintf(fo, "screenWidth=240\nscreenHeight=320\n"); fclose(fo);
        GameConfig o; loadGameConfig("viejo", o); CHECK(!o.notifyPause, "13e: una config antigua (sin la clave) queda en 'No'");
        system("rm -rf ./J2MEWiiU_data");
    }

    // ------------------------------------------------------------------ 14) Servidor FTP desde el menu del emulador
    {
        system("rm -rf ./J2MEWiiU_data"); ensureDirs();
        const std::string base = cfgBaseDir();
        auto tap = [](int id, int b) { btn(id, b, true); btn(id, b, false); };
        const int OK_ = kMenuOkBtn, BK_ = kMenuBackBtn;
        const char *jarEnv = getenv("J2U_TEST_JAR"); std::string jarPath = jarEnv ? jarEnv : "t4/game.jar";
        std::vector<uint8_t> jarData; if (FILE *jf = fopen(jarPath.c_str(), "rb")) { uint8_t b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, jf)) > 0) jarData.insert(jarData.end(), b, b + n); fclose(jf); }
        gRt.reset(); gDownPi.clear(); gGames.clear(); gSel = 0; gGlobal = GlobalConfig(); gCfg = GameConfig();
        buildAppMenu();
        int idx = -1; for (int i = 0; i < (int)gMenu.items.size(); ++i) if (gMenu.items[i].label.find("Servidor FTP") == 0) idx = i;
        CHECK(idx >= 0, "14a: el menu del emulador tiene 'Servidor FTP'");
        gScreen = S_APPMENU; gMenu.sel = idx; tap(100, OK_);
        CHECK(gScreen == S_FTP && gMenu.title == "Servidor FTP", "14b: A abre la pantalla del servidor FTP");
        CHECK(!ftpRunning() && gMenu.items[0].value() == "Apagado" && gMenu.items[1].value() == "-" && gMenu.items[3].value() == "-", "14c: empieza apagado");
        gMenu.sel = 0; tap(100, OK_);
        CHECK(ftpRunning() && ftpPort() > 0 && gMenu.items[0].value() == "Encendido", "14d: A enciende el servidor");
        CHECK(gMenu.items[1].label == "IP de la consola" && gMenu.items[1].value() == ftpAddress() && !ftpAddress().empty(), ("14d: fila 'IP de la consola' -> " + gMenu.items[1].value()).c_str());
        CHECK(gMenu.items[2].label == "Puerto" && gMenu.items[2].value() == std::to_string(ftpPort()), "14d: fila 'Puerto'");
        CHECK(gMenu.items[3].value() == "ftp://" + ftpAddress() + ":" + std::to_string(ftpPort()), ("14d: fila con la direccion completa -> " + gMenu.items[3].value()).c_str());
        if (!jarData.empty()) {
            auto tcp = [](int port) { int fd = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(0x7F000001u);
                                      if (connect(fd, (sockaddr *)&a, sizeof a) != 0) { close(fd); return -1; } return fd; };
            auto rl = [](int fd) { std::string r; char ch; while (recv(fd, &ch, 1, 0) == 1) { r += ch; if (r.size() >= 2 && r.compare(r.size() - 2, 2, "\r\n") == 0) break; } return r; };
            int c = tcp(ftpPort()); rl(c);
            auto cmd = [&](const std::string &l) { std::string m = l + "\r\n"; send(c, m.data(), m.size(), 0); return rl(c); };
            cmd("USER a"); cmd("PASS b"); std::string pr = cmd("PASV");
            unsigned n1, n2, n3, n4, p1 = 0, p2 = 0; sscanf(strchr(pr.c_str(), '(') + 1, "%u,%u,%u,%u,%u,%u", &n1, &n2, &n3, &n4, &p1, &p2);
            int d = tcp((int)(p1 * 256 + p2));
            std::string st = cmd("STOR subido.jar");
            send(d, jarData.data(), jarData.size(), 0); close(d);
            std::string fin = rl(c); cmd("QUIT"); close(c);
            CHECK(st.compare(0, 3, "150") == 0 && fin.compare(0, 3, "226") == 0, ("14e: se sube un .jar real por FTP -> " + fin).c_str());
            CHECK(ftpReceived() == 1 && ftpLastFile() == "subido.jar" && gMenu.items[6].value() == "1" && gMenu.items[7].value() == "subido.jar", "14e: la pantalla muestra el archivo recibido");
            CHECK(gGames.empty(), "14f: mientras el FTP sigue abierto la biblioteca no se recarga sola (no se bloquea la interfaz)");
            tap(100, BK_);
            CHECK(gScreen == S_APPMENU && gMenu.sel == idx, "14f: B vuelve al menu del emulador con el cursor en 'Servidor FTP'");
            CHECK(gGames.size() == 1 && gGames[0].id == "subido", "14f: al salir, el juego recibido aparece en la biblioteca");
            CHECK(ftpRunning(), "14g: el servidor sigue encendido al salir del menu");
            // arrancar una partida apaga el FTP (no compite por CPU con el emulador)
            gScreen = S_LIBRARY; gSel = 0; startGame(gGames[0]);
            CHECK(!ftpRunning() && gScreen == S_PLAYING, "14h: iniciar un juego apaga el servidor FTP");
            stopGame();
        } else printf("SKIP 14e-14h: falta %s (se crea en run_tests.sh)\n", jarPath.c_str());
        if (ftpRunning()) { gScreen = S_FTP; buildFtpMenu(); gMenu.sel = 0; tap(100, OK_); }
        CHECK(!ftpRunning(), "14i: A sobre 'Servidor' lo apaga");
        ftpStop();
        system("rm -rf ./J2MEWiiU_data");
    }

    // ------------------------------------------------------------------ 15) Mapeo tactil virtual (el mando "toca" la pantalla)
    {
        system("rm -rf ./J2MEWiiU_data"); ensureDirs();
        auto setup = [&]() {
            for (int i = 0; i < PI_COUNT; ++i) if (gPiHeld[i]) padInput(i, false, PAD_GAMEPAD);
            gCfg = GameConfig(); gCfg.tmOn = true; gCfgId = "tm";
            gRt.reset(new FakeRt); gScreen = S_PLAYING; resetGameKeys(); gTm.reset(); tmSync();
            for (int i = 0; i < 4; ++i) gTm.axis(i, 0);
        };
        auto ptrs = [&]() { std::string r; for (auto &x : rt()->ptr) r += x + " | "; return r; };
        auto addCtl = [&](int t, int in, float x, float y, float r) { VirtualControl c; c.type = t; c.input = in; c.x = x; c.y = y; c.r = r; gCfg.tmControls.push_back(c); };
        auto tick = [&](int n, float dt = 0.016f) { for (int i = 0; i < n; ++i) gTm.tick(dt); };

        // 15a) boton virtual: A toca el centro mientras se mantiene y NO envia tecla
        setup(); addCtl(VC_BUTTON, PI_A, 0.5f, 0.25f, 0.07f);
        btn(100, SDL_CONTROLLER_BUTTON_A, true);
        CHECK(ptrs() == "D 120,80 | " && keys().empty(), ("15a: A pulsa en (120,80) sin enviar tecla -> " + ptrs() + keys()).c_str());
        btn(100, SDL_CONTROLLER_BUTTON_A, false);
        CHECK(ptrs() == "D 120,80 | U 120,80 | ", ("15a: al soltar A se suelta el toque -> " + ptrs()).c_str());
        btn(100, SDL_CONTROLLER_BUTTON_B, true); btn(100, SDL_CONTROLLER_BUTTON_B, false);
        CHECK(!keys().empty() && rt()->ptr.size() == 2, ("15a: lo no asignado (B) sigue enviando su tecla -> " + keys()).c_str());

        // 15b) desactivado: todo como siempre
        setup(); addCtl(VC_BUTTON, PI_A, 0.5f, 0.25f, 0.07f); gCfg.tmOn = false;
        btn(100, SDL_CONTROLLER_BUTTON_A, true); btn(100, SDL_CONTROLLER_BUTTON_A, false);
        CHECK(rt()->ptr.empty() && keys() == "+-5 --5 ", ("15b: con el mapeo apagado A envia su tecla -> " + keys() + ptrs()).c_str());

        // 15c) joystick con el stick analogico: centro -> arrastre -> vuelve al centro y suelta
        setup(); addCtl(VC_STICK, VS_LEFT, 0.5f, 0.5f, 0.25f);          // radio = 0.25 * 240 = 60 px
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 30000);
        tick(1);
        CHECK(ptrs() == "D 120,160 | M 174,160 | " && keys().empty(), ("15c: stick a la derecha -> toca el centro y arrastra a +55px sin enviar flechas -> " + ptrs() + keys()).c_str());
        axis(100, SDL_CONTROLLER_AXIS_LEFTY, -32767); tick(1);
        CHECK(rt()->ptr.size() == 3 && rt()->ptr.back() == "M 160,115", ("15c: diagonal arriba-derecha se recorta al radio (no pasa de 60px) -> " + ptrs()).c_str());
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 0); axis(100, SDL_CONTROLLER_AXIS_LEFTY, 0); tick(1);
        CHECK(rt()->ptr.size() == 5 && rt()->ptr[3] == "M 120,160" && rt()->ptr[4] == "U 120,160", ("15c: al centrar el stick vuelve al centro y suelta -> " + ptrs()).c_str());
        tick(3);
        CHECK(rt()->ptr.size() == 5, "15c: en reposo no genera mas eventos");

        // 15d) joystick con la cruceta
        setup(); addCtl(VC_STICK, VS_DPAD, 0.5f, 0.5f, 0.25f);
        btn(100, SDL_CONTROLLER_BUTTON_DPAD_LEFT, true); tick(1);
        CHECK(ptrs() == "D 120,160 | M 60,160 | " && keys().empty(), ("15d: cruceta izquierda arrastra a -60px -> " + ptrs() + keys()).c_str());
        btn(100, SDL_CONTROLLER_BUTTON_DPAD_LEFT, false); tick(1);
        CHECK(rt()->ptr.back() == "U 120,160", "15d: soltar la cruceta suelta el toque");

        // 15e) cursor libre: el stick lo mueve, ZR hace clic, arrastra mientras se mantiene
        setup(); gCfg.cursorStick = CURSOR_RIGHT; gCfg.cursorClick = PI_ZR; gCfg.cursorSpeed = 5;
        axis(100, SDL_CONTROLLER_AXIS_RIGHTX, 32767); tick(3, 0.1f); axis(100, SDL_CONTROLLER_AXIS_RIGHTX, 0);
        CHECK(std::fabs(gTm.cursorU - 0.8f) < 0.01f && std::fabs(gTm.cursorV - 0.5f) < 0.001f && rt()->ptr.empty(), "15e: el stick mueve el cursor sin tocar la pantalla");
        axis(100, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 30000);
        CHECK(ptrs() == "D 192,160 | " && keys().empty(), ("15e: ZR hace clic en el cursor -> " + ptrs()).c_str());
        axis(100, SDL_CONTROLLER_AXIS_RIGHTY, 32767); tick(1, 0.1f); axis(100, SDL_CONTROLLER_AXIS_RIGHTY, 0);
        CHECK(rt()->ptr.size() == 2 && rt()->ptr[1].compare(0, 2, "M ") == 0, ("15e: mover con el clic pulsado arrastra -> " + ptrs()).c_str());
        axis(100, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0);
        CHECK(rt()->ptr.back().compare(0, 2, "U ") == 0, "15e: soltar ZR suelta el toque");
        // con la imagen girada, "derecha" en pantalla sigue siendo derecha en pantalla
        setup(); gCfg.cursorStick = CURSOR_LEFT; gCfg.rotation = 1; tmSync();
        SDL_Rect dd = gameDest(); double x0, y0, x1, y1;
        tmNormToScreen(gTm.cursorU, gTm.cursorV, dd.x, dd.y, dd.w, dd.h, 1, x0, y0);
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 32767); tick(3, 0.1f); axis(100, SDL_CONTROLLER_AXIS_LEFTX, 0);
        tmNormToScreen(gTm.cursorU, gTm.cursorV, dd.x, dd.y, dd.w, dd.h, 1, x1, y1);
        CHECK(x1 > x0 + 20 && std::fabs(y1 - y0) < 1, "15e: con giro de 90 grados el cursor sigue el stick tal como se ve en pantalla");

        // 15f) un solo puntero: la ultima fuente manda y la desplazada no lo recupera sola
        setup(); addCtl(VC_STICK, VS_LEFT, 0.5f, 0.5f, 0.25f); addCtl(VC_BUTTON, PI_A, 0.1f, 0.1f, 0.07f);
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 32767); tick(1);
        size_t before = rt()->ptr.size();
        btn(100, SDL_CONTROLLER_BUTTON_A, true);
        CHECK(rt()->ptr.size() == before + 2 && rt()->ptr[before] == "U 180,160" && rt()->ptr[before + 1] == "D 24,32", ("15f: pulsar un boton suelta antes el joystick -> " + ptrs()).c_str());
        tick(5);
        CHECK(rt()->ptr.size() == before + 2, "15f: el stick no se roba el puntero en cada fotograma");
        btn(100, SDL_CONTROLLER_BUTTON_A, false);
        CHECK(rt()->ptr.back() == "U 24,32" && rt()->ptr.size() == before + 3, "15f: soltar el boton suelta su toque");
        tick(2); axis(100, SDL_CONTROLLER_AXIS_LEFTX, 0); tick(2);
        CHECK(rt()->ptr.size() == before + 3, "15f: tras volver al reposo el joystick desplazado no emite nada raro");
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, -32767); tick(1);
        CHECK(rt()->ptr.size() == before + 5 && rt()->ptr[before + 3] == "D 120,160", "15f: inclinando de nuevo el stick vuelve a tocar");
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 0); tick(1);

        // 15g) el dedo del GamePad pasa por el mismo arbitro y se comporta como antes
        setup(); addCtl(VC_BUTTON, PI_A, 0.5f, 0.5f, 0.07f);
        { SDL_Event e; memset(&e, 0, sizeof e); e.tfinger.x = 0.5f; e.tfinger.y = 0.5f;
          e.type = SDL_FINGERDOWN; handleEvent(e); e.tfinger.x = 0.52f; e.type = SDL_FINGERMOTION; handleEvent(e); e.type = SDL_FINGERUP; handleEvent(e); }
        CHECK(rt()->ptr.size() == 3 && rt()->ptr[0][0] == 'D' && rt()->ptr[1][0] == 'M' && rt()->ptr[2][0] == 'U', ("15g: dedo = pulsar, arrastrar, soltar -> " + ptrs()).c_str());
        rt()->ptr.clear();
        { SDL_Event e; memset(&e, 0, sizeof e); e.tfinger.x = 0.4f; e.tfinger.y = 0.4f; e.type = SDL_FINGERDOWN; handleEvent(e); }
        btn(100, SDL_CONTROLLER_BUTTON_A, true);
        CHECK(rt()->ptr.size() == 3 && rt()->ptr[1][0] == 'U' && rt()->ptr[2] == "D 120,160", ("15g: un boton virtual pulsado le quita el puntero al dedo -> " + ptrs()).c_str());
        { SDL_Event e; memset(&e, 0, sizeof e); e.tfinger.x = 0.4f; e.tfinger.y = 0.4f; e.type = SDL_FINGERUP; handleEvent(e); }
        CHECK(rt()->ptr.size() == 3, "15g: soltar el dedo desplazado no suelta el toque del boton");
        btn(100, SDL_CONTROLLER_BUTTON_A, false);

        // 15g2) con el mapeo APAGADO (valor por defecto) el dedo no se suelta solo en cada fotograma: pulsar, arrastrar y soltar llegan tal cual
        setup(); gCfg.tmOn = false; rt()->ptr.clear();
        { SDL_Event e; memset(&e, 0, sizeof e); e.tfinger.x = 0.5f; e.tfinger.y = 0.5f; e.type = SDL_FINGERDOWN; handleEvent(e);
          tick(5);
          CHECK(rt()->ptr.size() == 1 && rt()->ptr[0][0] == 'D', ("15g2: con el mapeo apagado el dedo sigue pulsado tras varios fotogramas -> " + ptrs()).c_str());
          e.tfinger.x = 0.55f; e.type = SDL_FINGERMOTION; handleEvent(e); tick(5);
          CHECK(rt()->ptr.size() == 2 && rt()->ptr[1][0] == 'M', ("15g2: arrastrar es un arrastre, no un pulsar nuevo -> " + ptrs()).c_str());
          e.type = SDL_FINGERUP; handleEvent(e); tick(2);
          CHECK(rt()->ptr.size() == 3 && rt()->ptr[2][0] == 'U' && gTm.mux.active == SRC_NONE, ("15g2: soltar el dedo -> " + ptrs()).c_str()); }

        // 15g3) si el "soltar" llega cuando ya no se esta jugando, el puntero NO se queda pegado (despues los toques llegarian como arrastres sin pulsar)
        setup(); rt()->ptr.clear();
        { SDL_Event e; memset(&e, 0, sizeof e); e.tfinger.x = 0.5f; e.tfinger.y = 0.5f; e.type = SDL_FINGERDOWN; handleEvent(e);
          gScreen = S_LIBRARY; e.type = SDL_FINGERUP; handleEvent(e);
          CHECK(gTm.mux.active == SRC_NONE && rt()->ptr.back()[0] == 'U', ("15g3: soltar fuera del juego libera el puntero -> " + ptrs()).c_str());
          gScreen = S_PLAYING; e.type = SDL_FINGERDOWN; handleEvent(e);
          CHECK(rt()->ptr.back()[0] == 'D', ("15g3: el siguiente toque llega como pulsar -> " + ptrs()).c_str());
          e.type = SDL_FINGERUP; handleEvent(e); }

        // 15g4) con el mapeo apagado, lo que SI es del mapeo (un boton virtual pulsado) se sigue soltando al apagarlo
        setup(); addCtl(VC_BUTTON, PI_A, 0.5f, 0.5f, 0.07f); rt()->ptr.clear();
        btn(100, SDL_CONTROLLER_BUTTON_A, true); gCfg.tmOn = false; tick(1);
        CHECK(rt()->ptr.size() == 2 && rt()->ptr[1][0] == 'U' && !gTm.anyActive(), ("15g4: apagar el mapeo suelta el boton virtual -> " + ptrs()).c_str());

        // 15h) abrir el menu (+ y -) suelta todo lo que el mapeo tuviera pulsado
        setup(); addCtl(VC_BUTTON, PI_A, 0.5f, 0.5f, 0.07f);
        btn(100, SDL_CONTROLLER_BUTTON_A, true);
        btn(100, SDL_CONTROLLER_BUTTON_START, true); btn(100, SDL_CONTROLLER_BUTTON_BACK, true);
        CHECK(gScreen == S_INGAME && rt()->ptr.back().compare(0, 2, "U ") == 0, ("15h: abrir el menu suelta el toque -> " + ptrs()).c_str());
        btn(100, SDL_CONTROLLER_BUTTON_START, false); btn(100, SDL_CONTROLLER_BUTTON_BACK, false); btn(100, SDL_CONTROLLER_BUTTON_A, false);
        gScreen = S_PLAYING;

        // 15i) apagar el mapeo con algo pulsado lo suelta en el siguiente fotograma
        setup(); addCtl(VC_STICK, VS_LEFT, 0.5f, 0.5f, 0.25f);
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 32767); tick(1); gCfg.tmOn = false; tick(1);
        CHECK(rt()->ptr.back().compare(0, 2, "U ") == 0 && !gTm.anyActive(), "15i: desactivar el mapeo suelta el toque");
        axis(100, SDL_CONTROLLER_AXIS_LEFTX, 0);

        // 15j) geometria: normalizado <-> pantalla es reversible con los 4 giros
        bool geomOk = true;
        for (int rot = 0; rot < 4; ++rot) for (double u : {0.0, 0.25, 0.9}) for (double v : {0.1, 0.5, 1.0}) {
            double sx, sy, u2, v2; tmNormToScreen(u, v, 100, 50, 300, 500, rot, sx, sy); tmScreenToNorm(sx, sy, 100, 50, 300, 500, rot, u2, v2);
            if (std::fabs(u - u2) > 1e-9 || std::fabs(v - v2) > 1e-9) geomOk = false;
        }
        CHECK(geomOk, "15j: tmNormToScreen / tmScreenToNorm son inversas (giros 0..3)");
        { // coherente con screenToGame, la funcion que ya usa el dedo
            bool same = true; SDL_Rect d{100, 50, 500, 300};
            for (int rot = 0; rot < 4; ++rot) {
                double sx, sy; tmNormToScreen(0.3, 0.7, d.x, d.y, d.w, d.h, rot, sx, sy);
                int gx, gy; screenToGame((int)sx, (int)sy, d, rot, 1000, 1000, gx, gy);
                if (std::abs(gx - 300) > 3 || std::abs(gy - 700) > 3) same = false;
            }
            CHECK(same, "15j: la posicion dibujada coincide con el punto que recibiria un dedo en el mismo sitio");
        }

        // 15k) persistencia por juego
        setup(); gCfg.tmShow = false; gCfg.tmAlpha = 80; gCfg.cursorStick = CURSOR_LEFT; gCfg.cursorClick = PI_R3; gCfg.cursorSpeed = 8;
        addCtl(VC_BUTTON, PI_ZL, 0.123f, 0.456f, 0.071f); addCtl(VC_STICK, VS_DPAD, 0.2f, 0.8f, 0.15f);
        saveGameConfig("tmsave", gCfg);
        GameConfig lc; loadGameConfig("tmsave", lc);
        CHECK(lc.tmOn && !lc.tmShow && lc.tmAlpha == 80 && lc.cursorStick == CURSOR_LEFT && lc.cursorClick == PI_R3 && lc.cursorSpeed == 8 && lc.tmControls.size() == 2 &&
              lc.tmControls[0].type == VC_BUTTON && lc.tmControls[0].input == PI_ZL && std::fabs(lc.tmControls[0].x - 0.123f) < 0.002f && std::fabs(lc.tmControls[0].r - 0.071f) < 0.002f &&
              lc.tmControls[1].type == VC_STICK && lc.tmControls[1].input == VS_DPAD, "15k: el mapeo se guarda y se recarga por juego");
        { FILE *fo = fopen("./J2MEWiiU_data/config/malo.cfg", "w");
          fprintf(fo, "tmOn=1\ntmAlpha=999\ncursorStick=9\ncursorClick=15\ncursorSpeed=0\ntm0=0,23,500,500,70\ntm1=0,99,500,500,70\ntm2=1,7,500,500,70\ntm3=basura\ntm4=0,0,5000,-5,9999\n"); fclose(fo);
          GameConfig b; loadGameConfig("malo", b);
          CHECK(b.tmAlpha == 100 && b.cursorStick == CURSOR_COUNT - 1 && b.cursorClick == PI_ZR && b.cursorSpeed == 1 && b.tmControls.size() == 2 &&
                b.tmControls[0].input == PI_R3 && b.tmControls[1].type == VC_BUTTON && b.tmControls[1].x == 1.f && b.tmControls[1].y == 0.f && b.tmControls[1].r == 0.4f,
                "15k: valores corruptos se corrigen o se descartan sin romper nada"); }
        GameConfig old; loadGameConfig("viejo", old);
        CHECK(!old.tmOn && old.tmControls.empty(), "15k: una config antigua queda con el mapeo apagado");

        // 15l) menu y plantillas
        setup(); buildTouchMap(); bool hasTm = false;
        for (auto &it : gMenu.items) hasTm |= it.label == "Editar controles en pantalla...";
        CHECK(hasTm && gMenu.items.back().label == "Volver", "15l: el menu del mapeo existe");
        CHECK(gMenu.title == "Mapeo virtual" && gMenu.items[0].label == "Activar mapeo virtual", "15l: el menu se llama 'Mapeo virtual' y trae dentro el interruptor de activar");
        { bool was = gCfg.tmOn; gMenu.items[0].change(0); bool flipped = gCfg.tmOn != was; gMenu.items[0].change(0);
          CHECK(flipped && gCfg.tmOn == was && gMenu.items[0].value() == (was ? "Si" : "No"), "15l: el interruptor activa y desactiva el mapeo desde dentro"); }
        gCfg.tmOn = false; gTmTemplate = 0; tmApplyTemplate(0);
        CHECK(gCfg.tmOn && gCfg.tmControls.size() == 5 && gCfg.tmControls[0].type == VC_STICK && gCfg.tmControls[0].input == VS_LEFT, "15l: plantilla 'Stick izq. + A/B/X/Y'");
        tmApplyTemplate(2);
        CHECK(gCfg.tmControls.empty() && gCfg.cursorStick == CURSOR_RIGHT && gCfg.cursorClick == PI_ZR, "15l: plantilla 'Solo cursor'");
        buildSettings(false); bool hasEntry = false; for (auto &it : gMenu.items) hasEntry |= it.label == "Mapeo virtual...";
        CHECK(hasEntry, "15l: entrada en Ajustes");
        buildInGame(); hasEntry = false; for (auto &it : gMenu.items) hasEntry |= it.label == "Mapeo virtual...";
        CHECK(hasEntry, "15l: entrada en el menu en juego");

        // 15m) editor en pantalla (mando)
        setup(); gCfg.tmOn = false; gSettingsFromInGame = true; gTeSel = -1; openTouchEditor();
        CHECK(gScreen == S_TOUCHEDIT, "15m: se abre el editor");
        btn(100, SDL_CONTROLLER_BUTTON_A, true); btn(100, SDL_CONTROLLER_BUTTON_A, false);
        btn(100, SDL_CONTROLLER_BUTTON_Y, true); btn(100, SDL_CONTROLLER_BUTTON_Y, false);
        CHECK(gCfg.tmControls.size() == 2 && gCfg.tmControls[0].type == VC_BUTTON && gCfg.tmControls[1].type == VC_STICK && gTeSel == 1, "15m: A anade un boton, Y un joystick (queda seleccionado)");
        float x0e = gCfg.tmControls[1].x;
        btn(100, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true); btn(100, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, false);
        CHECK(gCfg.tmControls[1].x > x0e, "15m: la cruceta mueve el control");
        float r0 = gCfg.tmControls[1].r;
        axis(100, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 30000); axis(100, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0);
        CHECK(gCfg.tmControls[1].r > r0, "15m: ZR agranda");
        btn(100, SDL_CONTROLLER_BUTTON_X, true); btn(100, SDL_CONTROLLER_BUTTON_X, false);
        CHECK(gCfg.tmControls[1].input == VS_RIGHT, "15m: X cambia la entrada del joystick");
        btn(100, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, true); btn(100, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, false);
        CHECK(gTeSel == 0, "15m: L elige el control anterior");
        btn(100, SDL_CONTROLLER_BUTTON_X, true); btn(100, SDL_CONTROLLER_BUTTON_X, false);
        CHECK(gCfg.tmControls[0].input == PI_B, "15m: X en un boton pasa a la siguiente entrada");
        { int safety = 0; while ((int)gCfg.tmControls.size() < kMaxVirtualControls && safety++ < 40) teAdd(VC_BUTTON); teAdd(VC_BUTTON);
          CHECK((int)gCfg.tmControls.size() == kMaxVirtualControls, "15m: hay un maximo de controles"); }
        gCfg.tmControls.resize(2); gTeSel = 1;
        btn(100, SDL_CONTROLLER_BUTTON_BACK, true); btn(100, SDL_CONTROLLER_BUTTON_BACK, false);
        CHECK(gCfg.tmControls.size() == 1 && gTeSel == 0, "15m: - borra el control seleccionado");
        // dedo: tocar selecciona y arrastrar mueve
        gCfg.rotation = 0; gCfg.tmControls.clear(); addCtl(VC_BUTTON, PI_A, 0.3f, 0.3f, 0.07f); addCtl(VC_BUTTON, PI_B, 0.7f, 0.7f, 0.07f); gTeSel = -1;
        { SDL_Rect d = gameDest(); double sx, sy; tmNormToScreen(0.7, 0.7, d.x, d.y, d.w, d.h, 0, sx, sy);
          SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_FINGERDOWN; e.tfinger.x = (float)(sx / SW); e.tfinger.y = (float)(sy / SH); handleEvent(e);
          CHECK(gTeSel == 1 && gTeDrag, "15m: tocar un control lo selecciona");
          e.type = SDL_FINGERMOTION; e.tfinger.x += 0.05f; handleEvent(e);
          CHECK(gCfg.tmControls[1].x > 0.7f && std::fabs(gCfg.tmControls[1].y - 0.7f) < 0.01f, "15m: arrastrar con el dedo lo mueve");
          e.type = SDL_FINGERUP; handleEvent(e); CHECK(!gTeDrag, "15m: soltar termina el arrastre");
          e.type = SDL_FINGERDOWN; e.tfinger.x = 0.02f; e.tfinger.y = 0.98f; handleEvent(e); CHECK(gTeSel == -1, "15m: tocar fuera deselecciona"); e.type = SDL_FINGERUP; handleEvent(e); }
        btn(100, SDL_CONTROLLER_BUTTON_B, true); btn(100, SDL_CONTROLLER_BUTTON_B, false);
        CHECK(gScreen == S_TOUCHMAP, "15m: B guarda y vuelve al menu del mapeo");
        GameConfig sv; loadGameConfig("tm", sv);
        CHECK(sv.tmControls.size() == 2, "15m: al salir del editor se guarda en el archivo del juego");

        // 15m2) el panel de instrucciones no tapa el control que se esta colocando
        gCfg.rotation = 0; gCfg.tmControls.clear(); addCtl(VC_BUTTON, PI_A, 0.5f, 0.1f, 0.07f); addCtl(VC_BUTTON, PI_B, 0.5f, 0.9f, 0.07f);
        gTeSel = -1; CHECK(!teLegendAtBottom(), "15m: sin seleccion el panel va arriba");
        gTeSel = 0; CHECK(teLegendAtBottom(), "15m: control arriba -> el panel baja");
        gTeSel = 1; CHECK(!teLegendAtBottom(), "15m: control abajo -> el panel sube");

        // 15n) el dibujo no revienta (con SDL falso) en ninguna combinacion
        setup(); gCfg.cursorStick = CURSOR_RIGHT; addCtl(VC_BUTTON, PI_A, 0.5f, 0.5f, 0.07f); addCtl(VC_STICK, VS_LEFT, 0.2f, 0.8f, 0.15f);
        for (int rot = 0; rot < 4; ++rot) { gCfg.rotation = rot; drawTouchOverlay(gameDest(), false); drawTouchOverlay(gameDest(), true); gScreen = S_TOUCHEDIT; drawTouchEditor(); }
        gRt.reset(); drawTouchEditor();
        CHECK(true, "15n: dibujar overlay y editor (con y sin juego) no falla");

        gScreen = S_LIBRARY; gRt.reset(new FakeRt); gCfg = GameConfig(); gTm.reset();
        system("rm -rf ./J2MEWiiU_data");
    }
    system("rm -rf ./J2MEWiiU_data");
    flushConfigWrites();
    printf(fails ? "FALLOS: %d\n" : "TODO OK\n", fails);
    return fails ? 1 : 0;
}
// huecos que app_main referencia pero esta prueba no ejecuta
void setCldcData(const uint8_t *, size_t) {}
void setExtraImageDecoder(bool (*)(const uint8_t *, size_t, int &, int &, std::vector<uint32_t> &)) {}
