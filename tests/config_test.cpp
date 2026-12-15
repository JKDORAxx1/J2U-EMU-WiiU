// Pruebas del guardado de ajustes y del escaneo de la biblioteca (primer arranque, migración del tema, sin lecturas de SD al guardar).
// Compilar: g++ -std=gnu++17 -DJ2ME_BASE='"/tmp/j2u_cfgtest"' -I../source config_test.cpp ../source/config.cpp ../source/library.cpp ../source/jar.cpp -lz -lpthread
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#include "config.h"
#include "library.h"

static int fails = 0;
#define CHECK(c, msg) do { if (c) printf("OK   %s\n", msg); else { printf("MAL  %s\n", msg); ++fails; } } while (0)
static std::string slurp(const std::string &p) { std::string t; if (FILE *f = fopen(p.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) t.append(b, n); fclose(f); } return t; }
static bool exists(const std::string &p) { struct stat st; return stat(p.c_str(), &st) == 0; }
static void put(const std::string &p, const std::string &t) { FILE *f = fopen(p.c_str(), "wb"); fwrite(t.data(), 1, t.size(), f); fclose(f); }
static int gSteps = 0, gLastDone = -1, gLastTotal = -1;
static void prog(int d, int t) { ++gSteps; gLastDone = d; gLastTotal = t; }

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--theme")) { GlobalConfig h; loadGlobalConfig(h); printf("%d\n", h.theme); return 0; }
    int rc0 = system("rm -rf /tmp/j2u_cfgtest"); (void)rc0;
    ensureDirs();
    const std::string base = cfgBaseDir();
    startConfigWriter();

    // --- primer arranque: sin ningún archivo
    GlobalConfig g;
    CHECK(!loadGlobalConfig(g), "primer arranque: no hay global.cfg");
    g.theme = 2; g.showHints = false;
    saveGlobalConfig(g);                                   // no debe leer la SD (ya la leyó loadGlobalConfig) y debe escribir
    waitConfigWrites();
    std::string gt = slurp(base + "/config/global.cfg");
    CHECK(gt.find("theme=2") != std::string::npos && gt.find("themeV=2") != std::string::npos, "global.cfg se escribe en el primer guardado");
    CHECK(gt.find("libraryView") == std::string::npos, "global.cfg ya no guarda la vista de la biblioteca");

    // --- migración del tema: ajustes antiguos (sin themeV): 0 Wii U, 1 Switch (quitado), 2 SNES, 3 Wii
    struct { int old, now; } mig[] = {{0, 0}, {1, 0}, {2, 1}, {3, 2}};
    for (auto &m : mig) {
        put(base + "/config/global.cfg", "showHints=1\ntheme=" + std::to_string(m.old) + "\nlibraryView=1\n");
        int rc = system((std::string("./config_test --theme > /tmp/j2u_theme.txt")).c_str()); (void)rc;
        std::string out = slurp("/tmp/j2u_theme.txt");
        CHECK(atoi(out.c_str()) == m.now, ("tema antiguo " + std::to_string(m.old) + " -> " + std::to_string(m.now)).c_str());
    }
    put(base + "/config/global.cfg", "theme=1\nthemeV=2\n");     // ajustes ya nuevos: el 1 es Super Nintendo y no se toca
    { int rc = system("./config_test --theme > /tmp/j2u_theme.txt"); (void)rc; }
    CHECK(atoi(slurp("/tmp/j2u_theme.txt").c_str()) == 1, "ajustes nuevos (themeV=2) no se renumeran");

    // --- guardar ajustes de un juego: crea el archivo y no reescribe si no hay cambios
    GameConfig c;
    CHECK(!loadGameConfig("juego_240x320", c), "juego sin ajustes: no hay archivo");
    CHECK(c.screenWidth == 240 && c.screenHeight == 320, "la resolución se deduce del nombre");
    { GameConfig v; loadGameConfig("nfs_velocity_xyz", v, "com.ea.nfsmw2.MonkeyApp");
      CHECK(v.screenWidth == 640 && v.screenHeight == 360 && v.landscape, "juego conocido (Velocity): arranca en 640x360 horizontal");
      GameConfig n; loadGameConfig("algun_juego_n97_by", n);
      CHECK(n.screenWidth == 640 && n.screenHeight == 360 && n.landscape, "nombre con \"n97\": horizontal 640x360");
      GameConfig q; loadGameConfig("juego_gran97x", q);
      CHECK(q.screenWidth == 240 && q.screenHeight == 320, "\"n97\" dentro de otra palabra no cuenta");
      GameConfig w; loadGameConfig("juego_n97_480x800", w, "com.ea.nfsmw2.MonkeyApp");
      CHECK(w.screenWidth == 480 && w.screenHeight == 800, "una resolución escrita en el nombre manda sobre la tabla");
      GameConfig o; loadGameConfig("otro_juego", o, "com.ejemplo.Otro");
      CHECK(o.screenWidth == 240 && o.screenHeight == 320, "juego desconocido: se queda en 240x320"); }
    c.fpsLimit = 30; c.volume = 70;
    saveGameConfig("juego_240x320", c);
    waitConfigWrites();
    std::string p = base + "/config/juego_240x320.cfg";
    CHECK(exists(p), "el .cfg del juego se crea al guardar");
    struct stat s1; stat(p.c_str(), &s1);
    saveGameConfig("juego_240x320", c);                    // sin cambios
    waitConfigWrites();
    struct stat s2; stat(p.c_str(), &s2);
    CHECK(s1.st_mtime == s2.st_mtime && s1.st_size == s2.st_size, "guardar sin cambios no toca la SD");
    c.volume = 40; saveGameConfig("juego_240x320", c);
    GameConfig d; loadGameConfig("juego_240x320", d);
    CHECK(d.volume == 40 && d.fpsLimit == 30, "lo último guardado se lee enseguida (sin esperar a la SD)");
    waitConfigWrites();
    CHECK(slurp(p).find("volume=40") != std::string::npos, "y acaba en el archivo");

    // --- escaneo de la biblioteca: primer arranque con JAR nuevos
    mkdir((base + "/games").c_str(), 0777);
    for (int i = 0; i < 5; ++i) system(("cp " + std::string(getenv("J2U_TEST_JAR") ? getenv("J2U_TEST_JAR") : "t4/game.jar") + " " + base + "/games/g" + std::to_string(i) + ".jar").c_str());
    gSteps = 0;
    auto v = scanGames(base + "/games", prog);
    CHECK(v.size() == 5, "se leen los 5 JAR");
    CHECK(gLastDone == 5 && gLastTotal == 5 && gSteps >= 2, "el progreso llega a 5/5");
    CHECK(exists(base + "/cache/library.idx"), "library.idx ya está escrito al volver de scanGames (no queda escritura grande en segundo plano)");
    gSteps = 0;
    v = scanGames(base + "/games", prog);
    CHECK(v.size() == 5 && gSteps == 0, "segundo arranque: todo sale de la caché, sin abrir JAR ni avisos");

    // --- borrar un juego no se queda esperando
    GameInfo gi = v[0];
    DeleteReport r = deleteGame(gi);
    CHECK(r.jar, "se borra el juego");
    flushConfigWrites();
    printf(fails ? "FALLOS: %d\n" : "TODO OK\n", fails);
    return fails ? 1 : 0;
}
