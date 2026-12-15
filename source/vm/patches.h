// Parches por juego (1.4.5). Se activan solo si el JAR coincide EXACTAMENTE con la versión conocida: manifest + bytes del código.
#pragma once
#include <string>
#include <vector>
#include <cstdint>
struct VM; struct Object;

struct GamePatches {
    bool pvz = false;        // Plants vs Zombies 4.6.0 (EA, 320x480 táctil)
    int pvzTickMs = 43;      // periodo de cada "tick" del juego en ms (el original usa 166 = 6 ticks/s)
    std::string name;        // nombre para el registro
};

// Decide qué parches aplican según el manifest del JAR. fpsLimit: tope de fps elegido en el menú (-1 = Auto, 0 = sin límite).
bool detectGamePatches(const std::string &manifest, int fpsLimit, GamePatches &p);
// Modifica los bytes de una clase antes de cargarla (mismo tamaño, solo si encuentra el patrón exacto). Devuelve true si cambió algo.
bool patchClassBytes(const GamePatches &p, const std::string &cls, std::vector<uint8_t> &bytes, std::string &log);
// Operación 0xcf del intérprete: giro de 90° de la pantalla del juego (el bucle Java que sustituye). 0 = bien, 1 = null, 2 = índice fuera, 3 = no aplica.
int pvzRotate(VM &vm, Object *self);
