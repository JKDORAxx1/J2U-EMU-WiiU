package com.mascotcapsule.micro3d.v3;
import java.io.IOException;
/** Modelo 3D con esqueleto (MBAC, versiones 2 a 5). La geometría se procesa en Java; el rasterizado es nativo (m3g.cpp). */
public class Figure {
  static final int F_TRANSPARENT = 1, F_DOUBLE = 16, F_LIGHT = 32, F_SPEC = 64;   // bits 1..2 de material: modo de mezcla (0, 2, 4, 6)
  // ---- datos del modelo
  int nV, nBones, nPatterns, nTextures;
  float[] origV, origN;            // posición (unidades del modelo) y normal (4096 = 1.0) por vértice
  int[] boneLen, boneParent; float[] boneMtx;
  // triángulos con textura (ya ordenados por mezcla/cara/doble cara) y de color
  int nT, nC;
  int[] tIdx, tFlags, tFace, tPat; float[] tUV;         // tIdx: 3 por triángulo; tUV: 6 por triángulo
  int[] cIdx, cFlags, cPat, cRGB;
  int[] tGroups, cGroups;                               // grupos de 6 enteros: {mezcla, cara, doble cara, transparente, inicio, cuenta}
  // ---- estado
  float[] skinV, skinN; int pattern; int skinGen; float[] posT, posC; int posGen = -1;
  Texture[] textures; int textureIndex = -1;

  public Figure(byte[] b) {
    if (b == null) throw new NullPointerException();
    try { load(b); } catch (IOException e) { throw new RuntimeException(e.toString()); }
    skin(null);
  }
  public Figure(String name) throws IOException {
    if (name == null) throw new NullPointerException();
    byte[] b = Texture.readResource(name);
    if (b == null) throw new IOException("Resource not found: " + name);
    load(b); skin(null);
  }
  public final void dispose() {}
  public final int getNumPattern() { return nPatterns; }
  public final int getNumTextures() { return textures == null ? 0 : textures.length; }
  public final Texture getTexture() { return textureIndex < 0 ? null : textures[textureIndex]; }
  public final void selectTexture(int idx) {
    if (idx < 0 || idx >= getNumTextures()) throw new IllegalArgumentException();
    textureIndex = idx;
  }
  public final void setPattern(int idx) { pattern = idx; }
  public final void setPosture(ActionTable t, int action, int frame) {
    if (t == null) throw new NullPointerException();
    if (action < 0 || action >= t.getNumActions()) throw new IllegalArgumentException();
    pattern = t.patternAt(action, frame, pattern);
    float[] am = new float[nBones * 12];
    t.pose(action, frame, am);
    skin(am);
  }
  public final void setTexture(Texture tex) {
    if (tex == null) throw new NullPointerException();
    if (!tex.forModel) throw new IllegalArgumentException();
    textures = new Texture[] { tex }; textureIndex = 0;
  }
  public final void setTexture(Texture[] t) {
    if (t == null) throw new NullPointerException();
    if (t.length == 0) throw new IllegalArgumentException();
    for (int i = 0; i < t.length; i++) { if (t[i] == null) throw new NullPointerException(); if (!t[i].forModel) throw new IllegalArgumentException(); }
    textures = t; textureIndex = -1;
  }

