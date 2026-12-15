// Ajustes globales y por juego.
#pragma once
#include <string>
#include <vector>
void writeFileAsync(const std::string &path, const std::string &content);   // escribe en un hilo aparte (la SD de la Wii U es lenta)
void bootLog(const char *msg);   // anota una etapa del arranque en cache/boot.log (escritura inmediata; solo las primeras ~300 líneas)
void bootLogEnable(bool on);     // apaga/enciende boot.log (cada línea es un fopen/fclose en la SD: se apaga al entrar al bucle principal)
void waitConfigWrites();         // espera a que termine lo que haya en cola, sin detener el hilo (se usa antes de borrar un juego)
void startConfigWriter();   // crea el hilo de escritura (llamar una vez al arrancar, antes del primer guardado)
void writeFileSync(const std::string &path, const std::string &content);   // escribe ya, en el hilo que llama
void flushConfigWrites();   // esperar a las escrituras en segundo plano (llamar antes de salir)

enum ScaleMode { SCALE_FIT = 0, SCALE_INTEGER, SCALE_STRETCH, SCALE_ORIGINAL, SCALE_COUNT };
enum ScreenTarget { TARGET_BOTH = 0, TARGET_TV, TARGET_GAMEPAD, TARGET_COUNT };

// Entradas físicas del Wii U GamePad / Mando Pro que se pueden asignar a una tecla J2ME.
enum PadInput {
    PI_A, PI_B, PI_X, PI_Y, PI_L, PI_R, PI_ZL, PI_ZR,
    PI_UP, PI_DOWN, PI_LEFT, PI_RIGHT, PI_PLUS, PI_MINUS,
    PI_LS_UP, PI_LS_DOWN, PI_LS_LEFT, PI_LS_RIGHT, PI_RS_UP, PI_RS_DOWN, PI_RS_LEFT, PI_RS_RIGHT,
    PI_L3, PI_R3, PI_COUNT
};
enum PadKind { PAD_GAMEPAD = 0, PAD_PRO, PAD_KINDS };

// ---- Mapeo táctil virtual (para juegos que solo responden al toque de pantalla) ----
// Un control virtual es un círculo "flotante" sobre la imagen del juego. Hace que el mando TOQUE la pantalla del juego:
//  - VC_BUTTON: mientras se mantiene la entrada del mando (input = PadInput) hay un toque en el centro del círculo.
//  - VC_STICK : un stick (o la cruceta) arrastra el toque desde el centro hacia donde se inclina (input = VcStickSrc).
// Posición y radio son fracciones de la imagen del juego (sin girar), así no dependen de la resolución ni del giro.
enum VcType { VC_BUTTON = 0, VC_STICK, VC_TYPE_COUNT };
enum VcStickSrc { VS_LEFT = 0, VS_RIGHT, VS_DPAD, VS_COUNT };
enum CursorStick { CURSOR_OFF = 0, CURSOR_LEFT, CURSOR_RIGHT, CURSOR_COUNT };
static const int kMaxVirtualControls = 24;
struct VirtualControl {
    int type = VC_BUTTON;
    int input = PI_A;               // botón: PadInput; stick: VcStickSrc
    float x = 0.5f, y = 0.5f;       // centro: 0..1 sobre el ancho / alto del juego
    float r = 0.07f;                // radio: fracción del lado MENOR del juego (0.02 .. 0.40)
};
// Entradas que se pueden usar como botón táctil (las direcciones de los sticks no: para eso está el joystick).
inline bool isTouchButtonInput(int pi) { return (pi >= PI_A && pi <= PI_MINUS) || pi == PI_L3 || pi == PI_R3; }

// key[mando][entrada] = código de tecla J2ME (0 = sin asignar)
struct KeyMap {
    int key[PAD_KINDS][PI_COUNT];
    KeyMap();
    void reset();
};

struct GameConfig {
    int screenWidth = 240;        // resolución virtual J2ME
    int screenHeight = 320;
    bool landscape = false;       // orientación (horizontal = ancho > alto; se recuerda en resoluciones cuadradas)
    int scaleMode = SCALE_FIT;
    bool keepAspect = true;
    bool filter = false;          // filtrado bilineal
    int target = TARGET_BOTH;     // dónde mostrar el juego
    int tvZoom = 100;             // % de zoom en TV
    int padZoom = 100;            // % de zoom en GamePad
    bool showFps = false;
    int rotation = 0;             // giro de la imagen en cuartos de vuelta horario: 0, 90, 180, 270 grados
    int fpsLimit = -1;            // -1 = Auto (el emulador mide el juego y decide), 0 = sin límite, N = tope de fps del juego
    int fontSmall = 12, fontMedium = 14, fontLarge = 18;
    bool fontAA = true;
    bool touchInput = true;       // pantalla táctil del GamePad como puntero
    int backgroundColor = 0x000000;
    int volume = 100;             // volumen del audio (0..100)
    int midletIndex = 0;          // qué MIDlet del JAR se ejecuta (0 = MIDlet-1); solo importa en paquetes con varios juegos
    bool notifyPause = false;     // avisar al juego (hideNotify/showNotify) al abrir/cerrar el menú en juego (por defecto no)
    // Mapeo táctil virtual (por juego)
    bool tmOn = false;            // activo: las entradas asignadas dejan de enviar teclas y tocan la pantalla
    bool tmShow = true;           // dibujar los controles sobre el juego
    int tmAlpha = 60;             // opacidad de los controles (20..100 %)
    int cursorStick = CURSOR_OFF; // stick que mueve el cursor libre (sin controles hace falta solo esto)
    int cursorClick = PI_ZR;      // entrada que "hace clic" con el cursor
    int cursorSpeed = 5;          // velocidad del cursor (1..10)
    std::vector<VirtualControl> tmControls;
    KeyMap keymap;                // mapeo de botones (por mando)
};

struct GlobalConfig {
    bool showHints = true;
    bool audioFollow = true;      // el sonido sale solo por la pantalla elegida en "Mostrar en" (TV o GamePad)
    bool navSound = true;         // sonido al moverse por los menús y la biblioteca
    int theme = 0;                // índice del tema de color (0 = Wii U, 1 = Super Nintendo, 2 = Wii)
    int lang = 0;                 // idioma de la interfaz: 0 = Español, 1 = English (ver i18n.h)
    int ftpPort = 0;              // puerto del servidor FTP: 0 = automático (prueba 21, 2121 y 5000); otro valor = solo ese puerto
    KeyMap keymap;                // mapeo predeterminado para los juegos sin mapeo propio
};

std::string cfgBaseDir();
// midletClass (opcional): clase principal del MIDlet-1; si el juego aún no tiene ajustes, sirve para elegir la resolución que necesita.
bool loadGameConfig(const std::string &id, GameConfig &c, const std::string &midletClass = std::string());
bool saveGameConfig(const std::string &id, const GameConfig &c);
bool deleteGameConfig(const std::string &id);          // borra config/<id>.cfg (y olvida lo escrito para poder recrearlo)
bool loadGlobalConfig(GlobalConfig &c);
bool saveGlobalConfig(const GlobalConfig &c);
void ensureDirs();

// Presets de resolución habituales en J2ME
struct ResPreset { int w, h; };
extern const ResPreset RES_PRESETS[];
extern const int RES_PRESET_COUNT;
