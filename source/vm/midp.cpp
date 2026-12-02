// Nativos de MIDP: gráficos (rasterizador por software), eventos, imágenes, RMS.
#include "midp.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include "font6x12.h"

#define NAT(sig) vm.natives[sig] = [](VM &vm, Thread &t, Value *a, Value *r) -> void
#define UNUSED (void)vm; (void)t; (void)a; (void)r

static inline void retI(Value *r, int32_t v) { r->l = 0; r->i = v; }
static inline void retRef(Value *r, Object *o) { r->l = 0; r->ref = o; }

// ----------------------------------------------------------------------------- rasterizador
static inline uint32_t blend(uint32_t dst, uint32_t src) {
    uint32_t a = src >> 24;
    if (a == 255) return src;
    if (a == 0) return dst;
    uint32_t ia = 255 - a;
    uint32_t rb = (((src & 0xFF00FF) * a + (dst & 0xFF00FF) * ia) >> 8) & 0xFF00FF;
    uint32_t g = (((src & 0x00FF00) * a + (dst & 0x00FF00) * ia) >> 8) & 0x00FF00;
    return 0xFF000000u | rb | g;
}

struct Surf {
    uint32_t *px; int w, h, cx0, cy0, cx1, cy1;
    void clampClip() {
        if (cx0 < 0) cx0 = 0;
        if (cy0 < 0) cy0 = 0;
        if (cx1 > w) cx1 = w;
        if (cy1 > h) cy1 = h;
    }
    inline void put(int x, int y, uint32_t c) {
        if (x >= cx0 && x < cx1 && y >= cy0 && y < cy1) px[(size_t)y * w + x] = blend(px[(size_t)y * w + x], c);
    }
};

static bool mkSurf(VM &vm, Thread &t, Value *a, Surf &s) {
    Array *arr = (Array *)a[0].ref;
    if (!arr) { vm.throwNew(t, "java/lang/NullPointerException"); return false; }
    s.px = (uint32_t *)adata(arr);
    s.w = a[1].i; s.h = a[2].i;
    s.cx0 = a[3].i; s.cy0 = a[4].i; s.cx1 = a[5].i; s.cy1 = a[6].i;
    if ((int64_t)s.w * s.h > arr->length) { vm.throwNew(t, "java/lang/ArrayIndexOutOfBoundsException"); return false; }
    s.clampClip();
    return true;
}

static void fillRectPx(Surf &s, int x, int y, int rw, int rh, uint32_t c) {
    int x0 = std::max(x, s.cx0), y0 = std::max(y, s.cy0);
    int x1 = (int)std::min<int64_t>((int64_t)x + rw, s.cx1), y1 = (int)std::min<int64_t>((int64_t)y + rh, s.cy1);
    if (x0 >= x1 || y0 >= y1) return;
    bool opaque = (c >> 24) == 255;
    for (int j = y0; j < y1; ++j) {
        uint32_t *row = s.px + (size_t)j * s.w;
        if (opaque) for (int i = x0; i < x1; ++i) row[i] = c;
        else for (int i = x0; i < x1; ++i) row[i] = blend(row[i], c);
    }
}