  // ------------------------------------------------------------------ esqueleto
  /** Transforma vértices y normales con la jerarquía de huesos (más la pose de la acción, si hay). */
  void skin(float[] act) {
    skinGen++;
    if (skinV == null) { skinV = new float[nV * 3]; if (origN != null) skinN = new float[nV * 3]; }
    float[] tmp = new float[nBones * 12];
    int v = 0;
    for (int i = 0; i < nBones; i++) {
      int o = i * 12, p = boneParent[i];
      if (p < 0) System.arraycopy(boneMtx, o, tmp, o, 12); else mul(tmp, p * 12, boneMtx, o, tmp, o);
      if (act != null) mul(tmp, o, act, o, tmp, o);
      float m00 = tmp[o], m01 = tmp[o + 1], m02 = tmp[o + 2], m03 = tmp[o + 3], m10 = tmp[o + 4], m11 = tmp[o + 5], m12 = tmp[o + 6], m13 = tmp[o + 7];
      float m20 = tmp[o + 8], m21 = tmp[o + 9], m22 = tmp[o + 10], m23 = tmp[o + 11];
      for (int j = 0, n = boneLen[i]; j < n; j++, v++) {
        int k = v * 3; float x = origV[k], y = origV[k + 1], z = origV[k + 2];
        skinV[k] = x * m00 + y * m01 + z * m02 + m03; skinV[k + 1] = x * m10 + y * m11 + z * m12 + m13; skinV[k + 2] = x * m20 + y * m21 + z * m22 + m23;
        if (origN != null) {
          x = origN[k]; y = origN[k + 1]; z = origN[k + 2];
          skinN[k] = x * m00 + y * m01 + z * m02; skinN[k + 1] = x * m10 + y * m11 + z * m12; skinN[k + 2] = x * m20 + y * m21 + z * m22;
        }
      }
    }
  }
  /** r = a(3x4) * b(3x4) (r puede coincidir con a). */
  private static void mul(float[] a, int ao, float[] b, int bo, float[] r, int ro) {
    float l00 = a[ao], l01 = a[ao + 1], l02 = a[ao + 2], l03 = a[ao + 3], l10 = a[ao + 4], l11 = a[ao + 5], l12 = a[ao + 6], l13 = a[ao + 7];
    float l20 = a[ao + 8], l21 = a[ao + 9], l22 = a[ao + 10], l23 = a[ao + 11];
    float r00 = b[bo], r01 = b[bo + 1], r02 = b[bo + 2], r03 = b[bo + 3], r10 = b[bo + 4], r11 = b[bo + 5], r12 = b[bo + 6], r13 = b[bo + 7];
    float r20 = b[bo + 8], r21 = b[bo + 9], r22 = b[bo + 10], r23 = b[bo + 11];
    r[ro] = l00 * r00 + l01 * r10 + l02 * r20; r[ro + 1] = l00 * r01 + l01 * r11 + l02 * r21; r[ro + 2] = l00 * r02 + l01 * r12 + l02 * r22;
    r[ro + 3] = l00 * r03 + l01 * r13 + l02 * r23 + l03;
    r[ro + 4] = l10 * r00 + l11 * r10 + l12 * r20; r[ro + 5] = l10 * r01 + l11 * r11 + l12 * r21; r[ro + 6] = l10 * r02 + l11 * r12 + l12 * r22;
    r[ro + 7] = l10 * r03 + l11 * r13 + l12 * r23 + l13;
    r[ro + 8] = l20 * r00 + l21 * r10 + l22 * r20; r[ro + 9] = l20 * r01 + l21 * r11 + l22 * r21; r[ro + 10] = l20 * r02 + l21 * r12 + l22 * r22;
    r[ro + 11] = l20 * r03 + l21 * r13 + l22 * r23 + l23;
  }

  // ------------------------------------------------------------------ lectura MBAC
  private byte[] d; private int pos, cache, cached;
  private int ub() throws IOException { if (pos >= d.length) throw new IOException("EOF"); return d[pos++] & 0xff; }
  private int us() throws IOException { int a = ub(); return a | (ub() << 8); }
  private int ss() throws IOException { return (short) us(); }
  private int bits(int n) throws IOException {
    if (n > 25) throw new IOException("bad bit size " + n);
    while (n > cached) { cache |= ub() << cached; cached += 8; }
    int r = cache & ~(0xffffffff << n); cached -= n; cache >>>= n; return r;
  }
  private int sbits(int n) throws IOException { int z = 32 - n; return (bits(n) << z) >> z; }
  private void clearCache() { cache = 0; cached = 0; }

