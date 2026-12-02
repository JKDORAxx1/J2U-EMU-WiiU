// Anfitrión MIDP: estado compartido entre la VM (nativos de lcdui/rms) y el Runtime.
#pragma once
#include <atomic>
#include <array>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "vm.h"

struct MidpHost {
    int width = 240, height = 320;
    std::vector<uint32_t> frame;                 // último fotograma volcado por el juego (ARGB)
    std::deque<std::array<int, 4>> events;       // cola de eventos hacia Display.poll0()
    std::map<std::string, std::string> appProps; // MANIFEST.MF / .jad
    std::string saveDir;                         // carpeta de RMS de este juego
    bool exitRequested = false;
    std::atomic<int> fpsCap{0};                  // límite de fotogramas/s que el juego puede volcar (0 = sin límite)
    int64_t lastFlushMs = 0;
    uint64_t flushCount = 0;                     // fotogramas volcados por el juego (diagnóstico)
    struct DecodedImg { int w = 0, h = 0; std::vector<uint32_t> px; };
    std::unordered_map<std::string, DecodedImg> imgCache;   // PNG ya decodificados por nombre de recurso
    size_t imgCacheBytes = 0;
    std::function<bool(const uint8_t *, size_t, int &, int &, std::vector<uint32_t> &)> decoder;
    std::string lastNotice;                      // último aviso para mostrar en pantalla (p. ej. imagen que no se pudo cargar)
};

enum MidpEvent { EV_KEY_DOWN = 1, EV_KEY_UP = 2, EV_KEY_REPEAT = 3, EV_PTR_DOWN = 4, EV_PTR_UP = 5, EV_PTR_DRAG = 6,
                 EV_HIDE = 8, EV_SHOW = 9, EV_REPAINT = 11 };

inline MidpHost *midpHost(VM &vm) { return (MidpHost *)vm.host; }
void registerMidpNatives(VM &vm);
void registerMediaNatives(VM &vm);      // media.cpp (audio)
void registerM3GNatives(VM &vm);       // m3g.cpp (JSR-184)
