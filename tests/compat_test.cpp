// Pruebas de compatibilidad: PNG entrelazado (Adam7) y JAR con varios MIDlets. Uso: compat_test <carpeta con los archivos de make_fixtures.py>
#include "library.h"
#include "vm/png.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
static int fails = 0;
#define CHECK(c, msg) do { if (c) printf("OK   %s\n", msg); else { printf("MAL  %s\n", msg); ++fails; } } while (0)
int main(int argc, char **argv) {
    std::string dir = argc > 1 ? argv[1] : "compat/out";
    std::ifstream f(dir + "/adam7.png", std::ios::binary); std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    int w = 0, h = 0; std::vector<uint32_t> px;
    CHECK(decodePng(b.data(), b.size(), w, h, px) && w == 13 && h == 11, "PNG entrelazado Adam7: se decodifica");
    std::ifstream t(dir + "/adam7.txt"); std::string tok; size_t i = 0; bool same = px.size() == 143;
    while (t >> tok && same) same = i < px.size() && px[i++] == (uint32_t)strtoul(tok.c_str(), nullptr, 16);
    CHECK(same && i == 143, "PNG entrelazado: los píxeles coinciden con los originales");
    GameInfo g;
    CHECK(loadGameInfo(dir + "/pack2.jar", g) && g.midlets.size() == 2, "JAR con dos MIDlets: se leen los dos");
    CHECK(g.midletClass == "com.ej.Uno" && g.midlets[1].cls == "com.ej.Dos" && g.midlets[1].name == "Segundo", "clases y nombres (con línea continuada del manifiesto)");
    printf(fails ? "FALLOS: %d\n" : "todo bien\n", fails);
    return fails != 0;
}
