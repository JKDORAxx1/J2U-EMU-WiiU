// Prueba del idioma: traducción, texto sin traducir, guardado y lectura de "lang" en global.cfg.
// Compilar: g++ -std=gnu++17 -DJ2ME_BASE='"/tmp/j2u_i18ntest"' -I../source i18n_test.cpp ../source/i18n.cpp ../source/config.cpp -lpthread
#include <cstdio>
#include <cstdlib>
#include "config.h"
#include "i18n.h"
static int fails = 0;
#define CHECK(c, msg) do { if (c) printf("OK   %s\n", msg); else { printf("MAL  %s\n", msg); ++fails; } } while (0)
int main() {
    int rc = system("rm -rf /tmp/j2u_i18ntest"); (void)rc;
    ensureDirs(); startConfigWriter();
    CHECK(language() == LANG_ES && T("Jugar") == "Jugar", "por defecto: español");
    setLanguage(LANG_EN);
    CHECK(T("Jugar") == "Play" && T("Si") == "Yes" && T("Ajustes") == "Settings", "inglés: traduce");
    CHECK(T("frase que no existe") == "frase que no existe", "sin traducción: se muestra igual");
    CHECK(T("no se pudo borrar el .jar") == "could not delete the .jar", "mensajes de error traducidos");
    setLanguage(LANG_ES);
    CHECK(T("Jugar") == "Jugar", "vuelta a español");
    CHECK(std::string(languageName(LANG_EN)) == "English", "nombre del idioma");
    GlobalConfig g; g.lang = 1; saveGlobalConfig(g); waitConfigWrites();
    GlobalConfig h; CHECK(loadGlobalConfig(h) && h.lang == 1, "lang=1 se guarda y se lee");
    flushConfigWrites();
    printf(fails ? "FALLOS: %d\n" : "todo bien\n", fails);
    return fails != 0;
}
