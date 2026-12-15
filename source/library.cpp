#include "library.h"
#include "config.h"
#include "jar.h"
#include <algorithm>
#include <dirent.h>
#include <map>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

static std::string trim(std::string s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.erase(0, 1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
    return s;
}

bool loadGameInfo(const std::string &jarPath, GameInfo &g) {
    Jar jar;
    if (!jar.openLazy(jarPath)) return false;      // solo el índice: no se lee el JAR entero
    g.path = jarPath;
    size_t sl = jarPath.find_last_of("/\\");
    std::string file = sl == std::string::npos ? jarPath : jarPath.substr(sl + 1);
    size_t dot = file.rfind('.');
    g.id = dot == std::string::npos ? file : file.substr(0, dot);
    g.name = g.id;

    std::vector<uint8_t> mf;
    if (!jar.read("META-INF/MANIFEST.MF", mf)) return true;   // sin manifiesto: se usa el nombre del archivo
    auto m = parseManifest(mf);
    if (m.count("MIDlet-Name") && !m["MIDlet-Name"].empty()) g.name = m["MIDlet-Name"];
    if (m.count("MIDlet-Vendor")) g.vendor = m["MIDlet-Vendor"];
    if (m.count("MIDlet-Version")) g.version = m["MIDlet-Version"];

    // MIDlet-1: nombre, icono, clase
    std::string icon;
    if (m.count("MIDlet-1")) {
        const std::string &v = m["MIDlet-1"];
        size_t a = v.find(','), b = a == std::string::npos ? a : v.find(',', a + 1);
        if (a != std::string::npos && b != std::string::npos) {
            icon = trim(v.substr(a + 1, b - a - 1));
            g.midletClass = trim(v.substr(b + 1));
        }
    }
    for (int i = 1; i <= 16; ++i) {                          // MIDlet-1 .. MIDlet-16: nombre, icono, clase
        auto it = m.find("MIDlet-" + std::to_string(i));
        if (it == m.end()) { if (i == 1) continue; break; }
        const std::string &v = it->second;
        size_t a = v.find(','), b = a == std::string::npos ? a : v.find(',', a + 1);
        if (a == std::string::npos || b == std::string::npos) continue;
        GameInfo::Midlet md; md.name = trim(v.substr(0, a)); md.cls = trim(v.substr(b + 1));
        if (md.cls.empty()) continue;
        if (md.name.empty()) md.name = md.cls;
        g.midlets.push_back(md);
    }
    if (icon.empty() && m.count("MIDlet-Icon")) icon = trim(m["MIDlet-Icon"]);
    if (!icon.empty()) {
        if (icon[0] == '/') icon.erase(0, 1);
        jar.read(icon, g.iconPng);
    }
    return true;
}

// ----------------------------------------------------------------------------- caché de la biblioteca
// cache/library.idx guarda nombre, datos e icono de cada JAR junto con su tamaño y fecha. Al recargar solo se abren los JAR
// nuevos o modificados: con cientos de juegos pasa de varios segundos (leer toda la SD) a una fracción de segundo.
struct CacheEntry { uint64_t size = 0; int64_t mtime = 0; GameInfo g; };
static const uint32_t kCacheVersion = 3;     // 3: guarda la lista de MIDlets del JAR

static void putU32(std::string &o, uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back((char)((v >> (8 * i)) & 255)); }
static void putU64(std::string &o, uint64_t v) { putU32(o, (uint32_t)v); putU32(o, (uint32_t)(v >> 32)); }
static void putStr(std::string &o, const std::string &s) { putU32(o, (uint32_t)s.size()); o += s; }

struct Reader {
    const std::string &d; size_t p = 0; bool ok = true;
    explicit Reader(const std::string &s) : d(s) {}
    uint32_t u32() { if (p + 4 > d.size()) { ok = false; return 0; } uint32_t v = 0; for (int i = 0; i < 4; ++i) v |= (uint32_t)(uint8_t)d[p + i] << (8 * i); p += 4; return v; }
    uint64_t u64() { uint64_t lo = u32(); uint64_t hi = u32(); return lo | (hi << 32); }
    std::string str(uint32_t maxLen = 1u << 20) {
        uint32_t n = u32();
        if (!ok || n > maxLen || p + n > d.size()) { ok = false; return std::string(); }
        std::string s = d.substr(p, n); p += n; return s;
    }
};

static std::string cachePath() { return cfgBaseDir() + "/cache/library.idx"; }

static std::map<std::string, CacheEntry> readCache() {
    std::map<std::string, CacheEntry> m;
    std::string data;
    if (FILE *f = fopen(cachePath().c_str(), "rb")) {
        char buf[16384]; size_t n;
        while ((n = fread(buf, 1, sizeof buf, f)) > 0) data.append(buf, n);
        fclose(f);
    }
    if (data.size() < 12 || data.compare(0, 4, "J2UL") != 0) return m;
    Reader r(data);
    r.p = 4;
    if (r.u32() != kCacheVersion) return m;
    uint32_t count = r.u32();
    for (uint32_t i = 0; i < count && r.ok; ++i) {
        CacheEntry e;
        std::string fname = r.str(1024);
        e.size = r.u64(); e.mtime = (int64_t)r.u64();
        e.g.name = r.str(); e.g.vendor = r.str(); e.g.version = r.str(); e.g.midletClass = r.str();
        uint32_t nm = r.u32();
        if (nm > 32) { r.ok = false; break; }
        for (uint32_t k = 0; k < nm && r.ok; ++k) { GameInfo::Midlet md; md.name = r.str(1024); md.cls = r.str(1024); e.g.midlets.push_back(md); }
        std::string icon = r.str(4u << 20);
        if (!r.ok) break;
        e.g.iconPng.assign(icon.begin(), icon.end());
        m[fname] = std::move(e);
    }
    if (!r.ok) m.clear();                                    // archivo dañado: se ignora y se vuelve a crear
    return m;
}

static void writeCache(const std::vector<std::pair<std::string, CacheEntry>> &v) {
    std::string o = "J2UL";
    putU32(o, kCacheVersion);
    putU32(o, (uint32_t)v.size());
    for (auto &kv : v) {
        putStr(o, kv.first);
        putU64(o, kv.second.size); putU64(o, (uint64_t)kv.second.mtime);
        putStr(o, kv.second.g.name); putStr(o, kv.second.g.vendor); putStr(o, kv.second.g.version); putStr(o, kv.second.g.midletClass);
        putU32(o, (uint32_t)kv.second.g.midlets.size());
        for (auto &md : kv.second.g.midlets) { putStr(o, md.name); putStr(o, md.cls); }
        putU32(o, (uint32_t)kv.second.g.iconPng.size());
        o.append((const char *)kv.second.g.iconPng.data(), kv.second.g.iconPng.size());
    }
    // Se escribe AQUÍ, no en segundo plano: quien llama ya muestra un aviso de espera. Antes esta escritura (puede pesar cientos de KB por
    // los iconos) corría en el hilo de ajustes y, justo después del primer arranque, cualquier lectura de la SD de la interfaz
    // (guardar ajustes, pulsar Jugar) se quedaba esperando a que terminara: parecía que el emulador se congelaba.
    writeFileSync(cachePath(), o);
}

std::vector<GameInfo> scanGames(const std::string &dir, ScanProgressFn progress) {
    std::vector<GameInfo> v;
    DIR *d = opendir(dir.c_str());
    if (!d) return v;
    bootLog("scanGames: leyendo cache");
    std::map<std::string, CacheEntry> old = readCache();

    // Primera pasada: solo nombres, tamaños y fechas (rápido). Así se sabe cuántos JAR hay que abrir y se puede mostrar el avance.
    struct Item { std::string fname, path; uint64_t size; int64_t mtime; bool cached; };
    std::vector<Item> items;
    int toRead = 0;
    while (dirent *e = readdir(d)) {
        size_t n = strlen(e->d_name);
        if (n < 5 || strcasecmp(e->d_name + n - 4, ".jar") != 0) continue;
        Item it;
        it.fname = e->d_name; it.path = dir + "/" + it.fname;
        struct stat st;
        if (stat(it.path.c_str(), &st) != 0) continue;
        it.size = (uint64_t)st.st_size; it.mtime = (int64_t)st.st_mtime;
        auto c = old.find(it.fname);
        it.cached = c != old.end() && c->second.size == it.size && c->second.mtime == it.mtime;
        if (!it.cached) ++toRead;
        items.push_back(std::move(it));
    }
    closedir(d);
    bootLog(("scanGames: " + std::to_string(items.size()) + " JAR, " + std::to_string(toRead) + " por leer").c_str());

    // Segunda pasada: los JAR sin cambios salen de la caché; los nuevos o modificados se abren (solo su índice).
    std::vector<std::pair<std::string, CacheEntry>> fresh;
    bool changed = false;
    int done = 0;
    if (progress && toRead) progress(0, toRead);
    for (Item &it : items) {
        CacheEntry ce;
        ce.size = it.size; ce.mtime = it.mtime;
        if (it.cached) {
            ce.g = std::move(old[it.fname].g);              // sin abrir el JAR
            ce.g.path = it.path;
            size_t dot = it.fname.rfind('.');
            ce.g.id = it.fname.substr(0, dot);
        } else {
            changed = true;
            const bool ok = loadGameInfo(it.path, ce.g);
            ++done;
            if (progress) progress(done, toRead);
            if (!ok) { bootLog(("  JAR no valido: " + it.fname).c_str()); continue; }
        }
        v.push_back(ce.g);
        fresh.emplace_back(it.fname, std::move(ce));
    }
    if (fresh.size() != old.size()) changed = true;         // se añadió o quitó algún juego
    bootLog(("scanGames: fin, " + std::to_string(v.size()) + " juegos").c_str());
    if (changed) writeCache(fresh);
    std::sort(v.begin(), v.end(), [](const GameInfo &a, const GameInfo &b) {
        return strcasecmp(a.name.c_str(), b.name.c_str()) < 0; });
    return v;
}

// ----------------------------------------------------------------------------- eliminar un juego
static bool fileExists(const std::string &p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0;
}

// Borra una carpeta y todo lo que contiene (sin seguir enlaces). Devuelve cuántos archivos se borraron; false si algo falló.
static bool removeTree(const std::string &path, int &files, int depth = 0) {
    struct stat st;
    if (lstat(path.c_str(), &st) != 0) return true;            // ya no existe
    if (!S_ISDIR(st.st_mode)) { if (remove(path.c_str()) != 0) return false; ++files; return true; }
    if (depth > 8) return false;                               // protección: estructura absurda
    bool ok = true;
    if (DIR *d = opendir(path.c_str())) {
        std::vector<std::string> names;
        while (dirent *e = readdir(d)) {
            std::string n = e->d_name;
            if (n != "." && n != "..") names.push_back(n);
        }
        closedir(d);
        for (auto &n : names) ok = removeTree(path + "/" + n, files, depth + 1) && ok;
    }
    return rmdir(path.c_str()) == 0 && ok;
}

// El id sale del nombre del archivo; nunca debe poder apuntar fuera de su carpeta (p. ej. un "..jar" daría id "." = toda la carpeta saves).
static bool safeId(const std::string &id) {
    return !id.empty() && id != "." && id != ".." && id.find('/') == std::string::npos && id.find('\\') == std::string::npos;
}

DeleteReport deleteGame(const GameInfo &g) {
    DeleteReport r;
    if (!safeId(g.id) || g.path.empty()) { r.error = "identificador de juego no valido"; return r; }

    // 1) El .jar primero: si no se puede borrar (tarjeta protegida, archivo en uso...) no se pierde nada más.
    if (fileExists(g.path) && remove(g.path.c_str()) != 0) { r.error = "no se pudo borrar el .jar"; return r; }
    r.jar = true;

    // 2) El .jad con el mismo nombre (si lo hay)
    if (g.path.size() > 4) {
        std::string base = g.path.substr(0, g.path.size() - 4);
        for (const char *ext : {".jad", ".JAD", ".Jad"})
            if (fileExists(base + ext) && remove((base + ext).c_str()) == 0) r.jad = true;
    }

    // 3) Ajustes, registro y partidas guardadas
    waitConfigWrites();                                      // un ajuste recién cambiado puede estar aún en cola: que exista antes de contarlo y borrarlo
    const std::string base = cfgBaseDir();
    r.config = fileExists(base + "/config/" + g.id + ".cfg");
    bool cfgOk = deleteGameConfig(g.id);
    r.log = fileExists(base + "/cache/" + g.id + ".log");
    bool logOk = !r.log || remove((base + "/cache/" + g.id + ".log").c_str()) == 0;
    bool savesOk = removeTree(base + "/saves/" + g.id, r.saveFiles);

    r.ok = cfgOk && logOk && savesOk;
    if (!r.ok) r.error = !savesOk ? "no se pudieron borrar todas las partidas guardadas" : !cfgOk ? "no se pudieron borrar los ajustes" : "no se pudo borrar el registro";
    return r;
}
