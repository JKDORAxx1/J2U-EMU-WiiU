// Biblioteca de juegos: escanea games/*.jar y lee nombre + icono del manifiesto.
#pragma once
#include <string>
#include <vector>
#include <cstdint>

struct GameInfo {
    std::string id;            // nombre de archivo sin extensión (clave de config)
    std::string path;          // ruta del .jar
    std::string name;          // MIDlet-Name
    std::string vendor;
    std::string version;
    std::string midletClass;   // clase principal del MIDlet-1
    // Todos los MIDlets del JAR (MIDlet-1, MIDlet-2...): hay paquetes con varios juegos (p. ej. Hot Pursuit + Shift). El primero es midletClass.
    struct Midlet { std::string name, cls; };
    std::vector<Midlet> midlets;
    std::vector<uint8_t> iconPng;  // bytes PNG del icono (vacío si no hay)
};

// Resultado de eliminar un juego. Si el .jar no se pudo borrar NO se toca nada más (ok = false, jar = false).
struct DeleteReport {
    bool ok = false;          // el juego quedó eliminado por completo
    bool jar = false;         // se borró el .jar
    bool jad = false;         // había un .jad y se borró
    bool config = false;      // se borró config/<id>.cfg
    bool log = false;         // se borró cache/<id>.log
    int saveFiles = 0;        // archivos borrados de saves/<id>/ (partidas guardadas / RMS)
    std::string error;        // motivo si ok = false
};
// Borra el juego y TODO lo suyo: .jar (+ .jad), ajustes (config), registro (cache/<id>.log) y partidas (saves/<id>/).
DeleteReport deleteGame(const GameInfo &g);

// Aviso de avance mientras se leen JAR nuevos (hecho, total). Lo llama scanGames en el hilo que lo invoca; sirve para redibujar un aviso de espera.
typedef void (*ScanProgressFn)(int done, int total);
std::vector<GameInfo> scanGames(const std::string &dir, ScanProgressFn progress = nullptr);
bool loadGameInfo(const std::string &jarPath, GameInfo &out);