void registerMidpNatives(VM &vm) {
    const std::string G = "javax/microedition/lcdui/Graphics.";
    NAT("javax/microedition/lcdui/Graphics.clear0([II)V") {
        UNUSED; Array *arr = (Array *)a[0].ref; if (!arr) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        uint32_t *p = (uint32_t *)adata(arr); for (int i = 0; i < arr->length; ++i) p[i] = (uint32_t)a[1].i;
    };
    NAT("javax/microedition/lcdui/Graphics.fillRect0([IIIIIIIIIIII)V") {
        UNUSED; Surf s; if (!mkSurf(vm, t, a, s)) return;
        fillRectPx(s, a[7].i, a[8].i, a[9].i, a[10].i, (uint32_t)a[11].i);
    };
    NAT("javax/microedition/lcdui/Graphics.drawLine0([IIIIIIIIIIIII)V") {
        UNUSED; Surf s; if (!mkSurf(vm, t, a, s)) return;
        int x0 = a[7].i, y0 = a[8].i, x1 = a[9].i, y1 = a[10].i; uint32_t c = (uint32_t)a[11].i; bool dotted = a[12].i != 0;
        int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 0;
        for (;;) {
            if (!dotted || (n++ & 1) == 0) s.put(x0, y0, c);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    };
    NAT("javax/microedition/lcdui/Graphics.fillArc0([IIIIIIIIIIIIII)V") {
        UNUSED; Surf s; if (!mkSurf(vm, t, a, s)) return;
        int x = a[7].i, y = a[8].i, rw = a[9].i, rh = a[10].i, start = a[11].i, arc = a[12].i; uint32_t c = (uint32_t)a[13].i;
        double cx = x + rw / 2.0, cy = y + rh / 2.0, rx = rw / 2.0, ry = rh / 2.0;
        bool full = arc >= 360 || arc <= -360;
        if (full) {      // elipse completa: un tramo horizontal por fila (sin atan2 ni sqrt por píxel)
            for (int j = std::max(y, s.cy0); j < std::min(y + rh, s.cy1); ++j) {
                double ny = (j + 0.5 - cy) / ry, q = 1.0 - ny * ny;
                if (q < 0) continue;
                double half = rx * std::sqrt(q);
                int xa = (int)std::ceil(cx - half - 0.5), xb = (int)std::floor(cx + half - 0.5);
                fillRectPx(s, xa, j, xb - xa + 1, 1, c);
            }
            return;
        }
        double st = std::fmod((double)start, 360.0); if (st < 0) st += 360;
        for (int j = std::max(y, s.cy0); j < std::min(y + rh, s.cy1); ++j)
            for (int i = std::max(x, s.cx0); i < std::min(x + rw, s.cx1); ++i) {
                double nx = (i + 0.5 - cx) / rx, ny = (j + 0.5 - cy) / ry;
                if (nx * nx + ny * ny > 1.0) continue;
                if (!full) {
                    double ang = std::atan2(-ny, nx) * 180.0 / M_PI; if (ang < 0) ang += 360;
                    double d = arc > 0 ? std::fmod(ang - st + 720.0, 360.0) : std::fmod(st - ang + 720.0, 360.0);
                    if (d > std::abs(arc)) continue;
                }
                s.px[(size_t)j * s.w + i] = blend(s.px[(size_t)j * s.w + i], c);
            }
    };
    NAT("javax/microedition/lcdui/Graphics.fillTri0([IIIIIIIIIIIIII)V") {
        UNUSED; Surf s; if (!mkSurf(vm, t, a, s)) return;
        int x1 = a[7].i, y1 = a[8].i, x2 = a[9].i, y2 = a[10].i, x3 = a[11].i, y3 = a[12].i; uint32_t c = (uint32_t)a[13].i;
        int minx = std::max(std::min({x1, x2, x3}), s.cx0), maxx = std::min(std::max({x1, x2, x3}), s.cx1 - 1);
        int miny = std::max(std::min({y1, y2, y3}), s.cy0), maxy = std::min(std::max({y1, y2, y3}), s.cy1 - 1);
        auto edge = [](int ax, int ay, int bx, int by, int px, int py) -> int64_t { return (int64_t)(bx - ax) * (py - ay) - (int64_t)(by - ay) * (px - ax); };
        int64_t area = edge(x1, y1, x2, y2, x3, y3);
        if (area == 0) return;
        for (int j = miny; j <= maxy; ++j)
            for (int i = minx; i <= maxx; ++i) {
                int64_t w0 = edge(x2, y2, x3, y3, i, j), w1 = edge(x3, y3, x1, y1, i, j), w2 = edge(x1, y1, x2, y2, i, j);
                bool in = area > 0 ? (w0 >= 0 && w1 >= 0 && w2 >= 0) : (w0 <= 0 && w1 <= 0 && w2 <= 0);
                if (in) s.px[(size_t)j * s.w + i] = blend(s.px[(size_t)j * s.w + i], c);
            }
    };
    NAT("javax/microedition/lcdui/Graphics.drawString0([IIIIIIILjava/lang/String;IIIII)V") {
        UNUSED; Surf s; if (!mkSurf(vm, t, a, s)) return;
        if (!a[7].ref) return;
        std::u16string str = vm.toU16(a[7].ref);
        int x = a[8].i, y = a[9].i; uint32_t c = (uint32_t)a[10].i; int scale = a[11].i < 1 ? 1 : a[11].i, bold = a[12].i;
        for (char16_t ch : str) {
            int gi = ch >= 32 && ch <= 126 ? ch - 32 : (ch >= 160 && ch <= 255 ? ch - 160 + 95 : -1);
            if (gi >= 0 && ch != ' ') {
                for (int row = 0; row < FONT_H; ++row) {
                    uint8_t bits = FONT_DATA[gi][row];
                    if (!bits) continue;
                    for (int col = 0; col < FONT_W; ++col) {
                        if (!(bits & (1 << (FONT_W - 1 - col)))) continue;
                        if (scale == 1) { for (int b = 0; b <= bold; ++b) s.put(x + col + b, y + row, c); }
                        else for (int b = 0; b <= bold; ++b) fillRectPx(s, x + col * scale + b, y + row * scale, scale, scale, c);
                    }
                }
            }
            x += FONT_W * scale + bold;
        }
    };
    NAT("javax/microedition/lcdui/Graphics.blit0([IIIIIII[IIIIIIIIIIZ)V") {
        UNUSED;
        Array *da = (Array *)a[0].ref, *sa = (Array *)a[7].ref;
        if (!da || !sa) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        Surf d; d.px = (uint32_t *)adata(da); d.w = a[1].i; d.h = a[2].i; d.cx0 = a[3].i; d.cy0 = a[4].i; d.cx1 = a[5].i; d.cy1 = a[6].i;
        if ((int64_t)d.w * d.h > da->length) { vm.throwNew(t, "java/lang/ArrayIndexOutOfBoundsException"); return; }
        d.clampClip();
        const uint32_t *sp = (const uint32_t *)adata(sa);
        int sw = a[8].i, sh = a[9].i, sx = a[10].i, sy = a[11].i, rw = a[12].i, rh = a[13].i, tr = a[14].i, dx = a[15].i, dy = a[16].i;
        bool alpha = a[17].i != 0;
        if ((int64_t)sw * sh > sa->length) { vm.throwNew(t, "java/lang/ArrayIndexOutOfBoundsException"); return; }
        int ow = tr >= 4 ? rh : rw, oh = tr >= 4 ? rw : rh;
        int i0 = std::max(0, d.cx0 - dx), j0 = std::max(0, d.cy0 - dy);
        int i1 = std::min(ow, d.cx1 - dx), j1 = std::min(oh, d.cy1 - dy);
        if (tr == 0 || tr == 2) {
            // Camino rápido (sin giro 90°): recorte previo de la región de origen y bucles por fila sin switch ni comprobaciones por píxel.
            bool mir = tr == 2;
            // columnas válidas i: origen px = sx + (mir ? rw-1-i : i) debe estar en [0, sw)
            int lo = i0, hi = i1;
            if (!mir) { lo = std::max(lo, -sx); hi = std::min(hi, sw - sx); }
            else { lo = std::max(lo, rw - 1 - (sw - 1 - sx)); hi = std::min(hi, rw - 1 + sx + 1); }
            int jlo = std::max(j0, -sy), jhi = std::min(j1, sh - sy);
            if (lo >= hi || jlo >= jhi) return;
            for (int j = jlo; j < jhi; ++j) {
                uint32_t *drow = d.px + (size_t)(dy + j) * d.w + dx;
                const uint32_t *srow = sp + (size_t)(sy + j) * sw;
                if (!mir) {
                    const uint32_t *sr = srow + sx;
                    if (!alpha) { for (int i = lo; i < hi; ++i) drow[i] = sr[i] | 0xFF000000u; }
                    else for (int i = lo; i < hi; ++i) {
                        uint32_t c = sr[i], al = c >> 24;
                        if (al == 255) drow[i] = c;
                        else if (al) drow[i] = blend(drow[i], c);
                    }
                } else {
                    const uint32_t *sr = srow + sx + rw - 1;
                    if (!alpha) { for (int i = lo; i < hi; ++i) drow[i] = sr[-i] | 0xFF000000u; }
                    else for (int i = lo; i < hi; ++i) {
                        uint32_t c = sr[-i], al = c >> 24;
                        if (al == 255) drow[i] = c;
                        else if (al) drow[i] = blend(drow[i], c);
                    }
                }
            }
            return;
        }
        for (int j = j0; j < j1; ++j) {
            uint32_t *drow = d.px + (size_t)(dy + j) * d.w + dx;
            for (int i = i0; i < i1; ++i) {
                int u, v;
                switch (tr) {
                    case 1: u = i; v = rh - 1 - j; break;
                    case 2: u = rw - 1 - i; v = j; break;
                    case 3: u = rw - 1 - i; v = rh - 1 - j; break;
                    case 4: u = j; v = i; break;
                    case 5: u = j; v = rh - 1 - i; break;
                    case 6: u = rw - 1 - j; v = i; break;
                    case 7: u = rw - 1 - j; v = rh - 1 - i; break;
                    default: u = i; v = j;
                }
                int px = sx + u, py = sy + v;
                if (px < 0 || py < 0 || px >= sw || py >= sh) continue;
                uint32_t c = sp[(size_t)py * sw + px];
                drow[i] = alpha ? blend(drow[i], c) : (c | 0xFF000000u);
            }
        }
    };

    // ---------------- Display / MIDlet
    NAT("javax/microedition/lcdui/Display.width0()I") { UNUSED; retI(r, midpHost(vm)->width); };
    NAT("javax/microedition/lcdui/Display.height0()I") { UNUSED; retI(r, midpHost(vm)->height); };
    NAT("javax/microedition/lcdui/Display.poll0()[I") {
        UNUSED; MidpHost *h = midpHost(vm);
        if (h->events.empty()) { retRef(r, nullptr); return; }
        auto ev = h->events.front(); h->events.pop_front();
        Array *arr = vm.newPrimArray('I', 4);
        if (!arr) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        memcpy(adata(arr), ev.data(), 16);
        retRef(r, arr);
    };
    NAT("javax/microedition/lcdui/Display.flush0([III)V") {
        UNUSED; MidpHost *h = midpHost(vm);
        Array *arr = (Array *)a[0].ref; int w = a[1].i, hh = a[2].i;
        if (!arr || w != h->width || hh != h->height || (int64_t)w * hh > arr->length) return;   // la resolución cambió: se descarta
        h->frame.resize((size_t)w * hh); h->flushCount++;
        const uint32_t *src = (const uint32_t *)adata(arr);
        uint32_t *dstp = h->frame.data(); size_t n = h->frame.size();
        for (size_t i = 0; i < n; ++i) dstp[i] = src[i] | 0xFF000000u;
        // Límite de FPS: un juego que dibuja sin parar (sin Thread.sleep) gastaba toda la CPU y corría muy por encima de su ritmo.
        // El hilo que vuelca se duerme hasta el siguiente instante permitido (los demás hilos Java siguen).
        int cap = h->fpsCap.load();
        if (cap > 0) {
            int64_t now = vm.nowMs(), next = h->lastFlushMs + 1000 / cap;
            if (now < next) { t.state = T_SLEEPING; t.wakeAt = next; h->lastFlushMs = next; }
            else h->lastFlushMs = now;
        }
    };
    NAT("javax/microedition/midlet/MIDlet.exit0()V") { UNUSED; midpHost(vm)->exitRequested = true; };
    NAT("javax/microedition/midlet/MIDlet.prop0(Ljava/lang/String;)Ljava/lang/String;") {
        UNUSED; MidpHost *h = midpHost(vm);
        if (!a[0].ref) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        auto it = h->appProps.find(vm.toUtf8(a[0].ref));
        retRef(r, it == h->appProps.end() ? nullptr : vm.newStringUtf8(it->second));
    };

    // ---------------- Image
    NAT("javax/microedition/lcdui/Image.decode0([B)[I") {
        UNUSED; MidpHost *h = midpHost(vm);
        Array *b = (Array *)a[0].ref;
        if (!b) { vm.throwNew(t, "java/lang/NullPointerException"); return; }
        int w = 0, hh = 0; std::vector<uint32_t> px;
        if (!h->decoder || !h->decoder(adata(b), (size_t)b->length, w, hh, px) || w <= 0 || hh <= 0) {
            char hd[48] = ""; const uint8_t *q = adata(b);
            for (int i = 0; i < 8 && i < b->length; ++i) snprintf(hd + i * 3, 4, "%02X ", q[i]);
            std::string m = "[img] imagen NO decodificada (" + std::to_string(b->length) + " bytes, cabecera " + hd + ")\n";
            if (vm.output) vm.output(m, false);
            h->lastNotice = "Imagen no decodificada (" + std::to_string(b->length) + " bytes)";
            retRef(r, nullptr); return;
        }
        Array *out = vm.newPrimArray('I', 2 + w * hh);
        if (!out) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        int32_t *o = (int32_t *)adata(out); o[0] = w; o[1] = hh;
        memcpy(o + 2, px.data(), (size_t)w * hh * 4);
        retRef(r, out);
    };

    // Carga directa de un recurso del JAR como imagen: lectura + decodificación en C++ y caché por nombre
    // (los juegos recargan los mismos sprites muchas veces; así solo se inflan y decodifican una vez).
    NAT("javax/microedition/lcdui/Image.loadRes0(Ljava/lang/String;)[I") {
        UNUSED; MidpHost *h = midpHost(vm);
        if (!a[0].ref) { retRef(r, nullptr); return; }
        std::string n = vm.toUtf8(a[0].ref);
        if (!n.empty() && n[0] == '/') n.erase(0, 1);
        auto it = h->imgCache.find(n);
        if (it == h->imgCache.end()) {
            std::vector<uint8_t> data; MidpHost::DecodedImg di;
            bool found = vm.resourceLoader && vm.resourceLoader(n, data);
            if (!found || !h->decoder || !h->decoder(data.data(), data.size(), di.w, di.h, di.px) || di.w <= 0 || di.h <= 0) {
                std::string m = found ? "[img] recurso '" + n + "' encontrado pero NO decodificado (" + std::to_string(data.size()) + " bytes)\n"
                                      : "[img] recurso '" + n + "' NO encontrado en el JAR\n";
                if (vm.output) vm.output(m, false);
                h->lastNotice = found ? "Imagen no decodificada: " + n : "Imagen no encontrada: " + n;
                retRef(r, nullptr); return;
            }
            size_t bytes = di.px.size() * 4;
            if (h->imgCacheBytes + bytes > (48u << 20)) { h->imgCache.clear(); h->imgCacheBytes = 0; }
            h->imgCacheBytes += bytes;
            it = h->imgCache.emplace(n, std::move(di)).first;
        }
        const MidpHost::DecodedImg &di = it->second;
        Array *out = vm.newPrimArray('I', 2 + di.w * di.h);
        if (!out) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        int32_t *o = (int32_t *)adata(out); o[0] = di.w; o[1] = di.h;
        memcpy(o + 2, di.px.data(), (size_t)di.w * di.h * 4);
        retRef(r, out);
    };

    // ---------------- RMS (un archivo por almacén)
    auto path = [](VM &vm, Object *name) {
        std::string n = vm.toUtf8(name), clean;
        for (char c : n) clean += (isalnum((unsigned char)c) || c == '-' || c == '.') ? c : '_';
        return midpHost(vm)->saveDir + "/" + clean + ".rms";
    };
    (void)path;
    NAT("javax/microedition/rms/RecordStore.read0(Ljava/lang/String;)[B") {
        UNUSED;
        std::string n = vm.toUtf8(a[0].ref), clean;
        for (char c : n) clean += (isalnum((unsigned char)c) || c == '-' || c == '.') ? c : '_';
        FILE *f = fopen((midpHost(vm)->saveDir + "/" + clean + ".rms").c_str(), "rb");
        if (!f) { retRef(r, nullptr); return; }
        fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
        Array *arr = vm.newPrimArray('B', (int)sz);
        if (!arr) { fclose(f); vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        size_t got = fread(adata(arr), 1, (size_t)sz, f); (void)got; fclose(f);
        retRef(r, arr);
    };
    NAT("javax/microedition/rms/RecordStore.write0(Ljava/lang/String;[B)Z") {
        UNUSED;
        std::string n = vm.toUtf8(a[0].ref), clean;
        for (char c : n) clean += (isalnum((unsigned char)c) || c == '-' || c == '.') ? c : '_';
        Array *arr = (Array *)a[1].ref;
        mkdir(midpHost(vm)->saveDir.c_str(), 0777);
        std::string p = midpHost(vm)->saveDir + "/" + clean + ".rms", tmp = p + ".tmp";
        FILE *f = fopen(tmp.c_str(), "wb");
        if (!f) { retI(r, 0); return; }
        bool ok = fwrite(adata(arr), 1, (size_t)arr->length, f) == (size_t)arr->length;
        ok = (fclose(f) == 0) && ok;
        if (ok) { remove(p.c_str()); ok = rename(tmp.c_str(), p.c_str()) == 0; }
        retI(r, ok);
    };
    NAT("javax/microedition/rms/RecordStore.delete0(Ljava/lang/String;)Z") {
        UNUSED;
        std::string n = vm.toUtf8(a[0].ref), clean;
        for (char c : n) clean += (isalnum((unsigned char)c) || c == '-' || c == '.') ? c : '_';
        retI(r, remove((midpHost(vm)->saveDir + "/" + clean + ".rms").c_str()) == 0);
    };
    NAT("javax/microedition/rms/RecordStore.list0()[Ljava/lang/String;") {
        UNUSED; std::vector<std::string> names;
        if (DIR *d = opendir(midpHost(vm)->saveDir.c_str())) {
            while (dirent *e = readdir(d)) { std::string n = e->d_name; if (n.size() > 4 && n.substr(n.size() - 4) == ".rms") names.push_back(n.substr(0, n.size() - 4)); }
            closedir(d);
        }
        Array *arr = vm.newArray(vm.arrayClass("[Ljava/lang/String;"), (int)names.size());
        if (!arr) { vm.throwNew(t, "java/lang/OutOfMemoryError"); return; }
        for (size_t i = 0; i < names.size(); ++i) ((Object **)adata(arr))[i] = vm.newStringUtf8(names[i]);
        retRef(r, arr);
    };

    registerMediaNatives(vm);
    registerM3GNatives(vm);
}
