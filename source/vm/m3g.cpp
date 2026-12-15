// Nativos de M3G (JSR-184, modo inmediato): rasterizador de triángulos por software con z-buffer.
// Tubería: vértices -> clip space -> recorte plano cercano -> proyección -> culling -> scanline con
// interpolación perspectiva-correcta de textura (cada 8 px), color Gouraud, niebla y mezcla.
#include "midp.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#define NAT(sig) vm.natives[sig] = [](VM &vm, Thread &t, Value *a, Value *r) -> void
#define UNUSED (void)vm; (void)t; (void)a; (void)r

namespace {

struct CV { float x, y, z, w, u, v, r, g, b, a; };          // vértice en clip space (+ atributos)
struct SV { float x, y, z, iw, uw, vw, r, g, b, a; };       // vértice en pantalla

struct Ctx {
    uint32_t *fb; float *depth; int fw, fh;
    int cx0, cy0, cx1, cy1;
    int blend, depthTest, depthWrite, colorWrite, alphaTh;
    int hasTex, tw, th, wrapS, wrapT, texFunc, maskW, maskH; const uint32_t *tex;
    int fogMode; uint32_t fogColor; float fogNear, fogFar, fogDensity; float zBias;
    // --- camino rápido (ver rasterTriFast): textura MODULATE con color constante, sin niebla ni umbral alfa ---
    bool fast; int shiftW; int kr, kg, kb, ka; bool white; bool dTest, dWrite;
};

inline int ifloor(float f) { int i = (int)f; return f < (float)i ? i - 1 : i; }
inline int iceil(float f) { int i = (int)f; return f > (float)i ? i + 1 : i; }
inline int clamp255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

// Lectura genérica de un componente de un arreglo Java (byte[] / short[] / float[])
inline float comp(const Array *a, int i, bool isColor) {
    const uint8_t *d = adata(const_cast<Array *>(a));
    switch (a->etype) {
        case 'B': return isColor ? (float)d[i] : (float)(int8_t)d[i];
        case 'S': return (float)((const int16_t *)d)[i];
        case 'F': return ((const float *)d)[i];
        case 'I': return (float)((const int32_t *)d)[i];
    }
    return 0;
}

inline uint32_t texel(const Ctx &c, float u, float v) {
    int x = ifloor(u * (float)c.tw), y = ifloor(v * (float)c.th);
    if (c.wrapS) { x = c.maskW >= 0 ? (x & c.maskW) : ((x % c.tw) + c.tw) % c.tw; } else x = x < 0 ? 0 : (x >= c.tw ? c.tw - 1 : x);
    if (c.wrapT) { y = c.maskH >= 0 ? (y & c.maskH) : ((y % c.th) + c.th) % c.th; } else y = y < 0 ? 0 : (y >= c.th ? c.th - 1 : y);
    return c.tex[(size_t)y * c.tw + x];
}

void drawSpan(const Ctx &c, int y, const SV &L, const SV &R) {
    float xl = L.x, xr = R.x;
    if (xr <= xl) return;
    int i0 = iceil(xl - 0.5f), i1 = iceil(xr - 0.5f);
    if (i0 < c.cx0) i0 = c.cx0;
    if (i1 > c.cx1) i1 = c.cx1;
    if (i0 >= i1) return;
    float inv = 1.0f / (xr - xl), off = ((float)i0 + 0.5f) - xl;
#define STEP(f) const float f##d = (R.f - L.f) * inv; float f = L.f + f##d * off;
    STEP(z) STEP(iw) STEP(uw) STEP(vw) STEP(r) STEP(g) STEP(b) STEP(a)
#undef STEP
    uint32_t *frow = c.fb + (size_t)y * c.fw;
    float *drow = c.depth ? c.depth + (size_t)y * c.fw : nullptr;
    float uC = 0, vC = 0, duC = 0, dvC = 0; int chunk = 0;
    for (int i = i0; i < i1; ++i, z += zd, iw += iwd, uw += uwd, vw += vwd, r += rd, g += gd, b += bd, a += ad, uC += duC, vC += dvC, --chunk) {
        if (c.hasTex && chunk <= 0) {   // u,v exactos cada 8 píxeles, lineales entre medias
            int n = std::min(8, i1 - i);
            float w0 = iw > 1e-12f ? 1.0f / iw : 0.0f;
            uC = uw * w0; vC = vw * w0;
            float iw1 = iw + iwd * (float)n;
            float w1 = iw1 > 1e-12f ? 1.0f / iw1 : w0;
            duC = (((uw + uwd * (float)n) * w1) - uC) / (float)n;
            dvC = (((vw + vwd * (float)n) * w1) - vC) / (float)n;
            chunk = n;
        }
        static const bool noFar = getenv("J2ME_M3G_NOFAR") != nullptr;
        if ((!noFar && z > 1.0f) || z < -1.001f) continue;
        float zt = z + c.zBias;
        if (drow && c.depthTest && zt > drow[i]) continue;
        int cr = clamp255((int)r), cg = clamp255((int)g), cb = clamp255((int)b), ca = clamp255((int)a);
        if (c.hasTex) {
            uint32_t tx = texel(c, uC, vC);
            int tr = (tx >> 16) & 255, tg = (tx >> 8) & 255, tb = tx & 255, ta = tx >> 24;
            switch (c.texFunc) {
                case 1: cr = tr; cg = tg; cb = tb; ca = ta; break;                                   // REPLACE
                case 2: cr = (cr * (255 - ta) + tr * ta) / 255; cg = (cg * (255 - ta) + tg * ta) / 255; cb = (cb * (255 - ta) + tb * ta) / 255; break; // DECAL
                case 3: cr = std::min(255, cr + tr); cg = std::min(255, cg + tg); cb = std::min(255, cb + tb); ca = ca * ta / 255; break;      // ADD
                default: cr = cr * tr / 255; cg = cg * tg / 255; cb = cb * tb / 255; ca = ca * ta / 255; break;                                // MODULATE / BLEND
            }
        }
        if (ca < c.alphaTh) continue;
        if (c.blend == 1 && ca == 0) continue;
        if (c.fogMode) {
            float dist = iw > 1e-12f ? 1.0f / iw : 1e9f, f;
            if (c.fogMode == 1) { float dn = c.fogFar - c.fogNear; f = dn != 0 ? (c.fogFar - dist) / dn : 1.0f; }
            else f = std::exp(-c.fogDensity * dist);
            if (f < 0) f = 0; else if (f > 1) f = 1;
            int fr = (c.fogColor >> 16) & 255, fg = (c.fogColor >> 8) & 255, fb = c.fogColor & 255, k = (int)(f * 256.0f);
            cr = (cr * k + fr * (256 - k)) >> 8; cg = (cg * k + fg * (256 - k)) >> 8; cb = (cb * k + fb * (256 - k)) >> 8;
        }
        if (drow && c.depthWrite) drow[i] = zt;
        if (!c.colorWrite) continue;
        uint32_t out;
        switch (c.blend) {
            case 1: {   // ALPHA
                if (ca == 255) { out = 0xFF000000u | (cr << 16) | (cg << 8) | cb; break; }
                uint32_t d = frow[i]; int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255, ia = 255 - ca;
                out = 0xFF000000u | (((cr * ca + dr * ia) / 255) << 16) | (((cg * ca + dg * ia) / 255) << 8) | ((cb * ca + db * ia) / 255); break; }
            case 2: {   // ALPHA_ADD
                uint32_t d = frow[i]; int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
                out = 0xFF000000u | (std::min(255, dr + cr * ca / 255) << 16) | (std::min(255, dg + cg * ca / 255) << 8) | std::min(255, db + cb * ca / 255); break; }
            case 3: case 4: {   // MODULATE / MODULATE_X2
                uint32_t d = frow[i]; int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255, k = c.blend == 4 ? 2 : 1;
                out = 0xFF000000u | (std::min(255, cr * dr * k / 255) << 16) | (std::min(255, cg * dg * k / 255) << 8) | std::min(255, cb * db * k / 255); break; }
            default: out = 0xFF000000u | (cr << 16) | (cg << 8) | cb; break;   // REPLACE
        }
        frow[i] = out;
    }
}

inline SV lerpSV(const SV &p, const SV &q, float t) {
    SV o; const float *a = &p.x, *b = &q.x; float *d = &o.x;
    for (int k = 0; k < 10; ++k) d[k] = a[k] + (b[k] - a[k]) * t;
    return o;
}

void rasterTri(const Ctx &c, SV v0, SV v1, SV v2) {
    if (v1.y < v0.y) std::swap(v0, v1);
    if (v2.y < v0.y) std::swap(v0, v2);
    if (v2.y < v1.y) std::swap(v1, v2);
    float H = v2.y - v0.y;
    if (H < 1e-6f) return;
    int ys = std::max(iceil(v0.y - 0.5f), c.cy0), ye = std::min(iceil(v2.y - 0.5f), c.cy1);
    for (int y = ys; y < ye; ++y) {
        float yc = (float)y + 0.5f;
        SV A = lerpSV(v0, v2, (yc - v0.y) / H), B;
        if (yc < v1.y) { float d = v1.y - v0.y; B = d > 1e-6f ? lerpSV(v0, v1, (yc - v0.y) / d) : v1; }
        else { float d = v2.y - v1.y; B = d > 1e-6f ? lerpSV(v1, v2, (yc - v1.y) / d) : v1; }
        if (A.x > B.x) drawSpan(c, y, B, A); else drawSpan(c, y, A, B);
    }
}


// ---------------------------------------------------------------------------------------------------------------------
// Camino rápido. La inmensa mayoría de las llamadas de los juegos J2ME 3D son: textura (potencia de 2, con repetición),
// MODULATE, color constante (sin colores por vértice), sin niebla ni umbral alfa, mezcla REPLACE o ALPHA.
// Para ese caso: coordenadas de textura en coma fija 16.16 (la PowerPC de la Wii U tarda mucho en convertir float->int),
// gradientes del triángulo calculados una vez (no se interpolan 10 floats por cada borde y línea), divisiones por 255 exactas
// sin dividir, y variantes compiladas por separado según mezcla/profundidad/color blanco. El resto de casos usa el camino general.
// ---------------------------------------------------------------------------------------------------------------------
inline uint32_t div255(uint32_t x) { return (x + 1 + (x >> 8)) >> 8; }     // exacto para 0 <= x <= 65025

template <int BLEND, bool DTEST, bool DWRITE, bool WHITE>
void spanFast(const Ctx &c, int y, int i0, int i1, float z, float zd, float iw, float iwd, float uw, float uwd, float vw, float vwd) {
    uint32_t *frow = c.fb + (size_t)y * c.fw;
    float *drow = c.depth ? c.depth + (size_t)y * c.fw : nullptr;
    const uint32_t *tex = c.tex; const uint32_t mW = (uint32_t)c.maskW, mH = (uint32_t)c.maskH; const int sh = c.shiftW;
    const float twf = (float)c.tw * 65536.0f, thf = (float)c.th * 65536.0f, zb = c.zBias;
    const uint32_t kr = (uint32_t)c.kr, kg = (uint32_t)c.kg, kb = (uint32_t)c.kb, ka = (uint32_t)c.ka;
    int i = i0;
    while (i < i1) {
        int n = i1 - i < 8 ? i1 - i : 8;
        // u,v exactos al inicio y al final del tramo; entre medias, incrementos fijos
        float w0 = iw > 1e-12f ? 1.0f / iw : 0.0f;
        float u0 = uw * w0, v0 = vw * w0;
        float iw1 = iw + iwd * (float)n;
        float w1 = iw1 > 1e-12f ? 1.0f / iw1 : w0;
        float u1 = (uw + uwd * (float)n) * w1, v1 = (vw + vwd * (float)n) * w1;
        float fn = 1.0f / (float)n;
        uint32_t U = (uint32_t)(int32_t)((u0 - floorf(u0)) * twf), V = (uint32_t)(int32_t)((v0 - floorf(v0)) * thf);
        uint32_t dU = (uint32_t)(int32_t)(int64_t)((u1 - u0) * twf * fn), dV = (uint32_t)(int32_t)(int64_t)((v1 - v0) * thf * fn);
        for (int k = 0; k < n; ++k, ++i, z += zd, U += dU, V += dV) {
            static const bool noFar = getenv("J2ME_M3G_NOFAR") != nullptr;
        if ((!noFar && z > 1.0f) || z < -1.001f) continue;
            float zt = z + zb;
            if (DTEST && zt > drow[i]) continue;
            uint32_t tx = tex[(((V >> 16) & mH) << sh) | ((U >> 16) & mW)];
            if (BLEND == 0) {                                   // REPLACE: sin alfa
                uint32_t out;
                if (WHITE) out = tx | 0xFF000000u;
                else out = 0xFF000000u | (div255(kr * ((tx >> 16) & 255)) << 16) | (div255(kg * ((tx >> 8) & 255)) << 8) | div255(kb * (tx & 255));
                if (DWRITE) drow[i] = zt;
                frow[i] = out;
            } else {                                            // ALPHA
                uint32_t ta = tx >> 24, ca = WHITE ? ta : div255(ka * ta);
                if (ca == 0) continue;
                uint32_t tr = (tx >> 16) & 255, tg = (tx >> 8) & 255, tb = tx & 255;
                uint32_t cr = WHITE ? tr : div255(kr * tr), cg = WHITE ? tg : div255(kg * tg), cb = WHITE ? tb : div255(kb * tb);
                if (DWRITE) drow[i] = zt;
                if (ca == 255) { frow[i] = 0xFF000000u | (cr << 16) | (cg << 8) | cb; continue; }
                uint32_t d = frow[i], ia = 255 - ca;
                frow[i] = 0xFF000000u | (div255(cr * ca + ((d >> 16) & 255) * ia) << 16) | (div255(cg * ca + ((d >> 8) & 255) * ia) << 8) | div255(cb * ca + (d & 255) * ia);
            }
        }
        iw += iwd * (float)n; uw += uwd * (float)n; vw += vwd * (float)n;
        (void)iw1;
    }
}

typedef void (*SpanFn)(const Ctx &, int, int, int, float, float, float, float, float, float, float, float);
template <int B, bool T, bool W> SpanFn pickWhite(bool white) { return white ? (SpanFn)spanFast<B, T, W, true> : (SpanFn)spanFast<B, T, W, false>; }
SpanFn pickSpan(const Ctx &c) {
    bool t = c.dTest, w = c.dWrite;
    if (c.blend == 0) {
        if (t) return w ? pickWhite<0, true, true>(c.white) : pickWhite<0, true, false>(c.white);
        return w ? pickWhite<0, false, true>(c.white) : pickWhite<0, false, false>(c.white);
    }
    if (t) return w ? pickWhite<1, true, true>(c.white) : pickWhite<1, true, false>(c.white);
    return w ? pickWhite<1, false, true>(c.white) : pickWhite<1, false, false>(c.white);
}

void rasterTriFast(const Ctx &c, SpanFn span, SV v0, SV v1, SV v2) {
    if (v1.y < v0.y) std::swap(v0, v1);
    if (v2.y < v0.y) std::swap(v0, v2);
    if (v2.y < v1.y) std::swap(v1, v2);
    float H = v2.y - v0.y;
    if (H < 1e-6f) return;
    float area2 = (v1.x - v0.x) * (v2.y - v0.y) - (v2.x - v0.x) * (v1.y - v0.y);
    if (!(std::fabs(area2) > 1e-6f)) return;
    float inv = 1.0f / area2;
    float ex1 = v1.x - v0.x, ex2 = v2.x - v0.x, ey1 = v1.y - v0.y, ey2 = v2.y - v0.y;
#define GRAD(f) const float f##dx = ((v1.f - v0.f) * ey2 - (v2.f - v0.f) * ey1) * inv, f##dy = ((v2.f - v0.f) * ex1 - (v1.f - v0.f) * ex2) * inv;
    GRAD(z) GRAD(iw) GRAD(uw) GRAD(vw)
#undef GRAD
    int ys = std::max(iceil(v0.y - 0.5f), c.cy0), ye = std::min(iceil(v2.y - 0.5f), c.cy1);
    float dShort1 = v1.y - v0.y, dShort2 = v2.y - v1.y;
    for (int y = ys; y < ye; ++y) {
        float yc = (float)y + 0.5f;
        float xa = v0.x + (v2.x - v0.x) * ((yc - v0.y) / H), xb;
        if (yc < v1.y) xb = dShort1 > 1e-6f ? v0.x + (v1.x - v0.x) * ((yc - v0.y) / dShort1) : v1.x;
        else xb = dShort2 > 1e-6f ? v1.x + (v2.x - v1.x) * ((yc - v1.y) / dShort2) : v1.x;
        float xl = xa < xb ? xa : xb, xr = xa < xb ? xb : xa;
        if (xr <= xl) continue;
        int i0 = iceil(xl - 0.5f), i1 = iceil(xr - 0.5f);
        if (i0 < c.cx0) i0 = c.cx0;
        if (i1 > c.cx1) i1 = c.cx1;
        if (i0 >= i1) continue;
        float dx = ((float)i0 + 0.5f) - v0.x, dy = yc - v0.y;
        span(c, y, i0, i1, v0.z + zdx * dx + zdy * dy, zdx, v0.iw + iwdx * dx + iwdy * dy, iwdx,
             v0.uw + uwdx * dx + uwdy * dy, uwdx, v0.vw + vwdx * dx + vwdy * dy, vwdx);
    }
}

} // namespace


