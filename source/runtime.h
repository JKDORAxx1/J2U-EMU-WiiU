// Interfaz entre la interfaz de usuario y el motor J2ME.
//
// IMPORTANTE: la Wii U no tiene JVM, así que aquí hace falta un intérprete de bytecode Java (CLDC 1.1)
// más las clases de javax.microedition.* implementadas en nativo. Esa pieza va detrás de esta
// interfaz. Mientras no exista, `PlaceholderRuntime` dibuja un patrón de prueba para poder
// probar menús, resolución, escalado, FPS y salida al TV/GamePad.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "config.h"
#include "library.h"

// Códigos de tecla J2ME estándar (MIDP/Canvas)
enum J2meKey {
    KEY_UP = -1, KEY_DOWN = -2, KEY_LEFT = -3, KEY_RIGHT = -4, KEY_FIRE = -5,
    KEY_SOFT_LEFT = -6, KEY_SOFT_RIGHT = -7,
    KEY_NUM0 = 48, KEY_NUM1, KEY_NUM2, KEY_NUM3, KEY_NUM4, KEY_NUM5, KEY_NUM6, KEY_NUM7, KEY_NUM8, KEY_NUM9,
    KEY_STAR = 42, KEY_POUND = 35
};

class Runtime {
public:
    virtual ~Runtime() {}
    virtual bool start(const GameInfo &game, const GameConfig &cfg) = 0;
    virtual void stop() = 0;
    virtual void pause(bool p) = 0;
    // true = al pausar/reanudar (menú en juego) se avisa al juego con hideNotify()/showNotify(). Por defecto NO: el menú del
    // emulador es una superposición, no una interrupción de la aplicación (ver j2me_runtime.cpp).
    virtual void setNotifyPause(bool) {}
    virtual void resize(int w, int h) = 0;           // cambio de resolución en caliente
    virtual void keyEvent(int j2meKey, bool down) = 0;
    virtual void pointerEvent(int x, int y, bool down) = 0;
    virtual void update() = 0;                       // un paso (se llama a fpsLimit Hz)
    virtual const uint32_t *pixels() const = 0;      // ARGB8888, width()*height()
    virtual int width() const = 0;
    virtual int height() const = 0;
    virtual int currentFpsCap() const { return 0; }      // tope de fps que se aplica ahora al juego (0 = ninguno)
    virtual void setFpsCap(int) {}                       // límite de fps del juego (0 = sin límite)
    virtual uint64_t frameSerial() const { return 0; }   // cambia cuando hay un fotograma nuevo (0 = no se sabe: subir siempre)
    virtual bool isReal() const = 0;                 // false = solo patrón de prueba
    virtual std::string status() const = 0;
    virtual std::string notice() const { return std::string(); }   // último aviso del juego para mostrar en pantalla
    virtual bool loading() const { return false; }   // el juego aún se está cargando (se muestra "Cargando...")
    virtual bool finished() const { return false; }  // el juego terminó (notifyDestroyed / todos los hilos acabaron / error)
    virtual bool stuck() const { return false; }     // stop() no logró detener el hilo del juego: NO se debe destruir este objeto (se abandona)
};

// Librería base CLDC (JAR incrustado). Si no se asigna, createRuntime() devuelve el runtime de prueba.
void setCldcData(const uint8_t *data, size_t size);
// Decodificador de imágenes adicional (JPEG/GIF/BMP...) que puede aportar la interfaz (SDL_image). PNG ya va incluido.
typedef bool (*ImageDecodeFn)(const uint8_t *data, size_t size, int &w, int &h, std::vector<uint32_t> &argb);
void setExtraImageDecoder(ImageDecodeFn fn);

Runtime *createRuntime();
