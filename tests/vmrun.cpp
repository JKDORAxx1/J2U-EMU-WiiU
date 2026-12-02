// Ejecuta main() de una clase Java con la VM en el PC (sin MIDP). uso: vmrun <cldc.bin> <app.jar> <Clase>
#include "../source/vm/vm.h"
#include <cstdio>
#include <memory>
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    FILE *f = fopen(argv[1], "rb"); if (!f) return 2;
    static std::vector<uint8_t> cldc; uint8_t buf[8192]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) cldc.insert(cldc.end(), buf, buf + n);
    fclose(f);
    VM vm;
    auto lib = std::make_shared<Jar>(); if (!lib->openRef(cldc.data(), cldc.size())) return 3;
    auto app = std::make_shared<Jar>(); if (!app->open(argv[2])) return 3;
    vm.jars.push_back(lib); vm.jars.push_back(app);
    vm.output = [](const std::string &s, bool) { fputs(s.c_str(), stdout); };
    vm.props["microedition.platform"] = "J2ME Wii U";
    if (!vm.boot()) { fprintf(stderr, "boot: %s\n", vm.lastError.c_str()); return 4; }
    std::string cls = argv[3]; for (char &c : cls) if (c == '.') c = '/';
    Value a; a.l = 0; a.ref = nullptr;
    if (!vm.spawnStatic(cls, "main", "([Ljava/lang/String;)V", {a})) { fprintf(stderr, "spawn: %s\n", vm.lastError.c_str()); return 5; }
    while (vm.tick(60000)) { if (!vm.anyRunnable()) { int64_t w = vm.nextWakeMs(); if (w < 0) break; } }
    fflush(stdout);
}