  private void load(byte[] data) throws IOException {
    d = data; pos = 0; clearCache();
    if (ub() != 'M' || ub() != 'B') throw new IOException("Not a MBAC file");
    int ver = ub();
    if (ub() != 0 || ver < 2 || ver > 5) throw new IOException("Unsupported MBAC version " + ver);
    int vFmt = 1, nFmt = 0, pFmt = 1, bFmt = 1;
    if (ver > 3) { vFmt = ub(); nFmt = ub(); pFmt = ub(); bFmt = ub(); }
    if (bFmt != 1) throw new IOException("Unexpected bone format " + bFmt);
    nV = us(); int nT3 = us(), nT4 = us(); nBones = us();
    int nC3 = 0, nC4 = 0, nCol = 0; nTextures = 1; nPatterns = 1;
    if (pFmt >= 3) { nC3 = us(); nC4 = us(); nTextures = us(); nPatterns = us(); nCol = us(); }
    if (nV > 21845 || nTextures > 16 || nPatterns > 33 || nCol > 256 || nTextures < 1 || nPatterns < 1) throw new IOException("MBAC format error");
    // cuántos polígonos por (patrón, textura): pat[p][0]={C3,C4}, pat[p][1+j]={T3,T4}
    int[][][] pat = new int[nPatterns][nTextures + 1][2];
    if (ver == 5) {
      for (int i = 0; i < nPatterns; i++) {
        pat[i][0][0] = us(); pat[i][0][1] = us();
        for (int j = 1; j <= nTextures; j++) { pat[i][j][0] = us(); pat[i][j][1] = us(); }
      }
    } else { pat[0][0][0] = nC3; pat[0][0][1] = nC4; pat[0][1][0] = nT3; pat[0][1][1] = nT4; }

    origV = new float[nV * 3];
    if (vFmt == 1) { for (int i = 0; i < origV.length; i++) origV[i] = ss(); }
    else if (vFmt == 2) {
      int[] sizes = { 8, 10, 13, 16 }; int i = 0;
      while (i < origV.length) {
        int chunk = bits(8), size = sizes[chunk >> 6], cnt = (chunk & 0x3f) + 1;
        if (i + cnt * 3 > origV.length) throw new IOException("vertex overflow");
        for (int k = 0; k < cnt * 3; k++) origV[i++] = sbits(size);
      }
    } else throw new IOException("Unexpected vertex format " + vFmt);
    clearCache();
    if (nFmt != 0) {
      origN = new float[nV * 3];
      if (nFmt == 1) { for (int i = 0; i < origN.length; i++) origN[i] = ss(); }
      else if (nFmt == 2) {
        int[] pool = { 0, 0, 4096, 0, 0, -4096, 0, 0 };
        for (int i = 0; i < nV; i++) {
          int x = bits(7), y, z;
          if (x == 64) { int t = bits(3); if (t > 5) throw new IOException("normal"); z = pool[t++]; y = pool[t++]; x = pool[t]; }
          else {
            x = (x << 25) >> 19; y = (bits(7) << 25) >> 19; int sign = bits(1);
            int dq = 4096 * 4096 - x * x - y * y; z = dq > 0 ? (int) Math.round(Math.sqrt(dq)) : 0; if (sign == 1) z = -z;
          }
          origN[i * 3] = x; origN[i * 3 + 1] = y; origN[i * 3 + 2] = z;
        }
      } else throw new IOException("Unsupported normal format " + nFmt);
    }
    clearCache();

    // polígonos de color (sin textura)
    int totC = nC3 + nC4; int[] cI = new int[totC * 4], cF = new int[totC], cRgb = new int[totC], cP = new int[totC];
    if (totC > 0) readPolyC(nCol, nC3, cI, cF, cRgb);
    // polígonos con textura
    int totT = nT3 + nT4; int[] tI = new int[totT * 4], tF = new int[totT], tU = new int[totT * 8];
    if (totT > 0) {
      if (pFmt == 1) readPolyV1(nT3, tI, tF, tU);
      else if (pFmt == 2) readPolyV2(nT3, tI, tF, tU);
      else if (pFmt == 3) readPolyV3(nT3, tI, tF, tU);
      else throw new IOException("Unexpected polygon format " + pFmt);
    }
    clearCache();
    // patrón y cara de cada polígono
    int c3 = 0, c4 = nC3, t3 = 0, t4 = nT3; int[] tP = new int[totT], tFc = new int[totT];
    for (int i = 0; i < nPatterns; i++) {
      int p = i == 0 ? 0 : 1 << i;
      for (int j = 0; j < pat[i][0][0] && c3 < nC3; j++) cP[c3++] = p;
      for (int j = 0; j < pat[i][0][1] && c4 < totC; j++) cP[c4++] = p;
      for (int tx = 0; tx < nTextures; tx++) {
        for (int j = 0; j < pat[i][tx + 1][0] && t3 < nT3; j++) { tP[t3] = p; tFc[t3++] = tx; }
        for (int j = 0; j < pat[i][tx + 1][1] && t4 < totT; j++) { tP[t4] = p; tFc[t4++] = tx; }
      }
    }
    // huesos
    boneLen = new int[nBones]; boneParent = new int[nBones]; boneMtx = new float[nBones * 12];
    int sum = 0;
    for (int i = 0; i < nBones; i++) {
      boneLen[i] = us(); boneParent[i] = ss();
      if (boneParent[i] < -1 || boneParent[i] >= nBones) throw new IOException("bad bone parent");
      for (int k = 0; k < 12; k++) { int v = ss(); boneMtx[i * 12 + k] = (k % 4 == 3) ? v : v * (1.0f / 4096.0f); }
      sum += boneLen[i];
    }
    if (sum != nV) throw new IOException("Bone vertices " + sum + " != " + nV);
    buildTriangles(nT3, nT4, tI, tF, tU, tP, tFc, nC3, nC4, cI, cF, cRgb, cP);
    d = null;
  }