void registerM3GNatives(VM &vm) {
    NAT("javax/microedition/m3g/Graphics3D.clear0([I[FIIIIIIZZ)V") {
        UNUSED;
        Array *fbA = (Array *)a[0].ref, *dA = (Array *)a[1].ref;
        if (!fbA) return;
        int fw = a[2].i, x0 = a[3].i, y0 = a[4].i, x1 = a[5].i, y1 = a[6].i; uint32_t col = (uint32_t)a[7].i;
        bool cc = a[8].i != 0, cd = a[9].i != 0;
        int fh = fw > 0 ? (int)(fbA->length / fw) : 0;
        x0 = std::max(x0, 0); y0 = std::max(y0, 0); x1 = std::min(x1, fw); y1 = std::min(y1, fh);
        uint32_t *fb = (uint32_t *)adata(fbA); float *d = dA && dA->length >= fbA->length ? (float *)adata(dA) : nullptr;
        for (int y = y0; y < y1; ++y) {
            if (cc) for (int x = x0; x < x1; ++x) fb[(size_t)y * fw + x] = col;
            if (cd && d) for (int x = x0; x < x1; ++x) d[(size_t)y * fw + x] = 1.0f;
        }
    };

    NAT("javax/microedition/m3g/Graphics3D.draw0([I[FLjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;[I[I[F[I)V") {
        UNUSED;
        Array *fbA = (Array *)a[0].ref, *dA = (Array *)a[1].ref, *pos = (Array *)a[2].ref, *tc = (Array *)a[3].ref, *col = (Array *)a[4].ref,
              *idx = (Array *)a[5].ref, *txA = (Array *)a[6].ref, *fpA = (Array *)a[7].ref, *ipA = (Array *)a[8].ref;
        if (!fbA || !pos || !idx || !fpA || !ipA || fpA->length < 28 || ipA->length < 29) return;
        const int *ip = (const int *)adata(ipA); const float *fp = (const float *)adata(fpA);
        Ctx c;
        c.fb = (uint32_t *)adata(fbA); c.fw = ip[0]; c.fh = ip[1];
        if ((int64_t)c.fw * c.fh > fbA->length || c.fw <= 0 || c.fh <= 0) return;
        c.depth = (dA && (int64_t)dA->length >= (int64_t)c.fw * c.fh) ? (float *)adata(dA) : nullptr;
        c.cx0 = std::max(ip[2], 0); c.cy0 = std::max(ip[3], 0); c.cx1 = std::min(ip[4], c.fw); c.cy1 = std::min(ip[5], c.fh);
        float vpX = (float)ip[6], vpY = (float)ip[7], vpW = (float)ip[8], vpH = (float)ip[9];
        int nIdx = std::min(ip[10], idx->length), posC = ip[11], tcC = ip[12], colC = ip[13], cull = ip[14];
        c.blend = ip[15]; static const bool noDepth = getenv("J2ME_M3G_NODEPTH") != nullptr; c.depthTest = noDepth ? 0 : ip[16]; c.depthWrite = ip[17]; c.colorWrite = ip[27]; c.alphaTh = ip[26];
        c.hasTex = ip[28] && txA && tc && tcC >= 2; c.tex = c.hasTex ? (const uint32_t *)adata(txA) : nullptr;
        c.tw = ip[18]; c.th = ip[19];
        if (c.hasTex && ((int64_t)c.tw * c.th > txA->length || c.tw <= 0 || c.th <= 0)) c.hasTex = 0;
        c.wrapS = ip[20]; c.wrapT = ip[21]; c.texFunc = ip[22];
        c.maskW = (c.tw > 0 && (c.tw & (c.tw - 1)) == 0) ? c.tw - 1 : -1; c.maskH = (c.th > 0 && (c.th & (c.th - 1)) == 0) ? c.th - 1 : -1;
        c.fogMode = ip[24]; c.fogColor = (uint32_t)ip[25]; c.fogNear = fp[23]; c.fogFar = fp[24]; c.fogDensity = fp[25];
        c.zBias = fp[27] * 1.0e-5f;
        c.dTest = c.depth && c.depthTest; c.dWrite = c.depth && c.depthWrite;
        c.kr = clamp255((int)((ip[23] >> 16) & 255)); c.kg = clamp255((int)((ip[23] >> 8) & 255)); c.kb = clamp255((int)(ip[23] & 255)); c.ka = (int)(((uint32_t)ip[23] >> 24) & 255);
        c.white = c.kr == 255 && c.kg == 255 && c.kb == 255 && c.ka == 255;
        static const bool noFast = getenv("J2ME_M3G_SLOW") != nullptr; c.fast = !noFast && c.hasTex && c.texFunc == 0 && c.fogMode == 0 && c.alphaTh == 0 && c.colorWrite && (c.blend == 0 || c.blend == 1) && c.wrapS && c.wrapT &&
                 c.maskW >= 0 && c.maskH >= 0 && c.tw <= 65536 && c.th <= 65536 && !(col && colC >= 3);
        c.shiftW = 0; if (c.fast) while ((1 << c.shiftW) < c.tw) ++c.shiftW;
        SpanFn spanFn = c.fast ? pickSpan(c) : nullptr;
        if (posC < 2 || posC > 4) return;
        int nv = pos->length / posC;
        if (c.hasTex) nv = std::min(nv, (int)(tc->length / tcC));
        const int *ix = (const int *)adata(idx);
        float defA = (float)(((uint32_t)ip[23] >> 24) & 255), defR = (float)((ip[23] >> 16) & 255), defG = (float)((ip[23] >> 8) & 255), defB = (float)(ip[23] & 255);
        const float *M = fp; float pscale = fp[16], pb0 = fp[17], pb1 = fp[18], pb2 = fp[19], tscale = fp[20], tb0 = fp[21], tb1 = fp[22];

        static std::vector<CV> cv; static std::vector<uint8_t> done;   // sin thread_local: el enlazador de Wii U no soporta TLS
        int nvTot = pos->length / posC; if (col && colC >= 3) nvTot = std::min(nvTot, (int)(col->length / colC));
        nv = std::min(nv, nvTot);
        cv.resize(nv); done.assign(nv, 0);
        auto fetch = [&](int i) -> const CV & {
            CV &o = cv[i];
            if (done[i]) return o;
            done[i] = 1;
            float px = comp(pos, i * posC, false) * pscale + pb0, py = comp(pos, i * posC + 1, false) * pscale + pb1;
            float pz = posC > 2 ? comp(pos, i * posC + 2, false) * pscale + pb2 : 0.0f;
            o.x = M[0] * px + M[1] * py + M[2] * pz + M[3];
            o.y = M[4] * px + M[5] * py + M[6] * pz + M[7];
            o.z = M[8] * px + M[9] * py + M[10] * pz + M[11];
            o.w = M[12] * px + M[13] * py + M[14] * pz + M[15];
            if (col && colC >= 3) {
                o.r = comp(col, i * colC, true); o.g = comp(col, i * colC + 1, true); o.b = comp(col, i * colC + 2, true);
                o.a = colC > 3 ? comp(col, i * colC + 3, true) : 255.0f;
                o.a = o.a * defA / 255.0f;
            } else { o.r = defR; o.g = defG; o.b = defB; o.a = defA; }
            if (c.hasTex) { o.u = comp(tc, i * tcC, false) * tscale + tb0; o.v = comp(tc, i * tcC + 1, false) * tscale + tb1; } else { o.u = o.v = 0; }
            return o;
        };

        for (int k = 0; k + 2 < nIdx; k += 3) {
            int i0 = ix[k], i1 = ix[k + 1], i2 = ix[k + 2];
            if (i0 < 0 || i1 < 0 || i2 < 0 || i0 >= nv || i1 >= nv || i2 >= nv) continue;
            CV in[3] = { fetch(i0), fetch(i1), fetch(i2) };
            // descarte trivial (todo fuera por un mismo lado)
            if ((in[0].x < -in[0].w && in[1].x < -in[1].w && in[2].x < -in[2].w) || (in[0].x > in[0].w && in[1].x > in[1].w && in[2].x > in[2].w) ||
                (in[0].y < -in[0].w && in[1].y < -in[1].w && in[2].y < -in[2].w) || (in[0].y > in[0].w && in[1].y > in[1].w && in[2].y > in[2].w) ||
                (in[0].z > in[0].w && in[1].z > in[1].w && in[2].z > in[2].w)) continue;
            // recorte contra el plano cercano (z + w >= eps)
            CV poly[4]; int np = 0;
            const float EPS = 1e-4f;
            for (int e = 0; e < 3; ++e) {
                const CV &P = in[e], &Q = in[(e + 1) % 3];
                float dp = P.z + P.w - EPS, dq = Q.z + Q.w - EPS;
                if (dp >= 0) poly[np++] = P;
                if ((dp >= 0) != (dq >= 0)) {
                    float tt = dp / (dp - dq); CV o; const float *pa = &P.x, *pb = &Q.x; float *po = &o.x;
                    for (int q = 0; q < 10; ++q) po[q] = pa[q] + (pb[q] - pa[q]) * tt;
                    if (np < 4) poly[np++] = o;
                }
            }
            if (np < 3) continue;
            SV sv[4];
            for (int q = 0; q < np; ++q) {
                const CV &P = poly[q]; float iw = 1.0f / P.w;
                sv[q].x = vpX + (P.x * iw * 0.5f + 0.5f) * vpW;
                sv[q].y = vpY + (0.5f - P.y * iw * 0.5f) * vpH;
                sv[q].z = P.z * iw; sv[q].iw = iw; sv[q].uw = P.u * iw; sv[q].vw = P.v * iw;
                sv[q].r = P.r; sv[q].g = P.g; sv[q].b = P.b; sv[q].a = P.a;
            }
            float area = (sv[1].x - sv[0].x) * (sv[2].y - sv[0].y) - (sv[2].x - sv[0].x) * (sv[1].y - sv[0].y);
            if (area == 0) continue;
            if ((cull > 0 && area > 0) || (cull < 0 && area < 0)) continue;
            if (c.fast) { rasterTriFast(c, spanFn, sv[0], sv[1], sv[2]); if (np == 4) rasterTriFast(c, spanFn, sv[0], sv[2], sv[3]); }
            else { rasterTri(c, sv[0], sv[1], sv[2]); if (np == 4) rasterTri(c, sv[0], sv[2], sv[3]); }
        }
    };
    // Mascot Capsule Micro3D v3 (com.mascotcapsule.micro3d.v3.Graphics3D) comparte el rasterizador con M3G
    {
        auto it = vm.natives.find("javax/microedition/m3g/Graphics3D.draw0([I[FLjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;[I[I[F[I)V");
        if (it != vm.natives.end()) vm.natives["com/mascotcapsule/micro3d/v3/Graphics3D.draw0([I[FLjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;[I[I[F[I)V"] = it->second;
        auto ic = vm.natives.find("javax/microedition/m3g/Graphics3D.clear0([I[FIIIIIIZZ)V");
        if (ic != vm.natives.end()) vm.natives["com/mascotcapsule/micro3d/v3/Graphics3D.clear0([I[FIIIIIIZZ)V"] = ic->second;
    }
}
