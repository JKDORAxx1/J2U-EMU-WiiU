// Lector mínimo de ZIP/JAR (solo central directory + inflate raw con zlib).
#pragma once
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cstdio>

struct JarEntry { uint32_t localOffset, compSize, size; uint16_t method; };

class Jar {
public:
    Jar() = default;
    ~Jar();
    Jar(const Jar &) = delete;
    Jar &operator=(const Jar &) = delete;
    bool open(const std::string &path);            // lee el JAR completo en memoria (para ejecutar el juego)
    bool openLazy(const std::string &path);        // solo lee el índice (final del archivo); cada entrada se lee del disco al pedirla.
                                                   // Es lo que usa la biblioteca: antes se leían TODOS los JAR enteros solo para sacar nombre e icono.
    bool openMem(const uint8_t *p, size_t n);      // JAR en memoria (copia)
    bool openRef(const uint8_t *p, size_t n);      // JAR en memoria SIN copia: el bloque debe vivir más que el Jar
    bool has(const std::string &name) const { return entries.count(name) != 0; }
    bool read(const std::string &name, std::vector<uint8_t> &out) const;
    std::vector<std::string> names() const;
private:
    bool index();
    bool parseCentral(const uint8_t *cd, size_t cdLen, uint32_t count);
    const uint8_t *base() const { return ext ? ext : data.data(); }
    size_t size() const { return ext ? extSize : data.size(); }
    std::vector<uint8_t> data;                 // el JAR completo en memoria (modo open/openMem)
    const uint8_t *ext = nullptr;              // o un bloque externo sin copiar (openRef)
    size_t extSize = 0;
    FILE *fp = nullptr;                        // modo perezoso: archivo abierto
    uint64_t fileLen = 0;
    std::map<std::string, JarEntry> entries;
};

// Atributos de META-INF/MANIFEST.MF y del .jad
std::map<std::string, std::string> parseManifest(const std::vector<uint8_t> &raw);