  private void readPolyC(int nCol, int nC3, int[] idx, int[] flags, int[] rgb) throws IOException {
    int matBits = ub(), vBits = ub(), colBits = ub(), idBits = ub(); ub();
    int[] pal = new int[nCol];
    for (int i = 0; i < nCol; i++) {
      int r = bits(colBits), g = bits(colBits), b = bits(colBits);
      pal[i] = 0xFF000000 | ((r & 255) << 16) | ((g & 255) << 8) | (b & 255);
    }
    int tot = flags.length;
    for (int i = 0; i < tot; i++) {
      int mat = bits(matBits) << 1; int quad = i >= nC3 ? 1 : 0;
      int a = bits(vBits), b = bits(vBits), c = bits(vBits), dd = quad == 1 ? bits(vBits) : 0;
      if (a >= nV || b >= nV || c >= nV || dd >= nV) throw new IOException("index out of range");
      int ci = bits(idBits); if (ci >= nCol) throw new IOException("color id");
      idx[i * 4] = a; idx[i * 4 + 1] = b; idx[i * 4 + 2] = c; idx[i * 4 + 3] = quad == 1 ? dd : -1;
      flags[i] = mat; rgb[i] = pal[ci];
    }
  }
  private void tri(int[] idx, int[] flags, int[] uv, int i, int quad, int mat, int a, int b, int c, int dd) throws IOException {
    if (a >= nV || b >= nV || c >= nV || dd >= nV) throw new IOException("index out of range");
    idx[i * 4] = a; idx[i * 4 + 1] = b; idx[i * 4 + 2] = c; idx[i * 4 + 3] = quad == 1 ? dd : -1; flags[i] = mat;
  }
  private void readPolyV1(int nT3, int[] idx, int[] flags, int[] uv) throws IOException {
    for (int i = 0; i < flags.length; i++) {
      int quad = i >= nT3 ? 1 : 0, material = us();
      int a = us(), b = us(), c = us(), dd = quad == 1 ? us() : 0;
      int mat = ((material & 4) << 2) | ((material & 2) >> 1) | F_LIGHT;    // formato 1: siempre con iluminación
      tri(idx, flags, uv, i, quad, mat, a, b, c, dd);
      for (int k = 0; k < (quad == 1 ? 4 : 3) * 2; k++) uv[i * 8 + k] = ub();
    }
  }
  private void readPolyV2(int nT3, int[] idx, int[] flags, int[] uv) throws IOException {
    int matBits = ub(), vBits = ub();
    for (int i = 0; i < flags.length; i++) {
      int quad = i >= nT3 ? 1 : 0, mat = bits(matBits);
      int a = bits(vBits), b = bits(vBits), c = bits(vBits), dd = quad == 1 ? bits(vBits) : 0;
      tri(idx, flags, uv, i, quad, mat, a, b, c, dd);
      for (int k = 0; k < (quad == 1 ? 4 : 3) * 2; k++) uv[i * 8 + k] = bits(7);
    }
  }
  private void readPolyV3(int nT3, int[] idx, int[] flags, int[] uv) throws IOException {
    int matBits = bits(8), vBits = bits(8), uvBits = bits(8); bits(8);
    for (int i = 0; i < flags.length; i++) {
      int quad = i >= nT3 ? 1 : 0, mat = bits(matBits);
      int a = bits(vBits), b = bits(vBits), c = bits(vBits), dd = quad == 1 ? bits(vBits) : 0;
      tri(idx, flags, uv, i, quad, mat, a, b, c, dd);
      for (int k = 0; k < (quad == 1 ? 4 : 3) * 2; k++) uv[i * 8 + k] = bits(uvBits) & 0xff;
    }
  }

