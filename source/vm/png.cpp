#include "png.h"
#include <cstdlib>
#include <cstring>
#include <zlib.h>

static uint32_t be32(const uint8_t *p) { return ((uint32_t)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }

// Adam7: en cada una de las 7 pasadas se codifica una sub-imagen (empieza en xs,ys y salta dx,dy píxeles).
struct PngPass { int xs, ys, dx, dy; };
static const PngPass kAdam7[7] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};
static const PngPass kNoInterlace[1] = {{0, 0, 1, 1}};

bool decodePng(const uint8_t *d, size_t n, int &W, int &H, std::vector<uint32_t> &out) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    if (n < 33 || memcmp(d, sig, 8) != 0) return false;
    size_t pos = 8;
    int depth = 0, ctype = 0, interlace = 0;
    std::vector<uint8_t> idat, plte, trns;
    W = H = 0;
    while (pos + 12 <= n) {
        uint32_t len = be32(d + pos);
        const uint8_t *type = d + pos + 4, *body = d + pos + 8;
        if (pos + 12 + (size_t)len > n) return false;
        if (!memcmp(type, "IHDR", 4) && len >= 13) { W = be32(body); H = be32(body + 4); depth = body[8]; ctype = body[9]; interlace = body[12]; }
        else if (!memcmp(type, "PLTE", 4)) plte.assign(body, body + len);
        else if (!memcmp(type, "tRNS", 4)) trns.assign(body, body + len);
        else if (!memcmp(type, "IDAT", 4)) idat.insert(idat.end(), body, body + len);
        else if (!memcmp(type, "IEND", 4)) break;
        pos += 12 + len;
    }
    if (W <= 0 || H <= 0 || W > 4096 || H > 4096 || interlace > 1) return false;
    int channels = ctype == 0 ? 1 : ctype == 2 ? 3 : ctype == 3 ? 1 : ctype == 4 ? 2 : ctype == 6 ? 4 : 0;
    if (!channels || (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16)) return false;
    const int bpp = channels * depth;                 // bits por píxel
    const int bytes = bpp >= 8 ? bpp / 8 : 1;         // bytes por píxel para el filtrado

    const PngPass *passes = interlace ? kAdam7 : kNoInterlace;
    const int np = interlace ? 7 : 1;
    // Tamaño de cada pasada (sin entrelazado hay una sola, la imagen entera) y de los datos descomprimidos.
    int pw[7], ph[7];
    size_t total = 0;
    for (int p = 0; p < np; ++p) {
        pw[p] = (W - passes[p].xs + passes[p].dx - 1) / passes[p].dx;
        ph[p] = (H - passes[p].ys + passes[p].dy - 1) / passes[p].dy;
        if (pw[p] > 0 && ph[p] > 0) total += (((size_t)pw[p] * bpp + 7) / 8 + 1) * (size_t)ph[p];
    }
    std::vector<uint8_t> raw(total);
    uLongf rl = (uLongf)raw.size();
    if (uncompress(raw.data(), &rl, idat.data(), (uLong)idat.size()) != Z_OK || rl < raw.size()) return false;
    out.assign((size_t)W * H, 0);

    // Convierte una fila ya sin filtrar (cnt píxeles) a ARGB y la escribe en dst, un píxel cada "step" posiciones.
    auto convertRow = [&](const uint8_t *cur, int cnt, uint32_t *dst, int step) -> bool {
        if (depth == 8 && ctype == 6) {                       // RGBA 8 bits: caso más habitual
            for (int x = 0; x < cnt; ++x) { const uint8_t *q = &cur[x * 4]; dst[(size_t)x * step] = ((uint32_t)q[3] << 24) | ((uint32_t)q[0] << 16) | ((uint32_t)q[1] << 8) | q[2]; }
            return true;
        }
        if (depth == 8 && ctype == 2 && trns.size() < 6) {    // RGB 8 bits sin transparencia
            for (int x = 0; x < cnt; ++x) { const uint8_t *q = &cur[x * 3]; dst[(size_t)x * step] = 0xFF000000u | ((uint32_t)q[0] << 16) | ((uint32_t)q[1] << 8) | q[2]; }
            return true;
        }
        if (ctype == 3) {                                     // indexado (1/2/4/8 bits): paleta
            size_t pn = plte.size() / 3;
            for (int x = 0; x < cnt; ++x) {
                size_t idx;
                if (depth == 8) idx = cur[x];
                else { int per = 8 / depth, byte = cur[x / per], shift = 8 - depth * (x % per + 1); idx = (byte >> shift) & ((1 << depth) - 1); }
                if (idx >= pn) return false;
                uint32_t al = idx < trns.size() ? trns[idx] : 255;
                dst[(size_t)x * step] = (al << 24) | ((uint32_t)plte[idx * 3] << 16) | ((uint32_t)plte[idx * 3 + 1] << 8) | plte[idx * 3 + 2];
            }
            return true;
        }
        for (int x = 0; x < cnt; ++x) {
            uint32_t r, g, bl, al = 255;
            auto sample = [&](int idx) -> int {                 // muestra de 1/2/4/8/16 bits (16 -> byte alto)
                if (depth == 8) return cur[idx];
                if (depth == 16) return cur[idx * 2];
                int per = 8 / depth, byte = cur[idx / per], shift = 8 - depth * (idx % per + 1);
                return (byte >> shift) & ((1 << depth) - 1);
            };
            switch (ctype) {
                case 0: { int s = sample(x); int full = depth >= 8 ? s : s * 255 / ((1 << depth) - 1); r = g = bl = full;
                    if (trns.size() >= 2 && s == (depth == 16 ? trns[0] : trns[1])) { al = 0; }
                    break; }
                case 2: r = sample(x * 3); g = sample(x * 3 + 1); bl = sample(x * 3 + 2);
                    if (trns.size() >= 6 && depth == 8 && r == trns[1] && g == trns[3] && bl == trns[5]) { al = 0; }
                    break;
                case 4: r = g = bl = sample(x * 2); al = sample(x * 2 + 1); break;
                default: r = sample(x * 4); g = sample(x * 4 + 1); bl = sample(x * 4 + 2); al = sample(x * 4 + 3); break;
            }
            dst[(size_t)x * step] = (al << 24) | (r << 16) | (g << 8) | bl;
        }
        return true;
    };

    size_t off = 0;
    for (int p = 0; p < np; ++p) {
        if (pw[p] <= 0 || ph[p] <= 0) continue;                // pasada vacía (imágenes pequeñas): no ocupa datos
        const size_t stride = ((size_t)pw[p] * bpp + 7) / 8;
        std::vector<uint8_t> cur(stride), prev(stride, 0);
        for (int y = 0; y < ph[p]; ++y) {
            const uint8_t *row = &raw[off + (size_t)y * (stride + 1)];
            int ft = row[0];
            for (size_t i = 0; i < stride; ++i) {
                int x = row[1 + i], a = i >= (size_t)bytes ? cur[i - bytes] : 0, b = prev[i], c = i >= (size_t)bytes ? prev[i - bytes] : 0, v;
                switch (ft) {
                    case 0: v = x; break;
                    case 1: v = x + a; break;
                    case 2: v = x + b; break;
                    case 3: v = x + ((a + b) >> 1); break;
                    case 4: { int pp = a + b - c, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - c); v = x + ((pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c)); break; }
                    default: return false;
                }
                cur[i] = (uint8_t)v;
            }
            const int oy = passes[p].ys + y * passes[p].dy;
            if (!convertRow(cur.data(), pw[p], &out[(size_t)oy * W + passes[p].xs], passes[p].dx)) return false;
            prev.swap(cur);
        }
        off += (stride + 1) * (size_t)ph[p];
    }
    return true;
}
