#include "patches.h"
#include "vm.h"
#include <algorithm>
#include <cstring>

// ---------------------------------------------------------------------------------------------------------------------
// Plants vs Zombies 4.6.0 (EA, "LockedRes 320x480 Touch")
//  1) cc.paint() gira la pantalla 90° EN JAVA en cada fotograma: getRGB por filas + un bucle por píxel (320x480 = 153 600 píxeles,
//     ~3 millones de bytecodes por fotograma, el 94 % de toda la CPU del juego). Se sustituye ese bucle por una operación nativa (0xcf).
//  2) Game.run() espera 166 ms por tick (6 ticks/s) y toda la lógica va POR TICK (no usa el reloj): el juego jamás pasa de 6 fps.
//     Se cambia esa constante (long 166) por el periodo pedido. La velocidad de juego sube en proporción (ver notas).
// ---------------------------------------------------------------------------------------------------------------------
static const uint8_t kPvzRotLoop[88] = {
    0x03, 0x3d, 0x03, 0x3e, 0x1d, 0x2a, 0xb4, 0x00, 0x2e, 0xa2, 0x00, 0x4f, 0xb2, 0x00, 0x23, 0x2a, 0xb4, 0x00, 0x29, 0x03, 0x2a, 0xb4, 0x00, 0x30,
    0x03, 0x1d, 0x2a, 0xb4, 0x00, 0x30, 0x04, 0xb6, 0x00, 0x5a, 0x03, 0x36, 0x04, 0x15, 0x04, 0x2a, 0xb4, 0x00, 0x30, 0xa2, 0x00, 0x27, 0x2a, 0xb4,
    0x00, 0x2e, 0x1d, 0x64, 0x04, 0x64, 0x15, 0x04, 0x2a, 0xb4, 0x00, 0x2e, 0x68, 0x60, 0x3d, 0x2a, 0xb4, 0x00, 0x25, 0x1c, 0x2a, 0xb4, 0x00, 0x29,
    0x15, 0x04, 0x2e, 0x4f, 0x84, 0x04, 0x01, 0xa7, 0xff, 0xd6, 0x84, 0x03, 0x01, 0xa7, 0xff, 0xaf };
static const uint8_t kPvzLongTick[9] = { 5, 0, 0, 0, 0, 0, 0, 0, 0xA6 };   // CONSTANT_Long 166

static std::string lower(std::string s) { for (char &c : s) c = (char)tolower((unsigned char)c); return s; }
static std::string mfValue(const std::string &mf, const std::string &key) {
    size_t p = 0;
    while (p < mf.size()) {
        size_t e = mf.find('\n', p); if (e == std::string::npos) e = mf.size();
        std::string line = mf.substr(p, e - p); while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (lower(line.substr(0, key.size() + 1)) == lower(key) + ":") { std::string v = line.substr(key.size() + 1); size_t b = v.find_first_not_of(' '); return b == std::string::npos ? "" : v.substr(b); }
        p = e + 1;
    }
    return "";
}

bool detectGamePatches(const std::string &manifest, int fpsLimit, GamePatches &p) {
    p = GamePatches();
    if (mfValue(manifest, "MIDlet-Name") == "Plants vs Zombies" && mfValue(manifest, "MIDlet-Vendor") == "Electronic Arts Inc." &&
        mfValue(manifest, "MIDlet-Version") == "4.6.0") {
        p.pvz = true; p.name = "Plants vs Zombies 4.6.0";
        // El tope de fps del menú manda: N fps -> tick de 1000/N ms (de 6 a 60). Auto o sin límite -> ~23 fps.
        if (fpsLimit > 0) p.pvzTickMs = std::max(16, std::min(166, 1000 / fpsLimit));
        else p.pvzTickMs = 43;
        return true;
    }
    return false;
}

bool patchClassBytes(const GamePatches &p, const std::string &cls, std::vector<uint8_t> &b, std::string &log) {
    if (!p.pvz) return false;
    bool changed = false;
    if (cls == "cc") {
        auto it = std::search(b.begin(), b.end(), kPvzRotLoop, kPvzRotLoop + sizeof kPvzRotLoop);
        if (it != b.end()) {
            size_t i = (size_t)(it - b.begin());
            b[i] = 0xcf;                          // giro nativo
            b[i + 1] = 0xa7; b[i + 2] = 0x00; b[i + 3] = 0x57;   // goto +87: salta al final del bucle original (la instrucción siguiente)
            for (size_t k = 4; k < sizeof kPvzRotLoop; ++k) b[i + k] = 0x00;   // nop
            log += "[parche] " + p.name + ": giro de pantalla nativo en cc.paint\n"; changed = true;
        } else log += "[parche] " + p.name + ": NO se encontró el bucle de giro en cc (parche omitido)\n";
    } else if (cls == "Game") {
        auto it = std::search(b.begin(), b.end(), kPvzLongTick, kPvzLongTick + sizeof kPvzLongTick);
        if (it != b.end()) {
            size_t i = (size_t)(it - b.begin());
            b[i + 8] = (uint8_t)p.pvzTickMs;
            log += "[parche] " + p.name + ": tick del juego " + std::to_string(p.pvzTickMs) + " ms (original 166)\n"; changed = true;
        } else log += "[parche] " + p.name + ": NO se encontró el periodo de tick en Game (parche omitido)\n";
    }
    return changed;
}

int pvzRotate(VM &vm, Object *self) {
    static Class *ck = nullptr; static Field *fa, *fe, *ff, *si, *id, *iw, *ih;
    if (!self) return 1;
    if (ck != self->cls) {
        ck = self->cls;
        fa = vm.findField(ck, "a", "[I"); fe = vm.findField(ck, "e", "I"); ff = vm.findField(ck, "f", "I");
        si = vm.findField(ck, "a", "Ljavax/microedition/lcdui/Image;");
        Class *ic = vm.loadClass("javax/microedition/lcdui/Image");
        id = ic ? vm.findField(ic, "data", "[I") : nullptr; iw = ic ? vm.findField(ic, "w", "I") : nullptr; ih = ic ? vm.findField(ic, "h", "I") : nullptr;
    }
    if (!fa || !fe || !ff || !si || !id || !iw || !ih) return 3;
    Value *sf = ifields(self);
    int e = sf[fe->slot].i, f = sf[ff->slot].i;
    Array *dst = (Array *)sf[fa->slot].ref;
    Object *img = si->owner->statics[si->slot].ref;
    if (!dst || !img) return 1;
    Value *im = ifields(img);
    Array *src = (Array *)im[id->slot].ref; int sw = im[iw->slot].i, sh = im[ih->slot].i;
    if (!src) return 1;
    if (e < 0 || f < 0 || f > sw || e > sh || (int64_t)e * f > dst->length || (int64_t)sw * sh > src->length) return 2;
    const uint32_t *s = (const uint32_t *)adata(src); uint32_t *d = (uint32_t *)adata(dst);
    // dst[(e-1-j) + i*e] = src[j*sw + i]  (giro de 90° horario). Por bloques para no recorrer la memoria a saltos largos.
    const int B = 32;
    for (int j0 = 0; j0 < e; j0 += B) {
        int j1 = std::min(e, j0 + B);
        for (int i0 = 0; i0 < f; i0 += B) {
            int i1 = std::min(f, i0 + B);
            for (int i = i0; i < i1; ++i) {
                uint32_t *dr = d + (size_t)i * e + (e - 1);
                for (int j = j0; j < j1; ++j) dr[-j] = s[(size_t)j * sw + i];
            }
        }
    }
    return 0;
}