  /** Divide los cuadriláteros en dos triángulos (a,b,c) y (c,b,d) y ordena por (mezcla, cara, doble cara). */
  private void buildTriangles(int nT3, int nT4, int[] tI, int[] tF, int[] tU, int[] tP, int[] tFc,
                              int nC3, int nC4, int[] cI, int[] cF, int[] cRgb, int[] cP) {
    // --- con textura
    int quads = 0; for (int i = 0; i < nT3 + nT4; i++) if (tI[i * 4 + 3] >= 0) quads++;
    nT = (nT3 + nT4) + quads;
    int[] oi = new int[nT * 3], of = new int[nT], op = new int[nT], ofc = new int[nT]; float[] ou = new float[nT * 6];
    int n = 0;
    for (int i = 0; i < nT3 + nT4; i++) {
      int a = tI[i * 4], b = tI[i * 4 + 1], c = tI[i * 4 + 2], dd = tI[i * 4 + 3];
      float ua = tU[i * 8], va = tU[i * 8 + 1], ub_ = tU[i * 8 + 2], vb = tU[i * 8 + 3], uc = tU[i * 8 + 4], vc = tU[i * 8 + 5];
      oi[n * 3] = a; oi[n * 3 + 1] = b; oi[n * 3 + 2] = c; of[n] = tF[i]; op[n] = tP[i]; ofc[n] = tFc[i];
      ou[n * 6] = ua; ou[n * 6 + 1] = va; ou[n * 6 + 2] = ub_; ou[n * 6 + 3] = vb; ou[n * 6 + 4] = uc; ou[n * 6 + 5] = vc; n++;
      if (dd >= 0) {
        float ud = tU[i * 8 + 6], vd = tU[i * 8 + 7];
        oi[n * 3] = c; oi[n * 3 + 1] = b; oi[n * 3 + 2] = dd; of[n] = tF[i]; op[n] = tP[i]; ofc[n] = tFc[i];
        ou[n * 6] = uc; ou[n * 6 + 1] = vc; ou[n * 6 + 2] = ub_; ou[n * 6 + 3] = vb; ou[n * 6 + 4] = ud; ou[n * 6 + 5] = vd; n++;
      }
    }
    // orden estable por clave = (((mezcla>>1)*nTex + cara)*2 + doble)*2 + transparente
    int nk = 4 * nTextures * 4; int[] cnt = new int[nk + 1];
    int[] key = new int[nT];
    for (int i = 0; i < nT; i++) {
      int f = of[i];
      key[i] = (((((f & 6) >> 1) * nTextures + Math.min(ofc[i], nTextures - 1)) * 2) + ((f & F_DOUBLE) != 0 ? 1 : 0)) * 2 + (f & F_TRANSPARENT);
      cnt[key[i] + 1]++;
    }
    for (int i = 0; i < nk; i++) cnt[i + 1] += cnt[i];
    int[] start = new int[nk + 1]; System.arraycopy(cnt, 0, start, 0, nk + 1);
    tIdx = new int[nT * 3]; tFlags = new int[nT]; tFace = new int[nT]; tPat = new int[nT]; tUV = new float[nT * 6];
    for (int i = 0; i < nT; i++) {
      int o = cnt[key[i]]++;
      System.arraycopy(oi, i * 3, tIdx, o * 3, 3); System.arraycopy(ou, i * 6, tUV, o * 6, 6);
      tFlags[o] = of[i]; tFace[o] = Math.min(ofc[i], nTextures - 1); tPat[o] = op[i];
    }
    int ng = 0; for (int k = 0; k < nk; k++) if (start[k + 1] > start[k]) ng++;
    tGroups = new int[ng * 6]; int g = 0;
    for (int k = 0; k < nk; k++) if (start[k + 1] > start[k]) {
      int dk = k >> 1, tr = k & 1;
      tGroups[g * 6] = (dk / 2 / nTextures) << 1; tGroups[g * 6 + 1] = (dk / 2) % nTextures; tGroups[g * 6 + 2] = dk & 1; tGroups[g * 6 + 3] = tr;
      tGroups[g * 6 + 4] = start[k]; tGroups[g * 6 + 5] = start[k + 1] - start[k]; g++;
    }
    // --- de color
    int cq = 0; for (int i = 0; i < nC3 + nC4; i++) if (cI[i * 4 + 3] >= 0) cq++;
    nC = (nC3 + nC4) + cq;
    int[] ci2 = new int[nC * 3], cf2 = new int[nC], cp2 = new int[nC], cr2 = new int[nC]; n = 0;
    for (int i = 0; i < nC3 + nC4; i++) {
      int a = cI[i * 4], b = cI[i * 4 + 1], c = cI[i * 4 + 2], dd = cI[i * 4 + 3];
      ci2[n * 3] = a; ci2[n * 3 + 1] = b; ci2[n * 3 + 2] = c; cf2[n] = cF[i]; cp2[n] = cP[i]; cr2[n] = cRgb[i]; n++;
      if (dd >= 0) { ci2[n * 3] = c; ci2[n * 3 + 1] = b; ci2[n * 3 + 2] = dd; cf2[n] = cF[i]; cp2[n] = cP[i]; cr2[n] = cRgb[i]; n++; }
    }
    int nkc = 8; int[] cc = new int[nkc + 1]; int[] ck = new int[nC];
    for (int i = 0; i < nC; i++) { ck[i] = (((cf2[i] & 6) >> 1) * 2) + ((cf2[i] & F_DOUBLE) != 0 ? 1 : 0); cc[ck[i] + 1]++; }
    for (int i = 0; i < nkc; i++) cc[i + 1] += cc[i];
    int[] cs = new int[nkc + 1]; System.arraycopy(cc, 0, cs, 0, nkc + 1);
    cIdx = new int[nC * 3]; cFlags = new int[nC]; cPat = new int[nC]; cRGB = new int[nC];
    for (int i = 0; i < nC; i++) {
      int o = cc[ck[i]]++;
      System.arraycopy(ci2, i * 3, cIdx, o * 3, 3); cFlags[o] = cf2[i]; cPat[o] = cp2[i]; cRGB[o] = cr2[i];
    }
    int ngc = 0; for (int k = 0; k < nkc; k++) if (cs[k + 1] > cs[k]) ngc++;
    cGroups = new int[ngc * 6]; g = 0;
    for (int k = 0; k < nkc; k++) if (cs[k + 1] > cs[k]) {
      cGroups[g * 6] = (k / 2) << 1; cGroups[g * 6 + 1] = 0; cGroups[g * 6 + 2] = k & 1; cGroups[g * 6 + 3] = 0;
      cGroups[g * 6 + 4] = cs[k]; cGroups[g * 6 + 5] = cs[k + 1] - cs[k]; g++;
    }
  }
}
